#pragma once
#include <QWidget>
#include <QLabel>
#include <QTimer>

/**
 * @brief 反应力游戏UI组件
 */
class ReactionWidget : public QWidget {
    Q_OBJECT
public:
    explicit ReactionWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 显示方向标记
     * @param direction 方向（0=Up, 1=Down, 2=Left, 3=Right, -1=Unknown）
     * @param visible 是否显示
     */
    void showDirection(int direction, bool visible);
    
    /**
     * @brief 更新得分
     */
    void updateScore(int score);
    
    /**
     * @brief 更新剩余时间
     */
    void updateTime(float remainingTime);
    
    /**
     * @brief 显示反馈（正确/错误）
     */
    void showFeedback(bool correct, int points);
    
    /**
     * @brief 设置游戏时长
     */
    void setGameDuration(float duration);
    
    /**
     * @brief 开始游戏
     */
    void startGame();
    
    /**
     * @brief 结束游戏
     */
    void finishGame(int finalScore);
    
    /**
     * @brief 重置游戏界面
     */
    void reset();
    
signals:
    void gameFinished(int finalScore);

private:
    void setupUI();
    QString getDirectionText(int direction) const;
    QString getDirectionSymbol(int direction) const;
    
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_instructionLabel = nullptr;
    QLabel* m_directionLabel = nullptr;      // 显示方向箭头
    QLabel* m_scoreLabel = nullptr;           // 显示得分
    QLabel* m_timeLabel = nullptr;             // 显示剩余时间
    QLabel* m_feedbackLabel = nullptr;         // 显示反馈
    QLabel* m_resultLabel = nullptr;           // 显示最终结果
    
    float m_gameDuration = 15.0f;
    bool m_isPlaying = false;
};

