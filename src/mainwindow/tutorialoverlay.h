#pragma once

#include <QWidget>
#include <QPixmap>

class QPushButton;
class QLabel;
class QTextEdit;
class QPaintEvent;

/**
 * @brief 新手教程界面
 * 显示游戏简介和玩法说明，在玩家选择完成后显示
 */
class TutorialOverlay : public QWidget {
    Q_OBJECT
public:
    explicit TutorialOverlay(QWidget* parent = nullptr);

    void setBackgroundImage(const QString& imagePath);

signals:
    void startGameClicked();  // 点击"开始游戏"按钮
    void skipClicked();       // 点击"跳过"按钮

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void loadBackgroundImage();
    void setupUI();

    QLabel* m_titleLabel = nullptr;
    QTextEdit* m_introText = nullptr;
    QTextEdit* m_gameplayText = nullptr;
    QPushButton* m_startButton = nullptr;
    QPushButton* m_skipButton = nullptr;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;
};

