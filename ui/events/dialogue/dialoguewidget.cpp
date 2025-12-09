#include "dialoguewidget.h"
#include "../../../events/dialogue/dialoguenode.h"
#include "../../../entity/player.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QPixmap>
#include <QDebug>

DialogueWidget::DialogueWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void DialogueWidget::setupUI() {
    // 半透明背景
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建对话面板
    m_panel = new QWidget(this);
    m_panel->setObjectName("dialoguePanel");
    m_panel->setStyleSheet(
        "#dialoguePanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(255, 255, 255, 0.4);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(m_panel);
    panelLayout->setContentsMargins(30, 30, 30, 30);
    panelLayout->setSpacing(20);
    
    // 说话者名称
    m_speakerLabel = new QLabel(m_panel);
    QFont speakerFont = m_speakerLabel->font();
    speakerFont.setPointSize(speakerFont.pointSize() + 4);
    speakerFont.setBold(true);
    speakerFont.setFamily("Microsoft YaHei");
    m_speakerLabel->setFont(speakerFont);
    m_speakerLabel->setStyleSheet("color: #FFD700; padding: 5px;");
    m_speakerLabel->setAlignment(Qt::AlignLeft);
    
    // 对话文本
    m_textLabel = new QLabel(m_panel);
    m_textLabel->setWordWrap(true);
    QFont textFont = m_textLabel->font();
    textFont.setPointSize(textFont.pointSize() + 2);
    textFont.setFamily("Microsoft YaHei");
    m_textLabel->setFont(textFont);
    m_textLabel->setStyleSheet("color: #E0E0E0; padding: 10px; line-height: 1.5;");
    m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_textLabel->setMinimumHeight(100);
    
    // 角色立绘（可选）
    m_portraitLabel = new QLabel(m_panel);
    m_portraitLabel->setAlignment(Qt::AlignCenter);
    m_portraitLabel->setMaximumSize(150, 150);
    m_portraitLabel->setScaledContents(true);
    m_portraitLabel->hide();  // 默认隐藏
    
    // 选项布局
    auto* choiceWidget = new QWidget(m_panel);
    m_choiceLayout = new QVBoxLayout(choiceWidget);
    m_choiceLayout->setSpacing(10);
    
    // 添加到面板
    panelLayout->addWidget(m_speakerLabel);
    panelLayout->addWidget(m_textLabel);
    panelLayout->addWidget(m_portraitLabel);
    panelLayout->addStretch();
    panelLayout->addWidget(choiceWidget);
    
    // 将面板居中显示
    mainLayout->addStretch();
    mainLayout->addWidget(m_panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    // 设置面板大小
    m_panel->setMinimumSize(600, 400);
    m_panel->setMaximumSize(800, 600);
}

void DialogueWidget::setDialogueNode(const DialogueNode* node, const PlayerStats& stats) {
    // qDebug() << "=== DialogueWidget::setDialogueNode START ===";
    // qDebug() << "Node pointer:" << (void*)node;
    
    if (!node) {
        qWarning() << "DialogueWidget::setDialogueNode: Node is null";
        // qDebug() << "=== DialogueWidget::setDialogueNode END (null node) ===";
        return;
    }
    
    // qDebug() << "Node ID:" << node->nodeId;
    // qDebug() << "Speaker:" << node->speakerName;
    // qDebug() << "Text length:" << node->text.length();
    // qDebug() << "Choices count:" << node->choices.size();
    
    // 设置说话者名称
    if (node->speakerName.isEmpty()) {
        // qDebug() << "Speaker name is empty, hiding speaker label";
        m_speakerLabel->hide();
    } else {
        // qDebug() << "Setting speaker name:" << node->speakerName;
        m_speakerLabel->setText(node->speakerName);
        m_speakerLabel->show();
    }
    
    // 设置对话文本
    // qDebug() << "Setting dialogue text...";
    m_textLabel->setText(node->text);
    
    // 设置角色立绘
    if (!node->portraitPath.isEmpty()) {
        QPixmap portrait(node->portraitPath);
        if (!portrait.isNull()) {
            m_portraitLabel->setPixmap(portrait);
            m_portraitLabel->show();
        } else {
            m_portraitLabel->hide();
        }
    } else {
        m_portraitLabel->hide();
    }
    
    // 清除旧选项
    // qDebug() << "Clearing old choices...";
    clearChoices();
    // qDebug() << "Old choices cleared";
    
    // 创建新选项按钮
    // qDebug() << "Creating choice buttons...";
    for (int i = 0; i < node->choices.size(); ++i) {
        const DialogueChoice& choice = node->choices[i];
        // qDebug() << "Creating choice button" << i << ":" << choice.text;
        
        auto* button = new QPushButton(choice.text, this);
        button->setProperty("choiceIndex", i);
        
        // 检查是否满足条件
        bool available = choice.isAvailable(stats);
        // qDebug() << "Choice" << i << "available:" << available;
        button->setEnabled(available);
        
        // 样式
        QString styleSheet = 
            "QPushButton {"
            "background-color: #4a6fa5;"
            "color: white;"
            "border: 2px solid rgba(255, 255, 255, 0.4);"
            "border-radius: 8px;"
            "padding: 12px 20px;"
            "text-align: left;"
            "font-size: 14px;"
            "font-family: 'Microsoft YaHei';"
            "}"
            "QPushButton:hover:enabled {"
            "background-color: #5a7fb5;"
            "border: 2px solid rgba(255, 255, 255, 0.6);"
            "}"
            "QPushButton:pressed {"
            "background-color: #3a5f95;"
            "}"
            "QPushButton:disabled {"
            "background-color: #2a2a2a;"
            "color: #666666;"
            "border: 2px solid rgba(100, 100, 100, 0.4);"
            "}";
        
        button->setStyleSheet(styleSheet);
        button->setMinimumHeight(50);
        
        // qDebug() << "Connecting button signal...";
        connect(button, &QPushButton::clicked, this, &DialogueWidget::onChoiceButtonClicked);
        // qDebug() << "Button signal connected";
        
        m_choiceLayout->addWidget(button);
        m_choiceButtons.append(button);
        // qDebug() << "Choice button" << i << "added";
    }
    // qDebug() << "All choice buttons created, total:" << m_choiceButtons.size();
    // qDebug() << "=== DialogueWidget::setDialogueNode END ===";
}

void DialogueWidget::onChoiceButtonClicked() {
    // qDebug() << "=== DialogueWidget::onChoiceButtonClicked START ===";
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    // qDebug() << "Button pointer:" << (void*)button;
    
    if (!button) {
        qWarning() << "DialogueWidget::onChoiceButtonClicked: Button is null";
        // qDebug() << "=== DialogueWidget::onChoiceButtonClicked END (null button) ===";
        return;
    }
    
    int choiceIndex = button->property("choiceIndex").toInt();
    // qDebug() << "Choice index:" << choiceIndex;
    // qDebug() << "Emitting choiceSelected signal...";
    emit choiceSelected(choiceIndex);
    // qDebug() << "choiceSelected signal emitted";
    // qDebug() << "=== DialogueWidget::onChoiceButtonClicked END ===";
}

void DialogueWidget::clearChoices() {
    for (QPushButton* button : m_choiceButtons) {
        m_choiceLayout->removeWidget(button);
        button->deleteLater();
    }
    m_choiceButtons.clear();
}

