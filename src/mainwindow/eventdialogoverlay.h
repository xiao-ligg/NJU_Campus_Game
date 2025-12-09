#pragma once

#include <QWidget>
#include <QPixmap>
#include <QFont>

struct MapEvent;

class QLabel;
class QPushButton;
class QPaintEvent;

class EventDialogOverlay : public QWidget {
    Q_OBJECT
public:
    explicit EventDialogOverlay(QWidget* parent = nullptr);

    void setEventInfo(const MapEvent* ev);
    void setBackgroundImage(const QString& imagePath);
    void setTitleFont(const QFont& font);
    void setDetailFont(const QFont& font);
    void setButtonFont(const QFont& font);

signals:
    void accepted();
    void rejected();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    QWidget* m_panel = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_detailLabel = nullptr;
    QPushButton* m_yesButton = nullptr;
    QPushButton* m_noButton = nullptr;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;

    void initializeUi();
    void updatePanelGeometry();
    void loadBackgroundImage();
};

