#pragma once
#include "../eventbase.h"
#include "dialoguetree.h"
#include "dialoguenode.h"

class DialogueWidget;
class Player;

/**
 * @brief 对话事件 - 处理NPC对话、内心独白等
 * 
 * 功能：
 * - 加载对话树（从JSON或MapEvent）
 * - 管理对话流程
 * - 应用选项效果（属性变化）
 * - 检查选项条件
 */
class DialogueEvent : public EventBase {
    Q_OBJECT
public:
    explicit DialogueEvent(QObject* parent = nullptr);
    ~DialogueEvent() override;
    
    // === EventBase 接口实现 ===
    EventType getType() const override { return EventType::Dialogue; }
    void initialize(const MapEvent* mapEvent) override;
    void start() override;
    QWidget* getWidget() override;
    
    /**
     * @brief 设置玩家对象（用于检查条件和应用效果）
     */
    void setPlayer(Player* player) { m_player = player; }
    
    /**
     * @brief 选择一个对话选项
     * @param choiceIndex 选项索引
     */
    void selectChoice(int choiceIndex);
    
    /**
     * @brief 前进到指定节点
     * @param nodeId 节点ID
     */
    void advanceToNode(int nodeId);
    
    /**
     * @brief 子事件完成后继续对话
     * @param nextNodeId 下一个节点ID（-1表示结束）
     */
    void continueAfterSubEvent(int nextNodeId);
    
    /**
     * @brief 获取待处理的节点ID（用于子事件完成后继续）
     */
    int getPendingNextNodeId() const { return m_pendingNextNodeId; }
    
    /**
     * @brief 子事件完成后自动继续对话
     */
    void onSubEventFinished();
    
signals:
    /**
     * @brief 需要触发子事件的信号
     * @param eventType 事件类型（如 "MiniGame"）
     * @param eventProps 事件属性
     */
    void triggerSubEvent(const QString& eventType, const QMap<QString, QVariant>& eventProps);
    
private slots:
    void onChoiceSelected(int choiceIndex);
    
private:
    void applyChoiceEffects(const DialogueChoice& choice);
    void showCurrentNode();
    
    DialogueTree m_tree;
    const DialogueNode* m_currentNode = nullptr;
    DialogueWidget* m_widget = nullptr;
    Player* m_player = nullptr;
    int m_pendingNextNodeId = -1;  // 子事件完成后要跳转的节点ID（-1表示结束）
    bool m_hasPendingSubEvent = false;  // 是否有待处理的子事件
};

