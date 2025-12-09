#pragma once

#include <QWidget>
#include <QPixmap>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class QPushButton;
class QLabel;
class QTextEdit;
class QPaintEvent;

/**
 * @brief 游戏结束界面
 * 当玩家完成所有任务时显示
 */
class EndingOverlay : public QWidget {
    Q_OBJECT
public:
    explicit EndingOverlay(QWidget* parent = nullptr);

    void setBackgroundImage(const QString& imagePath);
    void setPlayerStats(int mastery, int strength, int spirit, int mood, int grade);
    void setRealWorldTime();  // 设置现实世界时间
    void generateEndingMessage(int mastery, int strength, int spirit, int mood, int grade);  // 调用LLM生成结语

signals:
    void returnToMenuClicked();  // 点击"返回主菜单"按钮
    void exitClicked();          // 点击"退出游戏"按钮

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onLLMReplyFinished(QNetworkReply* reply);

private:
    void loadBackgroundImage();
    void setupUI();
    void parseLLMResponse(const QByteArray& data);

    QLabel* m_titleLabel = nullptr;
    QTextEdit* m_endingText = nullptr;
    QLabel* m_statsLabel = nullptr;
    QLabel* m_timeLabel = nullptr;
    QPushButton* m_menuButton = nullptr;
    QPushButton* m_exitButton = nullptr;
    QPixmap m_backgroundPixmap;
    QString m_backgroundImagePath;
    QNetworkAccessManager* m_networkManager = nullptr;
};

