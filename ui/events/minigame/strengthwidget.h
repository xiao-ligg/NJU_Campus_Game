#pragma once
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QPainter>

/**
 * @brief 力量训练小游戏UI组件
 */
class StrengthWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(float ringPulseScale READ ringPulseScale WRITE setRingPulseScale)
public:
    explicit StrengthWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 重置游戏UI
     */
    void reset();
    
    /**
     * @brief 开始游戏
     */
    void startGame();
    
    /**
     * @brief 更新进度（0-1）
     */
    void updateProgress(float progress);
    
    /**
     * @brief 更新轮数显示
     */
    void updateRounds(int completed, int target);
    
    /**
     * @brief 处理按键反馈
     */
    void onKeyPress();
    
    /**
     * @brief 处理按键过快反馈
     */
    void onKeyPressTooFast();
    
    /**
     * @brief 处理完成一轮的反馈
     */
    void onRoundComplete(int roundNumber);
    
    /**
     * @brief 显示最终结果
     */
    void showFinalResult(int completedRounds, int totalPresses, float efficiency);

signals:
    void gameFinished();
    void giveUpRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupUI();
    void drawProgressRing(QPainter& painter);
    
    // UI组件
    QLabel* m_titleLabel = nullptr;
    QLabel* m_roundsLabel = nullptr;
    QLabel* m_hintLabel = nullptr;
    QPushButton* m_giveUpButton = nullptr;
    
    // 游戏状态
    bool m_gameStarted = false;
    float m_currentProgress = 0.0f;
    int m_completedRounds = 0;
    int m_targetRounds = 3;
    
    // 动画效果
    float m_ringPulseScale = 1.0f;       // 圆环脉冲缩放
    QPropertyAnimation* m_pulseAnimation = nullptr;
    QTimer* m_pulseTimer = nullptr;
    
    // 按键反馈
    bool m_showPressFeedback = false;
    QTimer* m_feedbackTimer = nullptr;
    bool m_showTooFastFeedback = false;
    QTimer* m_tooFastFeedbackTimer = nullptr;
    
    // 最终结果
    bool m_showResult = false;
    int m_finalCompletedRounds = 0;
    int m_finalTotalPresses = 0;
    float m_finalEfficiency = 0.0f;
    
    // 圆环参数
    int m_ringCenterX = 0;
    int m_ringCenterY = 0;
    int m_ringRadius = 150;
    int m_ringThickness = 20;
    
    // 属性访问器（用于动画）
    void setRingPulseScale(float scale);
    float ringPulseScale() const;
};

