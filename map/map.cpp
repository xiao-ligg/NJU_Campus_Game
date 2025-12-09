#include "Map.h"
#include <QDebug>
#include <algorithm>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QTransform>
#include <set>
#include <map>
// ======================
// 构造 / 析构
// ======================
Map::Map(const QString& mapPath)
    : m_mapPath(mapPath)
{
    m_animationTimer.start();
}

Map::~Map() {}

// ======================
// 加载 TMX 文件
// ======================
bool Map::load()
{
    if (!m_map.load(m_mapPath.toStdString())) {
        qWarning() << "Failed to load map:" << m_mapPath;
        return false;
    }
    // qDebug()<<"successfully load map"<<m_mapPath.toStdString();
    m_width  = m_map.getTileCount().x;
    m_height = m_map.getTileCount().y;
    m_tileWidth  = m_map.getTileSize().x;
    m_tileHeight = m_map.getTileSize().y;

    m_playerSpawn = QPointF(m_tileWidth, m_tileHeight);

    cacheTileImages();   // 缓存 tileset 图片
    collectLayers();     // 分类收集 background/building/building2/objectgroup


    parseCollision();
    parseEvents();

    return true;
}

// ======================
// 缓存 tileset 图片（GID -> QImage）以及动画帧信息
// ======================
namespace {
QRect tileRectForID(const tmx::Tileset& ts, std::uint32_t localID)
{
    const int tileW = ts.getTileSize().x;
    const int tileH = ts.getTileSize().y;
    int columns = ts.getColumnCount();
    if (columns <= 0) columns = 1;
    const int spacing = ts.getSpacing();
    const int margin = ts.getMargin();

    int col = static_cast<int>(localID % columns);
    int row = static_cast<int>(localID / columns);
    int x = margin + col * (tileW + spacing);
    int y = margin + row * (tileH + spacing);

    return QRect(x, y, tileW, tileH);
}
}

void Map::cacheTileImages()
{
    m_gidToImage.clear();
    m_tileAnimations.clear();

    QFileInfo mapInfo(m_mapPath);
    QDir mapDir = mapInfo.dir();

    const auto& tilesets = m_map.getTilesets();
    for (const auto& ts : tilesets)
    {
        QString imgPath = QString::fromStdString(ts.getImagePath());
        
        // 尝试多种路径解析方式
        QString resolvedPath;
        
        // 1. 尝试直接使用路径（可能是绝对路径或已解析的相对路径）
        if (QFile::exists(imgPath)) {
            resolvedPath = imgPath;
        }
        // 2. 尝试相对于地图文件目录
        else {
            QString relativeToMap = mapDir.absoluteFilePath(imgPath);
            if (QFile::exists(relativeToMap)) {
                resolvedPath = relativeToMap;
            }
            // 3. 尝试只使用文件名，在地图文件目录中查找
            else {
                QFileInfo imgInfo(imgPath);
                QString fileName = imgInfo.fileName();
                QString inMapDir = mapDir.absoluteFilePath(fileName);
                if (QFile::exists(inMapDir)) {
                    resolvedPath = inMapDir;
                }
                // 4. 尝试使用原始路径（如果还没有尝试过）
                else {
                    resolvedPath = relativeToMap;
                }
            }
        }

        QImage tilesetImage(resolvedPath);
        if (tilesetImage.isNull()) {
            qWarning() << "Failed to load tileset image:" << resolvedPath
                       << "(original path:" << imgPath << ")";
            qWarning() << "Tileset name:" << QString::fromStdString(ts.getName());
            continue;
        }

        // qDebug() << "Successfully loaded tileset image:" << resolvedPath;

        unsigned int firstGID = ts.getFirstGID();
        int tileW = ts.getTileSize().x;
        int tileH = ts.getTileSize().y;
        std::uint32_t tileCount = ts.getTileCount();
        int columns = ts.getColumnCount();
        if (columns <= 0) {
            columns = std::max(1, tilesetImage.width() / tileW);
        }

        // // qDebug() << "[Tileset]" << QString::fromStdString(ts.getName())
        //          << "firstGID:" << firstGID
        //          << "tileCount:" << tileCount
        //          << "columns:" << columns
        //          << "image:" << resolvedPath
        //          << "(original:" << imgPath << ")";

        int loadedTileCount = 0;
        for (std::uint32_t localID = 0; localID < tileCount; ++localID)
        {
            QRect rect = tileRectForID(ts, localID);
            bool inside = tilesetImage.rect().contains(rect);
            if (!inside) {
                static std::map<QString, std::set<std::uint32_t>> warnedTilesets;
                if (warnedTilesets[QString::fromStdString(ts.getName())].count(localID) == 0) {
                    qWarning() << "Tile rect out of bounds:"
                               << "tileset" << QString::fromStdString(ts.getName())
                               << "localID" << localID
                               << "rect" << rect
                               << "imageRect" << tilesetImage.rect();
                    warnedTilesets[QString::fromStdString(ts.getName())].insert(localID);
                }
                continue;
            }

            unsigned int gid = firstGID + localID;
            m_gidToImage[gid] = tilesetImage.copy(rect);
            loadedTileCount++;
        }
        
        qDebug() << "  Loaded" << loadedTileCount << "out of" << tileCount << "tiles for tileset" << QString::fromStdString(ts.getName());

        for (const auto& tile : ts.getTiles())
        {
            unsigned int gid = firstGID + tile.ID;

            if (!tile.animation.frames.empty())
            {
                TileAnimation anim;
                for (const auto& frame : tile.animation.frames)
                {
                    uint32_t frameGid = frame.tileID;
                    if (frameGid < firstGID || frameGid >= firstGID + tileCount) {
                        frameGid += firstGID;
                    }
                    anim.frames.push_back(frameGid);
                    anim.durations.push_back(frame.duration);
                    qDebug() << "  Animation frame for GID" << gid
                             << "frame tileID" << frame.tileID
                             << "=> global" << frameGid
                             << "duration" << frame.duration;
                }
                m_tileAnimations[gid] = anim;
                qDebug() << " Stored animation for GID" << gid
                         << "frame count:" << anim.frames.size();
            }
        }
    }

    qDebug() << "Loaded tilesets, total GIDs:" << m_gidToImage.size()
             << ", animations:" << m_tileAnimations.size();
}



// ======================
// 按类型分类图层
// ======================
void Map::collectLayers()
{
    m_backgroundLayers.clear();
    m_buildingLayers.clear();
    m_building2Layers.clear();
    m_objectLayers.clear();

    const auto& layers = m_map.getLayers();
    for (const auto& layer : layers)
    {
        if (layer->getType() == tmx::Layer::Type::Tile)
        {
            auto tileLayer = dynamic_cast<const tmx::TileLayer*>(layer.get());
            QString name = QString::fromStdString(layer->getName()).toLower();

            if (name.contains("background"))
                m_backgroundLayers.push_back(tileLayer);
            else if (name.contains("building2"))
                m_building2Layers.push_back(tileLayer);
            else if (name.contains("building"))
                m_buildingLayers.push_back(tileLayer);
        }
        else if (layer->getType() == tmx::Layer::Type::Object)
        {
            m_objectLayers.push_back(dynamic_cast<const tmx::ObjectGroup*>(layer.get()));
        }
    }
}

// ======================
// 处理翻转/旋转
//enum FlipFlag
//{
//    Horizontal = 0x8,
//    Vertical = 0x4,
//    Diagonal = 0x2
//};
// ======================
static QImage applyTransform(uint32_t gid, uint8_t flipFlags, const QImage& img)
{
    QTransform t;

    // flipFlags: bit0=H, bit1=V, bit2=D (对角线)
    bool flipH = flipFlags & 0x8;
    bool flipV = flipFlags & 0x4;
    bool flipD = flipFlags & 0x2;

    if (flipD) {
        t.rotate(90);
        t.scale(1, -1);
    }

    if (flipH) t.scale(-1, 1);
    if (flipV) t.scale(1, -1);

    return img.transformed(t);
}

// ======================
// 渲染地图（自动适应窗口大小）
// ======================
void Map::renderMap(QPainter* painter,
                    const QPointF& offset,
                    const QSizeF& windowSize,
                    bool fitToWindow)
{
    if (!painter) return;

    float mapPixelW = m_width * m_tileWidth;
    float mapPixelH = m_height * m_tileHeight;

    float scaleX = 1.f;
    float scaleY = 1.f;

    if (fitToWindow && windowSize.isValid()) {
        scaleX = windowSize.width() / mapPixelW;
        scaleY = windowSize.height() / mapPixelH;
    }

    // scaleX=1;
    // scaleY=1;

    auto renderLayer = [&](const tmx::TileLayer* layer) {
        const auto& tiles = layer->getTiles();
        int w = layer->getSize().x;
        int h = layer->getSize().y;

        for (int ty = 0; ty < h; ++ty) {
            for (int tx = 0; tx < w; ++tx) {
                const auto& tile = tiles[ty * w + tx];
                if (tile.ID == 0) continue; // 空 tile

                uint32_t gid = tile.ID;
                if (m_tileAnimations.count(gid)) {
                    const TileAnimation& anim = m_tileAnimations[gid];
                    int frameIndex = getAnimationFrameIndex(anim);
                    if (!anim.frames.empty())
                        gid = anim.frames[frameIndex % anim.frames.size()];
                }

                auto itImg = m_gidToImage.find(gid);
                if (itImg == m_gidToImage.end()) {
                    // 只警告一次每个缺失的 GID，避免刷屏
                    static std::set<uint32_t> warnedGids;
                    if (warnedGids.find(gid) == warnedGids.end()) {
                        qWarning() << "Missing GID in layer:" << gid
                                   << "at tile (" << tx << "," << ty << ")";
                        warnedGids.insert(gid);
                    }
                    continue;
                }

                QImage img = applyTransform(gid, tile.flipFlags, itImg->second);

                QRectF dest(
                    offset.x() + tx * m_tileWidth * scaleX,
                    offset.y() + ty * m_tileHeight * scaleY,
                    m_tileWidth * scaleX,
                    m_tileHeight * scaleY
                    );

                painter->drawImage(dest, img);
            }
        }
    };

    for (auto L : m_backgroundLayers) renderLayer(L);
    for (auto L : m_buildingLayers)    renderLayer(L);

    renderObjects(*painter, offset, scaleX, scaleY);

    for (auto L : m_building2Layers)   renderLayer(L);
}



// ======================
// 解析阻挡层
// ======================
void Map::parseCollision()
{
    m_blockCache.clear();

    auto process = [&](const std::vector<const tmx::TileLayer*>& layers) {
        for (auto layer : layers)
        {
            const auto& tiles = layer->getTiles();
            int width = m_width;

            for (size_t i = 0; i < tiles.size(); ++i)
            {
                if (tiles[i].ID != 0)
                {
                    int x = i % width;
                    int y = i / width;
                    m_blockCache[QPoint(x, y)] = true;
                }
            }
        }
    };

    process(m_buildingLayers);
    process(m_building2Layers);
}

// ======================
// 解析 ObjectGroup -> MapEvent
// ======================

void Map::parseEvents()
{
    m_events.clear();

    for (auto objLayer : m_objectLayers)
    {
        for (const auto& obj : objLayer->getObjects())
        {
            MapEvent ev;

            // 位置
            ev.position = QPointF(obj.getPosition().x, obj.getPosition().y);

            // 尺寸
            const auto& aabb = obj.getAABB();
            ev.size = QSizeF(aabb.width, aabb.height);

            // 类型 / 名称
            ev.type = QString::fromStdString(obj.getName());

            // 可见性
            ev.visible = obj.visible();

            // GID 和翻转
            ev.gid = obj.getTileID();
            ev.flipFlags = obj.getFlipFlags();

            // 读取 properties
            for (const auto& p : obj.getProperties())
            {
                QString key = QString::fromStdString(p.getName());

                switch (p.getType())
                {
                case tmx::Property::Type::String:
                    ev.props[key] = QString::fromStdString(p.getStringValue());
                    break;
                case tmx::Property::Type::Float:
                    ev.props[key] = p.getFloatValue();
                    break;
                case tmx::Property::Type::Int:
                    ev.props[key] = p.getIntValue();
                    break;
                case tmx::Property::Type::Boolean:
                    ev.props[key] = (bool)p.getBoolValue();
                    break;
                default:
                    break;
                }
            }

            // 保存到事件列表
            m_events.push_back(ev);

            QString typeLower = ev.type.toLower();
            bool isPlayerSpawn = (typeLower == "playerspawn" ||
                                  typeLower == "player_spawn" ||
                                  typeLower == "spawnpoint");

            if (!isPlayerSpawn) {
                auto propIt = ev.props.find("playerSpawn");
                if (propIt != ev.props.end() && propIt->second.toBool()) {
                    isPlayerSpawn = true;
                }
            }

            if (isPlayerSpawn) {
                QPointF spawnPos = ev.position;
                if (ev.size.isValid()) {
                    spawnPos.rx() += ev.size.width() / 2.0;
                    spawnPos.ry() += ev.size.height() / 2.0;
                }
                m_playerSpawn = spawnPos;
                qDebug() << "Player spawn set to" << m_playerSpawn << "from object" << ev.type;
            }

            // ===== qDebug 输出 =====
            // qDebug() << "Object:"
            //          << "Name =" << ev.type
            //          << ", Position =" << ev.position
            //          << ", Size =" << ev.size
            //          << ", GID =" << ev.gid
            //          << ", FlipFlags =" << ev.flipFlags
            //          << ", Visible =" << ev.visible
            //          << ", Properties count =" << ev.props.size();
        }
    }
}

void Map::renderObjects(QPainter& painter, const QPointF& offset,
                        float scaleX, float scaleY)
{
    for (const auto& ev : m_events)
        renderObject(painter, ev, offset, scaleX, scaleY);
}

void Map::renderObject(QPainter& painter, const MapEvent& ev,
                       const QPointF& offset, float scaleX, float scaleY)
{
    if (!ev.visible) return;
    if (ev.gid == 0) return;

    // ===== 1. 处理动画，与 tile 层一致 =====
    uint32_t gid = ev.gid;

    // 如果是动画 GID，则选择当前动画帧
    if (m_tileAnimations.count(gid))
    {
        const TileAnimation& anim = m_tileAnimations[gid];
        int frame = getAnimationFrameIndex(anim);   // 你前面已有这个算法
        gid = anim.frames[frame];
    }

    // ===== 2. 从缓存中取图像 =====
    if (!m_gidToImage.count(gid)) {
        qWarning() << "Object: Missing GID:" << gid;
        return;
    }
    QImage tileImg = m_gidToImage[gid];

    auto itImg = m_gidToImage.find(gid);
    if (itImg == m_gidToImage.end()) {
        qWarning() << "Object: Missing GID image for" << gid;
        return;
    }

    QImage finalImg = applyTransform(gid, ev.flipFlags, itImg->second);

    QSizeF drawSize = ev.size;
    if (drawSize.isEmpty()) {
        drawSize = finalImg.size();
    }

    QPointF drawPos = ev.position;
    drawPos.ry() -= drawSize.height();

    QRectF dest(
        offset.x() + drawPos.x() * scaleX,
        offset.y() + drawPos.y() * scaleY,
        drawSize.width() * scaleX,
        drawSize.height() * scaleY
    );

    painter.drawImage(dest, finalImg);
}

int Map::getAnimationFrameIndex(const TileAnimation& anim) const
{
    if (anim.frames.empty() || anim.durations.empty()) return 0;

    int total = 0;
    int count = std::min(anim.frames.size(), anim.durations.size());
    for (int i = 0; i < count; ++i) total += anim.durations[i];
    if (total <= 0) return 0;

    qint64 elapsed = m_animationTimer.isValid() ? m_animationTimer.elapsed() : 0;
    int t = static_cast<int>(elapsed % total);

    int acc = 0;
    for (int i = 0; i < count; ++i)
    {
        acc += anim.durations[i];
        if (t < acc) return i;
    }
    return 0;
}


// ======================
// tile 是否阻挡
// ======================
bool Map::isBlocked(int tileX, int tileY) const
{
    QPoint key(tileX, tileY);
    auto it = m_blockCache.find(key);
    return it != m_blockCache.end() && it->second;
}

// ======================
// Getter
// ======================
const std::vector<MapEvent>& Map::events() const { return m_events; }
int Map::widthInTiles() const { return m_width; }
int Map::heightInTiles() const { return m_height; }
int Map::tileWidth() const { return m_tileWidth; }
int Map::tileHeight() const { return m_tileHeight; }
