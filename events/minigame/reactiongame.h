#pragma once
#include "minigamebase.h"

class ReactionWidget;

/**
 * @brief 反应力游戏 - 根据屏幕上的方向标记按下对应按键
 * 
 * 玩法：
 * - 屏幕上随机出现上下左右箭头
 * - 玩家需要按下对应的方向键（W/A/S/D 或 方向键）
 * - 按下正确的按键耗时越少，得分越高
 * - 游戏时长可调整，默认15秒
 * - 根据最终得分改变玩家属性
 */
class ReactionGame : public MiniGameBase {
    Q_OBJECT
public:
    explicit ReactionGame(QObject* parent = nullptr);
    ~ReactionGame() override;
    
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    void startGame() override;
    QWidget* getWidget() override;
    void update(float deltaTime) override;
    
    /**
     * @brief 处理按键输入
     * @param key 按键代码
     */
    void handleKeyPress(int key);
    
    /**
     * @brief 获取当前得分
     */
    int getScore() const { return m_score; }
    
    /**
     * @brief 获取剩余时间
     */
    float getRemainingTime() const { return m_remainingTime; }

private slots:
    void onGameFinished(int finalScore);

private:
    /**
     * @brief 生成新的方向标记
     */
    void spawnNewDirection();
    
    /**
     * @brief 检查按键是否正确
     */
    bool checkKeyMatch(int key);
    
    /**
     * @brief 计算得分（基于反应时间）
     */
    int calculateScore(float reactionTime);
    
    /**
     * @brief 根据得分计算属性变化
     */
    void calculateRewards(int score);
    
    ReactionWidget* m_widget = nullptr;
    
    // 游戏状态
    enum class GameState {
        Waiting,    // 等待开始
        Playing,    // 游戏中
        Finished    // 已结束
    };
    GameState m_gameState = GameState::Waiting;
    
    // 游戏配置
    float m_gameDuration = 15.0f;      // 游戏时长（秒），默认15秒
    float m_remainingTime = 0.0f;      // 剩余时间
    float m_spawnInterval = 1.5f;       // 生成新标记的间隔（秒）
    float m_spawnTimer = 0.0f;          // 生成计时器
    
    // 当前标记
    enum class Direction {
        Up,     // 上 (W 或 ↑)
        Down,   // 下 (S 或 ↓)
        Left,   // 左 (A 或 ←)
        Right   // 右 (D 或 →)
    };
    Direction m_currentDirection = Direction::Up;
    bool m_hasCurrentDirection = false; // 是否有当前标记
    float m_directionSpawnTime = 0.0f;  // 标记出现的时间
    
    // 得分系统
    int m_score = 0;                    // 当前得分
    int m_correctCount = 0;              // 正确次数
    int m_wrongCount = 0;                // 错误次数
    
    // 按键映射
    QMap<int, Direction> m_keyToDirection;
    void initializeKeyMapping();
};

