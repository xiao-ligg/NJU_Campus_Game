#include "runwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDebug>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QLinearGradient>
#include <QTimer>
#include <QtMath>

RunWidget::RunWidget(QWidget* parent)
    : QWidget(parent)
    , m_gameStarted(false)
    , m_currentDistance(0.0f)
    , m_currentProgress(0.0f)
    , m_leftPromptActive(false)
    , m_rightPromptActive(false)
    , m_runnerX(0.0f)
    , m_runnerSpeed(0.0f)
    , m_animationFrame(0)
    , m_showResult(false)
    , m_finalDistance(0.0f)
    , m_finalAccuracy(0.0f)
    , m_finalPerfectRatio(0.0f)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "RunWidget {"
        "background-color: rgba(20, 30, 40, 250);"
        "border: 3px solid rgba(100, 150, 255, 0.8);"
        "border-radius: 15px;"
        "}"
    );
    
    setupUI();
    
    // 创建动画效果
    m_leftPromptEffect = new QGraphicsOpacityEffect(this);
    m_leftPromptEffect->setOpacity(0.3f);
    
    m_rightPromptEffect = new QGraphicsOpacityEffect(this);
    m_rightPromptEffect->setOpacity(0.3f);
    
    m_leftPromptAnimation = new QPropertyAnimation(m_leftPromptEffect, "opacity", this);
    m_leftPromptAnimation->setDuration(300);
    m_leftPromptAnimation->setStartValue(0.3);
    m_leftPromptAnimation->setEndValue(1.0);
    m_leftPromptAnimation->setEasingCurve(QEasingCurve::InOutSine);
    
    m_rightPromptAnimation = new QPropertyAnimation(m_rightPromptEffect, "opacity", this);
    m_rightPromptAnimation->setDuration(300);
    m_rightPromptAnimation->setStartValue(0.3);
    m_rightPromptAnimation->setEndValue(1.0);
    m_rightPromptAnimation->setEasingCurve(QEasingCurve::InOutSine);
    
    // 动画定时器
    m_animationTimer = new QTimer(this);
    connect(m_animationTimer, &QTimer::timeout, this, [this]() {
        m_animationFrame++;
        if (m_animationFrame >= 8) {
            m_animationFrame = 0;
        }
        update();
    });
    m_animationTimer->start(100);  // 10 FPS for runner animation
}

void RunWidget::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);
    
    // 标题
    m_titleLabel = new QLabel("跑步小游戏", this);
    QFont titleFont("Microsoft YaHei", 24, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.2);"
        "border-radius: 10px;"
        "padding: 10px;"
    );
    mainLayout->addWidget(m_titleLabel);
    
    // 距离和进度显示
    auto* infoLayout = new QHBoxLayout();
    
    m_distanceLabel = new QLabel("距离: 0.0 米", this);
    QFont infoFont("Microsoft YaHei", 16, QFont::Bold);
    m_distanceLabel->setFont(infoFont);
    m_distanceLabel->setStyleSheet("color: #87CEEB;");
    infoLayout->addWidget(m_distanceLabel);
    
    m_progressLabel = new QLabel("进度: 0%", this);
    m_progressLabel->setFont(infoFont);
    m_progressLabel->setStyleSheet("color: #90EE90;");
    m_progressLabel->setAlignment(Qt::AlignRight);
    infoLayout->addWidget(m_progressLabel);
    
    mainLayout->addLayout(infoLayout);
    
    // 提示标签（占位，实际提示用绘制）
    m_hintLabel = new QLabel("等待开始...", this);
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setStyleSheet(
        "color: #CCCCCC;"
        "font-size: 14px;"
        "padding: 10px;"
    );
    mainLayout->addWidget(m_hintLabel);
    
    // 添加弹性空间，让跑道区域在中间
    mainLayout->addStretch();
}

void RunWidget::reset() {
    m_gameStarted = false;
    m_currentDistance = 0.0f;
    m_currentProgress = 0.0f;
    m_runnerX = 0.0f;
    m_runnerSpeed = 0.0f;
    m_animationFrame = 0;
    m_leftPromptActive = false;
    m_rightPromptActive = false;
    m_showResult = false;
    
    if (m_leftPromptEffect) {
        m_leftPromptEffect->setOpacity(0.3f);
    }
    if (m_rightPromptEffect) {
        m_rightPromptEffect->setOpacity(0.3f);
    }
    
    updateDistance(0.0f);
    updateProgress(0.0f);
    
    if (m_hintLabel) {
        m_hintLabel->setText("等待开始...");
    }
}

void RunWidget::startGame() {
    m_gameStarted = true;
    m_runnerX = 0.0f;
    m_runnerSpeed = 0.0f;
    
    if (m_hintLabel) {
        m_hintLabel->setText("交替按 A 和 D 键！");
    }
    
    update();
}

void RunWidget::updateDistance(float distance) {
    m_currentDistance = distance;
    if (m_distanceLabel) {
        m_distanceLabel->setText(QString("距离: %1 米").arg(distance, 0, 'f', 1));
    }
}

void RunWidget::updateProgress(float progress) {
    m_currentProgress = progress;
    if (m_progressLabel) {
        m_progressLabel->setText(QString("进度: %1%").arg(static_cast<int>(progress * 100)));
    }
}

void RunWidget::setPromptActive(bool isLeft, bool active) {
    // 先清除所有提示
    m_leftPromptActive = false;
    m_rightPromptActive = false;
    
    if (m_leftPromptEffect) {
        m_leftPromptEffect->setOpacity(0.3f);
    }
    if (m_rightPromptEffect) {
        m_rightPromptEffect->setOpacity(0.3f);
    }
    
    // 然后激活指定的提示
    if (active) {
        if (isLeft) {
            m_leftPromptActive = true;
            if (m_leftPromptAnimation) {
                m_leftPromptAnimation->start();
            }
        } else {
            m_rightPromptActive = true;
            if (m_rightPromptAnimation) {
                m_rightPromptAnimation->start();
            }
        }
    }
    
    update();
}

void RunWidget::onCorrectKeyPress(bool isLeft, float timing, float normalizedDistance) {
    // 使用传入的归一化距离更新跑步者位置
    m_runnerX += normalizedDistance;
    
    // 限制在0-1范围内
    if (m_runnerX > 1.0f) {
        m_runnerX = 1.0f;
    }
    
    // 显示时机反馈
    QString feedback;
    if (timing >= 0.9f) {
        feedback = "完美！";
    } else if (timing >= 0.7f) {
        feedback = "很好！";
    } else {
        feedback = "不错";
    }
    
    if (m_hintLabel) {
        m_hintLabel->setText(feedback);
        m_hintLabel->setStyleSheet(
            "color: #90EE90;"
            "font-size: 16px;"
            "font-weight: bold;"
            "padding: 10px;"
        );
        
        // 1秒后恢复提示
        QTimer::singleShot(1000, this, [this]() {
            if (m_gameStarted && !m_showResult) {
                if (m_hintLabel) {
                    m_hintLabel->setText("交替按 A 和 D 键！");
                    m_hintLabel->setStyleSheet(
                        "color: #CCCCCC;"
                        "font-size: 14px;"
                        "padding: 10px;"
                    );
                }
            }
        });
    }
    
    update();
}

void RunWidget::onWrongKeyPress() {
    // 错误按键，减速
    m_runnerSpeed *= 0.5f;
    
    if (m_hintLabel) {
        m_hintLabel->setText("按错了！");
        m_hintLabel->setStyleSheet(
            "color: #FF6B6B;"
            "font-size: 16px;"
            "font-weight: bold;"
            "padding: 10px;"
        );
        
        QTimer::singleShot(1000, this, [this]() {
            if (m_gameStarted && !m_showResult) {
                if (m_hintLabel) {
                    m_hintLabel->setText("交替按 A 和 D 键！");
                    m_hintLabel->setStyleSheet(
                        "color: #CCCCCC;"
                        "font-size: 14px;"
                        "padding: 10px;"
                    );
                }
            }
        });
    }
    
    update();
}

void RunWidget::setRunnerPosition(float position) {
    m_runnerX = qBound(0.0f, position, 1.0f);
    update();
}

void RunWidget::showFinalResult(float distance, float accuracy, float perfectRatio) {
    m_showResult = true;
    m_finalDistance = distance;
    m_finalAccuracy = accuracy;
    m_finalPerfectRatio = perfectRatio;
    
    if (m_hintLabel) {
        QString resultText = QString("游戏结束！\n距离: %1 米\n准确率: %2%\n完美时机: %3%\n\n3秒后自动关闭...")
            .arg(distance, 0, 'f', 1)
            .arg(static_cast<int>(accuracy * 100))
            .arg(static_cast<int>(perfectRatio * 100));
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

void RunWidget::paintEvent(QPaintEvent* event) {
    QWidget::paintEvent(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // 计算跑道位置
    int trackWidth = width() - 200;  // 留出左右提示区域
    int trackStartX = 100;
    m_trackY = height() / 2 - m_trackHeight / 2;
    
    // 绘制跑道
    QRect trackRect(trackStartX, m_trackY, trackWidth, m_trackHeight);
    QLinearGradient trackGradient(trackRect.topLeft(), trackRect.bottomLeft());
    trackGradient.setColorAt(0, QColor(60, 60, 80));
    trackGradient.setColorAt(1, QColor(40, 40, 60));
    painter.fillRect(trackRect, trackGradient);
    
    // 绘制跑道线
    painter.setPen(QPen(QColor(100, 100, 120), 2));
    painter.drawLine(trackRect.left(), trackRect.top(), trackRect.right(), trackRect.top());
    painter.drawLine(trackRect.left(), trackRect.bottom(), trackRect.right(), trackRect.bottom());
    
    // 绘制跑道中间线
    painter.setPen(QPen(QColor(150, 150, 170), 1, Qt::DashLine));
    int centerY = trackRect.center().y();
    painter.drawLine(trackRect.left(), centerY, trackRect.right(), centerY);
    
    // 绘制提示圆圈
    drawPromptCircles(painter);
    
    // 绘制跑步者
    drawRunner(painter);
}

void RunWidget::drawPromptCircles(QPainter& painter) {
    int centerY = height() / 2;
    int leftX = 50;
    int rightX = width() - 50 - m_promptCircleSize;
    
    // 左侧提示圆圈
    QRect leftCircle(leftX, centerY - m_promptCircleSize / 2, m_promptCircleSize, m_promptCircleSize);
    
    float leftOpacity = m_leftPromptActive ? m_leftPromptEffect->opacity() : 0.3f;
    QColor leftColor = m_leftPromptActive ? QColor(100, 200, 255, static_cast<int>(255 * leftOpacity)) 
                                          : QColor(80, 80, 100, static_cast<int>(255 * leftOpacity));
    
    painter.setBrush(QBrush(leftColor));
    painter.setPen(QPen(QColor(150, 200, 255, static_cast<int>(255 * leftOpacity)), 3));
    painter.drawEllipse(leftCircle);
    
    // 绘制左脚emoji（简化版，用文字）
    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(255 * leftOpacity)), 2));
    QFont emojiFont("Segoe UI Emoji", 40);
    painter.setFont(emojiFont);
    painter.drawText(leftCircle, Qt::AlignCenter, "🦶");
    
    // 绘制"A"键提示
    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(255 * leftOpacity)), 1));
    QFont keyFont("Microsoft YaHei", 12, QFont::Bold);
    painter.setFont(keyFont);
    painter.drawText(leftCircle.adjusted(0, m_promptCircleSize + 5, 0, m_promptCircleSize + 20), 
                     Qt::AlignCenter, "A键");
    
    // 右侧提示圆圈
    QRect rightCircle(rightX, centerY - m_promptCircleSize / 2, m_promptCircleSize, m_promptCircleSize);
    
    float rightOpacity = m_rightPromptActive ? m_rightPromptEffect->opacity() : 0.3f;
    QColor rightColor = m_rightPromptActive ? QColor(100, 200, 255, static_cast<int>(255 * rightOpacity)) 
                                           : QColor(80, 80, 100, static_cast<int>(255 * rightOpacity));
    
    painter.setBrush(QBrush(rightColor));
    painter.setPen(QPen(QColor(150, 200, 255, static_cast<int>(255 * rightOpacity)), 3));
    painter.drawEllipse(rightCircle);
    
    // 绘制右脚emoji
    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(255 * rightOpacity)), 2));
    painter.setFont(emojiFont);
    painter.drawText(rightCircle, Qt::AlignCenter, "🦶");
    
    // 绘制"D"键提示
    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(255 * rightOpacity)), 1));
    painter.setFont(keyFont);
    painter.drawText(rightCircle.adjusted(0, m_promptCircleSize + 5, 0, m_promptCircleSize + 20), 
                     Qt::AlignCenter, "D键");
}

void RunWidget::drawRunner(QPainter& painter) {
    if (!m_gameStarted) return;
    
    int trackWidth = width() - 200;
    int trackStartX = 100;
    int runnerX = trackStartX + static_cast<int>(m_runnerX * trackWidth);
    int runnerY = m_trackY + m_trackHeight / 2;
    
    // 绘制简单的跑步者（圆形身体 + 线条表示动作）
    painter.setPen(QPen(QColor(255, 200, 100), 3));
    painter.setBrush(QBrush(QColor(255, 220, 150)));
    
    // 身体（圆形）
    QRect bodyRect(runnerX - m_runnerSize / 2, runnerY - m_runnerSize / 2, 
                   m_runnerSize, m_runnerSize);
    painter.drawEllipse(bodyRect);
    
    // 根据动画帧绘制跑步动作（简化版）
    int frame = m_animationFrame % 4;
    int legOffset = (frame < 2) ? -10 : 10;  // 左右腿交替
    
    // 左腿
    painter.drawLine(runnerX - 5, runnerY + m_runnerSize / 2, 
                     runnerX - 15 + legOffset, runnerY + m_runnerSize / 2 + 20);
    
    // 右腿
    painter.drawLine(runnerX + 5, runnerY + m_runnerSize / 2, 
                     runnerX + 15 - legOffset, runnerY + m_runnerSize / 2 + 20);
    
    // 头部
    painter.setBrush(QBrush(QColor(255, 220, 200)));
    painter.drawEllipse(runnerX - 8, runnerY - m_runnerSize / 2 - 10, 16, 16);
}

void RunWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update();
}

