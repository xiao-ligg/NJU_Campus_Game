#pragma once
#include "../eventbase.h"
#include <QMap>

/**
 * @brief 小游戏奖励结构
 */
struct MiniGameReward {
    QMap<QString, int> attributeChanges;  // 属性变化
    int expGain = 0;                      // 经验值
    QString message;                      // 奖励消息
    
    void clear() {
        attributeChanges.clear();
        expGain = 0;
        message.clear();
    }
};

/**
 * @brief 小游戏基类
 * 
 * 所有小游戏的抽象基类，提供：
 * - 游戏开始/结束接口
 * - 奖励系统
 * - 难度设置
 */
class MiniGameBase : public EventBase {
    Q_OBJECT
public:
    explicit MiniGameBase(QObject* parent = nullptr);
    virtual ~MiniGameBase() = default;
    
    EventType getType() const override { return EventType::MiniGame; }
    
    /**
     * @brief 开始游戏
     */
    virtual void startGame() = 0;
    
    /**
     * @brief 结束游戏
     * @param won 是否获胜
     */
    virtual void endGame(bool won);
    
    /**
     * @brief 设置难度等级
     */
    void setDifficulty(int level) { m_difficulty = level; }
    int getDifficulty() const { return m_difficulty; }
    
    /**
     * @brief 获取奖励
     */
    MiniGameReward getWinReward() const { return m_winReward; }
    MiniGameReward getLoseReward() const { return m_loseReward; }
    
signals:
    void gameWon();
    void gameLost();
    
protected:
    int m_difficulty = 1;
    MiniGameReward m_winReward;
    MiniGameReward m_loseReward;
    
    void applyReward(const MiniGameReward& reward);
};

