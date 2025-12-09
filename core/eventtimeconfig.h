#pragma once
#include <QObject>
#include <QString>
#include <QMap>
#include <QJsonObject>
#include "gametimesystem.h"

/**
 * @brief 事件时间配置管理器
 * 管理每个剧情对应的触发时间，从JSON文件加载配置
 */
class EventTimeConfig : public QObject {
    Q_OBJECT
public:
    explicit EventTimeConfig(QObject* parent = nullptr);
    
    /**
     * @brief 从JSON文件加载事件时间配置
     * @param filePath JSON配置文件路径
     * @return 加载是否成功
     */
    bool loadFromJson(const QString& filePath);
    
    /**
     * @brief 重新加载配置文件（用于运行时更新）
     * @param filePath JSON配置文件路径
     * @return 加载是否成功
     */
    bool reloadFromJson(const QString& filePath);
    
    /**
     * @brief 检查事件是否可以在当前时间触发
     * @param plotValue Plot属性的值（用于标识剧情）
     * @param dialogueFile dialogueFile属性的值（用于标识剧情）
     * @param timeSystem 游戏时间系统
     * @return 如果事件可以在当前时间触发，返回true
     */
    bool canTriggerEvent(const QString& plotValue, const QString& dialogueFile, 
                        GameTimeSystem* timeSystem) const;
    
    /**
     * @brief 获取事件的触发时间
     * @param plotValue Plot属性的值
     * @param dialogueFile dialogueFile属性的值
     * @param month 输出参数：触发月份（1-12）
     * @param day 输出参数：触发日期（1-31）
     * @param period 输出参数：触发时间段
     * @return 如果找到配置，返回true
     */
    bool getEventTriggerTime(const QString& plotValue, const QString& dialogueFile,
                            int& month, int& day, GameTimeSystem::TimePeriod& period) const;
    
    /**
     * @brief 检查是否有事件的时间配置
     * @param plotValue Plot属性的值
     * @param dialogueFile dialogueFile属性的值
     * @return 如果存在配置，返回true
     */
    bool hasEventConfig(const QString& plotValue, const QString& dialogueFile) const;
    
    /**
     * @brief 获取第一个事件的触发时间（用于初始化）
     * @param month 输出参数：触发月份（1-12）
     * @param day 输出参数：触发日期（1-31）
     * @param period 输出参数：触发时间段
     * @return 如果找到第一个事件，返回true
     */
    bool getFirstEventTime(int& month, int& day, GameTimeSystem::TimePeriod& period) const;
    
    /**
     * @brief 获取下一个事件的触发时间（在当前事件之后）
     * @param currentPlotValue 当前事件的Plot属性值
     * @param currentDialogueFile 当前事件的dialogueFile属性值
     * @param month 输出参数：下一个事件的触发月份
     * @param day 输出参数：下一个事件的触发日期
     * @param period 输出参数：下一个事件的触发时间段
     * @return 如果找到下一个事件，返回true
     */
    bool getNextEventTime(const QString& currentPlotValue, const QString& currentDialogueFile,
                         int& month, int& day, GameTimeSystem::TimePeriod& period) const;
    
    /**
     * @brief 获取所有事件的有序列表（按时间顺序）
     * @return 事件列表，每个元素包含dialogueFile、plot、day、period
     */
    QList<QMap<QString, QVariant>> getOrderedEvents() const;
    
    /**
     * @brief 根据dialogueFile获取任务ID（从文件名推断）
     * @param dialogueFile 对话文件路径
     * @return 任务ID（文件名，不含路径和扩展名）
     */
    QString getTaskIdFromDialogueFile(const QString& dialogueFile) const;
    
    /**
     * @brief 规范化dialogueFile路径（用于匹配）
     * @param filePath 原始文件路径
     * @return 规范化后的路径（统一使用正斜杠，去除相对路径前缀）
     */
    QString normalizeDialogueFile(const QString& filePath) const;
    
    /**
     * @brief 获取指定时间点的所有事件
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     * @param period 时间段
     * @return 事件列表，每个元素包含dialogueFile、plot等信息
     */
    QList<QMap<QString, QVariant>> getEventsAtTime(int month, int day, GameTimeSystem::TimePeriod period) const;
    
    /**
     * @brief 检查指定时间点的所有事件是否都已完成
     * @param month 月份（1-12）
     * @param day 日期（1-31）
     * @param period 时间段
     * @param taskProgress 任务进度映射（任务ID -> 版本号）
     * @return 如果所有事件都已完成（版本>=1），返回true
     */
    bool areAllEventsCompletedAtTime(int month, int day, GameTimeSystem::TimePeriod period,
                                     const QMap<QString, int>& taskProgress) const;
    
    /**
     * @brief 获取下一个有事件的时间点（从指定时间开始查找）
     * @param startMonth 起始月份（1-12）
     * @param startDay 起始日期（1-31）
     * @param startPeriod 起始时间段
     * @param month 输出参数：下一个事件的月份
     * @param day 输出参数：下一个事件的日期
     * @param period 输出参数：下一个事件的时间段
     * @return 如果找到下一个事件，返回true
     */
    bool getNextEventTimePoint(int startMonth, int startDay, GameTimeSystem::TimePeriod startPeriod,
                               int& month, int& day, GameTimeSystem::TimePeriod& period) const;
    
    /**
     * @brief 检查所有任务是否都已完成
     * @param taskProgress 任务进度映射（任务ID -> 版本号）
     * @return 如果所有任务都已完成（版本>=1），返回true
     */
    bool areAllTasksCompleted(const QMap<QString, int>& taskProgress) const;
    
private:
    /**
     * @brief 事件标识结构
     */
    struct EventIdentifier {
        QString plot;           // Plot属性的值（可为空）
        QString dialogueFile;   // dialogueFile属性的值（可为空）
        
        bool operator<(const EventIdentifier& other) const {
            if (plot != other.plot) return plot < other.plot;
            return dialogueFile < other.dialogueFile;
        }
    };
    
    /**
     * @brief 事件时间配置结构
     */
    struct EventTimeInfo {
        int month;                                  // 触发月份（1-12）
        int day;                                    // 触发日期（1-31）
        GameTimeSystem::TimePeriod period;          // 触发时间段
    };
    
    QMap<EventIdentifier, EventTimeInfo> m_eventTimes;  // 事件时间配置映射
    
    // 按时间顺序存储的事件列表（用于快速查找下一个事件）
    struct OrderedEvent {
        EventIdentifier identifier;
        EventTimeInfo timeInfo;
        QString displayName;     // 显示名称
        QString description;     // 描述信息
        QString requirements;    // 完成要求

        bool operator<(const OrderedEvent& other) const {
            if (timeInfo.month != other.timeInfo.month) {
                return timeInfo.month < other.timeInfo.month;
            }
            if (timeInfo.day != other.timeInfo.day) {
                return timeInfo.day < other.timeInfo.day;
            }
            return static_cast<int>(timeInfo.period) < static_cast<int>(other.timeInfo.period);
        }
    };
    QList<OrderedEvent> m_orderedEvents;  // 按时间顺序排列的事件列表
    
    /**
     * @brief 从字符串解析时间段
     * @param periodStr 时间段字符串（"Morning", "Afternoon", "Evening", "Night"）
     * @return 时间段枚举值，如果解析失败返回Morning
     */
    GameTimeSystem::TimePeriod parseTimePeriod(const QString& periodStr) const;
};

