#include "notificationevent.h"
#include "../../map/map.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

NotificationEvent::NotificationEvent(QObject* parent)
    : EventBase(parent)
    , m_widget(nullptr)
{
}

NotificationEvent::~NotificationEvent() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void NotificationEvent::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) {
        qWarning() << "NotificationEvent::initialize: mapEvent is null";
        return;
    }
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type;
    
    // 读取通知消息
    auto msgIt = mapEvent->props.find("message");
    if (msgIt != mapEvent->props.end()) {
        m_message = msgIt->second.toString();
        // qDebug() << "NotificationEvent: Loaded message:" << m_message;
    } else {
        m_message = "这是一条通知消息。";
        qWarning() << "NotificationEvent: No message property found, using default";
    }
    
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    }
    
    // qDebug() << "NotificationEvent initialized, message:" << m_message;
}

void NotificationEvent::start() {
    // qDebug() << "NotificationEvent::start() called";
    setupWidget();
    // qDebug() << "NotificationEvent: Widget created, message:" << m_message;
}

QWidget* NotificationEvent::getWidget() {
    return m_widget;
}

void NotificationEvent::setupWidget() {
    if (m_widget) {
        m_widget->deleteLater();
    }
    
    m_widget = new QWidget();
    m_widget->setAttribute(Qt::WA_StyledBackground, true);
    m_widget->setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    
    auto* mainLayout = new QVBoxLayout(m_widget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建面板
    auto* panel = new QWidget(m_widget);
    panel->setObjectName("notificationPanel");
    panel->setStyleSheet(
        "#notificationPanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(255, 255, 255, 0.4);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(40, 40, 40, 40);
    panelLayout->setSpacing(20);
    
    // 消息标签
    auto* messageLabel = new QLabel(m_message, panel);
    messageLabel->setWordWrap(true);
    QFont font = messageLabel->font();
    font.setPointSize(font.pointSize() + 3);
    font.setFamily("Microsoft YaHei");
    messageLabel->setFont(font);
    messageLabel->setStyleSheet("color: #E0E0E0; padding: 20px;");
    messageLabel->setAlignment(Qt::AlignCenter);
    
    // 确定按钮
    auto* okButton = new QPushButton("确定", panel);
    okButton->setStyleSheet(
        "QPushButton {"
        "background-color: #4a6fa5;"
        "color: white;"
        "border: 2px solid rgba(255, 255, 255, 0.4);"
        "border-radius: 8px;"
        "padding: 12px 30px;"
        "font-size: 16px;"
        "font-weight: bold;"
        "font-family: 'Microsoft YaHei';"
        "}"
        "QPushButton:hover {"
        "background-color: #5a7fb5;"
        "border: 2px solid rgba(255, 255, 255, 0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #3a5f95;"
        "}"
    );
    okButton->setMinimumHeight(50);
    okButton->setMaximumWidth(200);
    
    connect(okButton, &QPushButton::clicked, this, &NotificationEvent::onOkClicked);
    
    panelLayout->addWidget(messageLabel);
    panelLayout->addWidget(okButton, 0, Qt::AlignCenter);
    
    mainLayout->addStretch();
    mainLayout->addWidget(panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    panel->setMinimumSize(400, 250);
    panel->setMaximumSize(600, 400);
}

void NotificationEvent::onOkClicked() {
    emit eventFinished(EventResult::Success);
}

