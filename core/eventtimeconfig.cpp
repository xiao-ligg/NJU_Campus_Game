#include "eventtimeconfig.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <algorithm>

EventTimeConfig::EventTimeConfig(QObject* parent)
    : QObject(parent)
{
}

bool EventTimeConfig::loadFromJson(const QString& filePath) {
    return reloadFromJson(filePath);
}

bool EventTimeConfig::reloadFromJson(const QString& filePath) {
    m_eventTimes.clear();
    m_orderedEvents.clear();
    
    // 尝试多个可能的路径
    QStringList possiblePaths;
    possiblePaths << filePath;  // 原始路径
    possiblePaths << QDir::currentPath() + "/" + filePath;  // 当前工作目录
    possiblePaths << QCoreApplication::applicationDirPath() + "/" + filePath;  // 可执行文件目录
    
    QFile file;
    QString actualPath;
    bool found = false;
    
    for (const QString& path : possiblePaths) {
        file.setFileName(path);
        if (file.open(QIODevice::ReadOnly)) {
            actualPath = path;
            found = true;
            // qDebug() << "EventTimeConfig: Found config file at:" << actualPath;
            break;
        }
    }
    
    if (!found) {
        qWarning() << "EventTimeConfig: Failed to open config file. Tried paths:";
        for (const QString& path : possiblePaths) {
            qWarning() << "  -" << path;
        }
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    if (data.isEmpty()) {
        qWarning() << "EventTimeConfig: Config file is empty:" << actualPath;
        return false;
    }
    
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "EventTimeConfig: JSON parse error:" << parseError.errorString();
        return false;
    }
    
    if (!doc.isObject()) {
        qWarning() << "EventTimeConfig: Root must be an object";
        return false;
    }
    
    QJsonObject root = doc.object();
    
    // 读取events数组
    if (!root.contains("events") || !root["events"].isArray()) {
        qWarning() << "EventTimeConfig: Missing or invalid 'events' array";
        return false;
    }
    
    QJsonArray eventsArray = root["events"].toArray();
    
    for (const QJsonValue& eventValue : eventsArray) {
        if (!eventValue.isObject()) {
            qWarning() << "EventTimeConfig: Event entry must be an object, skipping";
            continue;
        }
        
        QJsonObject eventObj = eventValue.toObject();
        
        // 读取事件标识（plot或dialogueFile至少需要一个）
        QString plot = eventObj.value("plot").toString();
        QString dialogueFile = eventObj.value("dialogueFile").toString();
        
        if (plot.isEmpty() && dialogueFile.isEmpty()) {
            qWarning() << "EventTimeConfig: Event entry must have 'plot' or 'dialogueFile', skipping";
            continue;
        }
        
        // 规范化dialogueFile路径
        if (!dialogueFile.isEmpty()) {
            dialogueFile = normalizeDialogueFile(dialogueFile);
        }
        
        // 读取触发时间
        if (!eventObj.contains("triggerDay") || !eventObj.contains("triggerPeriod")) {
            qWarning() << "EventTimeConfig: Event entry must have 'triggerDay' and 'triggerPeriod', skipping";
            continue;
        }

        int day = eventObj.value("triggerDay").toInt();
        QString periodStr = eventObj.value("triggerPeriod").toString();

        // 读取月份（可选，默认为9月）
        int month = 9;
        if (eventObj.contains("triggerMonth")) {
            month = eventObj.value("triggerMonth").toInt();
            if (month < 1 || month > 12) {
                qWarning() << "EventTimeConfig: Invalid triggerMonth:" << month << ", using 9";
                month = 9;
            }
        }

        if (day < 1 || day > 31) {
            qWarning() << "EventTimeConfig: Invalid triggerDay:" << day << ", skipping";
            continue;
        }

        GameTimeSystem::TimePeriod period = parseTimePeriod(periodStr);

        // 读取显示信息（可选，用于任务菜单）
        QString displayName = eventObj.value("displayName").toString();
        QString description = eventObj.value("description").toString();
        QString requirements = eventObj.value("requirements").toString();

        // 如果没有displayName，使用dialogueFile的文件名
        if (displayName.isEmpty() && !dialogueFile.isEmpty()) {
            displayName = getTaskIdFromDialogueFile(dialogueFile);
        }

        // 创建事件标识
        EventIdentifier identifier;
        identifier.plot = plot;
        identifier.dialogueFile = dialogueFile;

        // 存储配置
        EventTimeInfo timeInfo;
        timeInfo.month = month;
        timeInfo.day = day;
        timeInfo.period = period;

        m_eventTimes[identifier] = timeInfo;

        // 添加到有序列表
        OrderedEvent orderedEvent;
        orderedEvent.identifier = identifier;
        orderedEvent.timeInfo = timeInfo;
        orderedEvent.displayName = displayName;
        orderedEvent.description = description;
        orderedEvent.requirements = requirements;
        m_orderedEvents.append(orderedEvent);
        
        // 输出任务名称、JSON文件路径和触发时间
        QString taskId = plot.isEmpty() ? getTaskIdFromDialogueFile(dialogueFile) : plot;
        qDebug() << "EventTimeConfig: Loaded event - Task:" << taskId 
                 << "JSON:" << dialogueFile 
                 << "Time:" << month << "月" << day << "日" << periodStr;
    }
    
    // 注意：不进行排序，保持JSON文件中定义的顺序，这样开发者可以通过调整JSON顺序来控制任务顺序
    
    // qDebug() << "EventTimeConfig: Successfully loaded" << m_eventTimes.size() << "event time configurations";
    return true;
}

bool EventTimeConfig::canTriggerEvent(const QString& plotValue, const QString& dialogueFile, 
                                     GameTimeSystem* timeSystem) const {
    if (!timeSystem) {
        // 如果没有时间系统，默认允许触发（向后兼容）
        return true;
    }
    
    // 规范化dialogueFile路径
    QString normalizedDialogueFile = normalizeDialogueFile(dialogueFile);
    
    // 尝试匹配事件
    EventIdentifier identifier;
    identifier.plot = plotValue;
    identifier.dialogueFile = normalizedDialogueFile;
    
    // 首先尝试精确匹配（plot和dialogueFile都匹配）
    auto it = m_eventTimes.find(identifier);
    if (it != m_eventTimes.end()) {
        const EventTimeInfo& timeInfo = it.value();
        bool canTrigger = timeSystem->isTimeReached(timeInfo.month, timeInfo.day, timeInfo.period);
        // qDebug() << "EventTimeConfig: Found exact match for plot:" << plotValue 
        //          << "dialogueFile:" << dialogueFile 
        //          << "Required:" << timeInfo.month << "月" << timeInfo.day << "日" << static_cast<int>(timeInfo.period)
        //          << "Current:" << timeSystem->getCurrentMonth() << "月" << timeSystem->getCurrentDay() << "日" << static_cast<int>(timeSystem->getCurrentPeriod())
        //          << "Can trigger:" << canTrigger;
        return canTrigger;
    }
    
    // 如果精确匹配失败，尝试只匹配plot
    if (!plotValue.isEmpty()) {
        identifier.dialogueFile = "";
        it = m_eventTimes.find(identifier);
        if (it != m_eventTimes.end()) {
            const EventTimeInfo& timeInfo = it.value();
            bool canTrigger = timeSystem->isTimeReached(timeInfo.month, timeInfo.day, timeInfo.period);
            // qDebug() << "EventTimeConfig: Found plot match for plot:" << plotValue 
            //          << "Required:" << timeInfo.month << "月" << timeInfo.day << "日" << static_cast<int>(timeInfo.period)
            //          << "Current:" << timeSystem->getCurrentMonth() << "月" << timeSystem->getCurrentDay() << "日" << static_cast<int>(timeSystem->getCurrentPeriod())
            //          << "Can trigger:" << canTrigger;
            return canTrigger;
        }
    }
    
    // 如果plot匹配失败，尝试只匹配dialogueFile
    if (!normalizedDialogueFile.isEmpty()) {
        identifier.plot = "";
        identifier.dialogueFile = normalizedDialogueFile;
        it = m_eventTimes.find(identifier);
        if (it != m_eventTimes.end()) {
            const EventTimeInfo& timeInfo = it.value();
            bool canTrigger = timeSystem->isTimeReached(timeInfo.month, timeInfo.day, timeInfo.period);
            // qDebug() << "EventTimeConfig: Found dialogueFile match for dialogueFile:" << dialogueFile 
            //          << "Required:" << timeInfo.month << "月" << timeInfo.day << "日" << static_cast<int>(timeInfo.period)
            //          << "Current:" << timeSystem->getCurrentMonth() << "月" << timeSystem->getCurrentDay() << "日" << static_cast<int>(timeSystem->getCurrentPeriod())
            //          << "Can trigger:" << canTrigger;
            return canTrigger;
        }
    }
    
    // 如果没有找到配置，默认允许触发（向后兼容）
    // qDebug() << "EventTimeConfig: No config found for plot:" << plotValue 
    //          << "dialogueFile:" << dialogueFile << ", allowing trigger (backward compatibility)";
    return true;
}

bool EventTimeConfig::getEventTriggerTime(const QString& plotValue, const QString& dialogueFile,
                                         int& month, int& day, GameTimeSystem::TimePeriod& period) const {
    QString normalizedDialogueFile = normalizeDialogueFile(dialogueFile);
    
    EventIdentifier identifier;
    identifier.plot = plotValue;
    identifier.dialogueFile = normalizedDialogueFile;
    
    // 尝试精确匹配
    auto it = m_eventTimes.find(identifier);
    if (it != m_eventTimes.end()) {
        const EventTimeInfo& timeInfo = it.value();
        month = timeInfo.month;
        day = timeInfo.day;
        period = timeInfo.period;
        return true;
    }
    
    // 尝试只匹配plot
    if (!plotValue.isEmpty()) {
        identifier.dialogueFile = "";
        it = m_eventTimes.find(identifier);
        if (it != m_eventTimes.end()) {
            const EventTimeInfo& timeInfo = it.value();
            month = timeInfo.month;
            day = timeInfo.day;
            period = timeInfo.period;
            return true;
        }
    }
    
    // 尝试只匹配dialogueFile
    if (!normalizedDialogueFile.isEmpty()) {
        identifier.plot = "";
        identifier.dialogueFile = normalizedDialogueFile;
        it = m_eventTimes.find(identifier);
        if (it != m_eventTimes.end()) {
            const EventTimeInfo& timeInfo = it.value();
            month = timeInfo.month;
            day = timeInfo.day;
            period = timeInfo.period;
            return true;
        }
    }
    
    return false;
}

bool EventTimeConfig::hasEventConfig(const QString& plotValue, const QString& dialogueFile) const {
    QString normalizedDialogueFile = normalizeDialogueFile(dialogueFile);
    
    EventIdentifier identifier;
    identifier.plot = plotValue;
    identifier.dialogueFile = normalizedDialogueFile;
    
    // 尝试精确匹配
    if (m_eventTimes.contains(identifier)) {
        return true;
    }
    
    // 尝试只匹配plot
    if (!plotValue.isEmpty()) {
        identifier.dialogueFile = "";
        if (m_eventTimes.contains(identifier)) {
            return true;
        }
    }
    
    // 尝试只匹配dialogueFile
    if (!normalizedDialogueFile.isEmpty()) {
        identifier.plot = "";
        identifier.dialogueFile = normalizedDialogueFile;
        if (m_eventTimes.contains(identifier)) {
            return true;
        }
    }
    
    return false;
}

GameTimeSystem::TimePeriod EventTimeConfig::parseTimePeriod(const QString& periodStr) const {
    QString periodLower = periodStr.toLower();
    
    if (periodLower == "morning") {
        return GameTimeSystem::TimePeriod::Morning;
    } else if (periodLower == "afternoon") {
        return GameTimeSystem::TimePeriod::Afternoon;
    } else if (periodLower == "evening") {
        return GameTimeSystem::TimePeriod::Evening;
    } else if (periodLower == "night") {
        return GameTimeSystem::TimePeriod::Night;
    }
    
    qWarning() << "EventTimeConfig: Unknown time period:" << periodStr << ", defaulting to Morning";
    return GameTimeSystem::TimePeriod::Morning;
}

QString EventTimeConfig::normalizeDialogueFile(const QString& filePath) const {
    if (filePath.isEmpty()) {
        return filePath;
    }
    
    QString normalized = filePath;
    
    // 统一使用正斜杠
    normalized = normalized.replace("\\", "/");
    
    // 移除相对路径前缀（如 "./"）
    if (normalized.startsWith("./")) {
        normalized = normalized.mid(2);
    }
    
    // 转换为小写以便匹配（可选，根据实际需求决定）
    // normalized = normalized.toLower();
    
    return normalized;
}

bool EventTimeConfig::getFirstEventTime(int& month, int& day, GameTimeSystem::TimePeriod& period) const {
    if (m_orderedEvents.isEmpty()) {
        return false;
    }
    
    const OrderedEvent& firstEvent = m_orderedEvents.first();
    month = firstEvent.timeInfo.month;
    day = firstEvent.timeInfo.day;
    period = firstEvent.timeInfo.period;
    return true;
}

bool EventTimeConfig::getNextEventTime(const QString& currentPlotValue, const QString& currentDialogueFile,
                                       int& month, int& day, GameTimeSystem::TimePeriod& period) const {
    QString normalizedDialogueFile = normalizeDialogueFile(currentDialogueFile);
    
    // qDebug() << "EventTimeConfig: getNextEventTime - currentPlot:" << currentPlotValue 
    //          << "currentDialogueFile:" << currentDialogueFile 
    //          << "normalized:" << normalizedDialogueFile;
    
    // 找到当前事件在有序列表中的位置
    int currentIndex = -1;
    for (int i = 0; i < m_orderedEvents.size(); ++i) {
        const OrderedEvent& event = m_orderedEvents[i];
        
        // 尝试匹配
        bool match = false;
        
        // 优先匹配 plot（如果提供了）
        if (!currentPlotValue.isEmpty() && !event.identifier.plot.isEmpty()) {
            if (event.identifier.plot == currentPlotValue) {
                // plot 匹配，检查 dialogueFile（如果提供了）
                if (normalizedDialogueFile.isEmpty() || event.identifier.dialogueFile.isEmpty() || 
                    event.identifier.dialogueFile == normalizedDialogueFile) {
                    match = true;
                    // qDebug() << "EventTimeConfig: Matched by plot at index" << i;
                }
            }
        }
        
        // 如果 plot 匹配失败，尝试只匹配 dialogueFile
        if (!match && !normalizedDialogueFile.isEmpty() && !event.identifier.dialogueFile.isEmpty()) {
            if (event.identifier.dialogueFile == normalizedDialogueFile) {
                match = true;
                // qDebug() << "EventTimeConfig: Matched by dialogueFile at index" << i;
            }
        }
        
        // 如果还是没匹配，尝试部分匹配 dialogueFile（文件名匹配）
        if (!match && !normalizedDialogueFile.isEmpty() && !event.identifier.dialogueFile.isEmpty()) {
            // 提取文件名（不含路径）
            QString currentFileName = normalizedDialogueFile;
            if (currentFileName.contains('/')) {
                currentFileName = currentFileName.mid(currentFileName.lastIndexOf('/') + 1);
            }
            if (currentFileName.endsWith(".json")) {
                currentFileName = currentFileName.left(currentFileName.length() - 5);
            }
            
            QString eventFileName = event.identifier.dialogueFile;
            if (eventFileName.contains('/')) {
                eventFileName = eventFileName.mid(eventFileName.lastIndexOf('/') + 1);
            }
            if (eventFileName.endsWith(".json")) {
                eventFileName = eventFileName.left(eventFileName.length() - 5);
            }
            
            if (currentFileName == eventFileName) {
                match = true;
                // qDebug() << "EventTimeConfig: Matched by filename at index" << i;
            }
        }
        
        if (match) {
            currentIndex = i;
            break;
        }
    }
    
    // 如果找到当前事件，返回下一个事件的时间
    if (currentIndex >= 0 && currentIndex < m_orderedEvents.size() - 1) {
        const OrderedEvent& nextEvent = m_orderedEvents[currentIndex + 1];
        month = nextEvent.timeInfo.month;
        day = nextEvent.timeInfo.day;
        period = nextEvent.timeInfo.period;
        // 输出下一个事件的任务名称、JSON文件路径和触发时间
        QString nextTaskId = nextEvent.identifier.plot.isEmpty() ? 
                             getTaskIdFromDialogueFile(nextEvent.identifier.dialogueFile) : 
                             nextEvent.identifier.plot;
        QString nextDialogueFile = nextEvent.identifier.dialogueFile;
        QString periodStr;
        switch (period) {
            case GameTimeSystem::TimePeriod::Morning: periodStr = "Morning"; break;
            case GameTimeSystem::TimePeriod::Afternoon: periodStr = "Afternoon"; break;
            case GameTimeSystem::TimePeriod::Evening: periodStr = "Evening"; break;
            case GameTimeSystem::TimePeriod::Night: periodStr = "Night"; break;
        }
        qDebug() << "EventTimeConfig: Next event - Task:" << nextTaskId 
                 << "JSON:" << nextDialogueFile 
                 << "Time:" << month << "月" << day << "日" << periodStr;
        return true;
    }
    
    // 如果没有找到当前事件或已经是最后一个，返回false
    // qDebug() << "EventTimeConfig: Could not find next event (currentIndex:" << currentIndex 
    //          << "total events:" << m_orderedEvents.size() << ")";
    return false;
}

QList<QMap<QString, QVariant>> EventTimeConfig::getOrderedEvents() const {
    QList<QMap<QString, QVariant>> result;

    for (const OrderedEvent& event : m_orderedEvents) {
        QMap<QString, QVariant> eventInfo;
        eventInfo["dialogueFile"] = event.identifier.dialogueFile;
        eventInfo["plot"] = event.identifier.plot;
        eventInfo["month"] = event.timeInfo.month;
        eventInfo["day"] = event.timeInfo.day;
        eventInfo["period"] = static_cast<int>(event.timeInfo.period);
        eventInfo["displayName"] = event.displayName;
        eventInfo["description"] = event.description;
        eventInfo["requirements"] = event.requirements;
        result.append(eventInfo);
    }

    return result;
}

QString EventTimeConfig::getTaskIdFromDialogueFile(const QString& dialogueFile) const {
    QString normalized = normalizeDialogueFile(dialogueFile);
    // 移除路径和扩展名，只保留文件名
    QString taskId = normalized.split('/').last();
    taskId = taskId.left(taskId.lastIndexOf('.'));
    return taskId;
}

QList<QMap<QString, QVariant>> EventTimeConfig::getEventsAtTime(int month, int day, GameTimeSystem::TimePeriod period) const {
    QList<QMap<QString, QVariant>> result;
    
    for (const OrderedEvent& event : m_orderedEvents) {
        if (event.timeInfo.month == month && 
            event.timeInfo.day == day && 
            event.timeInfo.period == period) {
            QMap<QString, QVariant> eventInfo;
            eventInfo["dialogueFile"] = event.identifier.dialogueFile;
            eventInfo["plot"] = event.identifier.plot;
            eventInfo["month"] = event.timeInfo.month;
            eventInfo["day"] = event.timeInfo.day;
            eventInfo["period"] = static_cast<int>(event.timeInfo.period);
            eventInfo["displayName"] = event.displayName;
            eventInfo["description"] = event.description;
            eventInfo["requirements"] = event.requirements;
            result.append(eventInfo);
        }
    }
    
    return result;
}

bool EventTimeConfig::areAllEventsCompletedAtTime(int month, int day, GameTimeSystem::TimePeriod period,
                                                  const QMap<QString, int>& taskProgress) const {
    QList<QMap<QString, QVariant>> eventsAtTime = getEventsAtTime(month, day, period);
    
    // 如果该时间点没有事件，返回true（认为已完成）
    if (eventsAtTime.isEmpty()) {
        return true;
    }
    
    // 检查该时间点的所有事件是否都已完成
    for (const QMap<QString, QVariant>& eventInfo : eventsAtTime) {
        QString dialogueFile = eventInfo["dialogueFile"].toString();
        QString plot = eventInfo["plot"].toString();
        
        // 确定任务ID
        QString taskId;
        if (!plot.isEmpty()) {
            taskId = plot;
        } else if (!dialogueFile.isEmpty()) {
            taskId = getTaskIdFromDialogueFile(dialogueFile);
        } else {
            // 如果既没有plot也没有dialogueFile，跳过这个事件
            continue;
        }
        
        // 检查任务进度
        int version = taskProgress.value(taskId, 0);
        if (version < 1) {
            // 至少有一个事件未完成
            return false;
        }
    }
    
    // 所有事件都已完成
    return true;
}

bool EventTimeConfig::getNextEventTimePoint(int startMonth, int startDay, GameTimeSystem::TimePeriod startPeriod,
                                            int& month, int& day, GameTimeSystem::TimePeriod& period) const {
    if (m_orderedEvents.isEmpty()) {
        return false;
    }
    
    // 计算起始时间的数值（用于比较）
    int startTimeValue = startMonth * 10000 + startDay * 100 + static_cast<int>(startPeriod);
    
    // 查找第一个时间大于起始时间的事件
    for (const OrderedEvent& event : m_orderedEvents) {
        int eventMonth = event.timeInfo.month;
        int eventDay = event.timeInfo.day;
        GameTimeSystem::TimePeriod eventPeriod = event.timeInfo.period;
        
        int eventTimeValue = eventMonth * 10000 + eventDay * 100 + static_cast<int>(eventPeriod);
        
        // 处理跨年情况：
        // 如果起始月份 >= 10（10月、11月、12月），而事件月份 <= 3（1月、2月、3月）
        // 且起始月份 > 事件月份，应该认为事件是下一年的
        bool eventIsNextYear = false;
        if (startMonth >= 10 && eventMonth <= 3 && startMonth > eventMonth) {
            eventIsNextYear = true;
        }
        
        // 如果是跨年的情况，给事件时间加上偏移量，使其大于起始时间
        if (eventIsNextYear) {
            eventTimeValue += 120000;  // 加上12个月的偏移量（12 * 10000）
        }
        
        if (eventTimeValue > startTimeValue) {
            month = eventMonth;
            day = eventDay;
            period = eventPeriod;
            return true;
        }
    }
    
    // 没有找到下一个事件
    return false;
}

bool EventTimeConfig::areAllTasksCompleted(const QMap<QString, int>& taskProgress) const {
    if (m_orderedEvents.isEmpty()) {
        return false;  // 如果没有事件，不算完成
    }
    
    // 检查所有事件对应的任务是否都已完成
    for (const OrderedEvent& event : m_orderedEvents) {
        QString dialogueFile = event.identifier.dialogueFile;
        QString plot = event.identifier.plot;
        
        // 确定任务ID
        QString taskId;
        if (!plot.isEmpty()) {
            taskId = plot;
        } else if (!dialogueFile.isEmpty()) {
            taskId = getTaskIdFromDialogueFile(dialogueFile);
        } else {
            // 如果既没有plot也没有dialogueFile，跳过这个事件
            continue;
        }
        
        // 检查任务进度
        int version = taskProgress.value(taskId, 0);
        if (version < 1) {
            // 至少有一个任务未完成
            return false;
        }
    }
    
    // 所有任务都已完成
    return true;
}

