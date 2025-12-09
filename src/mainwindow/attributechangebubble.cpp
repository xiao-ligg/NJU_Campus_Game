#include "attributechangebubble.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QTimer>
#include <QPainter>
#include <QFont>
#include <QMap>

AttributeChangeBubble::AttributeChangeBubble(const QString& attributeName, int delta, QWidget* parent)
    : QWidget(parent)
    , m_attributeName(attributeName)
    , m_delta(delta)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_DeleteOnClose, true);
    
    setupUI();
    
    // 设置透明度效果
    m_opacityEffect = new QGraphicsOpacityEffect(this);
    m_opacityEffect->setOpacity(1.0);
    setGraphicsEffect(m_opacityEffect);
    
    // 创建淡出动画
    m_fadeAnimation = new QPropertyAnimation(m_opacityEffect, "opacity", this);
    m_fadeAnimation->setDuration(FADE_DURATION_MS);
    m_fadeAnimation->setStartValue(1.0);
    m_fadeAnimation->setEndValue(0.0);
    m_fadeAnimation->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(m_fadeAnimation, &QPropertyAnimation::finished, this, [this]() {
        emit finished();
        close();
    });
    
    // 创建显示定时器
    m_displayTimer = new QTimer(this);
    m_displayTimer->setSingleShot(true);
    connect(m_displayTimer, &QTimer::timeout, this, &AttributeChangeBubble::startFadeOut);
}

void AttributeChangeBubble::setOpacity(qreal opacity)
{
    m_opacity = opacity;
    if (m_opacityEffect) {
        m_opacityEffect->setOpacity(opacity);
    }
}

void AttributeChangeBubble::showBubble()
{
    show();
    raise();
    
    // 3秒后开始淡出
    m_displayTimer->start(DISPLAY_DURATION_MS);
}

void AttributeChangeBubble::startFadeOut()
{
    if (m_fadeAnimation) {
        m_fadeAnimation->start();
    }
}

void AttributeChangeBubble::setupUI()
{
    setFixedSize(200, 80);
    
    // 设置样式
    setStyleSheet(
        "AttributeChangeBubble {"
        "background-color: rgba(30, 30, 50, 220);"
        "border: 2px solid rgba(100, 150, 255, 0.8);"
        "border-radius: 12px;"
        "}"
    );
    
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(4);
    
    // 属性名称标签
    QLabel* attrLabel = new QLabel(formatAttributeName(m_attributeName), this);
    QFont attrFont("Microsoft YaHei", 11, QFont::Bold);
    attrLabel->setFont(attrFont);
    attrLabel->setAlignment(Qt::AlignCenter);
    attrLabel->setStyleSheet("color: #B0C4DE;");
    layout->addWidget(attrLabel);
    
    // 变化值标签
    m_textLabel = new QLabel(formatDelta(m_delta), this);
    QFont deltaFont("Microsoft YaHei", 14, QFont::Bold);
    m_textLabel->setFont(deltaFont);
    m_textLabel->setAlignment(Qt::AlignCenter);
    
    // 根据正负值设置不同颜色
    if (m_delta > 0) {
        m_textLabel->setStyleSheet("color: #90EE90;");  // 绿色表示增加
    } else if (m_delta < 0) {
        m_textLabel->setStyleSheet("color: #FF6B6B;");  // 红色表示减少
    } else {
        m_textLabel->setStyleSheet("color: #87CEEB;");  // 蓝色表示无变化
    }
    
    layout->addWidget(m_textLabel);
}

QString AttributeChangeBubble::formatAttributeName(const QString& attr) const
{
    // 将属性名称转换为中文
    static QMap<QString, QString> attrMap = {
        {"mastery", "课程掌握"},
        {"strength", "身体素质"},
        {"spirit", "精神状态"},
        {"mood", "心情"},
        {"grade", "得分"}
    };
    
    return attrMap.value(attr, attr);
}

QString AttributeChangeBubble::formatDelta(int delta) const
{
    if (delta > 0) {
        return QString("+%1").arg(delta);
    } else if (delta < 0) {
        return QString::number(delta);
    } else {
        return "0";
    }
}

