#include "eventconfirmdialog.h"
#include "../../map/map.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

EventConfirmDialog::EventConfirmDialog(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void EventConfirmDialog::setupUI() {
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 160);");
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建面板
    m_panel = new QWidget(this);
    m_panel->setObjectName("confirmPanel");
    m_panel->setStyleSheet(
        "#confirmPanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(255, 255, 255, 0.4);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(m_panel);
    panelLayout->setContentsMargins(40, 40, 40, 40);
    panelLayout->setSpacing(24);
    
    // 标题
    m_titleLabel = new QLabel("发现事件！", m_panel);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);
    titleFont.setBold(true);
    titleFont.setFamily("Microsoft YaHei");
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet("color: #FFD700;");
    
    // 描述
    m_descriptionLabel = new QLabel(m_panel);
    m_descriptionLabel->setWordWrap(true);
    QFont descFont = m_descriptionLabel->font();
    descFont.setPointSize(descFont.pointSize() + 2);
    descFont.setFamily("Microsoft YaHei");
    m_descriptionLabel->setFont(descFont);
    m_descriptionLabel->setAlignment(Qt::AlignCenter);
    m_descriptionLabel->setStyleSheet("color: #E0E0E0; padding: 10px;");
    
    // 按钮布局
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(20);
    
    m_yesButton = new QPushButton("参与", m_panel);
    m_noButton = new QPushButton("离开", m_panel);
    
    QString buttonStyle = 
        "QPushButton {"
        "background-color: #4a6fa5;"
        "color: white;"
        "border: 2px solid rgba(255, 255, 255, 0.4);"
        "border-radius: 8px;"
        "padding: 12px 25px;"
        "font-size: 16px;"
        "font-weight: bold;"
        "font-family: 'Microsoft YaHei';"
        "min-width: 100px;"
        "}"
        "QPushButton:hover {"
        "background-color: #5a7fb5;"
        "border: 2px solid rgba(255, 255, 255, 0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #3a5f95;"
        "}";
    
    m_yesButton->setStyleSheet(buttonStyle);
    m_noButton->setStyleSheet(buttonStyle);
    m_yesButton->setMinimumHeight(50);
    m_noButton->setMinimumHeight(50);
    
    connect(m_yesButton, &QPushButton::clicked, this, &EventConfirmDialog::accepted);
    connect(m_noButton, &QPushButton::clicked, this, &EventConfirmDialog::rejected);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_yesButton);
    buttonLayout->addWidget(m_noButton);
    buttonLayout->addStretch();
    
    panelLayout->addWidget(m_titleLabel);
    panelLayout->addWidget(m_descriptionLabel);
    panelLayout->addStretch();
    panelLayout->addLayout(buttonLayout);
    
    mainLayout->addStretch();
    mainLayout->addWidget(m_panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    m_panel->setMinimumSize(500, 300);
    m_panel->setMaximumSize(700, 400);
}

void EventConfirmDialog::setEventInfo(const MapEvent* ev) {
    if (!ev) return;
    
    // 优先使用 description 属性作为事件名称
    QString eventName;
    auto descIt = ev->props.find("description");
    if (descIt != ev->props.end() && !descIt->second.toString().isEmpty()) {
        eventName = descIt->second.toString();
    } else {
        // 如果没有 description，尝试使用 name 属性
        auto nameIt = ev->props.find("name");
        if (nameIt != ev->props.end() && !nameIt->second.toString().isEmpty()) {
            eventName = nameIt->second.toString();
        } else {
            // 如果都没有，使用 type，但过滤掉通用的类型名
            QString type = ev->type;
            if (type.toLower() == "eventtriangle" || type.isEmpty()) {
                eventName = "未命名事件";
            } else {
                eventName = type;
            }
        }
    }
    
    m_titleLabel->setText("发现事件: " + eventName);
    
    // 描述文本：如果有 description，使用它；否则使用默认文本
    QString description;
    if (descIt != ev->props.end() && !descIt->second.toString().isEmpty()) {
        description = descIt->second.toString();
    } else {
        description = "你遇到了一个事件，要参与吗？";
    }
    
    m_descriptionLabel->setText(description);
}

