#pragma once
#include <QString>
#include <QMap>
#include "dialoguenode.h"

struct MapEvent;

/**
 * @brief 对话树 - 管理整个对话的节点结构
 * 
 * 支持两种加载方式：
 * 1. 从JSON文件加载完整对话树
 * 2. 从MapEvent属性创建简单对话
 */
class DialogueTree {
public:
    DialogueTree() = default;
    
    /**
     * @brief 从JSON文件加载对话树
     * @param filePath JSON文件路径
     * @return 是否加载成功
     */
    bool loadFromJson(const QString& filePath);
    
    /**
     * @brief 从MapEvent创建简单对话
     * @param mapEvent 地图事件
     * @return 是否创建成功
     */
    bool loadFromMapEvent(const MapEvent* mapEvent);
    
    /**
     * @brief 创建单节点简单对话
     * @param text 对话文本
     * @param speakerName 说话者名称
     */
    void createSimpleDialogue(const QString& text, const QString& speakerName = "");
    
    /**
     * @brief 获取指定ID的节点
     */
    const DialogueNode* getNode(int nodeId) const;
    
    /**
     * @brief 获取根节点
     */
    const DialogueNode* getRootNode() const;
    
    /**
     * @brief 添加节点
     */
    void addNode(const DialogueNode& node);
    
    /**
     * @brief 清空对话树
     */
    void clear();
    
    bool isEmpty() const { return m_nodes.isEmpty(); }
    int getRootNodeId() const { return m_rootNodeId; }
    void setRootNodeId(int id) { m_rootNodeId = id; }
    
private:
    QMap<int, DialogueNode> m_nodes;
    int m_rootNodeId = 0;
};

