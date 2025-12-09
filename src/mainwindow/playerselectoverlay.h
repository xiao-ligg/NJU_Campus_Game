#pragma once

#include <QWidget>
#include <QPixmap>
#include <QFont>

class QPushButton;
class QLabel;
class QPaintEvent;

struct PlayerInfo {
    QString name;
    QString idlePath;
    QString walkPath;
    int idleFrameCount;
    int walkFrameCount;
    QString description;
};

class PlayerSelectOverlay : public QWidget {
    Q_OBJECT
public:
    explicit PlayerSelectOverlay(QWidget* parent = nullptr);

    void setBackgroundImage(const QString& imagePath);
    void setPlayers(const QVector<PlayerInfo>& players);
    int getSelectedPlayerIndex() const { return m_selectedIndex; }
    const QVector<PlayerInfo>& getPlayers() const { return m_players; }

signals:
    void playerSelected(int playerIndex);
    void backClicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onPlayerButtonClicked(int index);
    void onConfirmClicked();
    void onBackClicked();

private:
    void loadBackgroundImage();
    void updatePlayerDisplay();

    QLabel* m_titleLabel = nullptr;
    QLabel* m_descriptionLabel = nullptr;
    QPushButton* m_confirmButton = nullptr;
    QPushButton* m_backButton = nullptr;
    QLayout* m_playerLayout = nullptr;  // 角色选择区域的布局
    QVector<QPushButton*> m_playerButtons;
    QVector<QLabel*> m_playerImageLabels;  // 角色图片标签
    QVector<PlayerInfo> m_players;
    int m_selectedIndex = -1;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;
};

