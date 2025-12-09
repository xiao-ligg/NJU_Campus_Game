#pragma once
#include "minigamebase.h"

class StrengthWidget;

/**
 * @brief 力量训练小游戏
 * 
 * 玩法：
 * - 屏幕中间有一个圆环进度条
 * - 玩家需要不断按H键来增加进度
 * - 停止按H键或按动频率不够时，进度会减少
 * - 需要填满三次圆环才能完成
 */
class StrengthGame : public MiniGameBase {
    Q_OBJECT
public:
    explicit StrengthGame(QObject* parent = nullptr);
    ~StrengthGame() override;
    
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    void startGame() override;
    QWidget* getWidget() override;
    void update(float deltaTime) override;
    
    /**
     * @brief 处理玩家按键
     * @param key Qt::Key_H
     */
    void handleKeyPress(int key);
    
private slots:
    void onGameFinished();
    void onGiveUp();
    
private:
    /**
     * @brief 结束游戏
     * @param isGiveUp 是否为放弃
     */
    void finishGame(bool isGiveUp = false);
    
    /**
     * @brief 根据当前轮数调整难度
     * 每完成一轮，难度递增：衰减速度增加，每次按键增加进度减少，最小间隔减少
     */
    void adjustDifficultyForRound();
    
    StrengthWidget* m_widget = nullptr;
    
    // 游戏状态
    bool m_isRunning = false;           // 游戏是否进行中
    float m_currentProgress = 0.0f;      // 当前进度（0-1）
    int m_completedRounds = 0;           // 已完成的轮数（需要3轮）
    int m_targetRounds = 3;              // 目标轮数
    
    // 进度变化参数（当前值，会根据轮数动态调整）
    float m_progressIncreasePerPress = 0.05f;  // 每次按键增加的进度
    float m_progressDecayRate = 0.3f;          // 进度衰减速度（每秒）
    float m_minPressInterval = 0.15f;          // 最小按键间隔（秒），超过此间隔会开始衰减
    
    // 基础参数（初始值，用于计算难度）
    float m_baseProgressIncreasePerPress = 0.05f;  // 基础每次按键增加的进度
    float m_baseProgressDecayRate = 0.3f;          // 基础进度衰减速度
    float m_baseMinPressInterval = 0.15f;          // 基础最小按键间隔
    
    // 按键追踪
    float m_gameTime = 0.0f;            // 游戏总时间（秒）
    float m_lastPressTime = 0.0f;        // 上次按键时间（游戏时间）
    int m_totalPresses = 0;              // 总按键次数
    int m_effectivePresses = 0;          // 有效按键次数（在有效间隔内）
};

