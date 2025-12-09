#pragma once
#include <QObject>
#include <QString>
#include <QMap>
#include <functional>
#include "eventbase.h"
#include "eventtypes.h"

struct MapEvent;

/**
 * @brief 事件工厂 - 根据 MapEvent 创建对应的事件实例
 * 
 * 使用单例模式，负责：
 * - 根据 MapEvent.props["eventType"] 创建对应的 EventBase 子类
 * - 管理当前活动的事件
 * - 提供事件注册机制
 */
class EventFactory : public QObject {
    Q_OBJECT
public:
    static EventFactory* instance();
    
    /**
     * @brief 根据 MapEvent 创建事件实例
     * @param mapEvent 地图事件数据
     * @return 创建的事件实例（调用者负责管理生命周期）
     */
    EventBase* createEvent(const MapEvent* mapEvent);
    
    /**
     * @brief 注册自定义事件创建器
     * @param typeName 事件类型名称（如 "Dialogue"）
     * @param creator 创建函数
     */
    void registerEventCreator(const QString& typeName, 
                             std::function<EventBase*()> creator);
    
    // === 当前活动事件管理 ===
    EventBase* currentEvent() const { return m_currentEvent; }
    void setCurrentEvent(EventBase* event);
    void clearCurrentEvent();
    
signals:
    void eventStarted(EventBase* event);
    void eventFinished(EventResult result);
    
private:
    EventFactory(QObject* parent = nullptr);
    ~EventFactory() override = default;
    
    void registerDefaultEvents();
    
    static EventFactory* s_instance;
    EventBase* m_currentEvent = nullptr;
    QMap<QString, std::function<EventBase*()>> m_eventCreators;
};

