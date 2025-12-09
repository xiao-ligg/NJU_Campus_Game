#ifndef MAP_H
#define MAP_H

#include <QString>
#include <QPoint>
#include <QPointF>
#include <QImage>
#include <QPainter>
#include <QElapsedTimer>
#include <vector>
#include <map>
#include <memory>
#include <variant>
#include <QtGlobal>
#include <tmxlite/Map.hpp>
#include <tmxlite/TileLayer.hpp>
#include <tmxlite/ObjectGroup.hpp>
#include <tmxlite/Tileset.hpp>

/**
 * @brief 地图事件结构
 */
struct MapEvent {
    QPointF position;                 // 对象位置
    QSizeF size;                       // 对象尺寸（AABB）
    QString type;                       // 对象 type / name
    std::map<QString, QVariant> props; // 属性
    uint32_t gid = 0;                  // tile GID（0 表示无图像）
    uint8_t flipFlags = 0;             // tile 翻转信息
    bool visible = true;               // 是否可见
};


struct TileAnimation {
    std::vector<uint32_t> frames; // GID 列表
    std::vector<int> durations;   // 每帧持续时间，单位毫秒
};
/**
 * @brief 用于 std::map 的 QPoint 比较器
 */
struct QPointCompare {
    bool operator()(const QPoint& a, const QPoint& b) const {
        if (a.x() != b.x())
            return a.x() < b.x();
        return a.y() < b.y();
    }
};

class Map {
public:
    explicit Map(const QString& mapPath);
    ~Map();

    bool load();  // 加载 TMX

    // 绘制整个地图（所有可视层）
   // void renderMap(QPainter* painter, const QPointF& offset = QPointF(0,0));
    // offset: 地图绘制偏移（相机位置）
    // windowSize: 窗口大小，用于计算缩放
    // fitToWindow: 是否让地图自适应窗口大小
    void renderMap(QPainter* painter, const QPointF& offset = QPointF(0,0),const QSizeF& windowSize = QSizeF(), bool fitToWindow = false);

    //对象层要单独写渲染函数
    /// 渲染单个 object（使用 ev.gid 取得瓦片图像）
    void renderObject(QPainter& painter, const MapEvent& ev,
                      const QPointF& offset, float scaleX, float scaleY);

    /// 渲染所有 object（遍历 m_events）
    void renderObjects(QPainter& painter, const QPointF& offset,
                       float scaleX, float scaleY);


    bool isBlocked(int tileX, int tileY) const;

    // 获取事件层中所有事件
    const std::vector<MapEvent>& events() const;

    QPointF playerSpawnPoint() const { return m_playerSpawn; }

    // 地图尺寸
    int widthInTiles() const;
    int heightInTiles() const;
    int tileWidth() const;
    int tileHeight() const;


    void saveRawGids(const tmx::TileLayer* layer);
private:
    QString m_mapPath;
    tmx::Map m_map;

    int m_width = 0;
    int m_height = 0;
    int m_tileWidth = 0;
    int m_tileHeight = 0;
    // 原始 GID 保存（保留旋转/翻转位）
    //std::map<const tmx::TileLayer*, std::vector<uint32_t>> m_rawTileGids;

    // 瓦片图片缓存 (GID -> QImage)
    std::map<unsigned int, QImage> m_gidToImage;

    // 不同类型的瓦片层
    std::vector<const tmx::TileLayer*> m_backgroundLayers;
    std::vector<const tmx::TileLayer*> m_buildingLayers;
    std::vector<const tmx::TileLayer*> m_building2Layers;

    // 事件层
    std::vector<const tmx::ObjectGroup*> m_objectLayers;

    // 是否阻挡 tile 的缓存 (tile 坐标 -> 是否 blocked)
    std::map<QPoint, bool, QPointCompare> m_blockCache;

    // 所有mapobject
    std::vector<MapEvent> m_events;
    //动画帧信息
    std::map<uint32_t, TileAnimation> m_tileAnimations;
    int getAnimationFrameIndex(const TileAnimation& anim) const;
    QElapsedTimer m_animationTimer;
    QPointF m_playerSpawn {32.f, 32.f};
    // 私有方法
    void cacheTileImages();
    void collectLayers();        // 分层收集 background/building/building2/objectgroup
    void parseCollision();       // 解析 collision 层到 m_blockCache
    void parseEvents();          // 解析 object layer 到 m_events
};

#endif // MAP_H
