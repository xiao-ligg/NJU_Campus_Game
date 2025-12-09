#pragma once
#include "../eventbase.h"

class QLabel;
class QPushButton;

/**
 * @brief 简单通知事件
 * 
 * 用于显示简单的文本通知，玩家点击"确定"即可关闭
 */
class NotificationEvent : public EventBase {
    Q_OBJECT
public:
    explicit NotificationEvent(QObject* parent = nullptr);
    ~NotificationEvent() override;
    
    EventType getType() const override { return EventType::Notification; }
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    QWidget* getWidget() override;
    
private slots:
    void onOkClicked();
    
private:
    void setupWidget();
    
    QWidget* m_widget = nullptr;
    QString m_message;
};

