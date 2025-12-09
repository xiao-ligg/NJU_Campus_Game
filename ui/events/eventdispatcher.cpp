#include "eventdispatcher.h"
#include "eventconfirmdialog.h"
#include "../../events/eventbase.h"
#include "../../map/map.h"
#include <QVBoxLayout>
#include <QDebug>
#include <QTimer>

EventDispatcher::EventDispatcher(QWidget* parent)
    : QWidget(parent)
    , m_currentEvent(nullptr)
    , m_pendingMapEvent(nullptr)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    // 创建堆栈窗口（用于切换确认对话框和事件UI）
    m_stack = new QStackedWidget(this);
    layout->addWidget(m_stack);
    
    // 创建确认对话框
    m_confirmDialog = new EventConfirmDialog(this);
    connect(m_confirmDialog, &EventConfirmDialog::accepted,
            this, &EventDispatcher::onConfirmAccepted);
    connect(m_confirmDialog, &EventConfirmDialog::rejected,
            this, &EventDispatcher::onConfirmRejected);
    
    m_stack->addWidget(m_confirmDialog);
}

void EventDispatcher::showEventConfirmation(const MapEvent* ev) {
    if (!ev) return;
    
    m_pendingMapEvent = ev;
    m_confirmDialog->setEventInfo(ev);
    
    // 显示确认对话框
    m_stack->setCurrentWidget(m_confirmDialog);
    show();
    raise();
    setFocus();
    
    // qDebug() << "EventDispatcher: Showing confirmation for" << ev->type;
}

void EventDispatcher::startEvent(EventBase* event) {
    if (!event) {
        qWarning() << "EventDispatcher::startEvent: event is null";
        return;
    }
    
    m_currentEvent = event;
    
    // 连接事件完成信号
    connect(event, &EventBase::eventFinished,
            this, &EventDispatcher::onEventFinished);
    
    // 启动事件
    event->start();
    
    // 获取事件的UI组件
    QWidget* eventWidget = event->getWidget();
    if (!eventWidget) {
        qWarning() << "EventDispatcher: Event has no widget";
        onEventFinished(EventResult::Failure);
        return;
    }
    
    // 添加到堆栈并显示
    m_stack->addWidget(eventWidget);
    m_stack->setCurrentWidget(eventWidget);
    
    // qDebug() << "EventDispatcher: Started event" << event->getEventName();
}

void EventDispatcher::clear() {
    // 清除所有事件UI（除了确认对话框）
    while (m_stack->count() > 1) {
        QWidget* widget = m_stack->widget(1);
        m_stack->removeWidget(widget);
        widget->deleteLater();
    }
    
    m_currentEvent = nullptr;
    m_pendingMapEvent = nullptr;
    
    hide();
}

void EventDispatcher::removeEventWidget(QWidget* widget) {
    if (!widget || !m_stack) return;
    
    // 找到并移除指定的 widget
    int index = m_stack->indexOf(widget);
    if (index >= 0 && index < m_stack->count()) {
        m_stack->removeWidget(widget);
        widget->deleteLater();
        
        // 如果移除后堆栈中还有事件 widget，显示最上面的
        if (m_stack->count() > 1) {
            m_stack->setCurrentIndex(m_stack->count() - 1);
        } else {
            // 只有确认对话框了，显示它
            m_stack->setCurrentIndex(0);
        }
        
        // qDebug() << "EventDispatcher: Removed sub-event widget, remaining widgets:" << m_stack->count();
    }
}

void EventDispatcher::addSubEventWidget(QWidget* widget) {
    if (!widget || !m_stack) {
        qWarning() << "EventDispatcher::addSubEventWidget: widget or stack is null";
        return;
    }
    
    // 添加到堆栈并显示
    m_stack->addWidget(widget);
    m_stack->setCurrentWidget(widget);
    
    // 确保 EventDispatcher 可见
    show();
    raise();
    
    qDebug() << "EventDispatcher: Added sub-event widget, total widgets:" << m_stack->count()
             << "current index:" << m_stack->currentIndex();
}

void EventDispatcher::onConfirmAccepted() {
    qDebug() << "EventDispatcher: Event confirmed";
    emit eventConfirmed(m_pendingMapEvent);
}

void EventDispatcher::onConfirmRejected() {
    qDebug() << "EventDispatcher: Event rejected";
    m_pendingMapEvent = nullptr;
    clear();
    emit eventRejected();
}

void EventDispatcher::onEventFinished(EventResult result) {
    qDebug() << "=== EventDispatcher::onEventFinished START ===";
    qDebug() << "Event result:" << static_cast<int>(result);
    qDebug() << "m_currentEvent pointer:" << (void*)m_currentEvent;
    qDebug() << "m_stack widget count:" << (m_stack ? m_stack->count() : -1);
    
    qDebug() << "Emitting eventCompleted signal...";
    emit eventCompleted(result);
    qDebug() << "eventCompleted signal emitted";
    
    // 延迟清理，让UI有时间更新
    qDebug() << "Scheduling clear() in 100ms...";
    QTimer::singleShot(100, this, [this]() {
        qDebug() << "EventDispatcher: Executing delayed clear()...";
        clear();
        qDebug() << "EventDispatcher: clear() completed";
    });
    qDebug() << "=== EventDispatcher::onEventFinished END ===";
}

