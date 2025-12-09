#include "gametimesystem.h"
#include <QDebug>

GameTimeSystem::GameTimeSystem(QObject* parent)
    : QObject(parent)
    , m_currentPeriod(TimePeriod::Morning)
    , m_currentMonth(9)
    , m_currentDay(1)
{
}

QString GameTimeSystem::getCurrentPeriodString() const {
    switch (m_currentPeriod) {
    case TimePeriod::Morning:
        return "上午";
    case TimePeriod::Afternoon:
        return "下午";
    case TimePeriod::Evening:
        return "傍晚";
    case TimePeriod::Night:
        return "晚上";
    }
    return "未知";
}

QString GameTimeSystem::getCurrentTimeString() const {
    switch (m_currentPeriod) {
    case TimePeriod::Morning:
        return "10:00";
    case TimePeriod::Afternoon:
        return "14:00";
    case TimePeriod::Evening:
        return "19:00";
    case TimePeriod::Night:
        return "22:30";
    }
    return "00:00";
}

QString GameTimeSystem::getCurrentDateString() const {
    return QString("%1月%2日").arg(m_currentMonth).arg(m_currentDay);
}

bool GameTimeSystem::advanceToNextPeriod() {
    bool cycleCompleted = false;
    
    switch (m_currentPeriod) {
    case TimePeriod::Morning:
        m_currentPeriod = TimePeriod::Afternoon;
        break;
    case TimePeriod::Afternoon:
        m_currentPeriod = TimePeriod::Evening;
        break;
    case TimePeriod::Evening:
        m_currentPeriod = TimePeriod::Night;
        break;
    case TimePeriod::Night:
        m_currentPeriod = TimePeriod::Morning;
        cycleCompleted = true;  // 完成一个循环
        break;
    }
    
    // qDebug() << "GameTimeSystem: Period changed to" << getCurrentPeriodString() << getCurrentTimeString();
    emit periodChanged(m_currentPeriod);
    
    return cycleCompleted;
}

void GameTimeSystem::advanceDay() {
    m_currentDay++;
    
    // 检查是否需要进入下一个月
    int daysInMonth = getDaysInMonth(m_currentMonth);
    if (m_currentDay > daysInMonth) {
        m_currentDay = 1;
        m_currentMonth++;
        if (m_currentMonth > 12) {
            m_currentMonth = 1;  // 进入下一年的1月
        }
    }
    
    // qDebug() << "GameTimeSystem: Day advanced to" << getCurrentDateString();
    emit dayChanged(m_currentDay);
}

void GameTimeSystem::reset() {
    m_currentPeriod = TimePeriod::Morning;
    m_currentMonth = 9;
    m_currentDay = 1;
    // qDebug() << "GameTimeSystem: Reset to" << getCurrentDateString() << getCurrentPeriodString() << getCurrentTimeString();
    emit periodChanged(m_currentPeriod);
    emit dayChanged(m_currentDay);
}

bool GameTimeSystem::isTimeReached(int month, int day, TimePeriod period) const {
    // 处理跨年的情况：如果当前月份是12月，而指定月份是1月，说明1月是下一年的，当前时间未到达
    // 如果当前月份是1月，而指定月份是12月，说明12月是上一年的，当前时间已到达
    bool isCrossYear = false;
    if (m_currentMonth == 12 && month == 1) {
        // 当前是12月，目标是1月，说明1月是下一年的，未到达
        return false;
    }
    if (m_currentMonth == 1 && month == 12) {
        // 当前是1月，目标是12月，说明12月是上一年的，已到达
        return true;
    }
    
    // 先比较月份
    if (m_currentMonth > month) {
        return true;  // 当前月份大于指定月份，肯定到达了
    }
    if (m_currentMonth < month) {
        return false;  // 当前月份小于指定月份，未到达
    }
    
    // 月份相同，比较日期
    if (m_currentDay > day) {
        return true;  // 当前日期大于指定日期，肯定到达了
    }
    if (m_currentDay < day) {
        return false;  // 当前日期小于指定日期，未到达
    }
    
    // 日期相同，检查时间段
    int currentPeriodValue = static_cast<int>(m_currentPeriod);
    int requiredPeriodValue = static_cast<int>(period);
    return currentPeriodValue >= requiredPeriodValue;
}

bool GameTimeSystem::isTimeExact(int month, int day, TimePeriod period) const {
    return m_currentMonth == month && m_currentDay == day && m_currentPeriod == period;
}

void GameTimeSystem::setTime(int month, int day, TimePeriod period) {
    if (month < 1 || month > 12) {
        qWarning() << "GameTimeSystem: Invalid month" << month << ", using 9";
        month = 9;
    }
    if (day < 1 || day > 31) {
        qWarning() << "GameTimeSystem: Invalid day" << day << ", using 1";
        day = 1;
    }
    
    // 检查日期是否在该月有效
    int daysInMonth = getDaysInMonth(month);
    if (day > daysInMonth) {
        qWarning() << "GameTimeSystem: Day" << day << "invalid for month" << month << ", using" << daysInMonth;
        day = daysInMonth;
    }
    
    m_currentMonth = month;
    m_currentDay = day;
    m_currentPeriod = period;
    // qDebug() << "GameTimeSystem: Time set to" << getCurrentDateString() << getCurrentPeriodString() << getCurrentTimeString();
    emit periodChanged(m_currentPeriod);
    emit dayChanged(m_currentDay);
}

int GameTimeSystem::getDaysInMonth(int month) const {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return 28;  // 简化处理，不考虑闰年
        default:
            return 30;
    }
}

