#pragma once
#include "minigamebase.h"

class GambleWidget;

/**
 * @brief 骰子游戏 - 保与搏的策略游戏
 * 
 * 玩法：
 * - 每轮玩家可选择"保"（停止本轮）或"搏"（继续掷）
 * - 每次掷出非1点，点数累加到本轮得分
 * - 若掷出1，本轮得分清零
 * - 每人每轮最多掷3次
 * - 多轮后总分最高者胜
 */
class GambleGame : public MiniGameBase {
    Q_OBJECT
public:
    explicit GambleGame(QObject* parent = nullptr);
    ~GambleGame() override;
    
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    void startGame() override;
    QWidget* getWidget() override;
    
    /**
     * @brief 玩家选择"搏"（继续掷骰子）
     */
    void playerRoll();
    
    /**
     * @brief 玩家选择"保"（停止本轮）
     */
    void playerHold();
    
    /**
     * @brief AI对手的回合
     */
    void aiTurn();
    
private slots:
    void onPlayerRollRequested();
    void onPlayerHoldRequested();
    void onDiceAnimationFinished();
    
private:
    /**
     * @brief 掷骰子
     * @return 骰子点数（1-6）
     */
    int rollDice();
    
    /**
     * @brief AI决策：是否继续掷骰子
     * @param currentRoundScore 当前轮得分
     * @param rollsThisRound 本轮已掷次数
     * @param totalScore AI总分
     * @param playerTotalScore 玩家总分
     * @return true表示继续，false表示停止
     */
    bool aiShouldContinue(int currentRoundScore, int rollsThisRound, 
                          int totalScore, int playerTotalScore);
    
    /**
     * @brief 检查游戏是否结束
     */
    void checkGameEnd();
    
    /**
     * @brief 开始新的一轮
     */
    void startNewRound();
    
    /**
     * @brief 完成当前轮（AI回合结束后调用）
     */
    void finishRound();
    
    GambleWidget* m_widget = nullptr;
    
    // 游戏状态
    int m_playerTotalScore = 0;      // 玩家总分
    int m_aiTotalScore = 0;          // AI总分
    int m_currentRound = 1;          // 当前轮次
    int m_maxRounds = 3;             // 总轮数
    
    // 当前轮状态
    int m_playerRoundScore = 0;      // 玩家本轮得分
    int m_aiRoundScore = 0;          // AI本轮得分
    int m_playerRollsThisRound = 0;  // 玩家本轮已掷次数
    int m_aiRollsThisRound = 0;      // AI本轮已掷次数
    bool m_isPlayerTurn = true;      // 是否玩家回合
    bool m_isPlayerRoundActive = false; // 玩家本轮是否还在进行
    bool m_isAiRoundActive = false;  // AI本轮是否还在进行
    
    // AI难度参数
    float m_aiAggressiveness = 0.6f; // AI激进程度（0-1，越高越激进）
    
    // 临时存储骰子值（在动画开始前确定，动画完成后使用）
    int m_pendingDiceValue = 1;
};

