#include "reactionwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QDebug>

// 方向值（与ReactionGame中的Direction对应）
// 0 = Up, 1 = Down, 2 = Left, 3 = Right, -1 = Unknown

ReactionWidget::ReactionWidget(QWidget* parent)
    : QWidget(parent)
    , m_panel(nullptr)
    , m_titleLabel(nullptr)
    , m_instructionLabel(nullptr)
    , m_directionLabel(nullptr)
    , m_scoreLabel(nullptr)
    , m_timeLabel(nullptr)
    , m_feedbackLabel(nullptr)
    , m_resultLabel(nullptr)
    , m_gameDuration(15.0f)
    , m_isPlaying(false)
{
    setupUI();
}

void ReactionWidget::setupUI() {
    // 半透明背景
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建游戏面板
    m_panel = new QWidget(this);
    m_panel->setObjectName("reactionPanel");
    m_panel->setStyleSheet(
        "#reactionPanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(0, 200, 255, 0.6);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(m_panel);
    panelLayout->setContentsMargins(30, 25, 30, 25);
    panelLayout->setSpacing(15);
    
    // 标题
    m_titleLabel = new QLabel("⚡ 反应力游戏 ⚡", m_panel);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    titleFont.setFamily("Microsoft YaHei");
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet("color: #00C8FF;");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    
    // 说明文字
    m_instructionLabel = new QLabel("根据屏幕上的方向标记，按下对应的按键！\n使用 W/A/S/D 或方向键", m_panel);
    QFont instructionFont = m_instructionLabel->font();
    instructionFont.setPointSize(instructionFont.pointSize() + 1);
    instructionFont.setFamily("Microsoft YaHei");
    m_instructionLabel->setFont(instructionFont);
    m_instructionLabel->setStyleSheet("color: #E0E0E0; padding: 8px;");
    m_instructionLabel->setAlignment(Qt::AlignCenter);
    
    // 得分和时间显示
    auto* infoLayout = new QHBoxLayout();
    
    m_scoreLabel = new QLabel("得分: 0", m_panel);
    QFont scoreFont = m_scoreLabel->font();
    scoreFont.setPointSize(scoreFont.pointSize() + 2);
    scoreFont.setBold(true);
    scoreFont.setFamily("Microsoft YaHei");
    m_scoreLabel->setFont(scoreFont);
    m_scoreLabel->setStyleSheet("color: #FFD700; padding: 8px;");
    
    m_timeLabel = new QLabel("剩余时间: 15.0秒", m_panel);
    QFont timeFont = m_timeLabel->font();
    timeFont.setPointSize(timeFont.pointSize() + 2);
    timeFont.setBold(true);
    timeFont.setFamily("Microsoft YaHei");
    m_timeLabel->setFont(timeFont);
    m_timeLabel->setStyleSheet("color: #FF6B6B; padding: 8px;");
    
    infoLayout->addWidget(m_scoreLabel);
    infoLayout->addStretch();
    infoLayout->addWidget(m_timeLabel);
    
    // 方向标记显示（大号）
    m_directionLabel = new QLabel("", m_panel);
    QFont directionFont = m_directionLabel->font();
    directionFont.setPointSize(80);
    directionFont.setBold(true);
    directionFont.setFamily("Microsoft YaHei");
    m_directionLabel->setFont(directionFont);
    m_directionLabel->setStyleSheet(
        "color: #00FF00;"
        "background-color: rgba(0, 255, 0, 0.1);"
        "border: 3px solid #00FF00;"
        "border-radius: 15px;"
        "padding: 25px;"
        "min-width: 150px;"
        "min-height: 150px;"
    );
    m_directionLabel->setAlignment(Qt::AlignCenter);
    m_directionLabel->hide();
    
    // 反馈标签
    m_feedbackLabel = new QLabel("", m_panel);
    QFont feedbackFont = m_feedbackLabel->font();
    feedbackFont.setPointSize(feedbackFont.pointSize() + 3);
    feedbackFont.setBold(true);
    feedbackFont.setFamily("Microsoft YaHei");
    m_feedbackLabel->setFont(feedbackFont);
    m_feedbackLabel->setAlignment(Qt::AlignCenter);
    m_feedbackLabel->setMinimumHeight(50);
    m_feedbackLabel->hide();
    
    // 结果显示
    m_resultLabel = new QLabel("", m_panel);
    QFont resultFont = m_resultLabel->font();
    resultFont.setPointSize(resultFont.pointSize() + 4);
    resultFont.setBold(true);
    resultFont.setFamily("Microsoft YaHei");
    m_resultLabel->setFont(resultFont);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setMinimumHeight(80);
    m_resultLabel->hide();
    
    // 添加到面板
    panelLayout->addWidget(m_titleLabel);
    panelLayout->addWidget(m_instructionLabel);
    panelLayout->addLayout(infoLayout);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_directionLabel, 0, Qt::AlignCenter);
    panelLayout->addWidget(m_feedbackLabel);
    panelLayout->addWidget(m_resultLabel);
    panelLayout->addStretch();
    
    // 将面板居中
    mainLayout->addStretch();
    mainLayout->addWidget(m_panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    // 适应 800x600 的主窗口
    m_panel->setMinimumSize(500, 450);
    m_panel->setMaximumSize(750, 550);
}

QString ReactionWidget::getDirectionText(int direction) const {
    switch (direction) {
        case 0:  // Up
            return "↑";
        case 1:  // Down
            return "↓";
        case 2:  // Left
            return "←";
        case 3:  // Right
            return "→";
        default:
            return "";
    }
}

QString ReactionWidget::getDirectionSymbol(int direction) const {
    return getDirectionText(direction);
}

void ReactionWidget::showDirection(int direction, bool visible) {
    if (visible && direction >= 0 && direction <= 3) {
        QString symbol = getDirectionSymbol(direction);
        m_directionLabel->setText(symbol);
        m_directionLabel->show();
    } else {
        m_directionLabel->hide();
        m_directionLabel->setText("");
    }
}

void ReactionWidget::updateScore(int score) {
    m_scoreLabel->setText(QString("得分: %1").arg(score));
}

void ReactionWidget::updateTime(float remainingTime) {
    if (remainingTime < 0) remainingTime = 0;
    m_timeLabel->setText(QString("剩余时间: %1秒").arg(QString::number(remainingTime, 'f', 1)));
    
    // 时间紧迫时改变颜色
    if (remainingTime <= 5.0f) {
        m_timeLabel->setStyleSheet("color: #FF0000; padding: 8px; font-weight: bold;");
    } else if (remainingTime <= 10.0f) {
        m_timeLabel->setStyleSheet("color: #FFA500; padding: 8px; font-weight: bold;");
    } else {
        m_timeLabel->setStyleSheet("color: #FF6B6B; padding: 8px; font-weight: bold;");
    }
}

void ReactionWidget::showFeedback(bool correct, int points) {
    if (correct) {
        m_feedbackLabel->setText(QString("✓ 正确！+%1分").arg(points));
        m_feedbackLabel->setStyleSheet("color: #00FF00; background-color: rgba(0, 255, 0, 0.1); padding: 10px; border-radius: 8px;");
    } else {
        m_feedbackLabel->setText("✗ 错误！");
        m_feedbackLabel->setStyleSheet("color: #FF0000; background-color: rgba(255, 0, 0, 0.1); padding: 10px; border-radius: 8px;");
    }
    
    m_feedbackLabel->show();
    
    // 1秒后隐藏反馈
    QTimer::singleShot(1000, this, [this]() {
        m_feedbackLabel->hide();
    });
}

void ReactionWidget::setGameDuration(float duration) {
    m_gameDuration = duration;
    updateTime(duration);
}

void ReactionWidget::startGame() {
    m_isPlaying = true;
    m_instructionLabel->setText("游戏开始！准备好！");
    m_instructionLabel->setStyleSheet("color: #00FF00; padding: 10px; font-weight: bold;");
    
    // 2秒后开始显示方向
    QTimer::singleShot(2000, this, [this]() {
        if (m_isPlaying) {
            m_instructionLabel->setText("根据屏幕上的方向标记，按下对应的按键！\n使用 W/A/S/D 或方向键");
            m_instructionLabel->setStyleSheet("color: #E0E0E0; padding: 10px;");
        }
    });
}

void ReactionWidget::finishGame(int finalScore) {
    m_isPlaying = false;
    m_directionLabel->hide();
    m_feedbackLabel->hide();
    
    m_resultLabel->setText(QString("游戏结束！\n最终得分: %1").arg(finalScore));
    m_resultLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(255, 215, 0, 0.1);"
        "padding: 30px;"
        "border-radius: 12px;"
        "border: 3px solid #FFD700;"
    );
    m_resultLabel->show();
    
    // 发射完成信号
    QTimer::singleShot(100, this, [this, finalScore]() {
        emit gameFinished(finalScore);
    });
}

void ReactionWidget::reset() {
    m_isPlaying = false;
    m_directionLabel->hide();
    m_feedbackLabel->hide();
    m_resultLabel->hide();
    updateScore(0);
    updateTime(m_gameDuration);
    m_instructionLabel->setText("根据屏幕上的方向标记，按下对应的按键！\n使用 W/A/S/D 或方向键");
    m_instructionLabel->setStyleSheet("color: #E0E0E0; padding: 10px;");
}

