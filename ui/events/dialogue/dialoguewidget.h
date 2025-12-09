#pragma once
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>

struct DialogueNode;
struct DialogueChoice;
struct PlayerStats;

/**
 * @brief 对话UI组件
 * 
 * 显示：
 * - 说话者名称
 * - 对话文本
 * - 角色立绘（可选）
 * - 对话选项按钮
 */
class DialogueWidget : public QWidget {
    Q_OBJECT
public:
    explicit DialogueWidget(QWidget* parent = nullptr);
    
    /**
     * @brief 设置并显示对话节点
     * @param node 对话节点
     * @param stats 玩家状态（用于检查选项条件）
     */
    void setDialogueNode(const DialogueNode* node, const PlayerStats& stats);
    
signals:
    void choiceSelected(int choiceIndex);
    
private slots:
    void onChoiceButtonClicked();
    
private:
    void setupUI();
    void clearChoices();
    
    QWidget* m_panel = nullptr;
    QLabel* m_speakerLabel = nullptr;
    QLabel* m_textLabel = nullptr;
    QLabel* m_portraitLabel = nullptr;
    QVBoxLayout* m_choiceLayout = nullptr;
    QVector<QPushButton*> m_choiceButtons;
};

