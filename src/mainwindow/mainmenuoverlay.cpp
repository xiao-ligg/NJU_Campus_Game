#include "mainmenuoverlay.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QFile>
#include "../../CONSTANTS.h"

MainMenuOverlay::MainMenuOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background-color: rgba(0, 0, 0, 200);");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(30);
    mainLayout->addStretch();

    // 标题（显示图片）
    m_titleLabel = new QLabel(this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "background-color: transparent;"
        "border: none;"
        "margin: 20px;"
    );
    m_titleLabel->setScaledContents(false);  // 不自动缩放，保持图片比例
    mainLayout->addWidget(m_titleLabel);

    // 按钮布局
    auto* buttonLayout = new QVBoxLayout();
    buttonLayout->setSpacing(20);
    buttonLayout->setContentsMargins(100, 0, 100, 0);

    m_startButton = new QPushButton(tr("开始游戏"), this);
    m_exitButton = new QPushButton(tr("退出游戏"), this);

    QFont buttonFont("Microsoft YaHei", 16, QFont::Bold);
    m_startButton->setFont(buttonFont);
    m_exitButton->setFont(buttonFont);

    m_startButton->setFixedSize(200, 50);
    m_exitButton->setFixedSize(200, 50);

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

    buttonLayout->addWidget(m_startButton);
    buttonLayout->addWidget(m_exitButton);
    buttonLayout->setAlignment(Qt::AlignCenter);

    mainLayout->addLayout(buttonLayout);
    mainLayout->addStretch();

    connect(m_startButton, &QPushButton::clicked, this, &MainMenuOverlay::startGameClicked);
    connect(m_exitButton, &QPushButton::clicked, this, &MainMenuOverlay::exitClicked);
}

void MainMenuOverlay::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void MainMenuOverlay::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 先绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
        // 然后绘制半透明背景层，确保文字可读性
        painter.fillRect(rect(), QColor(0, 0, 0, 150));
    }
}

void MainMenuOverlay::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    // 窗口大小改变时，重新加载标题图片以适配新尺寸
    if (!m_titleImagePath.isEmpty() && m_titleLabel && !m_titlePixmap.isNull()) {
        // 根据窗口宽度调整标题图片大小（最大宽度为窗口宽度的60%）
        int maxWidth = static_cast<int>(width() * 0.6);
        QPixmap scaledPixmap = m_titlePixmap.scaledToWidth(maxWidth, Qt::SmoothTransformation);
        m_titleLabel->setPixmap(scaledPixmap);
    }
}

void MainMenuOverlay::loadBackgroundImage()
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

void MainMenuOverlay::setTitleImage(const QString& imagePath)
{
    m_titleImagePath = imagePath;
    loadTitleImage();
}

void MainMenuOverlay::loadTitleImage()
{
    if (m_titleImagePath.isEmpty()) {
        if (m_titleLabel) {
            m_titleLabel->setPixmap(QPixmap());
            m_titleLabel->setText(GAME_NAME);  // 如果没有图片，显示文本作为后备
        }
        return;
    }
    
    if (QFile::exists(m_titleImagePath)) {
        m_titlePixmap = QPixmap(m_titleImagePath);
        if (m_titlePixmap.isNull()) {
            qWarning() << "Failed to load title image:" << m_titleImagePath;
            if (m_titleLabel) {
                m_titleLabel->setText(GAME_NAME);  // 加载失败时显示文本
            }
        } else {
            if (m_titleLabel) {
                // 设置图片，保持原始比例，但限制最大宽度
                QPixmap scaledPixmap = m_titlePixmap.scaledToWidth(600, Qt::SmoothTransformation);
                m_titleLabel->setPixmap(scaledPixmap);
                m_titleLabel->setText("");  // 清空文本
            }
        }
    } else {
        qWarning() << "Title image not found:" << m_titleImagePath;
        if (m_titleLabel) {
            m_titleLabel->setText(GAME_NAME);  // 文件不存在时显示文本
        }
    }
    update();
}

