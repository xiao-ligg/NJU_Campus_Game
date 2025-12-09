#pragma once
#include "minigamebase.h"

class LuckyWidget;

/**
 * @brief 幸运游戏 - 简单的运气小游戏
 * 
 * 玩法：
 * - 玩家下注一定数量的学习分数
 * - 随机抽取，有一定概率获胜
 * - 获胜获得奖励，失败失去赌注
 */
class LuckyGame : public MiniGameBase {
    Q_OBJECT
public:
    explicit LuckyGame(QObject* parent = nullptr);
    ~LuckyGame() override;
    
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    void startGame() override;
    QWidget* getWidget() override;
    
    /**
     * @brief 下注
     * @param amount 赌注金额（学习分数）
     */
    void placeBet(int amount);
    
    /**
     * @brief 开始游戏
     */
    void play();
    
private slots:
    void onBetPlaced(int amount);
    void onPlayRequested();
    
private:
    LuckyWidget* m_widget = nullptr;
    int m_betAmount = 0;
    float m_winRate = 0.5f;      // 胜率（默认50%）
    int m_minBet = 10;           // 最小赌注
    int m_maxBet = 100;          // 最大赌注
};

