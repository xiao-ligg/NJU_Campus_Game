#include "eventfactory.h"
#include "../map/map.h"
#include <QDebug>

// 前向声明（稍后会实现这些类）
#include "dialogue/dialogueevent.h"
#include "minigame/gamblegame.h"
#include "minigame/reactiongame.h"
#include "minigame/luckygame.h"
#include "minigame/rungame.h"
#include "minigame/strengthgame.h"
#include "simple/notificationevent.h"

EventFactory* EventFactory::s_instance = nullptr;

EventFactory* EventFactory::instance() {
    if (!s_instance) {
        s_instance = new EventFactory();
    }
    return s_instance;
}

EventFactory::EventFactory(QObject* parent)
    : QObject(parent)
    , m_currentEvent(nullptr)
{
    registerDefaultEvents();
}

void EventFactory::registerDefaultEvents() {
    // 注册对话事件
    registerEventCreator("Dialogue", []() -> EventBase* {
        return new DialogueEvent();
    });
    
    // 注册通知事件
    registerEventCreator("Notification", []() -> EventBase* {
        return new NotificationEvent();
    });
    
    // 注册小游戏事件
    registerEventCreator("MiniGame", []() -> EventBase* {
        return new GambleGame();  // 默认赌博游戏
    });
    
    // 注册反应力游戏
    registerEventCreator("ReactionGame", []() -> EventBase* {
        return new ReactionGame();
    });
    
    // 注册幸运游戏
    registerEventCreator("LuckyGame", []() -> EventBase* {
        return new LuckyGame();
    });
    
    // 注册跑步游戏
    registerEventCreator("RunGame", []() -> EventBase* {
        return new RunGame();
    });
    
    // 注册力量训练游戏
    registerEventCreator("StrengthGame", []() -> EventBase* {
        return new StrengthGame();
    });
}

EventBase* EventFactory::createEvent(const MapEvent* mapEvent) {
    if (!mapEvent) {
        qWarning() << "EventFactory::createEvent: mapEvent is null";
        return nullptr;
    }
    
    // 调试输出：显示所有属性（安全地处理大字符串）
    // qDebug() << "EventFactory: Processing MapEvent, type:" << mapEvent->type;
    // qDebug() << "EventFactory: MapEvent properties:";
    // for (const auto& prop : mapEvent->props) {
    //     QString propValue = prop.second.toString();
    //     // 限制输出长度，防止超大字符串导致崩溃
    //     if (propValue.size() > 200) {
    //         qDebug() << "  -" << prop.first << "=" << propValue.left(200) << "... (truncated, size:" << propValue.size() << ")";
    //     } else {
    //         qDebug() << "  -" << prop.first << "=" << propValue;
    //     }
    // }
    
    // 辅助函数：大小写不敏感地查找属性
    auto findPropCaseInsensitive = [&mapEvent](const QString& key) -> std::map<QString, QVariant>::const_iterator {
        QString keyLower = key.toLower();
        for (auto it = mapEvent->props.begin(); it != mapEvent->props.end(); ++it) {
            if (it->first.toLower() == keyLower) {
                return it;
            }
        }
        return mapEvent->props.end();
    };
    
    // 从 props 读取事件类型（大小写不敏感）
    QString eventType;
    auto it = findPropCaseInsensitive("eventType");
    if (it != mapEvent->props.end()) {
        QString eventTypeStr = it->second.toString();
        // 限制事件类型字符串长度
        if (eventTypeStr.size() > 100) {
            qWarning() << "EventFactory: eventType too long (" << eventTypeStr.size() << "), truncating";
            eventType = eventTypeStr.left(100);
        } else {
            eventType = eventTypeStr;
        }
        qDebug() << "EventFactory: Found eventType property:" << eventType;
    } else {
        // 如果没有 eventType 属性，尝试从其他属性推断事件类型
        // 1. 检查是否有 dialogueFile 属性（大小写不敏感）-> Dialogue 事件
        auto dialogueFileIt = findPropCaseInsensitive("dialogueFile");
        if (dialogueFileIt != mapEvent->props.end()) {
            eventType = "Dialogue";
            QString dialogueFile = dialogueFileIt->second.toString();
            // 限制文件路径长度
            if (dialogueFile.size() > 500) {
                qWarning() << "EventFactory: dialogueFile too long (" << dialogueFile.size() << "), truncating";
                dialogueFile = dialogueFile.left(500);
            }
            // qDebug() << "EventFactory: Inferred event type 'Dialogue' from dialogueFile property:" << dialogueFile;
        }
        // 2. 检查是否有 message 属性（大小写不敏感）-> Notification 事件
        else {
            auto messageIt = findPropCaseInsensitive("message");
            if (messageIt != mapEvent->props.end()) {
                eventType = "Notification";
                qDebug() << "EventFactory: Inferred event type 'Notification' from message property";
            }
            // 3. 检查是否有 Plot 属性且类型是 EventTriangle -> 默认为对话事件
            else {
                auto plotIt = findPropCaseInsensitive("plot");
                QString typeLower = mapEvent->type.toLower();
                
                if (plotIt != mapEvent->props.end() && typeLower == "eventtriangle") {
                    // EventTriangle 对象通常用于对话事件，尝试使用默认的教室对话文件
                    eventType = "Dialogue";
                    // 如果还没有 dialogueFile，尝试添加默认值
                    if (mapEvent->props.find("dialogueFile") == mapEvent->props.end() && 
                        findPropCaseInsensitive("dialogueFile") == mapEvent->props.end()) {
                        // 注意：我们不能修改 const MapEvent，但可以在创建后设置
                        // qDebug() << "EventFactory: EventTriangle with Plot property, inferring Dialogue event";
                        // qDebug() << "EventFactory: Note: Consider adding 'dialogueFile' property in Tiled editor";
                        // 默认使用教室对话文件（如果存在）
                        // 实际的文件路径应该从地图配置中获取，这里先推断为对话类型
                    }
                }
                // 4. 检查 MapEvent.type 是否匹配已知类型
                else if (typeLower == "dialogue" || typeLower.contains("dialogue")) {
                    eventType = "Dialogue";
                    // qDebug() << "EventFactory: Inferred event type 'Dialogue' from MapEvent.type";
                } else if (typeLower == "notification" || typeLower.contains("notification")) {
                    eventType = "Notification";
                    // qDebug() << "EventFactory: Inferred event type 'Notification' from MapEvent.type";
                } else if (typeLower == "minigame" || typeLower.contains("minigame") || typeLower.contains("game")) {
                    eventType = "MiniGame";
                    // qDebug() << "EventFactory: Inferred event type 'MiniGame' from MapEvent.type";
                } else if (typeLower == "eventtriangle") {
                    // EventTriangle 对象通常是对话事件
                    eventType = "Dialogue";
                    // qDebug() << "EventFactory: Inferred event type 'Dialogue' from EventTriangle (default for triangle markers)";
                } else {
                    qWarning() << "EventFactory: MapEvent missing 'eventType' property and cannot infer type.";
                    qWarning() << "  MapEvent.type:" << mapEvent->type;
                    qWarning() << "  Available properties:" << mapEvent->props.size();
                    for (const auto& prop : mapEvent->props) {
                        qWarning() << "    " << prop.first << "=" << prop.second.toString();
                    }
                    qWarning() << "  Hint: Add 'eventType' property in Tiled editor (e.g., 'Dialogue', 'Notification', 'MiniGame')";
                    return nullptr;
                }
            }
        }
    }
    
    // 查找对应的创建器
    if (!m_eventCreators.contains(eventType)) {
        qWarning() << "EventFactory: Unknown event type:" << eventType;
        return nullptr;
    }
    
    // 创建事件实例
    EventBase* event = m_eventCreators[eventType]();
    if (!event) {
        qWarning() << "EventFactory: Failed to create event of type:" << eventType;
        return nullptr;
    }
    
    // 初始化事件
    event->initialize(mapEvent);
    
    // qDebug() << "EventFactory: Created event" << event->getEventName() 
    //          << "of type" << eventType;
    
    return event;
}

void EventFactory::registerEventCreator(const QString& typeName, 
                                       std::function<EventBase*()> creator) {
    m_eventCreators[typeName] = creator;
    // qDebug() << "EventFactory: Registered event type:" << typeName;
}

void EventFactory::setCurrentEvent(EventBase* event) {
    if (m_currentEvent) {
        qWarning() << "EventFactory: Overwriting current event";
    }
    m_currentEvent = event;
    emit eventStarted(event);
}

void EventFactory::clearCurrentEvent() {
    if (m_currentEvent) {
        m_currentEvent->deleteLater();
        m_currentEvent = nullptr;
    }
}

