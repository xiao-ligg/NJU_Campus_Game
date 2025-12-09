#include "strengthwidget.h"
#include <QDebug>
#include <QPainter>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QTimer>
#include <QtMath>

StrengthWidget::StrengthWidget(QWidget* parent)
    : QWidget(parent)
    , m_gameStarted(false)
    , m_currentProgress(0.0f)
    , m_completedRounds(0)
    , m_targetRounds(3)
    , m_ringPulseScale(1.0f)
    , m_showPressFeedback(false)
    , m_showTooFastFeedback(false)
    , m_showResult(false)
    , m_ringCenterX(0)
    , m_ringCenterY(0)
    , m_ringRadius(150)
    , m_ringThickness(20)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setupUI();
}

void StrengthWidget::setupUI() {
    // 标题
    m_titleLabel = new QLabel("力量训练", this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFFFFF;"
        "font-size: 32px;"
        "font-weight: bold;"
        "background-color: transparent;"
    );
    
    // 轮数显示
    m_roundsLabel = new QLabel("第 1/3 轮", this);
    m_roundsLabel->setAlignment(Qt::AlignCenter);
    m_roundsLabel->setStyleSheet(
        "color: #FFD700;"
        "font-size: 24px;"
        "font-weight: bold;"
        "background-color: transparent;"
    );
    
    // 提示标签
    m_hintLabel = new QLabel("不断按 H 键来填满圆环！", this);
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setStyleSheet(
        "color: #CCCCCC;"
        "font-size: 18px;"
        "background-color: transparent;"
    );
    
    // 放弃按钮
    m_giveUpButton = new QPushButton("放弃（训练效果减半）", this);
    m_giveUpButton->setStyleSheet(
        "QPushButton {"
        "  background-color: rgba(150, 50, 50, 200);"
        "  color: #FFFFFF;"
        "  font-size: 16px;"
        "  font-weight: bold;"
        "  border: 2px solid #FF6666;"
        "  border-radius: 8px;"
        "  padding: 10px 20px;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(180, 70, 70, 255);"
        "  border-color: #FF8888;"
        "}"
        "QPushButton:pressed {"
        "  background-color: rgba(120, 40, 40, 255);"
        "}"
    );
    connect(m_giveUpButton, &QPushButton::clicked, this, [this]() {
        emit giveUpRequested();
    });
    
    // 脉冲动画
    m_pulseAnimation = new QPropertyAnimation(this, "ringPulseScale", this);
    m_pulseAnimation->setDuration(500);
    m_pulseAnimation->setStartValue(1.0);
    m_pulseAnimation->setEndValue(1.1);
    m_pulseAnimation->setEasingCurve(QEasingCurve::InOutSine);
    
    // 反馈定时器
    m_feedbackTimer = new QTimer(this);
    m_feedbackTimer->setSingleShot(true);
    connect(m_feedbackTimer, &QTimer::timeout, this, [this]() {
        m_showPressFeedback = false;
        update();
    });
    
    m_tooFastFeedbackTimer = new QTimer(this);
    m_tooFastFeedbackTimer->setSingleShot(true);
    connect(m_tooFastFeedbackTimer, &QTimer::timeout, this, [this]() {
        m_showTooFastFeedback = false;
        update();
    });
}

void StrengthWidget::reset() {
    m_gameStarted = false;
    m_currentProgress = 0.0f;
    m_completedRounds = 0;
    m_ringPulseScale = 1.0f;
    m_showPressFeedback = false;
    m_showTooFastFeedback = false;
    m_showResult = false;
    
    if (m_pulseAnimation) {
        m_pulseAnimation->stop();
    }
    if (m_feedbackTimer) {
        m_feedbackTimer->stop();
    }
    if (m_tooFastFeedbackTimer) {
        m_tooFastFeedbackTimer->stop();
    }
}

void StrengthWidget::startGame() {
    m_gameStarted = true;
    m_currentProgress = 0.0f;
    m_completedRounds = 0;
    
    updateRounds(0, m_targetRounds);
    
    if (m_hintLabel) {
        m_hintLabel->setText("不断按 H 键来填满圆环！");
        m_hintLabel->setStyleSheet(
            "color: #CCCCCC;"
            "font-size: 18px;"
            "background-color: transparent;"
        );
    }
    
    update();
}

void StrengthWidget::updateProgress(float progress) {
    m_currentProgress = qBound(0.0f, progress, 1.0f);
    update();
}

void StrengthWidget::updateRounds(int completed, int target) {
    m_completedRounds = completed;
    m_targetRounds = target;
    
    if (m_roundsLabel) {
        m_roundsLabel->setText(QString("第 %1/%2 轮").arg(completed + 1).arg(target));
    }
    update();
}

void StrengthWidget::onKeyPress() {
    m_showPressFeedback = true;
    if (m_feedbackTimer) {
        m_feedbackTimer->start(100);
    }
    
    // 触发脉冲动画
    if (m_pulseAnimation) {
        m_pulseAnimation->setDirection(QPropertyAnimation::Forward);
        m_pulseAnimation->start();
    }
    
    update();
}

void StrengthWidget::onKeyPressTooFast() {
    m_showTooFastFeedback = true;
    if (m_tooFastFeedbackTimer) {
        m_tooFastFeedbackTimer->start(200);
    }
    update();
}

void StrengthWidget::onRoundComplete(int roundNumber) {
    // 完成一轮的反馈
    if (m_hintLabel) {
        m_hintLabel->setText(QString("完成第 %1 轮！继续努力！").arg(roundNumber));
        m_hintLabel->setStyleSheet(
            "color: #00FF00;"
            "font-size: 20px;"
            "font-weight: bold;"
            "background-color: transparent;"
        );
    }
    
    // 重置提示
    QTimer::singleShot(2000, this, [this]() {
        if (m_hintLabel && m_completedRounds < m_targetRounds) {
            m_hintLabel->setText("不断按 H 键来填满圆环！");
            m_hintLabel->setStyleSheet(
                "color: #CCCCCC;"
                "font-size: 18px;"
                "background-color: transparent;"
            );
        }
    });
    
    update();
}

void StrengthWidget::showFinalResult(int completedRounds, int totalPresses, float efficiency) {
    m_showResult = true;
    m_finalCompletedRounds = completedRounds;
    m_finalTotalPresses = totalPresses;
    m_finalEfficiency = efficiency;
    
    if (m_hintLabel) {
        QString resultText = QString("训练完成！\n完成轮数: %1/%2\n总按键数: %3\n有效按键率: %4%\n\n3秒后自动关闭...")
            .arg(completedRounds)
            .arg(m_targetRounds)
            .arg(totalPresses)
            .arg(static_cast<int>(efficiency * 100));
        m_hintLabel->setText(resultText);
        m_hintLabel->setStyleSheet(
            "color: #FFD700;"
            "font-size: 18px;"
            "font-weight: bold;"
            "padding: 20px;"
            "background-color: rgba(100, 150, 255, 0.3);"
            "border-radius: 10px;"
        );
    }
    
    update();
}

void StrengthWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // 绘制背景（半透明黑色）
    painter.fillRect(rect(), QColor(0, 0, 0, 200));
    
    // 计算圆环中心位置
    m_ringCenterX = width() / 2;
    m_ringCenterY = height() / 2;
    
    // 绘制圆环进度条
    drawProgressRing(painter);
    
    // 绘制按键反馈
    if (m_showPressFeedback) {
        painter.setPen(QPen(QColor(0, 255, 0, 150), 3));
        painter.setBrush(QBrush(QColor(0, 255, 0, 50)));
        painter.drawEllipse(m_ringCenterX - m_ringRadius - 10, 
                           m_ringCenterY - m_ringRadius - 10,
                           (m_ringRadius + 10) * 2,
                           (m_ringRadius + 10) * 2);
    }
    
    if (m_showTooFastFeedback) {
        painter.setPen(QPen(QColor(255, 0, 0, 150), 3));
        painter.setBrush(QBrush(QColor(255, 0, 0, 50)));
        painter.drawEllipse(m_ringCenterX - m_ringRadius - 10, 
                           m_ringCenterY - m_ringRadius - 10,
                           (m_ringRadius + 10) * 2,
                           (m_ringRadius + 10) * 2);
    }
}

void StrengthWidget::drawProgressRing(QPainter& painter) {
    // 绘制背景圆环
    painter.setPen(QPen(QColor(100, 100, 100, 200), m_ringThickness));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(m_ringCenterX - m_ringRadius, 
                       m_ringCenterY - m_ringRadius,
                       m_ringRadius * 2,
                       m_ringRadius * 2);
    
    // 绘制进度圆环
    if (m_currentProgress > 0.0f) {
        QPen progressPen;
        // 根据进度改变颜色：0-0.5 红色到黄色，0.5-1.0 黄色到绿色
        QColor progressColor;
        if (m_currentProgress < 0.5f) {
            float ratio = m_currentProgress / 0.5f;
            progressColor = QColor(
                255,
                static_cast<int>(255 * ratio),
                0
            );
        } else {
            float ratio = (m_currentProgress - 0.5f) / 0.5f;
            progressColor = QColor(
                static_cast<int>(255 * (1.0f - ratio)),
                255,
                0
            );
        }
        
        progressPen.setColor(progressColor);
        progressPen.setWidth(m_ringThickness);
        progressPen.setCapStyle(Qt::RoundCap);
        painter.setPen(progressPen);
        painter.setBrush(Qt::NoBrush);
        
        // 绘制圆弧（从顶部开始，顺时针）
        QRectF ringRect(m_ringCenterX - m_ringRadius, 
                       m_ringCenterY - m_ringRadius,
                       m_ringRadius * 2,
                       m_ringRadius * 2);
        
        int startAngle = 90 * 16;  // 顶部（-90度，Qt使用1/16度为单位）
        int spanAngle = static_cast<int>(-360 * 16 * m_currentProgress * m_ringPulseScale);
        
        painter.drawArc(ringRect, startAngle, spanAngle);
    }
    
    // 绘制中心文字（显示当前进度百分比）
    painter.setPen(QColor(255, 255, 255));
    QFont font;
    font.setPointSize(32);
    font.setBold(true);
    painter.setFont(font);
    QString progressText = QString("%1%").arg(static_cast<int>(m_currentProgress * 100));
    QRectF textRect(m_ringCenterX - 100, m_ringCenterY - 30, 200, 60);
    painter.drawText(textRect, Qt::AlignCenter, progressText);
}

void StrengthWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    
    // 更新标签位置
    if (m_titleLabel) {
        m_titleLabel->setGeometry(0, 50, width(), 50);
    }
    
    if (m_roundsLabel) {
        m_roundsLabel->setGeometry(0, height() / 2 + m_ringRadius + 40, width(), 40);
    }
    
    if (m_hintLabel) {
        m_hintLabel->setGeometry(0, height() - 150, width(), 50);
    }
    
    if (m_giveUpButton) {
        m_giveUpButton->setGeometry(width() - 250, height() - 80, 200, 50);
    }
    
    // 更新圆环中心位置
    m_ringCenterX = width() / 2;
    m_ringCenterY = height() / 2;
}

// 添加属性访问器（用于动画）
void StrengthWidget::setRingPulseScale(float scale) {
    m_ringPulseScale = scale;
    update();
}

float StrengthWidget::ringPulseScale() const {
    return m_ringPulseScale;
}

