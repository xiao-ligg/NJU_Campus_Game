#include "tutorialoverlay.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QScrollArea>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QFile>
#include "../../CONSTANTS.h"

TutorialOverlay::TutorialOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background-color: rgba(0, 0, 0, 220);");

    setupUI();
}

void TutorialOverlay::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 30, 30, 30);  // 减少左右边距，让内容更宽
    mainLayout->setSpacing(20);

    // 标题
    m_titleLabel = new QLabel("新手教程", this);
    QFont titleFont("Microsoft YaHei", 32, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.3);"
        "border-radius: 12px;"
        "padding: 15px;"
        "margin-bottom: 10px;"
    );
    mainLayout->addWidget(m_titleLabel);

    // 创建滚动区域容器
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet(
        "QScrollArea {"
        "border: 2px solid rgba(255, 255, 255, 0.3);"
        "border-radius: 10px;"
        "background-color: rgba(30, 30, 40, 0.8);"
        "}"
        "QScrollBar:vertical {"
        "background-color: rgba(50, 50, 60, 0.8);"
        "width: 12px;"
        "border-radius: 6px;"
        "}"
        "QScrollBar::handle:vertical {"
        "background-color: rgba(150, 150, 170, 0.8);"
        "min-height: 30px;"
        "border-radius: 6px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "background-color: rgba(180, 180, 200, 0.9);"
        "}"
    );

    // 内容容器
    auto* contentWidget = new QWidget();
    auto* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(20, 20, 20, 20);  // 减少内容容器的左右边距
    contentLayout->setSpacing(25);

    // 游戏简介
    QLabel* introTitle = new QLabel("游戏简介", contentWidget);
    QFont sectionFont("Microsoft YaHei", 18, QFont::Bold);
    introTitle->setFont(sectionFont);
    introTitle->setStyleSheet("color: #87CEEB; margin-top: 10px;");
    contentLayout->addWidget(introTitle);

    m_introText = new QTextEdit(contentWidget);
    m_introText->setReadOnly(true);
    m_introText->setFrameStyle(QFrame::NoFrame);
    m_introText->setMinimumHeight(120);  // 设置最小高度
    m_introText->setStyleSheet(
        "QTextEdit {"
        "background-color: rgba(40, 40, 50, 0.6);"
        "color: #E0E0E0;"
        "border: 1px solid rgba(255, 255, 255, 0.2);"
        "border-radius: 8px;"
        "padding: 15px;"
        "font-size: 14px;"
        "font-family: 'Microsoft YaHei';"
        "line-height: 1.6;"
        "}"
    );
    m_introText->setPlainText(
        "欢迎来到校园生活模拟器！\n\n"
        "在这个游戏中，你将扮演一名南苏智科学生，体验丰富多彩的校园生活。"
        "你需要在不同的场景中完成各种任务，提升自己的各项属性，"
        "包括学习能力、身体素质、精神状态和心情。"
        "成绩这个属性则将根据你在期中、期末考试和体测中的表现，以及完成项目的情况，基于前四项属性得出。\n"
        "最后，我们接入了AI大语言模型来对你的综合表现进行评价。\n\n"
        "游戏采用时间推进系统，每个时间段都有不同的剧情和任务等待你去完成。"
        "合理安排时间，完成当前时间段的任务后，时间会自动推进到下一个有事件的时间点。\n\n"
        "探索校园的各个角落：宿舍、教室、图书馆、操场...每个地方都有独特的剧情和挑战，以及让人会心一笑的彩蛋等待着你！"
    );
    contentLayout->addWidget(m_introText);

    // 玩法说明
    QLabel* gameplayTitle = new QLabel("玩法说明", contentWidget);
    gameplayTitle->setFont(sectionFont);
    gameplayTitle->setStyleSheet("color: #87CEEB; margin-top: 10px;");
    contentLayout->addWidget(gameplayTitle);

    m_gameplayText = new QTextEdit(contentWidget);
    m_gameplayText->setReadOnly(true);
    m_gameplayText->setFrameStyle(QFrame::NoFrame);
    m_gameplayText->setMinimumHeight(200);  // 设置最小高度
    m_gameplayText->setStyleSheet(
        "QTextEdit {"
        "background-color: rgba(40, 40, 50, 0.6);"
        "color: #E0E0E0;"
        "border: 1px solid rgba(255, 255, 255, 0.2);"
        "border-radius: 8px;"
        "padding: 15px;"
        "font-size: 14px;"
        "font-family: 'Microsoft YaHei';"
        "line-height: 1.6;"
        "}"
    );
    m_gameplayText->setPlainText(
        "【基本操作】\n"
        "• 使用方向键（WASD 或 方向键）移动角色\n"
        "• 走到带有红色三角形标记的事件点可以触发剧情\n"
        "• 走到NPC身边可以触发对话\n"
        "• 按 J 键打开任务菜单，查看当前任务进度\n"
        "• 按 M 键打开校园地图，随时传送到想去的地方\n"
        "• 按 P 键打开属性列表，实时查看自己当前各项属性\n\n"
        "【时间系统】\n"
        "• 游戏时间分为四个时间段：上午、下午、傍晚、晚上\n"
        "• 完成当前时间段的任务后，时间会自动推进\n"
        "• 左上角显示当前时间和日期\n\n"
        "【属性系统】\n"
        "• 学习能力（Mastery）：通过上课、图书馆学习提升\n"
        "• 身体素质（Strength）：通过校园跑提升\n"
        "• 精神状态（Spirit）：通过休息、社交活动提升\n"
        "• 心情（Mood）：通过完成任务、小游戏提升\n"
        "• 成绩（Grade）：根据你在期中、期末考试和体测中的表现，以及完成项目的情况，基于前四项属性得出。\n\n"
        "【小游戏】\n"
        "• 校园跑小游戏：在正确时机按A/D键来推进游戏进度，锻炼反应能力\n"
        "• 体测小游戏：快速按压H键来推进游戏进度，考验手速\n"
        "• 概率论策略游戏：在保与搏之间做出选择\n\n"
        "【任务系统】\n"
        "• 每个剧情都有对应的任务，完成任务可以推进剧情\n"
        "• 在任务菜单中可以查看所有任务的完成情况\n"
        "• 完成任务后，时间会自动推进到下一个事件点"
    );
    contentLayout->addWidget(m_gameplayText);

    // 设置内容区域的最小高度
    contentLayout->addStretch();
    scrollArea->setWidget(contentWidget);
    mainLayout->addWidget(scrollArea, 1);  // 占据剩余空间

    // 按钮布局
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(30);
    buttonLayout->setContentsMargins(100, 20, 100, 10);

    m_skipButton = new QPushButton("跳过教程", this);
    m_startButton = new QPushButton("开始游戏", this);

    QFont buttonFont("Microsoft YaHei", 16, QFont::Bold);
    m_skipButton->setFont(buttonFont);
    m_startButton->setFont(buttonFont);

    m_skipButton->setFixedSize(180, 50);
    m_startButton->setFixedSize(180, 50);

    m_skipButton->setStyleSheet(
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

    m_startButton->setStyleSheet(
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

    buttonLayout->addWidget(m_skipButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_startButton);
    buttonLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addLayout(buttonLayout);

    connect(m_startButton, &QPushButton::clicked, this, &TutorialOverlay::startGameClicked);
    connect(m_skipButton, &QPushButton::clicked, this, &TutorialOverlay::skipClicked);
}

void TutorialOverlay::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void TutorialOverlay::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 先绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
        // 然后绘制半透明背景层，确保文字可读性
        painter.fillRect(rect(), QColor(0, 0, 0, 200));
    }
}

void TutorialOverlay::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
}

void TutorialOverlay::loadBackgroundImage()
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

