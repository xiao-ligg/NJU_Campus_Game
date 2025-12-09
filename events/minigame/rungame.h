#pragma once
#include "minigamebase.h"

class RunWidget;

/**
 * @brief 跑步小游戏
 * 
 * 玩法：
 * - 玩家需要交替点击A键和D键来模拟跑步
 * - 屏幕上有左右两个圆形标志，显示脚的emoji
 * - 当左边高亮时按A键，右边高亮时按D键
 * - 交替间隔先慢后快最后再慢（节奏变化）
 * - 有简单的人物跑动动画
 * - 动画移动取决于玩家按键是否正确
 * - 按键时机越准确，得分（跑步距离）越高
 */
class RunGame : public MiniGameBase {
    Q_OBJECT
public:
    explicit RunGame(QObject* parent = nullptr);
    ~RunGame() override;
    
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    void startGame() override;
    QWidget* getWidget() override;
    void update(float deltaTime) override;
    
    /**
     * @brief 处理玩家按键
     * @param key Qt::Key_A 或 Qt::Key_D
     */
    void handleKeyPress(int key);
    
private slots:
    void onGameFinished();
    
private:
    /**
     * @brief 开始下一个节奏提示
     */
    void startNextPrompt();
    
    /**
     * @brief 检查按键是否正确
     * @param key 按下的键
     * @return 时机准确度（0-1，1表示完美时机）
     */
    float checkKeyTiming(int key);
    
    /**
     * @brief 计算当前节奏间隔（先慢后快再慢）
     * @param progress 游戏进度（0-1）
     * @return 间隔时间（秒）
     */
    float calculateInterval(float progress);
    
    /**
     * @brief 结束游戏
     */
    void finishGame();
    
    RunWidget* m_widget = nullptr;
    
    // 游戏状态
    bool m_isRunning = false;           // 游戏是否进行中
    bool m_expectingLeft = true;        // 是否期望按A键（左）
    float m_gameTime = 0.0f;           // 游戏总时间
    float m_gameDuration = 30.0f;       // 游戏持续时间（秒）
    float m_currentInterval = 0.0f;     // 当前节奏间隔
    float m_promptStartTime = 0.0f;     // 当前提示开始时间
    float m_promptDuration = 0.3f;     // 提示高亮持续时间（秒）
    bool m_promptActive = false;       // 提示是否激活
    
    // 得分系统
    float m_totalDistance = 0.0f;       // 总跑步距离（米）
    int m_correctHits = 0;              // 正确按键次数
    int m_totalHits = 0;                // 总按键次数
    float m_perfectTimingCount = 0;     // 完美时机次数
    
    // 节奏参数
    float m_minInterval = 0.6f;         // 最慢间隔（秒）
    float m_maxInterval = 0.2f;         // 最快间隔（秒）
    float m_peakSpeedTime = 0.4f;       // 达到最快速度的时间点（0-1，更早达到最快速度）
    float m_fastSpeedDuration = 0.6f;    // 快速节奏持续时间比例（0-1，60%的时间处于快速状态）
    
    // 移动计算
    float m_expectedTotalSteps = 0.0f;  // 预期总步数
    float m_baseStepDistance = 0.0f;    // 基础每步距离（归一化到0-1）
    float m_totalNormalizedDistance = 0.0f;  // 累计归一化距离（用于确保正好到达1.0）
};

