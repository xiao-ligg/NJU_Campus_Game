#pragma once

#include <QObject>
#include <QString>
#include <QMap>
#include <QList>
#include <QStringList>
#include "../core/gametimesystem.h"

/**
 * @brief 剧情节点
 * 表示游戏中的一个剧情事件
 */
struct StorylineNode {
    QString storyId;                    // 剧情唯一ID
    QString taskId;                     // 对应的任务ID（用于任务进度追踪）
    QString eventFile;                  // 事件文件路径（JSON对话文件）
    int mapIndex;                       // 所在地图索引
    int day;                            // 要求的日期（从9月1日开始，1表示9月1日）
    GameTimeSystem::TimePeriod period;  // 要求的时间段
    QString previousStoryId;            // 前置剧情ID（空字符串表示第一个剧情）
    QString description;                // 剧情描述（用于显示）
    
    StorylineNode() : mapIndex(-1), day(1), period(GameTimeSystem::TimePeriod::Morning) {}
};

/**
 * @brief 剧情管理器
 * 管理全局剧情链表，控制剧情的触发顺序和时间
 */
class StorylineManager : public QObject {
    Q_OBJECT
public:
    explicit StorylineManager(QObject* parent = nullptr);
    
    /**
     * @brief 初始化剧情序列
     * 从配置中加载所有剧情节点，构建链表结构
     */
    void initialize();
    
    /**
     * @brief 获取当前应该触发的剧情ID
     * @param currentDay 当前日期
     * @param currentPeriod 当前时间段
     * @param completedStories 已完成的剧情ID集合
     * @return 当前应该触发的剧情ID，如果没有则返回空字符串
     */
    QString getCurrentStoryId(int currentDay, GameTimeSystem::TimePeriod currentPeriod, 
                             const QSet<QString>& completedStories) const;
    
    /**
     * @brief 获取剧情节点信息
     */
    const StorylineNode* getStoryNode(const QString& storyId) const;
    
    /**
     * @brief 检查剧情是否可以触发
     * @param storyId 剧情ID
     * @param currentDay 当前日期
     * @param currentPeriod 当前时间段
     * @param completedStories 已完成的剧情ID集合
     * @return 是否可以触发
     */
    bool canTriggerStory(const QString& storyId, int currentDay, 
                        GameTimeSystem::TimePeriod currentPeriod,
                        const QSet<QString>& completedStories) const;
    
    /**
     * @brief 获取下一个剧情的时间
     * 当完成一个剧情后，返回下一个剧情的时间要求
     * @param completedStoryId 刚完成的剧情ID
     * @return 下一个剧情的day和period，如果没有下一个剧情则返回(-1, Morning)
     */
    QPair<int, GameTimeSystem::TimePeriod> getNextStoryTime(const QString& completedStoryId) const;
    
    /**
     * @brief 获取所有剧情节点（用于调试和显示）
     */
    QList<const StorylineNode*> getAllStories() const;
    
    /**
     * @brief 添加剧情节点（用于扩展）
     * @param node 剧情节点
     */
    void addStoryNode(const StorylineNode& node);
    
    /**
     * @brief 从JSON文件加载剧情配置（可选，用于扩展）
     */
    bool loadFromJson(const QString& jsonPath);

signals:
    void storyUnlocked(const QString& storyId);

private:
    QMap<QString, StorylineNode> m_stories;  // 剧情ID -> 剧情节点
    QString m_firstStoryId;                   // 第一个剧情的ID
    
    /**
     * @brief 构建默认剧情序列
     * 这是初始的剧情配置，可以通过JSON文件扩展
     */
    void buildDefaultStoryline();
};




