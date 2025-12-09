#include "game.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QFont>
#include <QFontMetrics>
#include <QUrl>
#include <QFile>
#include "../CONSTANTS.h"
#include "../core/gametimesystem.h"
#include "../core/eventtimeconfig.h"

Game::Game(QObject* parent)
    : QObject(parent)
{
    //在这里加入所有用到的地图
    m_mapPaths.push_back(MAP_PLAYGROUND_PATH);
    m_mapPaths.push_back(MAP_DORMITORY_PATH);
    m_mapPaths.push_back(MAP_LIBRARY_PATH);
    m_mapPaths.push_back(MAP_ClASSROOM_PATH);
    m_mapPaths.push_back(MAP_CLASSROOM_OPT_PATH);
    // 初始化固定大小的地图数组，与 m_mapPaths 一一对应
    m_maps.resize(m_mapPaths.size());
    
    // 初始化BGM播放器
    m_audioOutput = new QAudioOutput(this);
    m_bgmPlayer = new QMediaPlayer(this);
    m_bgmPlayer->setAudioOutput(m_audioOutput);
    m_bgmPlayer->setLoops(QMediaPlayer::Infinite);  // 循环播放
    m_audioOutput->setVolume(0.5);  // 设置音量（0.0-1.0）
}

bool Game::initialize(int firstMapIndex)
{
    return initialize(firstMapIndex, PLAYER_KIANA_IDLE_PATH, PLAYER_KIANA_IDLE_FRAME_COUNT,
                      PLAYER_KIANA_WALK_PATH, PLAYER_KIANA_WALK_FRAME_COUNT);
}

bool Game::initialize(int firstMapIndex, const QString& playerIdlePath, int playerIdleFrameCount,
                      const QString& playerWalkPath, int playerWalkFrameCount)
{
    if (firstMapIndex < 0 || firstMapIndex >= m_mapPaths.size()) return false;
    if (firstMapIndex >= static_cast<int>(m_maps.size())) return false;

    // 创建第一张地图
    auto map = std::make_unique<Map>(QString::fromStdString(m_mapPaths[firstMapIndex]));
    if (!map->load()) {
        // qDebug() << "Failed to load map:" << QString::fromStdString(m_mapPaths[firstMapIndex]);
        return false;
    }

    // m_maps 大小已在构造函数中固定，直接使用索引
    m_maps[firstMapIndex] = std::move(map);
    currentMapIndex = firstMapIndex;
    
    // qDebug() << "Initialized game with map at index" << firstMapIndex << ":" << QString::fromStdString(m_mapPaths[firstMapIndex]);
    m_activeEvent = nullptr;
    m_lastEvent = nullptr;
    m_blockEventRetrigger = false;
    m_waitForMoveAfterEvent = false;
    m_lastEventPlayerPos = QPointF();
    m_eventsInRange.clear();

    // 创建玩家
    m_player = std::make_unique<Player>();
    QPointF spawn = getCurrentMap() ? getCurrentMap()->playerSpawnPoint() : QPointF(PLAYER_DEFAULT_SPAWN_X, PLAYER_DEFAULT_SPAWN_Y);
    m_player->setPosition(spawn);

    // 设置玩家动画
    m_player->initialize(playerIdlePath, PLAYER_FRAME_WIDTH, PLAYER_FRAME_HEIGHT, playerIdleFrameCount, PlayerStates::Idle);
    m_player->initialize(playerWalkPath, PLAYER_FRAME_WIDTH, PLAYER_FRAME_HEIGHT, playerWalkFrameCount, PlayerStates::Walking);
    
    // 注意：grade不再在初始化时计算，只在完成期中、期末、体测时计算

    if (!loadWorldMap(MAP_WORLD_OVERVIEW_PATH)) {
        qWarning() << "Failed to load world overview map:" << QString::fromStdString(MAP_WORLD_OVERVIEW_PATH);
    }

    // 播放当前地图的BGM
    playBGMForMap(firstMapIndex);

    m_gameState = GameState::Gameplay;
    return true;
}

void Game::render(QPainter& painter)
{
    if (!getCurrentMap() || !m_player) return;

    QSizeF windowSizeF = QSize(MAINWINDOW_SIZE_X, MAINWINDOW_SIZE_Y);
    float scaleX = windowSizeF.width() / (getCurrentMap()->widthInTiles() * getCurrentMap()->tileWidth());
    float scaleY = windowSizeF.height() / (getCurrentMap()->heightInTiles() * getCurrentMap()->tileHeight());

    // 玩家居中
    QPointF offset;
    offset.setX(windowSizeF.width() / 2 - m_player->getPosition().x() * scaleX);
    offset.setY(windowSizeF.height() / 2 - m_player->getPosition().y() * scaleY);

    // 限制偏移量
    offset.setX(qBound(
        -getCurrentMap()->widthInTiles() * getCurrentMap()->tileWidth() * scaleX + windowSizeF.width(),
        offset.x(),
        0.f
        ));
    offset.setY(qBound(
        -getCurrentMap()->heightInTiles() * getCurrentMap()->tileHeight() * scaleY + windowSizeF.height(),
        offset.y(),
        0.f
        ));

    getCurrentMap()->renderMap(&painter, offset, windowSizeF, true);

    // 绘制玩家时同步地图的缩放与偏移
    m_player->draw(&painter, offset, scaleX, scaleY);
    
    // 绘制 NPC 头顶对话
    renderNPCSpeechBubble(painter, offset, scaleX, scaleY);
}


void Game::update(float deltaTime)
{
    if (!m_player || !getCurrentMap()) return;

    QPointF oldPos = m_player->getPosition();
    m_player->update(deltaTime);

    // 碰撞检测 - 以角色脚下中心作为检测点，避免碰撞箱与显示错位
    QPointF feetPos = m_player->getFeetPosition();
    int tileX = int(feetPos.x()) / getCurrentMap()->tileWidth();
    int tileY = int(feetPos.y()) / getCurrentMap()->tileHeight();
    if (getCurrentMap()->isBlocked(tileX,tileY))
        m_player->setPosition(oldPos);
    else m_player->setPosition(m_player->getPosition());

    // 事件检测 - 边缘触发模式
    QPointF playerPos = m_player->getPosition();

    // 如果正在处理事件，不检测新事件
    if (m_activeEvent) return;
    
    // 等待玩家移动一定距离后再允许触发新事件
    if (m_waitForMoveAfterEvent) {
        float moveDx = playerPos.x() - m_lastEventPlayerPos.x();
        float moveDy = playerPos.y() - m_lastEventPlayerPos.y();
        const float minMoveDist = EVENT_TRIGGER_RADIUS * EVENT_TRIGGER_RADIUS * EVENT_TRIGGER_MIN_MOVE_FACTOR;
        if ((moveDx * moveDx + moveDy * moveDy) <= minMoveDist) {
            return;
        }
        m_waitForMoveAfterEvent = false;
    }

    // 辅助函数：检查事件是否有 Plot 属性（大小写不敏感）
    auto hasPlotProperty = [](const MapEvent& ev) -> bool {
        QString plotKeyLower = "plot";
        for (const auto& prop : ev.props) {
            if (prop.first.toLower() == plotKeyLower) {
                return true;
            }
        }
        return false;
    };
    
    // 辅助函数：检查事件是否只有 Dialogue 属性（NPC对话）
    auto hasOnlyDialogueProperty = [](const MapEvent& ev) -> bool {
        bool hasDialogue = false;
        bool hasOtherProps = false;
        QString plotKeyLower = "plot";
        QString eventTypeKeyLower = "eventtype";
        QString dialogueFileKeyLower = "dialoguefile";
        QString messageKeyLower = "message";
        
        for (const auto& prop : ev.props) {
            QString propKeyLower = prop.first.toLower();
            
            // 检查是否是 Dialogue 属性
            if (propKeyLower.startsWith("dialogue") && propKeyLower != dialogueFileKeyLower) {
                hasDialogue = true;
                continue;
            }
            
            // 检查是否是其他重要属性（Plot、eventType、dialogueFile、message）
            if (propKeyLower == plotKeyLower || 
                propKeyLower == eventTypeKeyLower || 
                propKeyLower == dialogueFileKeyLower ||
                propKeyLower == messageKeyLower) {
                hasOtherProps = true;
                break;
            }
            
            // 其他属性也认为不是纯NPC对话
            hasOtherProps = true;
            break;
        }
        
        return hasDialogue && !hasOtherProps;
    };
    
    // 边缘触发逻辑 - 只触发有 Plot 属性的事件
    std::set<const MapEvent*> newEventsInRange;
    
    for (const auto& ev : getCurrentMap()->events()) {
        // 跳过玩家出生点
        if(ev.type=="PlayerSpawn") continue;
        
        // 跳过只有 Dialogue 属性的 NPC（这些只显示对话气泡，不触发剧情窗口）
        if (hasOnlyDialogueProperty(ev)) {
            continue;
        }
        
        // 计算距离
        float dx = playerPos.x() - ev.position.x();
        float dy = playerPos.y() - ev.position.y();
        float distSq = dx*dx + dy*dy;
        
        // 检查是否在触发半径内
        if (distSq <= EVENT_TRIGGER_RADIUS * EVENT_TRIGGER_RADIUS) {
            // 只有包含 Plot 属性的事件才加入触发列表
            if (hasPlotProperty(ev)) {
                newEventsInRange.insert(&ev);
                
                // 边缘触发：只在首次进入半径时触发
                if (m_eventsInRange.find(&ev) == m_eventsInRange.end()) {
                    // 这是新进入的事件
                    // 根据任务进度选择事件版本
                    const MapEvent* selectedEvent = selectEventVersion(&ev);
                    if (!selectedEvent) {
                        continue;  // 版本选择失败，跳过此事件
                    }
                    
                    // 检查事件触发时间条件
                    if (m_eventTimeConfig && m_timeSystem) {
                        // 获取事件的Plot和dialogueFile属性
                        QString plotValue;
                        QString dialogueFile;
                        
                        // 查找Plot属性（大小写不敏感）
                        for (const auto& prop : selectedEvent->props) {
                            QString propKeyLower = prop.first.toLower();
                            if (propKeyLower == "plot") {
                                plotValue = prop.second.toString();
                            } else if (propKeyLower == "dialoguefile") {
                                dialogueFile = prop.second.toString();
                            }
                        }
                        
                        // 检查时间条件
                        if (!m_eventTimeConfig->canTriggerEvent(plotValue, dialogueFile, m_timeSystem)) {
                            // 时间未到，跳过触发
                            int triggerMonth, triggerDay;
                            GameTimeSystem::TimePeriod triggerPeriod;
                            if (m_eventTimeConfig->getEventTriggerTime(plotValue, dialogueFile, triggerMonth, triggerDay, triggerPeriod)) {
                                // 输出任务名称、JSON文件路径和触发时间
                                QString taskId = plotValue.isEmpty() ? 
                                                 m_eventTimeConfig->getTaskIdFromDialogueFile(dialogueFile) : 
                                                 plotValue;
                                QString periodStr;
                                switch (triggerPeriod) {
                                    case GameTimeSystem::TimePeriod::Morning: periodStr = "Morning"; break;
                                    case GameTimeSystem::TimePeriod::Afternoon: periodStr = "Afternoon"; break;
                                    case GameTimeSystem::TimePeriod::Evening: periodStr = "Evening"; break;
                                    case GameTimeSystem::TimePeriod::Night: periodStr = "Night"; break;
                                }
                                qDebug() << "Game: Event time not reached - Task:" << taskId 
                                         << "JSON:" << dialogueFile 
                                         << "Required Time:" << triggerMonth << "月" << triggerDay << "日" << periodStr;
                            }
                            continue;  // 跳过此事件
                        }
                    }
                    
                    m_activeEvent = selectedEvent;
                    if (m_player) {
                        m_player->clearInputs();
                    }
                    emit eventTriggered(m_activeEvent);
                    break;  // 一次只触发一个事件
                }
            }
        }
    }
    
    // 更新当前在半径内的事件集合
    m_eventsInRange = newEventsInRange;
    
    // 检测 NPC 头顶对话
    const MapEvent* nearestNPCWithDialogue = nullptr;
    float nearestDistSq = NPC_SPEECH_BUBBLE_RADIUS * NPC_SPEECH_BUBBLE_RADIUS;
    
    for (const auto& ev : getCurrentMap()->events()) {
        // 跳过玩家出生点
        if (ev.type == "PlayerSpawn") continue;
        
        // 检查是否有 Dialogue 属性
        bool hasDialogue = false;
        for (int i = 1; i <= NPC_MAX_DIALOGUE_COUNT; ++i) {
            QString key = QString("Dialogue%1").arg(i);
            if (ev.props.find(key) != ev.props.end()) {
                hasDialogue = true;
                break;
            }
        }
        
        if (!hasDialogue) continue;
        
        // 计算 NPC 中心位置（Tiled 中 position 是底部坐标）
        QPointF npcCenter;
        if (ev.size.height() > 0) {
            // 有尺寸信息，计算中心点
            npcCenter = QPointF(
                ev.position.x() + ev.size.width() / 2.0,
                ev.position.y() - ev.size.height() / 2.0  // Tiled y 坐标从底部开始
            );
        } else {
            // 没有尺寸信息，使用 position（假设是中心点）
            npcCenter = ev.position;
        }
        
        // 计算玩家到 NPC 中心的距离
        float dx = playerPos.x() - npcCenter.x();
        float dy = playerPos.y() - npcCenter.y();
        float distSq = dx * dx + dy * dy;
        
        // 找到最近的 NPC
        if (distSq < nearestDistSq) {
            nearestNPCWithDialogue = &ev;
            nearestDistSq = distSq;
        }
    }
    
    // 更新当前对话气泡
    if (nearestNPCWithDialogue) {
        // 如果是新的 NPC 或者当前没有对话，随机选择一条对话
        if (m_currentSpeechBubble.npc != nearestNPCWithDialogue || m_currentSpeechBubble.text.isEmpty()) {
            m_currentSpeechBubble.npc = nearestNPCWithDialogue;
            m_currentSpeechBubble.text = getRandomNPCDialogue(nearestNPCWithDialogue);
            m_currentSpeechBubble.position = nearestNPCWithDialogue->position;
            m_currentSpeechBubble.npcSize = nearestNPCWithDialogue->size;
        }
    } else {
        // 玩家离开范围，清除对话
        m_currentSpeechBubble.npc = nullptr;
        m_currentSpeechBubble.text.clear();
    }
}


bool Game::changeMap(int index)
{
    if (index < 0 || index >= m_mapPaths.size()) return false;
    if (index >= static_cast<int>(m_maps.size())) return false;

    // 检查地图是否已加载
    if (m_maps[index]) {
        currentMapIndex = index;
        QPointF spawn = getCurrentMap() ? getCurrentMap()->playerSpawnPoint() : QPointF(PLAYER_DEFAULT_SPAWN_X, PLAYER_DEFAULT_SPAWN_Y);
        m_player->setPosition(spawn);
        // 清空上一张地图留下的键盘和鼠标输入存留
        if (m_player) {
            m_player->clearInputs();
        }
        m_activeEvent = nullptr;
        m_lastEvent = nullptr;
        m_blockEventRetrigger = false;
        m_waitForMoveAfterEvent = false;
        m_lastEventPlayerPos = QPointF();
        m_eventsInRange.clear();  // 清空边缘触发状态
        m_currentSpeechBubble.npc = nullptr;  // 清除对话气泡
        m_currentSpeechBubble.text.clear();
        
        // 切换BGM
        playBGMForMap(index);
        
        // qDebug() << "Switched to already loaded map at index" << index;
        return true;
    }

    // 创建新地图（m_maps 大小已在构造函数中固定）
    auto map = std::make_unique<Map>(QString::fromStdString(m_mapPaths[index]));
    if (!map->load()) {
        qWarning() << "Failed to load map at index" << index << ":" << QString::fromStdString(m_mapPaths[index]);
        return false;
    }
    
    // m_maps 大小已在构造函数中固定，直接使用索引
    m_maps[index] = std::move(map);
    currentMapIndex = index;
    
    QPointF spawn = getCurrentMap() ? getCurrentMap()->playerSpawnPoint() : QPointF(PLAYER_DEFAULT_SPAWN_X, PLAYER_DEFAULT_SPAWN_Y);
    m_player->setPosition(spawn);
    // 清空上一张地图留下的键盘和鼠标输入存留
    if (m_player) {
        m_player->clearInputs();
    }
    m_activeEvent = nullptr;
    m_lastEvent = nullptr;
    m_blockEventRetrigger = false;
    m_waitForMoveAfterEvent = false;
    m_lastEventPlayerPos = QPointF();
    m_eventsInRange.clear();  // 清空边缘触发状态
    m_currentSpeechBubble.npc = nullptr;  // 清除对话气泡
    m_currentSpeechBubble.text.clear();
    
    // 切换BGM
    playBGMForMap(index);
    
    // qDebug() << "Loaded and switched to map at index" << index << ":" << QString::fromStdString(m_mapPaths[index]);
    return true;
}

void Game::handleMouseClick(const QPointF& pos)
{
    if (m_gameState == GameState::MainMenu) {
        // 处理菜单按钮点击
        // qDebug() << "Menu clicked at:" << pos;
    } else if (m_gameState == GameState::Gameplay) {
        // 游戏中点击处理事件或选择题
        // qDebug() << "Game clicked at:" << pos;
    }
}

void Game::handleEventDialogClosed(bool accepted)
{
    Q_UNUSED(accepted);
    if (m_activeEvent) {
        // 记录玩家位置，要求玩家移动一定距离后才能触发新事件
        m_waitForMoveAfterEvent = true;
        if (m_player) {
            m_lastEventPlayerPos = m_player->getPosition();
        } else {
            m_lastEventPlayerPos = QPointF();
        }
        
        // 清空当前活动事件
        m_activeEvent = nullptr;
    }
}

QString Game::getRandomNPCDialogue(const MapEvent* npc) const
{
    if (!npc) return QString();
    
    // 收集所有 Dialogue 属性
    QVector<QString> dialogues;
    for (int i = 1; i <= NPC_MAX_DIALOGUE_COUNT; ++i) {
        QString key = QString("Dialogue%1").arg(i);
        auto it = npc->props.find(key);
        if (it != npc->props.end()) {
            QString text = it->second.toString();
            if (!text.isEmpty()) {
                dialogues.append(text);
            }
        }
    }
    
    if (dialogues.isEmpty()) return QString();
    
    // 随机选择一条
    int index = QRandomGenerator::global()->bounded(dialogues.size());
    return dialogues[index];
}

void Game::renderNPCSpeechBubble(QPainter& painter, const QPointF& offset, float scaleX, float scaleY)
{
    if (!m_currentSpeechBubble.npc || m_currentSpeechBubble.text.isEmpty()) {
        return;
    }
    
    // 计算 NPC 头顶位置
    // Tiled 中对象的 position 是底部中心，renderObject 会将 y 减去高度
    // 所以我们也要做同样的处理
    QPointF npcDrawPos = m_currentSpeechBubble.position;
    npcDrawPos.ry() -= m_currentSpeechBubble.npcSize.height();  // Tiled 坐标从底部开始
    
    QPointF npcTopCenter(
        npcDrawPos.x() + m_currentSpeechBubble.npcSize.width() / 2.0,
        npcDrawPos.y()  // 已经是顶部了
    );
    
    // 转换为屏幕坐标
    QPointF screenPos(
        offset.x() + npcTopCenter.x() * scaleX,
        offset.y() + npcTopCenter.y() * scaleY - NPC_SPEECH_BUBBLE_OFFSET_Y
    );
    
    // 设置字体（支持中文）
    QFont font(NPC_SPEECH_BUBBLE_FONT_FAMILY, NPC_SPEECH_BUBBLE_FONT_SIZE);
    font.setBold(false);
    painter.setFont(font);
    
    QFontMetrics fm(font);
    QRect textRect = fm.boundingRect(m_currentSpeechBubble.text);
    
    // 设置气泡大小和位置
    int bubbleWidth = textRect.width() + NPC_SPEECH_BUBBLE_PADDING * 2;
    int bubbleHeight = textRect.height() + NPC_SPEECH_BUBBLE_PADDING * 2;
    
    QRectF bubbleRect(
        screenPos.x() - bubbleWidth / 2.0,
        screenPos.y() - bubbleHeight - NPC_SPEECH_BUBBLE_MARGIN,
        bubbleWidth,
        bubbleHeight
    );
    
    // 绘制气泡背景（半透明黑色圆角矩形）
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0, 0, 0, NPC_SPEECH_BUBBLE_BORDER_ALPHA), NPC_SPEECH_BUBBLE_BORDER_WIDTH));
    painter.setBrush(QBrush(QColor(0, 0, 0, NPC_SPEECH_BUBBLE_BG_ALPHA)));
    painter.drawRoundedRect(bubbleRect, NPC_SPEECH_BUBBLE_BORDER_RADIUS, NPC_SPEECH_BUBBLE_BORDER_RADIUS);
    
    // 绘制对话文字
    painter.setPen(QPen(Qt::white));
    painter.drawText(bubbleRect, Qt::AlignCenter, m_currentSpeechBubble.text);
}

bool Game::loadWorldMap(const std::string& path)
{
    if (path.empty()) {
        m_worldMap.reset();
        return false;
    }

    auto overview = std::make_unique<Map>(QString::fromStdString(path));
    if (!overview->load()) {
        return false;
    }

    m_worldMap = std::move(overview);
    return true;
}

void Game::playBGMForMap(int mapIndex)
{
    // 注意：音乐开关状态由MainWindow控制，这里只负责播放
    // 如果需要在Game类中也检查音乐开关，可以添加m_musicEnabled成员变量
    if (!m_bgmPlayer || !m_audioOutput) {
        qWarning() << "BGM player not initialized";
        return;
    }
    
    QString bgmPath;
    
    // 根据地图索引选择对应的BGM
    switch (mapIndex) {
        case 0:  // Playground
            bgmPath = BGM_PLAYGROUND_PATH;
            break;
        case 1:  // Dormitory
            bgmPath = BGM_DORMITORY_PATH;
            break;
        case 2:  // Library
            bgmPath = BGM_LIBRARY_PATH;
            break;
        case 3:  // Classroom
            bgmPath = BGM_CLASSROOM_PATH;
            break;
        default:
            qWarning() << "Unknown map index for BGM:" << mapIndex;
            return;
    }
    
    // 检查文件是否存在
    if (!QFile::exists(bgmPath)) {
        qWarning() << "BGM file not found:" << bgmPath;
        return;
    }
    
    // 如果新BGM与当前播放的BGM相同，则继续播放，不切换
    if (m_currentBGMPath == bgmPath && 
        m_bgmPlayer->playbackState() == QMediaPlayer::PlayingState) {
        // qDebug() << "BGM already playing for map" << mapIndex << ", continuing:" << bgmPath;
        return;
    }
    
    // 只有当BGM不同时才切换
    // 停止当前播放
    if (m_bgmPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_bgmPlayer->stop();
    }
    
    // 设置新的BGM并播放
    m_bgmPlayer->setSource(QUrl::fromLocalFile(bgmPath));
    m_bgmPlayer->play();
    m_currentBGMPath = bgmPath;  // 更新当前BGM路径
    
    // qDebug() << "Playing BGM for map" << mapIndex << ":" << bgmPath;
}

void Game::stopBGM()
{
    if (m_bgmPlayer && m_bgmPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_bgmPlayer->stop();
    }
    m_currentBGMPath.clear();  // 清空当前BGM路径
}

void Game::setMusicEnabled(bool enabled)
{
    if (!enabled) {
        // 关闭音乐：停止BGM
        stopBGM();
    } else {
        // 开启音乐：如果当前有地图，播放对应的BGM
        if (currentMapIndex >= 0 && currentMapIndex < static_cast<int>(m_maps.size())) {
            playBGMForMap(currentMapIndex);
        }
    }
}

// ======================
// 任务系统：事件版本选择
// ======================

const MapEvent* Game::selectEventVersion(const MapEvent* baseEvent) {
    if (!baseEvent || !m_player) {
        return baseEvent;  // 没有玩家或事件，返回原事件
    }
    
    // 检查是否有事件序列（eventSequence）
    auto eventSequenceIt = baseEvent->props.find("eventSequence");
    if (eventSequenceIt != baseEvent->props.end()) {
        QString eventSequenceStr = eventSequenceIt->second.toString();
        if (!eventSequenceStr.isEmpty()) {
            // 解析事件序列（用逗号或分号分隔）
            QStringList eventFiles;
            QStringList parts = eventSequenceStr.split(',', Qt::SkipEmptyParts);
            for (const QString& part : parts) {
                QStringList subParts = part.split(';', Qt::SkipEmptyParts);
                eventFiles.append(subParts);
            }
            
            // 按顺序检查每个事件的前置条件
            for (const QString& eventFile : eventFiles) {
                QString trimmedFile = eventFile.trimmed();
                if (trimmedFile.isEmpty()) {
                    continue;
                }
                
                // 创建临时MapEvent来检查前置条件
                MapEvent tempEvent = *baseEvent;
                tempEvent.props["dialogueFile"] = trimmedFile;
                tempEvent.props["eventType"] = "Dialogue";
                
                // 从EventTimeConfig获取事件顺序和时间要求
                // 事件触发顺序完全按照event_times.json中的顺序
                bool canTrigger = false;
                
                if (m_eventTimeConfig && m_timeSystem) {
                    // 获取当前事件在有序列表中的位置
                    QString normalizedFile = m_eventTimeConfig->normalizeDialogueFile(trimmedFile);
                    QString taskId = m_eventTimeConfig->getTaskIdFromDialogueFile(trimmedFile);
                    int currentVersion = m_player->getStats().getTaskProgress(taskId);
                    
                    // 如果任务已完成（版本>=1），跳过
                    if (currentVersion >= 1) {
                        // qDebug() << "Game: Event" << taskId << "already completed (version" << currentVersion << "), skipping";
                        continue;
                    }
                    
                    // 检查时间要求（从EventTimeConfig读取）
                    QString plotValue;
                    for (const auto& prop : baseEvent->props) {
                        if (prop.first.toLower() == "plot") {
                            plotValue = prop.second.toString();
                            break;
                        }
                    }
                    
                    if (m_eventTimeConfig->canTriggerEvent(plotValue, "data/events/dialogues/" + trimmedFile, m_timeSystem)) {
                        // 检查前置条件：需要上一个事件完成
                        QList<QMap<QString, QVariant>> orderedEvents = m_eventTimeConfig->getOrderedEvents();
                        int currentIndex = -1;
                        
                        // 找到当前事件在列表中的位置
                        for (int i = 0; i < orderedEvents.size(); ++i) {
                            const QMap<QString, QVariant>& eventInfo = orderedEvents[i];
                            QString eventDialogueFile = eventInfo["dialogueFile"].toString();
                            QString eventPlot = eventInfo["plot"].toString();
                            
                            bool match = false;
                            if (!normalizedFile.isEmpty() && m_eventTimeConfig->normalizeDialogueFile(eventDialogueFile) == normalizedFile) {
                                if (plotValue.isEmpty() || eventPlot == plotValue) {
                                    match = true;
                                }
                            } else if (!plotValue.isEmpty() && eventPlot == plotValue) {
                                match = true;
                            }
                            
                            if (match) {
                                currentIndex = i;
                                break;
                            }
                        }
                        
                        if (currentIndex >= 0) {
                            // 先检查当前任务是否已经完成，如果已完成则不能重复触发
                            int currentVersion = m_player->getStats().getTaskProgress(taskId);
                            if (currentVersion >= 1) {
                                // 任务已完成，不能重复触发
                                // qDebug() << "Game: Event" << taskId << "already completed (version" << currentVersion << "), cannot trigger again";
                            } else {
                                // 检查前置条件：如果是第一个事件，可以直接触发；否则需要上一个事件完成
                                if (currentIndex == 0) {
                                    canTrigger = true;
                                    // qDebug() << "Game: First event" << taskId << "can trigger";
                                } else {
                                    // 需要上一个事件完成
                                    const QMap<QString, QVariant>& prevEventInfo = orderedEvents[currentIndex - 1];
                                    QString prevDialogueFile = prevEventInfo["dialogueFile"].toString();
                                    QString prevTaskId = m_eventTimeConfig->getTaskIdFromDialogueFile(prevDialogueFile);
                                    int prevVersion = m_player->getStats().getTaskProgress(prevTaskId);

                                    if (prevVersion >= 1) {
                                        canTrigger = true;
                                        // qDebug() << "Game: Event" << taskId << "can trigger (prev event" << prevTaskId << "completed, version" << prevVersion << ")";
                                    } else {
                                        // qDebug() << "Game: Event" << taskId << "cannot trigger (prev event" << prevTaskId << "not completed, version" << prevVersion << ")";
                                    }
                                }
                            }
                        } else {
                            // 事件不在配置列表中，默认允许触发（向后兼容）
                            canTrigger = true;
                            // qDebug() << "Game: Event" << taskId << "not in config, allowing trigger (backward compatibility)";
                        }
                    } else {
                        // qDebug() << "Game: Event" << taskId << "time not reached";
                    }
                } else {
                    // 没有时间配置系统，默认允许触发（向后兼容）
                    QString taskId = trimmedFile.split('/').last();
                    taskId = taskId.left(taskId.lastIndexOf('.'));
                    int currentVersion = m_player->getStats().getTaskProgress(taskId);
                    if (currentVersion < 1) {
                        canTrigger = true;
                        // qDebug() << "Game: No time config system, allowing trigger for" << taskId;
                    }
                }
                
                if (canTrigger) {
                    // 找到第一个满足条件的事件，使用它
                    // qDebug() << "Game: Selected event from sequence:" << trimmedFile;
                    m_selectedEventVersion = tempEvent;
                    return &m_selectedEventVersion;
                }
            }
            
            // 如果所有事件都不满足条件，检查是否可以返回"所有任务已完成"的通知
            // 而不是返回第一个事件（因为时间可能未到）
            MapEvent allCompletedEvent = *baseEvent;
            allCompletedEvent.props["eventType"] = "Notification";
            allCompletedEvent.props["message"] = "所有任务已完成或时间未到！";
            allCompletedEvent.props["description"] = "所有任务已完成或时间未到！";
            m_selectedEventVersion = allCompletedEvent;
            // qDebug() << "Game: All events in sequence either completed or time not reached, returning notification.";
            return &m_selectedEventVersion;
        }
    }
    
    // 1. 从事件属性中读取任务ID（taskId）
    QString taskId;
    auto taskIdIt = baseEvent->props.find("taskId");
    if (taskIdIt != baseEvent->props.end()) {
        taskId = taskIdIt->second.toString();
    } else {
        // 如果没有指定taskId，使用事件的type或name作为taskId
        // 对于子事件，使用eventType；对于普通事件，使用type
        auto eventTypeIt = baseEvent->props.find("eventType");
        if (eventTypeIt != baseEvent->props.end()) {
            taskId = eventTypeIt->second.toString();
        } else {
            taskId = baseEvent->type;
        }
    }
    
    // 2. 获取当前任务进度（版本号）
    int currentVersion = m_player->getStats().getTaskProgress(taskId);
    
    // 3. 检查前置条件：从高版本向低版本检查，找到第一个满足前置条件的版本
    int selectedVersion = currentVersion;
    for (int version = currentVersion; version >= 0; version--) {
        // 检查该版本是否有前置条件要求
        QString requiredTasksKey = QString("requiredTasks_v%1").arg(version);
        auto requiredTasksIt = baseEvent->props.find(requiredTasksKey);
        
        if (requiredTasksIt != baseEvent->props.end()) {
            // 有前置条件，需要检查
            QString requiredTasksStr = requiredTasksIt->second.toString();
            if (checkRequiredTasks(requiredTasksStr)) {
                // 前置条件满足，使用此版本
                selectedVersion = version;
                // qDebug() << "Game: Version" << version << "of task" << taskId 
                //          << "meets prerequisites, selected";
                break;
            } else {
                // 前置条件不满足，继续检查更低版本
                // qDebug() << "Game: Version" << version << "of task" << taskId 
                //          << "requires tasks not completed, checking lower version...";
                continue;
            }
        } else {
            // 没有前置条件，直接使用此版本
            selectedVersion = version;
            break;
        }
    }
    
    // 4. 创建对应版本的事件
    m_selectedEventVersion = createEventVersion(baseEvent, selectedVersion);
    
    // qDebug() << "Game: Selected version" << selectedVersion
             //<< "for task" << taskId
             //<< "(current task_progress[" << taskId << "] = " << currentVersion << ")";
    
    return &m_selectedEventVersion;
}

bool Game::checkRequiredTasks(const QString& requiredTasksStr) {
    if (requiredTasksStr.isEmpty()) {
        return true;  // 没有前置条件，直接通过
    }
    
    if (!m_player) {
        return false;  // 没有玩家，无法检查
    }
    
    // 解析前置任务字符串
    // 格式1: "task1:1,task2:1" - 明确指定版本要求
    // 格式2: "task1,task2" - 默认要求版本>=1
    QStringList taskList = requiredTasksStr.split(',', Qt::SkipEmptyParts);
    
    for (const QString& taskStr : taskList) {
        QString trimmedTask = taskStr.trimmed();
        if (trimmedTask.isEmpty()) {
            continue;
        }
        
        // 检查是否包含版本号
        QStringList parts = trimmedTask.split(':');
        QString taskId = parts[0].trimmed();
        int requiredVersion = 1;  // 默认要求版本>=1
        
        if (parts.size() >= 2) {
            // 有明确指定版本号
            bool ok;
            requiredVersion = parts[1].trimmed().toInt(&ok);
            if (!ok) {
                qWarning() << "Game: Invalid version number in requiredTasks:" << parts[1];
                requiredVersion = 1;  // 解析失败，使用默认值
            }
        }
        
        // 检查该任务的当前版本
        int currentVersion = m_player->getStats().getTaskProgress(taskId);
        
        if (currentVersion < requiredVersion) {
            // 前置任务未完成
            // qDebug() << "Game: Required task" << taskId 
                     //<< "version" << requiredVersion
                     //<< "not met (current:" << currentVersion << ")";
            return false;
        }
    }
    
    // 所有前置任务都满足条件
    return true;
}

MapEvent Game::createEventVersion(const MapEvent* baseEvent, int version) {
    MapEvent versionedEvent = *baseEvent;  // 复制基础事件
    
    if (version == 0) {
        // 版本0：使用原始属性（无后缀）
        return versionedEvent;
    }
    
    // 版本N：查找带 _vN 后缀的属性，替换原始属性
    QString versionSuffix = QString("_v%1").arg(version);
    
    // 遍历所有属性，查找版本特定属性
    for (auto it = baseEvent->props.begin(); it != baseEvent->props.end(); ++it) {
        QString key = it->first;
        
        // 如果属性名以 _vN 结尾，说明这是版本N的属性
        if (key.endsWith(versionSuffix)) {
            // 去掉后缀，得到原始属性名
            QString baseKey = key.left(key.length() - versionSuffix.length());
            
            // 替换版本化事件中的属性
            versionedEvent.props[baseKey] = it->second;
            
            // qDebug() << "Game: Replaced property" << baseKey 
                     //<< "with version" << version << "value:" << it->second.toString();
        }
    }
    
    return versionedEvent;
}
