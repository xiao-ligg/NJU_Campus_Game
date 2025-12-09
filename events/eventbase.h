#pragma once
#include <QObject>
#include <QString>
#include <QWidget>
#include "eventtypes.h"

struct MapEvent;
struct PlayerStats;

/**
 * @brief 事件基类 - 所有游戏事件的抽象基类
 * 
 * 职责：
 * - 定义事件的通用接口
 * - 管理事件的生命周期
 * - 提供信号用于事件完成通知
 */
class EventBase : public QObject {
    Q_OBJECT
public:
    explicit EventBase(QObject* parent = nullptr);
    virtual ~EventBase() = default;
    
    // === 纯虚函数：子类必须实现 ===
    
    /**
     * @brief 获取事件类型
     */
    virtual EventType getType() const = 0;
    
    /**
     * @brief 从 MapEvent 初始化事件（读取配置数据）
     * @param mapEvent 地图事件数据（包含位置、属性等）
     */
    virtual void initialize(const MapEvent* mapEvent) = 0;
    
    /**
     * @brief 开始执行事件
     */
    virtual void start() = 0;
    
    /**
     * @brief 获取事件对应的UI组件
     * @return 事件的UI Widget，由子类创建和管理
     */
    virtual QWidget* getWidget() = 0;
    
    // === 可选虚函数 ===
    
    /**
     * @brief 事件内部更新逻辑（可选）
     * @param deltaTime 时间间隔（秒）
     */
    virtual void update(float deltaTime) { Q_UNUSED(deltaTime); }
    
    // === Getter ===
    
    QString getEventName() const { return m_eventName; }
    QString getDescription() const { return m_description; }
    const MapEvent* getMapEvent() const { return m_mapEvent; }
    
signals:
    /**
     * @brief 事件完成信号
     * @param result 事件结果（成功/失败/取消）
     */
    void eventFinished(EventResult result);
    
    /**
     * @brief 属性变化信号
     * @param attr 属性名称（如 "mastery", "strength", "spirit", "mood"）
     * @param delta 变化量
     */
    void attributeChanged(const QString& attr, int delta);
    
protected:
    QString m_eventName;
    QString m_description;
    const MapEvent* m_mapEvent = nullptr;
};

