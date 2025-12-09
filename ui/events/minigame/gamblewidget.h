#pragma once
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QResizeEvent>

/**
 * @brief 骰子游戏UI组件
 */
class GambleWidget : public QWidget {
    Q_OBJECT
public:
    explicit GambleWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 更新分数显示
     */
    void updateScores(int playerScore, int aiScore, int currentRound, int maxRounds);
    
    /**
     * @brief 设置玩家回合状态
     */
    void setPlayerTurn(bool isPlayerTurn);
    
    /**
     * @brief 启用/禁用玩家操作按钮
     */
    void enablePlayerActions(bool enabled);
    
    /**
     * @brief 开始骰子动画
     * @param isPlayer 是否为玩家掷骰子
     * @param finalValue 最终骰子值（1-6）
     */
    void startDiceAnimation(bool isPlayer, int finalValue);
    
    /**
     * @brief 显示骰子结果
     * @param isPlayer 是否为玩家
     * @param diceValue 骰子点数
     * @param roundScore 本轮得分
     * @param isBust 是否爆掉（掷出1）
     */
    void showDiceResult(bool isPlayer, int diceValue, int roundScore, bool isBust);
    
    /**
     * @brief 显示最终结果
     */
    void showFinalResult(bool playerWon, int playerScore, int aiScore);
    
    /**
     * @brief 重置游戏界面
     */
    void reset();
    
signals:
    void playerRollRequested();
    void playerHoldRequested();
    void diceAnimationFinished();
    
private slots:
    void onRollButtonClicked();
    void onHoldButtonClicked();
    void onDiceAnimationStep();
    
protected:
    void resizeEvent(QResizeEvent* event) override;
    
private:
    void setupUI();
    void drawDice(QPainter& painter, QRect rect, int value);
    void updateDiceDisplay(int value);
    
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_rulesLabel = nullptr;
    
    // 分数显示
    QLabel* m_playerScoreLabel = nullptr;
    QLabel* m_aiScoreLabel = nullptr;
    QLabel* m_roundLabel = nullptr;
    
    // 骰子显示区域
    QWidget* m_diceContainer = nullptr;
    QLabel* m_diceLabel = nullptr;
    QLabel* m_diceResultLabel = nullptr;
    
    // 按钮
    QPushButton* m_rollButton = nullptr;
    QPushButton* m_holdButton = nullptr;
    
    // 结果显示
    QLabel* m_resultLabel = nullptr;
    QWidget* m_resultOverlay = nullptr;  // 结果覆盖层
    QLabel* m_resultTitleLabel = nullptr;  // 结果标题
    QLabel* m_resultScoreLabel = nullptr;  // 结果分数
    
    // 动画
    QPropertyAnimation* m_diceAnimation = nullptr;
    QTimer* m_diceAnimationTimer = nullptr;
    QPropertyAnimation* m_resultFadeAnimation = nullptr;  // 结果淡入动画
    QGraphicsOpacityEffect* m_resultOpacityEffect = nullptr;
    int m_animationStep = 0;
    bool m_isAnimating = false;
    bool m_currentPlayerRoll = true;
    int m_finalDiceValue = 1;  // 动画开始前确定，动画结束时显示
};

