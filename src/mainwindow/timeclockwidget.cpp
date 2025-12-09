#include "timeclockwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

TimeClockWidget::TimeClockWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void TimeClockWidget::setupUI() {
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "background-color: rgba(0, 0, 0, 180);"
        "border-radius: 8px;"
        "border: 2px solid rgba(255, 255, 255, 0.3);"
    );
    
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(15, 10, 15, 10);
    layout->setSpacing(5);
    
    // 时间段标签
    m_periodLabel = new QLabel("上午", this);
    QFont periodFont = m_periodLabel->font();
    periodFont.setPointSize(periodFont.pointSize() + 2);
    periodFont.setBold(true);
    periodFont.setFamily("Microsoft YaHei");
    m_periodLabel->setFont(periodFont);
    m_periodLabel->setStyleSheet("color: #FFD700;");
    m_periodLabel->setAlignment(Qt::AlignCenter);
    
    // 时间标签
    m_timeLabel = new QLabel("10:00", this);
    QFont timeFont = m_timeLabel->font();
    timeFont.setPointSize(timeFont.pointSize() + 4);
    timeFont.setBold(true);
    timeFont.setFamily("Microsoft YaHei");
    m_timeLabel->setFont(timeFont);
    m_timeLabel->setStyleSheet("color: #FFFFFF;");
    m_timeLabel->setAlignment(Qt::AlignCenter);
    
    layout->addWidget(m_periodLabel);
    layout->addWidget(m_timeLabel);
    
    setFixedSize(120, 70);
}

void TimeClockWidget::updateTime(GameTimeSystem::TimePeriod period, const QString& timeString) {
    QString periodText;
    QString periodColor;
    
    switch (period) {
    case GameTimeSystem::TimePeriod::Morning:
        periodText = "上午";
        periodColor = "#FFD700";  // 金色
        break;
    case GameTimeSystem::TimePeriod::Afternoon:
        periodText = "下午";
        periodColor = "#87CEEB";  // 天蓝色
        break;
    case GameTimeSystem::TimePeriod::Evening:
        periodText = "傍晚";
        periodColor = "#FF8C00";  // 深橙色
        break;
    case GameTimeSystem::TimePeriod::Night:
        periodText = "晚上";
        periodColor = "#4169E1";  // 皇家蓝
        break;
    }
    
    m_periodLabel->setText(periodText);
    m_periodLabel->setStyleSheet(QString("color: %1;").arg(periodColor));
    m_timeLabel->setText(timeString);
}

