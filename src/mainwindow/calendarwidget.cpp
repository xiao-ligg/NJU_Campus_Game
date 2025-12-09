#include "calendarwidget.h"
#include <QVBoxLayout>

CalendarWidget::CalendarWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void CalendarWidget::setupUI() {
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "background-color: rgba(0, 0, 0, 180);"
        "border-radius: 8px;"
        "border: 2px solid rgba(255, 255, 255, 0.3);"
    );
    
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(15, 10, 15, 10);
    layout->setSpacing(5);
    
    // 日期标签
    m_dateLabel = new QLabel("9月1日", this);
    QFont dateFont = m_dateLabel->font();
    dateFont.setPointSize(dateFont.pointSize() + 2);
    dateFont.setBold(true);
    dateFont.setFamily("Microsoft YaHei");
    m_dateLabel->setFont(dateFont);
    m_dateLabel->setStyleSheet("color: #E0E0E0;");
    m_dateLabel->setAlignment(Qt::AlignCenter);
    
    layout->addWidget(m_dateLabel);
    
    setFixedSize(120, 50);
}

void CalendarWidget::updateDate(int month, int day) {
    QString dateText = QString("%1月%2日").arg(month).arg(day);
    m_dateLabel->setText(dateText);
}

