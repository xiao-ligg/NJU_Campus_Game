#pragma once

#include <QWidget>
#include <QPixmap>
#include <QFont>

class QPushButton;
class QLabel;
class QPaintEvent;

class MainMenuOverlay : public QWidget {
    Q_OBJECT
public:
    explicit MainMenuOverlay(QWidget* parent = nullptr);

    void setBackgroundImage(const QString& imagePath);
    void setTitleImage(const QString& imagePath);

signals:
    void startGameClicked();
    void exitClicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void loadBackgroundImage();
    void loadTitleImage();

    QLabel* m_titleLabel = nullptr;
    QPixmap m_titlePixmap;
    QString m_titleImagePath;
    QPushButton* m_startButton = nullptr;
    QPushButton* m_exitButton = nullptr;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;
};

