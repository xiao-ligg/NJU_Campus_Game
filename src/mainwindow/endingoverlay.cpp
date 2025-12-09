#include "endingoverlay.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QFile>
#include <QDateTime>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QTimer>
#include <QDebug>
#include <QMessageBox>
#include "../../CONSTANTS.h"

EndingOverlay::EndingOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background-color: rgba(0, 0, 0, 240);");

    // 初始化网络管理器
    m_networkManager = new QNetworkAccessManager(this);
    connect(m_networkManager, &QNetworkAccessManager::finished,
            this, &EndingOverlay::onLLMReplyFinished);

    setupUI();
}

void EndingOverlay::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 30, 30, 30);  // 减少边距，让内容区域更大
    mainLayout->setSpacing(20);

    // 标题
    m_titleLabel = new QLabel("游戏结束", this);
    QFont titleFont("Microsoft YaHei", 24, QFont::Bold);  // 从36改为24，字体更小
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.4);"
        "border-radius: 12px;"
        "padding: 15px;"
        "margin-bottom: 10px;"
    );
    mainLayout->addWidget(m_titleLabel);

    // 结束语
    m_endingText = new QTextEdit(this);
    m_endingText->setReadOnly(true);
    m_endingText->setFrameStyle(QFrame::NoFrame);
    m_endingText->setMinimumHeight(200);  // 从150增加到200，窗口更大
    m_endingText->setStyleSheet(
        "QTextEdit {"
        "background-color: rgba(40, 40, 50, 0.7);"
        "color: #E0E0E0;"
        "border: 2px solid rgba(255, 215, 0, 0.5);"
        "border-radius: 10px;"
        "padding: 25px;"
        "font-size: 16px;"
        "font-family: 'Microsoft YaHei';"
        "line-height: 1.8;"
        "}"
    );
    m_endingText->setPlainText(
        "恭喜你！你已经完成了所有的任务，体验了完整的校园生活！\n\n"
        "在这段旅程中，你通过学习和运动不断提升自己，"
        "在宿舍、教室、图书馆、操场等各个地方留下了美好的回忆。\n\n"
        "感谢你的游玩！希望这段校园生活模拟体验给你带来了快乐！"
    );
    mainLayout->addWidget(m_endingText);

    // 统计信息
    auto* statsLayout = new QHBoxLayout();
    statsLayout->setSpacing(30);

    m_statsLabel = new QLabel(this);
    m_statsLabel->setStyleSheet(
        "QLabel {"
        "background-color: rgba(50, 50, 70, 0.8);"
        "color: #E0E0E0;"
        "border: 1px solid rgba(255, 255, 255, 0.3);"
        "border-radius: 8px;"
        "padding: 15px;"
        "font-size: 14px;"
        "font-family: 'Microsoft YaHei';"
        "}"
    );
    statsLayout->addWidget(m_statsLabel);

    m_timeLabel = new QLabel(this);
    m_timeLabel->setStyleSheet(
        "QLabel {"
        "background-color: rgba(50, 50, 70, 0.8);"
        "color: #E0E0E0;"
        "border: 1px solid rgba(255, 255, 255, 0.3);"
        "border-radius: 8px;"
        "padding: 15px;"
        "font-size: 14px;"
        "font-family: 'Microsoft YaHei';"
        "}"
    );
    statsLayout->addWidget(m_timeLabel);

    mainLayout->addLayout(statsLayout);

    mainLayout->addStretch();

    // 按钮布局
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(30);
    buttonLayout->setContentsMargins(100, 20, 100, 10);

    m_menuButton = new QPushButton("返回主菜单", this);
    m_exitButton = new QPushButton("退出游戏", this);

    QFont buttonFont("Microsoft YaHei", 16, QFont::Bold);
    m_menuButton->setFont(buttonFont);
    m_exitButton->setFont(buttonFont);

    m_menuButton->setFixedSize(200, 50);
    m_exitButton->setFixedSize(200, 50);

    m_menuButton->setStyleSheet(
        "QPushButton {"
        "background-color: #4a6fa5;"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 10px;"
        "}"
        "QPushButton:hover {"
        "background-color: #5a7fb5;"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #3a5f95;"
        "}"
    );

    m_exitButton->setStyleSheet(
        "QPushButton {"
        "background-color: #6a4a5a;"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 10px;"
        "}"
        "QPushButton:hover {"
        "background-color: #7a5a6a;"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #5a3a4a;"
        "}"
    );

    buttonLayout->addWidget(m_menuButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_exitButton);
    buttonLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addLayout(buttonLayout);

    connect(m_menuButton, &QPushButton::clicked, this, &EndingOverlay::returnToMenuClicked);
    connect(m_exitButton, &QPushButton::clicked, this, &EndingOverlay::exitClicked);
}

void EndingOverlay::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void EndingOverlay::setPlayerStats(int mastery, int strength, int spirit, int mood, int grade)
{
    QString statsText = QString(
        "【最终属性】\n"
        "学习能力：%1\n"
        "身体素质：%2\n"
        "精神状态：%3\n"
        "心情：%4\n"
        "综合评分：%5"
    ).arg(mastery).arg(strength).arg(spirit).arg(mood).arg(grade, 0, 10);  // 使用十进制格式，确保完整显示
    
    m_statsLabel->setText(statsText);
}

void EndingOverlay::setRealWorldTime()
{
    // 获取当前系统时间
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString dateStr = currentDateTime.toString("yyyy年MM月dd日");
    QString timeStr = currentDateTime.toString("hh:mm:ss");
    
    QString timeText = QString(
        "【完成时间】\n"
        "日期：%1\n"
        "时间：%2"
    ).arg(dateStr).arg(timeStr);
    
    m_timeLabel->setText(timeText);
}

void EndingOverlay::generateEndingMessage(int mastery, int strength, int spirit, int mood, int grade)
{
    // 检查API密钥
    QString apiKey = LLM_API_KEY;
    if (apiKey.isEmpty()) {
        // 尝试从环境变量获取
        apiKey = qgetenv("LLM_API_KEY");
    }
    
    if (apiKey.isEmpty()) {
        qWarning() << "EndingOverlay: LLM API key not set, using default message";
        // 使用默认结语
        return;
    }
    
    // 构建提示词
    QString prompt = QString(
        "你是一个游戏结语生成器。请根据以下玩家属性，生成一段个性化的游戏结束寄语。\n\n"
        "玩家属性：\n"
        "- 学习能力：%1/100\n"
        "- 身体素质：%2/100\n"
        "- 精神状态：%3/100\n"
        "- 心情：%4/100\n"
        "- 综合评分：%5/100\n\n"
        "要求：\n"
        "1. 根据玩家的各项属性，生成一段温馨、鼓励的结语（100-200字）\n"
        "2. 可以针对属性特点进行个性化评价（比如学习能力强、身体素质好等）\n"
        "3. 语言要自然、流畅，符合校园生活的氛围\n"
        "4. 不要包含任何格式标记，只返回纯文本\n"
        "5. 要明确你玩家的身份是南京大学智能科学与技术学院的学生\n"
        "6. 用中文回复\n\n"
        "请生成结语："
    ).arg(mastery).arg(strength).arg(spirit).arg(mood).arg(grade, 0, 10);  // 使用十进制格式，确保完整显示
    
    // 构建JSON请求体（Kimi API格式与OpenAI兼容）
    QJsonObject requestBody;
    requestBody["model"] = LLM_MODEL;
    
    QJsonArray messages;
    // 添加system消息（可选，Kimi支持）
    QJsonObject systemMessage;
    systemMessage["role"] = "system";
    systemMessage["content"] = "你是一个游戏结语生成器，擅长根据玩家属性生成温馨、鼓励的个性化结语。";
    messages.append(systemMessage);
    
    // 添加user消息
    QJsonObject userMessage;
    userMessage["role"] = "user";
    userMessage["content"] = prompt;
    messages.append(userMessage);
    
    requestBody["messages"] = messages;
    requestBody["max_tokens"] = 500;
    requestBody["temperature"] = 0.8;
    
    QJsonDocument doc(requestBody);
    QByteArray data = doc.toJson();
    
    // 创建网络请求
    QUrl url(LLM_API_URL);
    QNetworkRequest request;
    request.setUrl(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", QString("Bearer %1").arg(apiKey).toUtf8());
    
    // 显示加载提示
    m_endingText->setPlainText("正在生成个性化结语...\n请稍候...");
    
    // 发送请求
    QNetworkReply* reply = m_networkManager->post(request, data);
    
    // 设置超时
    QTimer::singleShot(LLM_TIMEOUT_MS, reply, [reply]() {
        if (reply && reply->isRunning()) {
            reply->abort();
        }
    });
}

void EndingOverlay::onLLMReplyFinished(QNetworkReply* reply)
{
    if (!reply) return;
    
    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "EndingOverlay: LLM API error:" << reply->errorString();
        // 使用默认结语
        m_endingText->setPlainText(
            "恭喜你！你已经完成了所有的任务，体验了完整的校园生活！\n\n"
            "在这段旅程中，你通过学习和运动不断提升自己，"
            "在宿舍、教室、图书馆、操场等各个地方留下了美好的回忆。\n\n"
            "感谢你的游玩！希望这段校园生活模拟体验给你带来了快乐！"
        );
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    reply->deleteLater();
    
    parseLLMResponse(data);
}

void EndingOverlay::parseLLMResponse(const QByteArray& data)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    
    if (error.error != QJsonParseError::NoError) {
        qWarning() << "EndingOverlay: Failed to parse LLM response:" << error.errorString();
        // 使用默认结语
        m_endingText->setPlainText(
            "恭喜你！你已经完成了所有的任务，体验了完整的校园生活！\n\n"
            "在这段旅程中，你通过学习和运动不断提升自己，"
            "在宿舍、教室、图书馆、操场等各个地方留下了美好的回忆。\n\n"
            "感谢你的游玩！希望这段校园生活模拟体验给你带来了快乐！"
        );
        return;
    }
    
    QJsonObject root = doc.object();
    
    // 解析Kimi API响应格式（与OpenAI兼容）
    if (root.contains("choices")) {
        QJsonArray choices = root["choices"].toArray();
        if (!choices.isEmpty()) {
            QJsonObject choice = choices[0].toObject();
            if (choice.contains("message")) {
                QJsonObject message = choice["message"].toObject();
                if (message.contains("content")) {
                    QString content = message["content"].toString().trimmed();
                    if (!content.isEmpty()) {
                        m_endingText->setPlainText(content);
                        return;
                    }
                }
            }
        }
    }
    
    // 如果Kimi返回了错误信息，尝试解析并记录
    if (root.contains("error")) {
        QJsonObject error = root["error"].toObject();
        QString errorMsg = error.value("message").toString();
        qWarning() << "EndingOverlay: Kimi API error:" << errorMsg;
    }
    
    // 如果解析失败，使用默认结语
    qWarning() << "EndingOverlay: Failed to extract content from Kimi API response";
    m_endingText->setPlainText(
        "恭喜你！你已经完成了所有的任务，体验了完整的校园生活！\n\n"
        "在这段旅程中，你通过学习和运动不断提升自己，"
        "在宿舍、教室、图书馆、操场等各个地方留下了美好的回忆。\n\n"
        "感谢你的游玩！希望这段校园生活模拟体验给你带来了快乐！"
    );
}

void EndingOverlay::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 先绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
        // 然后绘制半透明背景层，确保文字可读性
        painter.fillRect(rect(), QColor(0, 0, 0, 220));
    }
}

void EndingOverlay::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
}

void EndingOverlay::loadBackgroundImage()
{
    if (m_backgroundImagePath.isEmpty()) {
        m_backgroundPixmap = QPixmap();
        return;
    }
    
    if (QFile::exists(m_backgroundImagePath)) {
        m_backgroundPixmap = QPixmap(m_backgroundImagePath);
        if (m_backgroundPixmap.isNull()) {
            qWarning() << "Failed to load background image:" << m_backgroundImagePath;
        }
    } else {
        qWarning() << "Background image not found:" << m_backgroundImagePath;
        m_backgroundPixmap = QPixmap();
    }
    update();
}

