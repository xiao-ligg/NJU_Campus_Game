#pragma once
#include <QWidget>
#include <QStackedWidget>
#include "../../events/eventtypes.h"

class EventBase;
class EventConfirmDialog;
struct MapEvent;

/**
 * @brief 事件分发器 - 管理事件的UI流程
 * 
 * 工作流程：
 * 1. 显示确认对话框（是否参与事件）
 * 2. 玩家确认后，创建事件实例并显示事件UI
 * 3. 事件完成后，发送完成信号
 */
class EventDispatcher : public QWidget {
    Q_OBJECT
public:
    explicit EventDispatcher(QWidget* parent = nullptr);
    
    /**
     * @brief 显示事件确认对话框（第一阶段）
     */
    void showEventConfirmation(const MapEvent* ev);
    
    /**
     * @brief 开始执行事件（第二阶段）
     */
    void startEvent(EventBase* event);
    
    /**
     * @brief 清理当前事件
     */
    void clear();
    
    /**
     * @brief 移除指定的事件 widget（用于子事件）
     * @param widget 要移除的 widget
     */
    void removeEventWidget(QWidget* widget);
    
    /**
     * @brief 添加子事件 widget 到堆栈（用于嵌套事件）
     * @param widget 子事件的 widget
     */
    void addSubEventWidget(QWidget* widget);
    
signals:
    void eventConfirmed(const MapEvent* ev);
    void eventRejected();
    void eventCompleted(EventResult result);
    
private slots:
    void onConfirmAccepted();
    void onConfirmRejected();
    void onEventFinished(EventResult result);
    
private:
    QStackedWidget* m_stack = nullptr;
    EventConfirmDialog* m_confirmDialog = nullptr;
    EventBase* m_currentEvent = nullptr;
    const MapEvent* m_pendingMapEvent = nullptr;
};

