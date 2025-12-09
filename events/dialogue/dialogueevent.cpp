#include "dialogueevent.h"
#include "../../ui/events/dialogue/dialoguewidget.h"
#include "../../entity/player.h"
#include "../../map/map.h"
#include <QDebug>

DialogueEvent::DialogueEvent(QObject* parent)
    : EventBase(parent)
    , m_currentNode(nullptr)
    , m_widget(nullptr)
    , m_player(nullptr)
    , m_pendingNextNodeId(-1)
    , m_hasPendingSubEvent(false)
{
}

DialogueEvent::~DialogueEvent() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void DialogueEvent::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) {
        qWarning() << "DialogueEvent::initialize: mapEvent is null";
        return;
    }
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    }
    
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
    
    // 方式1：从外部JSON文件加载
    auto fileIt = findPropCaseInsensitive("dialogueFile");
    if (fileIt != mapEvent->props.end()) {
        QString filePath = fileIt->second.toString();
        if (!m_tree.loadFromJson(filePath)) {
            qWarning() << "Failed to load dialogue from file:" << filePath;
            // fallback: 创建简单对话
            m_tree.loadFromMapEvent(mapEvent);
        }
    }
    // 如果缺少 dialogueFile，尝试根据 Plot 属性推断默认对话文件
    else {
        auto plotIt = findPropCaseInsensitive("plot");
        if (plotIt != mapEvent->props.end() && mapEvent->type.toLower() == "eventtriangle") {
            // EventTriangle 对象在教室地图中，默认使用教室对话文件
            QString defaultDialogueFile = "data/events/dialogues/classroom.json";
            // qDebug() << "DialogueEvent: No dialogueFile specified, trying default:" << defaultDialogueFile;
            if (m_tree.loadFromJson(defaultDialogueFile)) {
                // qDebug() << "DialogueEvent: Successfully loaded default dialogue file";
            } else {
                qWarning() << "DialogueEvent: Failed to load default dialogue file, falling back to simple dialogue";
                // fallback: 创建简单对话
                m_tree.loadFromMapEvent(mapEvent);
            }
        } else {
            // 方式2：从MapEvent属性加载
            m_tree.loadFromMapEvent(mapEvent);
        }
    }
    
    // qDebug() << "DialogueEvent initialized:" << m_eventName;
}

void DialogueEvent::start() {
    // qDebug() << "=== DialogueEvent::start START ===";
    // qDebug() << "Event name:" << m_eventName;
    // qDebug() << "Player pointer:" << (void*)m_player;
    
    // 获取根节点
    m_currentNode = m_tree.getRootNode();
    if (!m_currentNode) {
        qWarning() << "DialogueEvent::start: No root node";
        // qDebug() << "Emitting eventFinished(Failure)...";
        emit eventFinished(EventResult::Failure);
        // qDebug() << "=== DialogueEvent::start END (no root node) ===";
        return;
    }
    
    // qDebug() << "Root node ID:" << m_currentNode->nodeId;
    // qDebug() << "Root node speaker:" << m_currentNode->speakerName;
    
    // 创建UI widget
    if (!m_widget) {
        // qDebug() << "Creating new DialogueWidget...";
        m_widget = new DialogueWidget();
        // qDebug() << "DialogueWidget created:" << (void*)m_widget;
        // qDebug() << "Connecting choiceSelected signal...";
        connect(m_widget, &DialogueWidget::choiceSelected,
                this, &DialogueEvent::onChoiceSelected);
        // qDebug() << "Signal connected";
    } else {
        // qDebug() << "Using existing widget:" << (void*)m_widget;
    }
    
    // qDebug() << "Calling showCurrentNode...";
    showCurrentNode();
    // qDebug() << "showCurrentNode completed";
    
    // qDebug() << "=== DialogueEvent::start END ===";
}

QWidget* DialogueEvent::getWidget() {
    return m_widget;
}

void DialogueEvent::selectChoice(int choiceIndex) {
    // qDebug() << "=== DialogueEvent::selectChoice START ===";
    // qDebug() << "Choice index:" << choiceIndex;
    
    if (!m_currentNode) {
        qWarning() << "DialogueEvent::selectChoice: No current node";
        return;
    }
    
    // qDebug() << "Current node ID:" << m_currentNode->nodeId;
    // qDebug() << "Current node choices count:" << m_currentNode->choices.size();
    
    if (choiceIndex < 0 || choiceIndex >= m_currentNode->choices.size()) {
        qWarning() << "DialogueEvent::selectChoice: Invalid choice index" << choiceIndex;
        return;
    }
    
    const DialogueChoice& choice = m_currentNode->choices[choiceIndex];
    // qDebug() << "Selected choice text:" << choice.text;
    // qDebug() << "Selected choice nextNodeId:" << choice.nextNodeId;
    // qDebug() << "Selected choice triggerEventType:" << choice.triggerEventType;
    // qDebug() << "Selected choice attributeEffects count:" << choice.attributeEffects.size();
    
    // 应用选项效果
    // qDebug() << "Applying choice effects...";
    applyChoiceEffects(choice);
    // qDebug() << "Choice effects applied";
    
    // 检查是否需要触发子事件
    if (!choice.triggerEventType.isEmpty()) {
        // qDebug() << "DialogueEvent: Triggering sub-event" << choice.triggerEventType
        //          << "with props:" << choice.triggerEventProps
        //          << "nextNodeId:" << choice.nextNodeId;
        // 保存下一个节点ID，等待子事件完成后继续
        m_pendingNextNodeId = choice.nextNodeId;
        m_hasPendingSubEvent = true;
        // qDebug() << "Emitting triggerSubEvent signal...";
        emit triggerSubEvent(choice.triggerEventType, choice.triggerEventProps);
        // qDebug() << "triggerSubEvent signal emitted";
        // 注意：不立即跳转，等待子事件完成后再继续
        // 子事件完成后，MainWindow 会调用 continueAfterSubEvent
        // qDebug() << "=== DialogueEvent::selectChoice END (sub-event triggered) ===";
        return;
    }
    
    // 跳转到下一个节点
    if (choice.nextNodeId == -1) {
        // 对话结束
        // qDebug() << "DialogueEvent: Choice leads to end (nextNodeId = -1)";
        // qDebug() << "Emitting eventFinished(Success) signal...";
        emit eventFinished(EventResult::Success);
        // qDebug() << "eventFinished signal emitted";
        // qDebug() << "=== DialogueEvent::selectChoice END (event finished) ===";
    } else {
        // qDebug() << "Advancing to next node:" << choice.nextNodeId;
        advanceToNode(choice.nextNodeId);
        // qDebug() << "=== DialogueEvent::selectChoice END (advanced to next node) ===";
    }
}

void DialogueEvent::advanceToNode(int nodeId) {
    // qDebug() << "=== DialogueEvent::advanceToNode START ===";
    // qDebug() << "Target node ID:" << nodeId;
    
    const DialogueNode* nextNode = m_tree.getNode(nodeId);
    if (!nextNode) {
        qWarning() << "DialogueEvent::advanceToNode: Node not found" << nodeId;
        // qDebug() << "Emitting eventFinished(Failure) signal...";
        emit eventFinished(EventResult::Failure);
        // qDebug() << "=== DialogueEvent::advanceToNode END (node not found) ===";
        return;
    }
    
    // qDebug() << "Node found, speaker:" << nextNode->speakerName;
    // qDebug() << "Node text length:" << nextNode->text.length();
    // qDebug() << "Node choices count:" << nextNode->choices.size();
    
    m_currentNode = nextNode;
    // qDebug() << "Showing current node...";
    showCurrentNode();
    // qDebug() << "=== DialogueEvent::advanceToNode END ===";
}

void DialogueEvent::continueAfterSubEvent(int nextNodeId) {
    // qDebug() << "DialogueEvent: Continuing after sub-event, nextNodeId:" << nextNodeId;
    m_pendingNextNodeId = -1;
    m_hasPendingSubEvent = false;
    
    if (nextNodeId == -1) {
        // 对话结束
        // qDebug() << "DialogueEvent finished";
        emit eventFinished(EventResult::Success);
    } else {
        advanceToNode(nextNodeId);
    }
}

void DialogueEvent::onSubEventFinished() {
    if (m_hasPendingSubEvent) {
        int nextNodeId = m_pendingNextNodeId;
        continueAfterSubEvent(nextNodeId);
    }
}

void DialogueEvent::onChoiceSelected(int choiceIndex) {
    // qDebug() << "=== DialogueEvent::onChoiceSelected START ===";
    // qDebug() << "Choice index received:" << choiceIndex;
    // qDebug() << "Current node:" << (m_currentNode ? m_currentNode->nodeId : -1);
    // qDebug() << "Widget:" << (void*)m_widget;
    // qDebug() << "Player:" << (void*)m_player;
    
    // qDebug() << "Calling selectChoice...";
    selectChoice(choiceIndex);
    // qDebug() << "selectChoice completed";
    
    // qDebug() << "=== DialogueEvent::onChoiceSelected END ===";
}

void DialogueEvent::applyChoiceEffects(const DialogueChoice& choice) {
    if (!m_player) {
        qWarning() << "DialogueEvent::applyChoiceEffects: No player set, skipping effects";
        // 即使没有玩家对象，也继续执行，只是不应用效果
        // 这样可以避免在游戏介绍等场景中崩溃
        return;
    }
    
    PlayerStats& stats = m_player->getStats();
    bool hasValidEffect = false;
    
    // 应用所有属性变化
    for (auto it = choice.attributeEffects.begin(); 
         it != choice.attributeEffects.end(); ++it) {
        const QString& attr = it.key();
        int delta = it.value();
        bool effectApplied = false;
        
        if (attr == "mastery") {
            stats.mastery += delta;
            stats.mastery = qBound(0, stats.mastery, 100);
            effectApplied = true;
            hasValidEffect = true;
        } else if (attr == "strength") {
            stats.strength += delta;
            stats.strength = qBound(0, stats.strength, 100);
            effectApplied = true;
            hasValidEffect = true;
        } else if (attr == "spirit") {
            stats.spirit += delta;
            stats.spirit = qBound(0, stats.spirit, 100);
            effectApplied = true;
            hasValidEffect = true;
        } else if (attr == "mood") {
            stats.mood += delta;
            stats.mood = qBound(0, stats.mood, 100);
            effectApplied = true;
            hasValidEffect = true;
        } else if (attr == "grade") {
            // grade可以直接修改（某些剧情选项会直接影响grade）
            stats.grade += delta;
            stats.grade = qBound(0, stats.grade, 100);
            effectApplied = true;
            hasValidEffect = true;
        } else {
            // 未知属性，记录警告但不崩溃
            qWarning() << "DialogueEvent: Unknown attribute" << attr << ", ignoring";
            continue;
        }
        
        if (effectApplied) {
            emit attributeChanged(attr, delta);
            // qDebug() << "DialogueEvent: Applied effect:" << attr << delta;
        }
    }
    
    // 注意：grade不再实时计算，只在完成期中、期末、体测时计算
}

void DialogueEvent::showCurrentNode() {
    // qDebug() << "=== DialogueEvent::showCurrentNode START ===";
    
    if (!m_currentNode) {
        qWarning() << "DialogueEvent::showCurrentNode: No current node";
        // qDebug() << "=== DialogueEvent::showCurrentNode END (no node) ===";
        return;
    }
    
    if (!m_widget) {
        qWarning() << "DialogueEvent::showCurrentNode: No widget";
        // qDebug() << "=== DialogueEvent::showCurrentNode END (no widget) ===";
        return;
    }
    
    // qDebug() << "Current node ID:" << m_currentNode->nodeId;
    // qDebug() << "Speaker:" << m_currentNode->speakerName;
    // qDebug() << "Text length:" << m_currentNode->text.length();
    // qDebug() << "Choices count:" << m_currentNode->choices.size();
    // qDebug() << "Widget pointer:" << (void*)m_widget;
    // qDebug() << "Player pointer:" << (void*)m_player;
    
    // 获取玩家状态（用于检查选项条件）
    PlayerStats stats;
    if (m_player) {
        stats = m_player->getStats();
        // qDebug() << "Player stats - mastery:" << stats.mastery << "strength:" << stats.strength 
        //          << "spirit:" << stats.spirit << "mood:" << stats.mood;
    } else {
        // qDebug() << "No player set, using default stats";
    }
    
    // qDebug() << "Calling widget->setDialogueNode...";
    m_widget->setDialogueNode(m_currentNode, stats);
    // qDebug() << "widget->setDialogueNode completed successfully";
    
    // qDebug() << "=== DialogueEvent::showCurrentNode END ===";
}

