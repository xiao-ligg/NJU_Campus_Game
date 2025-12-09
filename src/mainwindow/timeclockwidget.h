#pragma once
#include <QWidget>
#include <QLabel>
#include "../../core/gametimesystem.h"

/**
 * @brief 时钟显示组件
 */
class TimeClockWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimeClockWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 更新时间显示
     */
    void updateTime(GameTimeSystem::TimePeriod period, const QString& timeString);
    
private:
    void setupUI();
    
    QLabel* m_periodLabel = nullptr;  // 时间段标签（上午/下午/傍晚/晚上）
    QLabel* m_timeLabel = nullptr;    // 时间标签（10:00）
};

