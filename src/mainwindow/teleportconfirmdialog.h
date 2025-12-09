#pragma once

#include <QWidget>
#include <QPixmap>
#include <QFont>

class QLabel;
class QPushButton;
class QKeyEvent;
class QPaintEvent;

class TeleportConfirmDialog : public QWidget {
    Q_OBJECT
public:
    explicit TeleportConfirmDialog(QWidget* parent = nullptr);

    void setMapIndex(int mapIndex);
    void setBackgroundImage(const QString& imagePath);
    void setTitleFont(const QFont& font);
    void setDetailFont(const QFont& font);
    void setButtonFont(const QFont& font);

signals:
    void accepted();
    void rejected();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_detailLabel = nullptr;
    QPushButton* m_yesButton = nullptr;
    QPushButton* m_noButton = nullptr;
    int m_mapIndex = -1;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;

    void initializeUi();
    void updatePanelGeometry();
    void loadBackgroundImage();
};

