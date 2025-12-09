#pragma once

#include <QWidget>
#include <QPixmap>
#include <QFont>

class QLabel;
class Player;
class QPaintEvent;

class PlayerStatsWindow : public QWidget {
    Q_OBJECT
public:
    explicit PlayerStatsWindow(QWidget* parent = nullptr);

    void setPlayer(Player* player);
    void updateStats();
    void setBackgroundImage(const QString& imagePath);
    void setTitleFont(const QFont& font);
    void setLabelFont(const QFont& font);
    void setValueFont(const QFont& font);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void initializeUi();
    void loadBackgroundImage();

    Player* m_player = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_masteryLabel = nullptr;
    QLabel* m_masteryValue = nullptr;
    QLabel* m_strengthLabel = nullptr;
    QLabel* m_strengthValue = nullptr;
    QLabel* m_spiritLabel = nullptr;
    QLabel* m_spiritValue = nullptr;
    QLabel* m_moodLabel = nullptr;
    QLabel* m_moodValue = nullptr;
    QLabel* m_gradeLabel = nullptr;
    QLabel* m_gradeValue = nullptr;
    
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;
};

