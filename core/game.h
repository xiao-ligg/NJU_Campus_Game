#pragma once
#include <QObject>
#include <QPointF>
#include <QVector>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <memory>
#include <vector>
#include <string>
#include <set>

#include "../entity/player.h"
#include "../map/map.h"

class GameTimeSystem;
class EventTimeConfig;

enum class GameState {
    MainMenu,
    Gameplay,
    Pause,
    GameOver,
    Victory
};

class Game : public QObject {
    Q_OBJECT
public:
    explicit Game(QObject* parent = nullptr);
    ~Game() override = default;

    // 初始化游戏，通过index创建第一张地图
    bool initialize(int firstMapIndex);
    // 初始化游戏，通过index创建第一张地图，并设置玩家
    bool initialize(int firstMapIndex, const QString& playerIdlePath, int playerIdleFrameCount,
                    const QString& playerWalkPath, int playerWalkFrameCount);

    // 更新游戏逻辑
    void update(float deltaTime);

    // 渲染
    void render(QPainter& painter);

    // 获取玩家对象
    Player* getPlayer() const { return m_player.get(); }
    Map* getWorldMap() const { return m_worldMap.get(); }
    int getCurrentMapIndex() const { return currentMapIndex; }
    
    // 获取当前活动的事件（selectEventVersion返回的版本）
    const MapEvent* getActiveEvent() const { return m_activeEvent; }

    // 当前地图
    Map* getCurrentMap() const {
        if (currentMapIndex >= 0 && currentMapIndex < m_maps.size())
            return m_maps[currentMapIndex].get();
        return nullptr;
    }

    GameState getGameState() const { return m_gameState; }

    // 切换地图
    bool changeMap(int index);

    // 鼠标点击事件处理
    void handleMouseClick(const QPointF& pos);

    void handleEventDialogClosed(bool accepted);
    
    // 设置音乐开关
    void setMusicEnabled(bool enabled);

signals:
    void eventTriggered(const MapEvent* ev);

public:
    std::vector<std::string> m_mapPaths; // 地图路径列表（手动填充）
    void stopBGM();  // 停止BGM播放
    void playBGMForMap(int mapIndex);  // BGM 播放相关
    
    // 任务系统：根据任务进度选择事件版本
    const MapEvent* selectEventVersion(const MapEvent* baseEvent);
    MapEvent createEventVersion(const MapEvent* baseEvent, int version);
    bool checkRequiredTasks(const QString& requiredTasksStr);  // 检查前置任务是否完成
    
    // 设置时间系统（用于检查事件时间要求）
    void setTimeSystem(GameTimeSystem* timeSystem) { m_timeSystem = timeSystem; }
    
    // 设置事件时间配置（用于检查事件触发时间）
    void setEventTimeConfig(EventTimeConfig* config) { m_eventTimeConfig = config; }

private:
    std::unique_ptr<Player> m_player;
    GameState m_gameState = GameState::MainMenu;

    std::vector<std::unique_ptr<Map>> m_maps; // 已加载地图
    int currentMapIndex = -1;
    std::unique_ptr<Map> m_worldMap;
    const MapEvent* m_activeEvent = nullptr;
    const MapEvent* m_lastEvent = nullptr;
    bool m_blockEventRetrigger = false;
    bool m_waitForMoveAfterEvent = false;
    QPointF m_lastEventPlayerPos;
    
    // 边缘触发：记录玩家当前在哪些事件的触发半径内
    std::set<const MapEvent*> m_eventsInRange;
    
    // NPC 头顶对话系统
    struct NPCSpeechBubble {
        const MapEvent* npc = nullptr;
        QString text;
        QPointF position;  // NPC 的世界坐标位置
        QSizeF npcSize;    // NPC 的尺寸
    };
    NPCSpeechBubble m_currentSpeechBubble;  // 当前显示的对话气泡

    bool loadWorldMap(const std::string& path);
    
    // 检查 NPC 是否有 Dialogue 属性并返回随机对话
    QString getRandomNPCDialogue(const MapEvent* npc) const;
    
    // 渲染 NPC 头顶对话
    void renderNPCSpeechBubble(QPainter& painter, const QPointF& offset, float scaleX, float scaleY);

    MapEvent m_selectedEventVersion;  // 存储当前选中的事件版本
    QMediaPlayer* m_bgmPlayer = nullptr;
    QAudioOutput* m_audioOutput = nullptr;
    QString m_currentBGMPath;  // 当前播放的BGM路径
    GameTimeSystem* m_timeSystem = nullptr;  // 时间系统引用
    EventTimeConfig* m_eventTimeConfig = nullptr;  // 事件时间配置引用
};
