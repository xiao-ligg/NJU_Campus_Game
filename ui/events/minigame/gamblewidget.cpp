#include "gamblewidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QTimer>
#include <QRandomGenerator>
#include <QGraphicsDropShadowEffect>
#include <QResizeEvent>

GambleWidget::GambleWidget(QWidget* parent)
    : QWidget(parent)
    , m_diceAnimationTimer(nullptr)
    , m_animationStep(0)
    , m_isAnimating(false)
    , m_currentPlayerRoll(true)
    , m_finalDiceValue(1)
{
    setupUI();
    
    // 初始化动画定时器
    m_diceAnimationTimer = new QTimer(this);
    m_diceAnimationTimer->setSingleShot(false);
    connect(m_diceAnimationTimer, &QTimer::timeout, this, &GambleWidget::onDiceAnimationStep);
}

void GambleWidget::setupUI() {
    // 半透明背景
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    
    // 获取父窗口（游戏主窗口）的大小
    QWidget* parentWindow = parentWidget();
    int parentWidth = 800;  // 默认值
    int parentHeight = 600;  // 默认值
    
    // 向上查找主窗口
    while (parentWindow) {
        if (parentWindow->isWindow()) {
            parentWidth = parentWindow->width();
            parentHeight = parentWindow->height();
            break;
        }
        parentWindow = parentWindow->parentWidget();
    }
    
    // 根据父窗口大小计算面板尺寸（使用父窗口的80-90%）
    int panelWidth = static_cast<int>(parentWidth * 0.85);
    int panelHeight = static_cast<int>(parentHeight * 0.85);
    
    // 设置最小和最大尺寸，确保在合理范围内
    int minWidth = 500;
    int minHeight = 550;
    int maxWidth = static_cast<int>(parentWidth * 0.95);
    int maxHeight = static_cast<int>(parentHeight * 0.95);
    
    panelWidth = qBound(minWidth, panelWidth, maxWidth);
    panelHeight = qBound(minHeight, panelHeight, maxHeight);
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建游戏面板
    m_panel = new QWidget(this);
    m_panel->setObjectName("gamblePanel");
    m_panel->setStyleSheet(
        "#gamblePanel {"
        "background-color: rgba(31, 31, 31, 250);"
        "border-radius: 16px;"
        "border: 3px solid rgba(255, 215, 0, 0.8);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(m_panel);
    panelLayout->setContentsMargins(30, 30, 30, 30);
    panelLayout->setSpacing(20);
    
    // 标题
    m_titleLabel = new QLabel("🎲 骰子游戏 🎲", m_panel);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 10);
    titleFont.setBold(true);
    titleFont.setFamily("Microsoft YaHei");
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet("color: #FFD700;");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    
    // 游戏规则说明
    m_rulesLabel = new QLabel(
        "游戏规则：\n"
        "• 每轮可选择\"保\"（停止本轮）或\"搏\"（继续掷）\n"
        "• 每次掷出非1点，点数累加到本轮得分\n"
        "• 若掷出1，本轮得分清零\n"
        "• 每人每轮最多掷3次\n"
        "• 多轮后总分最高者胜",
        m_panel
    );
    QFont rulesFont = m_rulesLabel->font();
    rulesFont.setPointSize(rulesFont.pointSize() + 1);
    rulesFont.setFamily("Microsoft YaHei");
    m_rulesLabel->setFont(rulesFont);
    m_rulesLabel->setStyleSheet(
        "color: #E0E0E0; "
        "background-color: rgba(0, 0, 0, 0.3); "
        "padding: 15px; "
        "border-radius: 8px; "
        "border: 1px solid rgba(255, 255, 255, 0.2);"
    );
    m_rulesLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_rulesLabel->setWordWrap(true);
    
    // 分数显示区域
    auto* scoreLayout = new QHBoxLayout();
    scoreLayout->setSpacing(30);
    
    m_playerScoreLabel = new QLabel("玩家总分: 0", m_panel);
    QFont scoreFont = m_playerScoreLabel->font();
    scoreFont.setPointSize(scoreFont.pointSize() + 3);
    scoreFont.setBold(true);
    scoreFont.setFamily("Microsoft YaHei");
    m_playerScoreLabel->setFont(scoreFont);
    m_playerScoreLabel->setStyleSheet("color: #4CAF50; background-color: rgba(76, 175, 80, 0.2); padding: 10px; border-radius: 8px;");
    m_playerScoreLabel->setAlignment(Qt::AlignCenter);
    
    m_aiScoreLabel = new QLabel("AI总分: 0", m_panel);
    m_aiScoreLabel->setFont(scoreFont);
    m_aiScoreLabel->setStyleSheet("color: #FF9800; background-color: rgba(255, 152, 0, 0.2); padding: 10px; border-radius: 8px;");
    m_aiScoreLabel->setAlignment(Qt::AlignCenter);
    
    m_roundLabel = new QLabel("第 1 / 3 轮", m_panel);
    m_roundLabel->setFont(scoreFont);
    m_roundLabel->setStyleSheet("color: #2196F3; background-color: rgba(33, 150, 243, 0.2); padding: 10px; border-radius: 8px;");
    m_roundLabel->setAlignment(Qt::AlignCenter);
    
    scoreLayout->addWidget(m_playerScoreLabel);
    scoreLayout->addWidget(m_roundLabel);
    scoreLayout->addWidget(m_aiScoreLabel);
    
    // 骰子显示区域
    m_diceContainer = new QWidget(m_panel);
    m_diceContainer->setMinimumHeight(150);
    m_diceContainer->setStyleSheet(
        "background-color: rgba(0, 0, 0, 0.4); "
        "border-radius: 12px; "
        "border: 2px solid rgba(255, 255, 255, 0.3);"
    );
    
    auto* diceLayout = new QVBoxLayout(m_diceContainer);
    diceLayout->setContentsMargins(20, 20, 20, 20);
    diceLayout->setSpacing(10);
    
    m_diceLabel = new QLabel(m_diceContainer);
    m_diceLabel->setMinimumSize(100, 100);
    m_diceLabel->setAlignment(Qt::AlignCenter);
    m_diceLabel->setStyleSheet(
        "background-color: white; "
        "border-radius: 12px; "
        "border: 3px solid #333;"
    );
    updateDiceDisplay(1);
    
    m_diceResultLabel = new QLabel("等待掷骰子...", m_diceContainer);
    QFont diceResultFont = m_diceResultLabel->font();
    diceResultFont.setPointSize(diceResultFont.pointSize() + 2);
    diceResultFont.setBold(true);
    diceResultFont.setFamily("Microsoft YaHei");
    m_diceResultLabel->setFont(diceResultFont);
    m_diceResultLabel->setStyleSheet("color: #E0E0E0;");
    m_diceResultLabel->setAlignment(Qt::AlignCenter);
    
    diceLayout->addStretch();
    diceLayout->addWidget(m_diceLabel, 0, Qt::AlignCenter);
    diceLayout->addWidget(m_diceResultLabel);
    diceLayout->addStretch();
    
    // 按钮区域
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(20);
    
    m_rollButton = new QPushButton("🎲 搏（继续掷）", m_panel);
    m_rollButton->setStyleSheet(
        "QPushButton {"
        "background-color: #4CAF50;"
        "color: white;"
        "border: 3px solid rgba(76, 175, 80, 0.8);"
        "border-radius: 10px;"
        "padding: 12px 25px;"
        "font-size: 16px;"
        "font-weight: bold;"
        "font-family: 'Microsoft YaHei';"
        "min-width: 150px;"
        "}"
        "QPushButton:hover {"
        "background-color: #66BB6A;"
        "border: 3px solid rgba(76, 175, 80, 1.0);"
        "}"
        "QPushButton:pressed {"
        "background-color: #388E3C;"
        "}"
        "QPushButton:disabled {"
        "background-color: #555555;"
        "border: 3px solid rgba(100, 100, 100, 0.5);"
        "color: #888888;"
        "}"
    );
    m_rollButton->setMinimumHeight(50);
    m_rollButton->setCursor(Qt::PointingHandCursor);
    connect(m_rollButton, &QPushButton::clicked, this, &GambleWidget::onRollButtonClicked);
    
    m_holdButton = new QPushButton("🛡️ 保（停止本轮）", m_panel);
    m_holdButton->setStyleSheet(
        "QPushButton {"
        "background-color: #FF9800;"
        "color: white;"
        "border: 3px solid rgba(255, 152, 0, 0.8);"
        "border-radius: 10px;"
        "padding: 12px 25px;"
        "font-size: 16px;"
        "font-weight: bold;"
        "font-family: 'Microsoft YaHei';"
        "min-width: 150px;"
        "}"
        "QPushButton:hover {"
        "background-color: #FFB74D;"
        "border: 3px solid rgba(255, 152, 0, 1.0);"
        "}"
        "QPushButton:pressed {"
        "background-color: #F57C00;"
        "}"
        "QPushButton:disabled {"
        "background-color: #555555;"
        "border: 3px solid rgba(100, 100, 100, 0.5);"
        "color: #888888;"
        "}"
    );
    m_holdButton->setMinimumHeight(50);
    m_holdButton->setCursor(Qt::PointingHandCursor);
    connect(m_holdButton, &QPushButton::clicked, this, &GambleWidget::onHoldButtonClicked);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_rollButton);
    buttonLayout->addWidget(m_holdButton);
    buttonLayout->addStretch();
    
    // 结果显示（小标签，用于中间状态）
    m_resultLabel = new QLabel(m_panel);
    QFont resultFont = m_resultLabel->font();
    resultFont.setPointSize(resultFont.pointSize() + 4);
    resultFont.setBold(true);
    resultFont.setFamily("Microsoft YaHei");
    m_resultLabel->setFont(resultFont);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setMinimumHeight(80);
    m_resultLabel->hide();
    
    // 创建结果覆盖层（大弹窗）
    m_resultOverlay = new QWidget(this);
    m_resultOverlay->setAttribute(Qt::WA_TransparentForMouseEvents, true);  // 允许鼠标事件穿透，避免阻塞
    m_resultOverlay->hide();
    
    auto* overlayLayout = new QVBoxLayout(m_resultOverlay);
    overlayLayout->setContentsMargins(0, 0, 0, 0);
    overlayLayout->setSpacing(20);
    
    // 半透明背景
    m_resultOverlay->setStyleSheet(
        "background-color: rgba(0, 0, 0, 200);"
    );
    
    // 结果内容容器
    QWidget* resultContent = new QWidget(m_resultOverlay);
    resultContent->setObjectName("resultContent");
    
    auto* contentLayout = new QVBoxLayout(resultContent);
    contentLayout->setContentsMargins(40, 40, 40, 40);
    contentLayout->setSpacing(20);
    
    // 结果标题
    m_resultTitleLabel = new QLabel(resultContent);
    QFont resultTitleFont = m_resultTitleLabel->font();
    resultTitleFont.setPointSize(resultTitleFont.pointSize() + 16);
    resultTitleFont.setBold(true);
    resultTitleFont.setFamily("Microsoft YaHei");
    m_resultTitleLabel->setFont(resultTitleFont);
    m_resultTitleLabel->setAlignment(Qt::AlignCenter);
    m_resultTitleLabel->setMinimumHeight(80);
    
    // 结果分数
    m_resultScoreLabel = new QLabel(resultContent);
    QFont resultScoreFont = m_resultScoreLabel->font();
    resultScoreFont.setPointSize(resultScoreFont.pointSize() + 6);
    resultScoreFont.setBold(true);
    resultScoreFont.setFamily("Microsoft YaHei");
    m_resultScoreLabel->setFont(resultScoreFont);
    m_resultScoreLabel->setAlignment(Qt::AlignCenter);
    m_resultScoreLabel->setMinimumHeight(60);
    
    contentLayout->addStretch();
    contentLayout->addWidget(m_resultTitleLabel);
    contentLayout->addWidget(m_resultScoreLabel);
    contentLayout->addStretch();
    
    resultContent->setStyleSheet(
        "#resultContent {"
        "background-color: rgba(31, 31, 31, 250);"
        "border-radius: 20px;"
        "border: 4px solid;"
        "}"
    );
    
    overlayLayout->addStretch();
    overlayLayout->addWidget(resultContent, 0, Qt::AlignCenter);
    overlayLayout->addStretch();
    
    // 创建淡入动画
    m_resultOpacityEffect = new QGraphicsOpacityEffect(m_resultOverlay);
    m_resultOverlay->setGraphicsEffect(m_resultOpacityEffect);
    m_resultFadeAnimation = new QPropertyAnimation(m_resultOpacityEffect, "opacity", this);
    m_resultFadeAnimation->setDuration(500);
    m_resultFadeAnimation->setStartValue(0.0);
    m_resultFadeAnimation->setEndValue(1.0);
    
    // 初始设置覆盖层大小（会在resizeEvent中更新）
    m_resultOverlay->setGeometry(0, 0, 1000, 800);
    
    // 添加到面板
    panelLayout->addWidget(m_titleLabel);
    panelLayout->addWidget(m_rulesLabel);
    panelLayout->addSpacing(10);
    panelLayout->addLayout(scoreLayout);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_diceContainer);
    panelLayout->addSpacing(10);
    panelLayout->addLayout(buttonLayout);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_resultLabel);
    panelLayout->addStretch();
    
    // 将面板居中
    mainLayout->addStretch();
    mainLayout->addWidget(m_panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    // 设置面板尺寸（基于父窗口大小）
    m_panel->setMinimumSize(minWidth, minHeight);
    m_panel->setMaximumSize(maxWidth, maxHeight);
    m_panel->resize(panelWidth, panelHeight);
}

void GambleWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    
    // 获取父窗口（游戏主窗口）的大小
    QWidget* parentWindow = parentWidget();
    int parentWidth = width();
    int parentHeight = height();
    
    // 向上查找主窗口
    while (parentWindow) {
        if (parentWindow->isWindow()) {
            parentWidth = parentWindow->width();
            parentHeight = parentWindow->height();
            break;
        }
        parentWindow = parentWindow->parentWidget();
    }
    
    // 根据父窗口大小动态调整面板尺寸
    if (m_panel) {
        int panelWidth = static_cast<int>(parentWidth * 0.85);
        int panelHeight = static_cast<int>(parentHeight * 0.85);
        
        int minWidth = 500;
        int minHeight = 550;
        int maxWidth = static_cast<int>(parentWidth * 0.95);
        int maxHeight = static_cast<int>(parentHeight * 0.95);
        
        panelWidth = qBound(minWidth, panelWidth, maxWidth);
        panelHeight = qBound(minHeight, panelHeight, maxHeight);
        
        m_panel->setMinimumSize(minWidth, minHeight);
        m_panel->setMaximumSize(maxWidth, maxHeight);
        m_panel->resize(panelWidth, panelHeight);
    }
    
    // 更新结果覆盖层大小
    if (m_resultOverlay) {
        m_resultOverlay->setGeometry(0, 0, width(), height());
    }
}

void GambleWidget::updateScores(int playerScore, int aiScore, int currentRound, int maxRounds) {
    m_playerScoreLabel->setText(QString("玩家总分: %1").arg(playerScore));
    m_aiScoreLabel->setText(QString("AI总分: %1").arg(aiScore));
    m_roundLabel->setText(QString("第 %1 / %2 轮").arg(currentRound).arg(maxRounds));
}

void GambleWidget::setPlayerTurn(bool isPlayerTurn) {
    if (isPlayerTurn) {
        m_diceResultLabel->setText("你的回合 - 选择\"保\"或\"搏\"");
        m_diceResultLabel->setStyleSheet("color: #4CAF50;");
    } else {
        m_diceResultLabel->setText("AI的回合 - 等待中...");
        m_diceResultLabel->setStyleSheet("color: #FF9800;");
    }
}

void GambleWidget::enablePlayerActions(bool enabled) {
    m_rollButton->setEnabled(enabled);
    m_holdButton->setEnabled(enabled);
}

void GambleWidget::startDiceAnimation(bool isPlayer, int finalValue) {
    m_isAnimating = true;
    m_animationStep = 0;
    m_currentPlayerRoll = isPlayer;
    
    // 使用传入的最终骰子值
    m_finalDiceValue = finalValue;
    
    m_diceResultLabel->setText(isPlayer ? "正在掷骰子..." : "AI正在掷骰子...");
    m_diceResultLabel->setStyleSheet(isPlayer ? "color: #4CAF50;" : "color: #FF9800;");
    
    // 禁用按钮
    m_rollButton->setEnabled(false);
    m_holdButton->setEnabled(false);
    
    // 开始动画（每100ms更新一次，持续1秒）
    m_diceAnimationTimer->start(100);
}

void GambleWidget::onDiceAnimationStep() {
    m_animationStep++;
    
    // 在动画过程中随机显示骰子点数（动画效果）
    // 最后一步显示最终值
    if (m_animationStep >= 10) {
        // 显示最终确定的骰子值
        updateDiceDisplay(m_finalDiceValue);
        m_diceAnimationTimer->stop();
        m_isAnimating = false;
        emit diceAnimationFinished();
    } else {
        // 动画过程中随机显示
        int randomValue = QRandomGenerator::global()->bounded(1, 7);
        updateDiceDisplay(randomValue);
    }
}

void GambleWidget::updateDiceDisplay(int value) {
    // 创建骰子图像
    QPixmap pixmap(100, 100);
    pixmap.fill(Qt::white);
    
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(Qt::black, 2));
    
    // 绘制骰子边框
    painter.drawRoundedRect(5, 5, 90, 90, 12, 12);
    
    // 根据点数绘制圆点
    int dotSize = 12;
    int spacing = 30;
    int centerX = 50;
    int centerY = 50;
    
    switch (value) {
    case 1:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - dotSize/2, centerY - dotSize/2, dotSize, dotSize);
        break;
    case 2:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY + spacing, dotSize, dotSize);
        break;
    case 3:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX, centerY, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY + spacing, dotSize, dotSize);
        break;
    case 4:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX - spacing, centerY + spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY + spacing, dotSize, dotSize);
        break;
    case 5:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX, centerY, dotSize, dotSize);
        painter.drawEllipse(centerX - spacing, centerY + spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY + spacing, dotSize, dotSize);
        break;
    case 6:
        painter.setBrush(Qt::black);
        painter.drawEllipse(centerX - spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY - spacing, dotSize, dotSize);
        painter.drawEllipse(centerX - spacing, centerY, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY, dotSize, dotSize);
        painter.drawEllipse(centerX - spacing, centerY + spacing, dotSize, dotSize);
        painter.drawEllipse(centerX + spacing, centerY + spacing, dotSize, dotSize);
        break;
    }
    
    m_diceLabel->setPixmap(pixmap);
    m_finalDiceValue = value;
}

void GambleWidget::showDiceResult(bool isPlayer, int diceValue, int roundScore, bool isBust) {
    updateDiceDisplay(diceValue);
    
    QString text;
    QString color;
    
    if (isBust) {
        text = QString("❌ 掷出1点！\n本轮得分清零！");
        color = "#FF4444";
    } else {
        QString playerName = isPlayer ? "你" : "AI";
        text = QString("🎲 %1掷出 %2 点\n本轮得分: %3").arg(playerName).arg(diceValue).arg(roundScore);
        color = isPlayer ? "#4CAF50" : "#FF9800";
    }
    
    m_diceResultLabel->setText(text);
    m_diceResultLabel->setStyleSheet(QString("color: %1;").arg(color));
}

void GambleWidget::showFinalResult(bool playerWon, int playerScore, int aiScore) {
    m_rollButton->setEnabled(false);
    m_holdButton->setEnabled(false);
    
    QString titleText;
    QString scoreText;
    QString borderColor;
    QString textColor;
    
    if (playerWon) {
        titleText = "🎉 恭喜获胜！";
        scoreText = QString("你的分数: %1  🆚  AI的分数: %2").arg(playerScore).arg(aiScore);
        borderColor = "#00FF00";
        textColor = "#00FF00";
    } else if (playerScore == aiScore) {
        titleText = "🤝 平局！";
        scoreText = QString("你的分数: %1  🆚  AI的分数: %2").arg(playerScore).arg(aiScore);
        borderColor = "#FFD700";
        textColor = "#FFD700";
    } else {
        titleText = "😢 很遗憾，输了...";
        scoreText = QString("你的分数: %1  🆚  AI的分数: %2").arg(playerScore).arg(aiScore);
        borderColor = "#FF6666";
        textColor = "#FF6666";
    }
    
    // 设置标题和分数
    m_resultTitleLabel->setText(titleText);
    m_resultTitleLabel->setStyleSheet(QString("color: %1;").arg(textColor));
    
    m_resultScoreLabel->setText(scoreText);
    m_resultScoreLabel->setStyleSheet(QString("color: #E0E0E0;"));
    
    // 设置边框颜色
    QWidget* resultContent = m_resultOverlay->findChild<QWidget*>("resultContent");
    if (resultContent) {
        resultContent->setStyleSheet(
            QString(
                "#resultContent {"
                "background-color: rgba(31, 31, 31, 250);"
                "border-radius: 20px;"
                "border: 4px solid %1;"
                "}"
            ).arg(borderColor)
        );
    }
    
    // 确保覆盖层大小正确
    m_resultOverlay->setGeometry(0, 0, width(), height());
    
    // 显示覆盖层并启动淡入动画
    m_resultOverlay->show();
    m_resultOverlay->raise();
    m_resultOpacityEffect->setOpacity(0.0);
    m_resultFadeAnimation->start();
    
    // 同时更新小标签（备用显示）
    QString resultText = QString("%1\n%2").arg(titleText).arg(scoreText);
    QString style = QString("color: %1; background-color: rgba(0, 0, 0, 0.3); padding: 20px; border-radius: 8px; border: 2px solid %1;").arg(textColor);
    m_resultLabel->setText(resultText);
    m_resultLabel->setStyleSheet(style);
    m_resultLabel->show();
}

void GambleWidget::reset() {
    m_rollButton->setEnabled(true);
    m_holdButton->setEnabled(true);
    m_resultLabel->hide();
    m_resultLabel->clear();
    if (m_resultOverlay) {
        m_resultOverlay->hide();
    }
    if (m_resultTitleLabel) {
        m_resultTitleLabel->clear();
    }
    if (m_resultScoreLabel) {
        m_resultScoreLabel->clear();
    }
    updateDiceDisplay(1);
    m_diceResultLabel->setText("等待掷骰子...");
    m_diceResultLabel->setStyleSheet("color: #E0E0E0;");
    m_isAnimating = false;
    if (m_diceAnimationTimer) {
        m_diceAnimationTimer->stop();
    }
}

void GambleWidget::onRollButtonClicked() {
    emit playerRollRequested();
}

void GambleWidget::onHoldButtonClicked() {
    emit playerHoldRequested();
}

void GambleWidget::drawDice(QPainter& painter, QRect rect, int value) {
    // 这个方法已经不需要了，因为updateDiceDisplay已经实现了绘制
    Q_UNUSED(painter);
    Q_UNUSED(rect);
    Q_UNUSED(value);
}
