#pragma once
#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QPainter>
#include <QPixmap>

/**
 * @brief 跑步小游戏UI组件
 */
class RunWidget : public QWidget {
    Q_OBJECT
public:
    explicit RunWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 重置游戏UI
     */
    void reset();
    
    /**
     * @brief 开始游戏
     */
    void startGame();
    
    /**
     * @brief 更新跑步距离显示
     */
    void updateDistance(float distance);
    
    /**
     * @brief 更新游戏进度
     */
    void updateProgress(float progress);
    
    /**
     * @brief 设置提示激活状态
     * @param isLeft 是否为左侧提示
     * @param active 是否激活
     */
    void setPromptActive(bool isLeft, bool active);
    
    /**
     * @brief 处理正确按键
     * @param isLeft 是否为左键
     * @param timing 时机准确度（0-1）
     * @param normalizedDistance 归一化的移动距离（0-1）
     */
    void onCorrectKeyPress(bool isLeft, float timing, float normalizedDistance);
    
    /**
     * @brief 处理错误按键
     */
    void onWrongKeyPress();
    
    /**
     * @brief 获取跑步者当前位置（0-1）
     */
    float getRunnerPosition() const { return m_runnerX; }
    
    /**
     * @brief 设置跑步者位置（用于游戏结束时确保到达终点）
     */
    void setRunnerPosition(float position);
    
    /**
     * @brief 显示最终结果
     */
    void showFinalResult(float distance, float accuracy, float perfectRatio);

signals:
    void gameFinished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupUI();
    void drawRunner(QPainter& painter);
    void drawPromptCircles(QPainter& painter);
    
    // UI组件
    QLabel* m_titleLabel = nullptr;
    QLabel* m_distanceLabel = nullptr;
    QLabel* m_progressLabel = nullptr;
    QLabel* m_hintLabel = nullptr;
    
    // 游戏状态
    bool m_gameStarted = false;
    float m_currentDistance = 0.0f;
    float m_currentProgress = 0.0f;
    
    // 提示状态
    bool m_leftPromptActive = false;
    bool m_rightPromptActive = false;
    QPropertyAnimation* m_leftPromptAnimation = nullptr;
    QPropertyAnimation* m_rightPromptAnimation = nullptr;
    QGraphicsOpacityEffect* m_leftPromptEffect = nullptr;
    QGraphicsOpacityEffect* m_rightPromptEffect = nullptr;
    
    // 跑步动画
    float m_runnerX = 0.0f;  // 跑步者X位置（0-1，相对于跑道）
    float m_runnerSpeed = 0.0f;  // 当前跑步速度
    QTimer* m_animationTimer = nullptr;
    int m_animationFrame = 0;  // 动画帧（用于跑步动作）
    
    // 最终结果
    bool m_showResult = false;
    float m_finalDistance = 0.0f;
    float m_finalAccuracy = 0.0f;
    float m_finalPerfectRatio = 0.0f;
    
    // 跑道尺寸
    int m_trackY = 0;
    int m_trackHeight = 100;
    int m_promptCircleSize = 80;
    int m_runnerSize = 40;  // 减小人物身体大小
};

