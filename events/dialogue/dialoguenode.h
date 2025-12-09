#pragma once
#include <QString>
#include <QVector>
#include <QMap>

struct PlayerStats;

/**
 * @brief 对话选项
 */
struct DialogueChoice {
    QString text;                           // 选项文本
    int nextNodeId = -1;                    // 下一个节点ID（-1表示结束）
    
    // 条件系统
    QMap<QString, int> requirements;        // 需求条件 {"mastery": 50, "strength": 30}
    
    // 效果系统
    QMap<QString, int> attributeEffects;    // 属性变化 {"mastery": 10, "mood": -5}
    
    // 触发事件系统
    QString triggerEventType;               // 触发的事件类型（如 "MiniGame"）
    QMap<QString, QVariant> triggerEventProps;  // 触发事件的属性（如 {"winRate": 0.5, "minBet": 10}）
    
    /**
     * @brief 检查选项是否可用（是否满足条件）
     */
    bool isAvailable(const PlayerStats& stats) const;
};

/**
 * @brief 对话节点
 */
struct DialogueNode {
    int nodeId = 0;                         // 节点ID
    QString speakerName;                    // 说话者名称（空表示旁白/内心独白）
    QString text;                           // 对话文本
    QString portraitPath;                   // 角色立绘路径
    QString backgroundPath;                 // 背景图片路径
    
    QVector<DialogueChoice> choices;        // 选项列表
    
    // 自动跳转（无选项时）
    int autoNextNodeId = -1;                // 自动跳转到的节点ID
    float autoDelay = 0.0f;                 // 自动跳转延迟（秒）
    
    /**
     * @brief 是否有可用的选项
     */
    bool hasChoices() const { return !choices.isEmpty(); }
    
    /**
     * @brief 是否是结束节点
     */
    bool isEndNode() const { 
        return choices.isEmpty() && autoNextNodeId == -1; 
    }
};

