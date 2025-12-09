#pragma once
#include <QObject>
#include <QString>

/**
 * @brief 游戏时间系统
 * 管理游戏中的时间段和日期
 */
class GameTimeSystem : public QObject {
    Q_OBJECT
public:
    enum class TimePeriod {
        Morning,    // 上午 10:00
        Afternoon,  // 下午 14:00
        Evening,    // 傍晚 19:00
        Night       // 晚上 22:30
    };
    
    explicit GameTimeSystem(QObject* parent = nullptr);
    
    /**
     * @brief 获取当前时间段
     */
    TimePeriod getCurrentPeriod() const { return m_currentPeriod; }
    
    /**
     * @brief 获取当前时间段字符串
     */
    QString getCurrentPeriodString() const;
    
    /**
     * @brief 获取当前时间字符串（如 "10:00"）
     */
    QString getCurrentTimeString() const;
    
    /**
     * @brief 获取当前月份（1-12）
     */
    int getCurrentMonth() const { return m_currentMonth; }
    
    /**
     * @brief 获取当前日期（1-31）
     */
    int getCurrentDay() const { return m_currentDay; }
    
    /**
     * @brief 获取当前日期字符串（如 "9月1日"）
     */
    QString getCurrentDateString() const;
    
    /**
     * @brief 推进到下一个时间段
     * @return 如果完成一个循环（四个时间段），返回true，表示日期应该+1
     */
    bool advanceToNextPeriod();
    
    /**
     * @brief 推进日期（完成一个时间段循环后调用）
     */
    void advanceDay();
    
    /**
     * @brief 重置时间系统（从上午10:00，9月1日开始）
     */
    void reset();
    
    /**
     * @brief 设置时间到指定的月份、日期和时间段
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     * @param period 时间段
     */
    void setTime(int month, int day, TimePeriod period);
    
    /**
     * @brief 检查是否到达指定的日期和时间
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     * @param period 时间段
     * @return 如果当前时间 >= 指定时间，返回true
     */
    bool isTimeReached(int month, int day, TimePeriod period) const;
    
    /**
     * @brief 检查是否到达指定的日期和时间（精确匹配）
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     * @param period 时间段
     * @return 如果当前时间 == 指定时间，返回true
     */
    bool isTimeExact(int month, int day, TimePeriod period) const;
    
signals:
    void periodChanged(TimePeriod newPeriod);
    void dayChanged(int newDay);
    
private:
    TimePeriod m_currentPeriod = TimePeriod::Morning;
    int m_currentMonth = 9;  // 当前月份（1-12）
    int m_currentDay = 1;    // 当前日期（1-31）
    
    /**
     * @brief 获取月份的天数
     * @param month 月份（1-12）
     * @return 该月的天数
     */
    int getDaysInMonth(int month) const;
};

