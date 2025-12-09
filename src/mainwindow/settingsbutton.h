#pragma once

#include <QPushButton>
#include <QMenu>

class SettingsButton : public QPushButton {
    Q_OBJECT
public:
    explicit SettingsButton(QWidget* parent = nullptr);

signals:
    void returnToMenuClicked();
    void exitGameClicked();
    void musicToggled(bool enabled);

private slots:
    void onReturnToMenu();
    void onExitGame();
    void onMusicToggled(bool enabled);

public:
    void setMusicEnabled(bool enabled);

private:
    QMenu* m_menu = nullptr;
    QAction* m_musicAction = nullptr;
};

