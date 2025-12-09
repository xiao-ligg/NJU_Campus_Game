#include "questmenu.h"

#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPaintEvent>
#include <QPainter>
#include <QFile>
#include <QFrame>
#include <QScrollArea>
#include <QKeyEvent>
#include <QDebug>
#include <QPair>

#include "../../entity/player.h"
#include "../../core/eventtimeconfig.h"
#include "../../core/gametimesystem.h"

QuestMenu::QuestMenu(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle(tr("任务菜单"));
    setFixedSize(500, 600);
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "QuestMenu {"
        "background-color: rgba(20, 20, 30, 250);"
        "border: 3px solid rgba(100, 150, 255, 0.8);"
        "border-radius: 15px;"
        "}"
    );
    initializeUi();
}

void QuestMenu::initializeUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    // 标题
    m_titleLabel = new QLabel(tr("任务列表"), this);
    QFont titleFont("Microsoft YaHei", 20, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.3);"
        "border-radius: 10px;"
        "padding: 10px;"
        "margin-bottom: 10px;"
    );
    mainLayout->addWidget(m_titleLabel);

    // 分隔线
    QFrame* line1 = new QFrame(this);
    line1->setFrameShape(QFrame::HLine);
    line1->setFrameShadow(QFrame::Sunken);
    line1->setStyleSheet("color: rgba(100, 150, 255, 0.5);");
    mainLayout->addWidget(line1);

    // 创建滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setStyleSheet(
        "QScrollArea {"
        "border: none;"
        "background-color: transparent;"
        "}"
        "QScrollBar:vertical {"
        "background-color: rgba(50, 50, 70, 200);"
        "width: 12px;"
        "border-radius: 6px;"
        "}"
        "QScrollBar::handle:vertical {"
        "background-color: rgba(100, 150, 255, 0.6);"
        "min-height: 30px;"
        "border-radius: 6px;"
        "}"
    );

    // 任务列表容器
    m_questListWidget = new QWidget();
    m_questListLayout = new QVBoxLayout(m_questListWidget);
    m_questListLayout->setContentsMargins(10, 10, 10, 10);
    m_questListLayout->setSpacing(10);
    m_questListLayout->addStretch();

    m_scrollArea->setWidget(m_questListWidget);
    mainLayout->addWidget(m_scrollArea);

    // 提示标签
    m_hintLabel = new QLabel(tr("按 J 键关闭"), this);
    m_hintLabel->setAlignment(Qt::AlignCenter);
    m_hintLabel->setStyleSheet(
        "color: #AAAAAA;"
        "font-size: 12px;"
        "padding: 5px;"
    );
    mainLayout->addWidget(m_hintLabel);
}

void QuestMenu::setPlayer(Player* player)
{
    m_player = player;
    updateQuests();
}

void QuestMenu::setEventTimeConfig(EventTimeConfig* config)
{
    m_eventTimeConfig = config;
    updateQuests();
}

void QuestMenu::updateQuests()
{
    clearQuestList();

    if (!m_player) {
        QLabel* noPlayerLabel = new QLabel(tr("暂无任务信息"), m_questListWidget);
        noPlayerLabel->setAlignment(Qt::AlignCenter);
        noPlayerLabel->setStyleSheet(
            "color: #888888;"
            "font-size: 14px;"
            "padding: 20px;"
        );
        m_questListLayout->insertWidget(0, noPlayerLabel);
        return;
    }

    const PlayerStats& stats = m_player->getStats();
    const QMap<QString, int>& taskProgress = stats.task_progress;

    // 从EventTimeConfig获取任务顺序（按时间顺序）
    QStringList taskOrder;
    if (m_eventTimeConfig) {
        QList<QMap<QString, QVariant>> orderedEvents = m_eventTimeConfig->getOrderedEvents();
        for (const QMap<QString, QVariant>& eventInfo : orderedEvents) {
            QString dialogueFile = eventInfo["dialogueFile"].toString();
            if (!dialogueFile.isEmpty()) {
                QString taskId = m_eventTimeConfig->getTaskIdFromDialogueFile(dialogueFile);
                if (!taskId.isEmpty() && !taskOrder.contains(taskId)) {
                    taskOrder.append(taskId);
                }
            }
        }
    }
    
    // 如果没有EventTimeConfig或列表为空，使用默认顺序（向后兼容）
    if (taskOrder.isEmpty()) {
        taskOrder = {
            // 教室场景
            "classroom_intro",
            "classroom_practice",
            "classroom_advanced",
            "classroom_exam",
            // 宿舍场景

            "dorm_intro",
            "dorm_social",
            "dorm_study",
            "dorm_rest",
            "dorm_noisy_roommate",
            // 操场场景
            "playground_intro",
            "playground_training",
            "playground_competition",
            "playground_master",
            // 图书馆场景
            "library_intro",
            "library_research",
            "library_advanced",
            "library_master"
        };
    }
    
    // taskNameMap 现在从配置文件动态获取
    
    // 从EventTimeConfig动态获取任务信息
    QMap<QString, QString> taskTimeMap;
    QMap<QString, QString> taskNameMap;
    QMap<QString, QString> taskDescriptionMap;
    if (m_eventTimeConfig) {
        QList<QMap<QString, QVariant>> orderedEvents = m_eventTimeConfig->getOrderedEvents();
        for (const QMap<QString, QVariant>& eventInfo : orderedEvents) {
            QString dialogueFile = eventInfo["dialogueFile"].toString();
            if (!dialogueFile.isEmpty()) {
                QString taskId = m_eventTimeConfig->getTaskIdFromDialogueFile(dialogueFile);
                int month = eventInfo["month"].toInt();
                int day = eventInfo["day"].toInt();
                int periodValue = eventInfo["period"].toInt();

                QString periodStr;
                switch (static_cast<GameTimeSystem::TimePeriod>(periodValue)) {
                    case GameTimeSystem::TimePeriod::Morning:
                        periodStr = "上午 10:00";
                        break;
                    case GameTimeSystem::TimePeriod::Afternoon:
                        periodStr = "下午 14:00";
                        break;
                    case GameTimeSystem::TimePeriod::Evening:
                        periodStr = "傍晚 19:00";
                        break;
                    case GameTimeSystem::TimePeriod::Night:
                        periodStr = "晚上 22:30";
                        break;
                }

                QString timeRequirement = QString("⏰ 时间要求：%1月%2日 %3").arg(month).arg(day).arg(periodStr);
                taskTimeMap[taskId] = timeRequirement;

                // 从配置文件读取任务名称和要求
                QString displayName = eventInfo["displayName"].toString();
                if (!displayName.isEmpty()) {
                    taskNameMap[taskId] = displayName;
                }

                QString requirements = eventInfo["requirements"].toString();
                if (!requirements.isEmpty()) {
                    taskDescriptionMap[taskId] = requirements;
                }
            }
        }
    }
    
    // 如果没有从EventTimeConfig获取到，使用默认值（向后兼容）
    if (taskTimeMap.isEmpty()) {
        taskTimeMap = {
            // 教室场景 - 循序渐进的课程安排
            {"classroom_intro", "⏰ 时间要求：9月1日 上午 10:00"},
            {"classroom_practice", "⏰ 时间要求：9月2日 上午 10:00"},
            {"classroom_advanced", "⏰ 时间要求：9月3日 下午 14:00"},
            {"classroom_exam", "⏰ 时间要求：9月4日 下午 14:00"},
            // 宿舍场景 - 不同时间段
            {"dorm_intro", "⏰ 时间要求：9月1日 傍晚 19:00"},
            {"dorm_social", "⏰ 时间要求：9月2日 傍晚 19:00"},
            {"dorm_study", "⏰ 时间要求：9月3日 晚上 22:30"},
            {"dorm_rest", "⏰ 时间要求：9月4日 晚上 22:30"},
            {"dorm_noisy_roommate", "⏰ 时间要求：9月5日 晚上 22:30"},
            // 操场场景 - 通常在下午和傍晚
            {"playground_intro", "⏰ 时间要求：9月2日 下午 14:00"},
            {"playground_training", "⏰ 时间要求：9月3日 下午 14:00"},
            {"playground_competition", "⏰ 时间要求：9月4日 傍晚 19:00"},
            {"playground_master", "⏰ 时间要求：9月5日 傍晚 19:00"},
            // 图书馆场景 - 通常在上午和下午
            {"library_intro", "⏰ 时间要求：9月1日 下午 14:00"},
            {"library_research", "⏰ 时间要求：9月3日 上午 10:00"},
            {"library_advanced", "⏰ 时间要求：9月4日 上午 10:00"},
            {"library_master", "⏰ 时间要求：9月5日 上午 10:00"}
        };

        // 默认的任务名称（向后兼容）
        if (taskNameMap.isEmpty()) {
            taskNameMap = {
                // 教室场景
                {"classroom_intro", "课堂入门 - 基础学习"},
                {"classroom_practice", "课堂练习 - 巩固知识"},
                {"classroom_advanced", "课堂进阶 - 深入学习"},
                {"classroom_exam", "课堂综合测试 - 检验成果"},
                // 宿舍场景
                {"dorm_intro", "宿舍适应 - 适应新环境"},
                {"dorm_social", "宿舍社交 - 建立友谊"},
                {"dorm_study", "宿舍学习 - 在宿舍学习"},
                {"dorm_rest", "宿舍休息 - 深度休息"},
                {"dorm_noisy_roommate", "舍友深夜打游戏 - 处理噪音问题"},
                // 操场场景
                {"playground_intro", "操场基础运动 - 开始运动"},
                {"playground_training", "操场训练 - 系统训练"},
                {"playground_competition", "操场比赛 - 参加比赛"},
                {"playground_master", "操场大师级 - 成为专家"},
                // 图书馆场景
                {"library_intro", "图书馆基础学习 - 开始学习"},
                {"library_research", "图书馆研究 - 深入研究"},
                {"library_advanced", "图书馆高级学习 - 高级学习"},
                {"library_master", "图书馆大师级 - 成为专家"}
            };
        }

        // 默认的任务要求（向后兼容）
        if (taskDescriptionMap.isEmpty()) {
            taskDescriptionMap = {
                // 教室场景
                {"classroom_intro", "• 前往教室场景\n• 触发课堂学习事件\n• 完成基础练习题\n• 选择完成选项"},
                {"classroom_practice", "• 完成课堂入门任务\n• 前往教室场景\n• 触发课堂练习事件\n• 完成练习题目\n• 选择完成选项"},
                {"classroom_advanced", "• 完成课堂练习任务\n• 前往教室场景\n• 触发课堂进阶事件\n• 完成进阶学习内容\n• 选择完成选项"},
                {"classroom_exam", "• 完成课堂进阶任务\n• 前往教室场景\n• 触发课堂综合测试事件\n• 完成综合测试\n• 选择完成选项"},
                // 宿舍场景
                {"dorm_intro", "• 前往宿舍场景\n• 触发宿舍适应事件\n• 与室友互动或整理物品\n• 选择完成选项"},
                {"dorm_social", "• 完成宿舍适应任务\n• 前往宿舍场景\n• 触发宿舍社交事件\n• 与室友建立友谊\n• 选择完成选项"},
                {"dorm_study", "• 完成宿舍社交任务\n• 前往宿舍场景\n• 触发宿舍学习事件\n• 在宿舍完成学习\n• 选择完成选项"},
                {"dorm_rest", "• 完成宿舍学习任务\n• 前往宿舍场景\n• 触发宿舍休息事件\n• 选择休息方式\n• 选择完成选项"},
                {"dorm_noisy_roommate", "• 完成宿舍休息任务\n• 前往宿舍场景\n• 触发舍友打游戏事件\n• 处理噪音问题（沟通或忍耐）\n• 选择完成选项"},
                // 操场场景
                {"playground_intro", "• 前往操场场景\n• 触发基础运动事件\n• 了解运动知识\n• 选择完成选项"},
                {"playground_training", "• 完成基础运动任务\n• 前往操场场景\n• 触发训练事件\n• 完成跑步或力量训练\n• 选择完成选项"},
                {"playground_competition", "• 完成训练任务\n• 前往操场场景\n• 触发比赛事件\n• 参加运动比赛\n• 选择完成选项"},
                {"playground_master", "• 完成比赛任务\n• 前往操场场景\n• 触发大师级事件\n• 完成高级训练或指导他人\n• 选择完成选项"},
                // 图书馆场景
                {"library_intro", "• 前往图书馆场景\n• 触发基础学习事件\n• 了解图书馆功能\n• 选择完成选项"},
                {"library_research", "• 完成基础学习任务\n• 前往图书馆场景\n• 触发研究事件\n• 完成专题研究\n• 选择完成选项"},
                {"library_advanced", "• 完成研究任务\n• 前往图书馆场景\n• 触发高级学习事件\n• 完成学术研究或讨论\n• 选择完成选项"},
                {"library_master", "• 完成高级学习任务\n• 前往图书馆场景\n• 触发大师级事件\n• 完成前沿研究或指导他人\n• 选择完成选项"}
            };
        }
    }
    
    // taskDescriptionMap 现在从配置文件动态获取

    // 即使任务进度为空，也显示所有预定义的任务

    // 按顺序分离任务：进行中、未完成（锁定）、已完成
    QList<QPair<QString, int>> completedQuests;
    QList<QPair<QString, int>> inProgressQuests;  // 进行中的任务（可以开始的）
    QList<QPair<QString, int>> lockedQuests;     // 未完成的任务（锁定的）
    QSet<QString> processedTasks;

    // 按定义的任务顺序处理
    for (const QString& taskId : taskOrder) {
        processedTasks.insert(taskId);
        int version = taskProgress.value(taskId, 0);
        
        // 如果版本号>=1，说明任务已完成
        if (version >= 1) {
            completedQuests.append(qMakePair(taskId, version));
        } else {
            // 检查是否可以开始这个任务（上一个任务是否完成）
            bool canStart = true;
            int taskIndex = taskOrder.indexOf(taskId);
            if (taskIndex > 0) {
                QString prevTaskId = taskOrder.at(taskIndex - 1);
                int prevVersion = taskProgress.value(prevTaskId, 0);
                if (prevVersion < 1) {
                    canStart = false;  // 上一个任务未完成，当前任务还不能开始
                }
            }
            
            // 根据是否可以开始，分类到不同的列表
            if (canStart) {
                inProgressQuests.append(qMakePair(taskId, version));
            } else {
                lockedQuests.append(qMakePair(taskId, version));
            }
        }
    }
    
    // 处理不在预定义列表中的其他任务
    for (auto it = taskProgress.begin(); it != taskProgress.end(); ++it) {
        QString taskId = it.key();
        if (!processedTasks.contains(taskId)) {
            int version = it.value();
            if (version >= 1) {
                completedQuests.append(qMakePair(taskId, version));
            } else {
                // 对于不在预定义列表中的任务，默认视为可以开始
                inProgressQuests.append(qMakePair(taskId, version));
            }
        }
    }

    // 显示顺序：进行中 → 未完成 → 已完成
    // 先插入进行中的任务（显示在最上面）
    if (!inProgressQuests.isEmpty()) {
        QLabel* sectionLabel = new QLabel(tr("进行中的任务"), m_questListWidget);
        sectionLabel->setStyleSheet(
            "color: #87CEEB;"
            "font-size: 16px;"
            "font-weight: bold;"
            "padding: 10px 5px 5px 5px;"
        );
        m_questListLayout->addWidget(sectionLabel);

        for (const auto& quest : inProgressQuests) {
            QString taskId = quest.first;
            int version = quest.second;

            QFrame* questFrame = new QFrame(m_questListWidget);
            questFrame->setStyleSheet(
                "QFrame {"
                "background-color: rgba(100, 150, 255, 0.15);"
                "border: 2px solid rgba(100, 150, 255, 0.4);"
                "border-radius: 8px;"
                "padding: 10px;"
                "margin: 5px 0px;"
                "}"
            );

            QVBoxLayout* questLayout = new QVBoxLayout(questFrame);
            questLayout->setContentsMargins(10, 10, 10, 10);
            questLayout->setSpacing(5);

            // 获取任务显示名称
            QString displayName = taskNameMap.value(taskId, taskId);
            QLabel* questNameLabel = new QLabel(displayName, questFrame);
            questNameLabel->setStyleSheet(
                "color: #FFFFFF;"
                "font-size: 14px;"
                "font-weight: bold;"
            );
            questLayout->addWidget(questNameLabel);

            QString statusText;
            if (version == 0) {
                statusText = tr("进行中");
            } else {
                statusText = tr("进度: 版本 %1").arg(version);
            }

            QLabel* questStatusLabel = new QLabel(statusText, questFrame);
            questStatusLabel->setStyleSheet(
                "color: #87CEEB;"
                "font-size: 12px;"
            );
            questLayout->addWidget(questStatusLabel);

            // 添加任务时间要求和完成要求描述（仅对进行中的任务显示）
            if (version == 0) {
                // 显示时间要求
                QString timeRequirement = taskTimeMap.value(taskId, "");
                if (!timeRequirement.isEmpty()) {
                    QLabel* questTimeLabel = new QLabel(timeRequirement, questFrame);
                    questTimeLabel->setStyleSheet(
                        "color: #FFD700;"
                        "font-size: 11px;"
                        "font-weight: bold;"
                        "padding: 3px 5px;"
                        "background-color: rgba(255, 215, 0, 0.2);"
                        "border-radius: 4px;"
                    );
                    questLayout->addWidget(questTimeLabel);
                }

                // 显示完成要求描述
                QString description = taskDescriptionMap.value(taskId, "");
                if (!description.isEmpty()) {
                    QLabel* questDescLabel = new QLabel(description, questFrame);
                    questDescLabel->setStyleSheet(
                        "color: #CCCCCC;"
                        "font-size: 11px;"
                        "padding: 5px;"
                        "background-color: rgba(0, 0, 0, 0.2);"
                        "border-radius: 4px;"
                    );
                    questDescLabel->setWordWrap(true);
                    questLayout->addWidget(questDescLabel);
                }
            }

            m_questListLayout->addWidget(questFrame);
        }
    }

    // 然后显示未完成的任务（锁定的任务）
    if (!lockedQuests.isEmpty()) {
        QLabel* sectionLabel = new QLabel(tr("未完成的任务"), m_questListWidget);
        sectionLabel->setStyleSheet(
            "color: #AAAAAA;"
            "font-size: 16px;"
            "font-weight: bold;"
            "padding: 10px 5px 5px 5px;"
        );
        m_questListLayout->addWidget(sectionLabel);

        for (const auto& quest : lockedQuests) {
            QString taskId = quest.first;
            int version = quest.second;

            QFrame* questFrame = new QFrame(m_questListWidget);
            questFrame->setStyleSheet(
                "QFrame {"
                "background-color: rgba(50, 50, 50, 0.15);"
                "border: 2px solid rgba(100, 100, 100, 0.4);"
                "border-radius: 8px;"
                "padding: 10px;"
                "margin: 5px 0px;"
                "}"
            );

            QVBoxLayout* questLayout = new QVBoxLayout(questFrame);
            questLayout->setContentsMargins(10, 10, 10, 10);
            questLayout->setSpacing(5);

            // 获取任务显示名称
            QString displayName = taskNameMap.value(taskId, taskId);
            QLabel* questNameLabel = new QLabel(displayName, questFrame);
            questNameLabel->setStyleSheet(
                "color: #888888;"
                "font-size: 14px;"
                "font-weight: bold;"
            );
            questLayout->addWidget(questNameLabel);

            QLabel* questStatusLabel = new QLabel(tr("🔒 需要完成上一个任务"), questFrame);
            questStatusLabel->setStyleSheet(
                "color: #666666;"
                "font-size: 12px;"
            );
            questLayout->addWidget(questStatusLabel);

            m_questListLayout->addWidget(questFrame);
        }
    }

    // 最后显示已完成的任务
    if (!completedQuests.isEmpty()) {
        QLabel* completedSectionLabel = new QLabel(tr("已完成的任务"), m_questListWidget);
        completedSectionLabel->setStyleSheet(
            "color: #90EE90;"
            "font-size: 16px;"
            "font-weight: bold;"
            "padding: 10px 5px 5px 5px;"
        );
        m_questListLayout->addWidget(completedSectionLabel);

        for (const auto& quest : completedQuests) {
            QString taskId = quest.first;
            int version = quest.second;

            QFrame* questFrame = new QFrame(m_questListWidget);
            questFrame->setStyleSheet(
                "QFrame {"
                "background-color: rgba(144, 238, 144, 0.15);"
                "border: 2px solid rgba(144, 238, 144, 0.4);"
                "border-radius: 8px;"
                "padding: 10px;"
                "margin: 5px 0px;"
                "}"
            );

            QVBoxLayout* questLayout = new QVBoxLayout(questFrame);
            questLayout->setContentsMargins(10, 10, 10, 10);
            questLayout->setSpacing(5);

            // 获取任务显示名称
            QString displayName = taskNameMap.value(taskId, taskId);
            QLabel* questNameLabel = new QLabel(displayName, questFrame);
            questNameLabel->setStyleSheet(
                "color: #FFFFFF;"
                "font-size: 14px;"
                "font-weight: bold;"
            );
            questLayout->addWidget(questNameLabel);

            QLabel* questStatusLabel = new QLabel(tr("已完成 (版本 %1)").arg(version), questFrame);
            questStatusLabel->setStyleSheet(
                "color: #90EE90;"
                "font-size: 12px;"
            );
            questLayout->addWidget(questStatusLabel);

            m_questListLayout->addWidget(questFrame);
        }
    }
}

void QuestMenu::clearQuestList()
{
    // 清除所有任务项（保留布局和stretch）
    QLayoutItem* item;
    while ((item = m_questListLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }
    m_questListLayout->addStretch();
}

void QuestMenu::setTitleFont(const QFont& font)
{
    if (m_titleLabel) {
        m_titleLabel->setFont(font);
    }
}

void QuestMenu::setQuestFont(const QFont& font)
{
    // 可以用于设置任务项的字体
    Q_UNUSED(font);
}

void QuestMenu::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
}

void QuestMenu::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_J) {
        emit closed();
        event->accept();
    } else {
        QWidget::keyPressEvent(event);
    }
}

