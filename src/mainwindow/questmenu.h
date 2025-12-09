#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QFont>

class QLabel;
class Player;
class QPaintEvent;
class EventTimeConfig;

class QuestMenu : public QWidget {
    Q_OBJECT
public:
    explicit QuestMenu(QWidget* parent = nullptr);

    void setPlayer(Player* player);
    void setEventTimeConfig(EventTimeConfig* config);
    void updateQuests();
    void setTitleFont(const QFont& font);
    void setQuestFont(const QFont& font);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

signals:
    void closed();

private:
    void initializeUi();
    void clearQuestList();

    Player* m_player = nullptr;
    EventTimeConfig* m_eventTimeConfig = nullptr;
    QLabel* m_titleLabel = nullptr;
    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_questListWidget = nullptr;
    QVBoxLayout* m_questListLayout = nullptr;
    QLabel* m_hintLabel = nullptr;
};

