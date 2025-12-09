#pragma once
#include <QWidget>

class QLabel;
class QPushButton;
struct MapEvent;

/**
 * @brief 事件确认对话框
 * 
 * 在玩家进入事件触发半径时显示，询问"是否参与事件？"
 */
class EventConfirmDialog : public QWidget {
    Q_OBJECT
public:
    explicit EventConfirmDialog(QWidget* parent = nullptr);
    
    /**
     * @brief 设置事件信息
     */
    void setEventInfo(const MapEvent* ev);
    
signals:
    void accepted();
    void rejected();
    
private:
    void setupUI();
    
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_descriptionLabel = nullptr;
    QPushButton* m_yesButton = nullptr;
    QPushButton* m_noButton = nullptr;
};

