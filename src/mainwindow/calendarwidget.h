#pragma once
#include <QWidget>
#include <QLabel>

/**
 * @brief 日历显示组件
 */
class CalendarWidget : public QWidget {
    Q_OBJECT
public:
    explicit CalendarWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 更新日期显示
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     */
    void updateDate(int month, int day);
    
private:
    void setupUI();
    
    QLabel* m_dateLabel = nullptr;  // 日期标签
};

