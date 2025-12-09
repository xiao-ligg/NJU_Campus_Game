#include "playerselectoverlay.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QFile>
#include "../../CONSTANTS.h"

PlayerSelectOverlay::PlayerSelectOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background-color: rgba(0, 0, 0, 200);");

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->setSpacing(20);

    // 标题
    m_titleLabel = new QLabel(UI_SELECT_CHARACTER_TITLE, this);
    QFont titleFont("Microsoft YaHei", 28, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.3);"
        "border-radius: 10px;"
        "padding: 15px;"
    );
    mainLayout->addWidget(m_titleLabel);

    // 玩家按钮区域（水平布局，包含多个角色）
    m_playerLayout = new QHBoxLayout();
    m_playerLayout->setSpacing(20);
    m_playerLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->addLayout(m_playerLayout);

    // 描述标签
    m_descriptionLabel = new QLabel(UI_SELECT_CHARACTER_HINT, this);
    QFont descFont("Microsoft YaHei", 14);
    m_descriptionLabel->setFont(descFont);
    m_descriptionLabel->setAlignment(Qt::AlignCenter);
    m_descriptionLabel->setWordWrap(true);
    m_descriptionLabel->setStyleSheet(
        "color: #E0E0E0;"
        "background-color: rgba(50, 50, 70, 0.5);"
        "border-radius: 8px;"
        "padding: 15px;"
        "min-height: 80px;"
    );
    mainLayout->addWidget(m_descriptionLabel);

    // 按钮区域
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(20);
    buttonLayout->addStretch();

    m_backButton = new QPushButton(tr("返回"), this);
    m_confirmButton = new QPushButton(tr("确认"), this);

    QFont buttonFont("Microsoft YaHei", 14, QFont::Bold);
    m_backButton->setFont(buttonFont);
    m_confirmButton->setFont(buttonFont);

    m_backButton->setFixedSize(120, 40);
    m_confirmButton->setFixedSize(120, 40);

    m_backButton->setStyleSheet(
        "QPushButton {"
        "background-color: #6a4a5a;"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 8px;"
        "}"
        "QPushButton:hover {"
        "background-color: #7a5a6a;"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #5a3a4a;"
        "}"
    );

    m_confirmButton->setStyleSheet(
        "QPushButton {"
        "background-color: #4a6fa5;"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 8px;"
        "}"
        "QPushButton:hover {"
        "background-color: #5a7fb5;"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #3a5f95;"
        "}"
    );
    m_confirmButton->setEnabled(false);  // 初始状态禁用

    buttonLayout->addWidget(m_backButton);
    buttonLayout->addWidget(m_confirmButton);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);
    mainLayout->addStretch();

    connect(m_backButton, &QPushButton::clicked, this, &PlayerSelectOverlay::onBackClicked);
    connect(m_confirmButton, &QPushButton::clicked, this, &PlayerSelectOverlay::onConfirmClicked);
}

void PlayerSelectOverlay::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void PlayerSelectOverlay::setPlayers(const QVector<PlayerInfo>& players)
{
    m_players = players;
    
    // 清除旧的按钮和图片标签
    for (auto* button : m_playerButtons) {
        delete button;
    }
    m_playerButtons.clear();
    
    for (auto* label : m_playerImageLabels) {
        delete label;
    }
    m_playerImageLabels.clear();

    // 创建新的按钮和图片标签
    for (int i = 0; i < m_players.size(); ++i) {
        // 创建垂直布局容器（图片 + 按钮）
        auto* playerWidget = new QWidget(this);
        auto* playerVLayout = new QVBoxLayout(playerWidget);
        playerVLayout->setContentsMargins(10, 10, 10, 10);
        playerVLayout->setSpacing(10);
        playerVLayout->setAlignment(Qt::AlignCenter);
        
        // 创建角色图片标签
        QLabel* imageLabel = new QLabel(playerWidget);
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setFixedSize(128, 128);  // 设置固定大小
        imageLabel->setStyleSheet(
            "QLabel {"
            "background-color: rgba(50, 50, 70, 0.6);"
            "border: 2px solid rgba(255,255,255,0.3);"
            "border-radius: 10px;"
            "}"
        );
        imageLabel->setScaledContents(false);  // 不自动缩放内容
        
        // 加载角色图片（从 idle 精灵图中提取第一帧）
        QString spritePath = m_players[i].idlePath;
        int frameWidth = PLAYER_FRAME_WIDTH;   // 使用常量定义的帧宽度
        int frameHeight = PLAYER_FRAME_HEIGHT; // 使用常量定义的帧高度
        
        QPixmap spriteSheet(spritePath);
        if (!spriteSheet.isNull()) {
            // 提取第一帧
            QPixmap firstFrame = spriteSheet.copy(0, 0, frameWidth, frameHeight);
            if (!firstFrame.isNull()) {
                // 缩放到合适的大小（保持比例，留出边框空间）
                QPixmap scaledFrame = firstFrame.scaled(112, 112, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                imageLabel->setPixmap(scaledFrame);
                imageLabel->setAlignment(Qt::AlignCenter);
            } else {
                qWarning() << "Failed to extract first frame from sprite:" << spritePath;
            }
        } else {
            qWarning() << "Failed to load sprite sheet:" << spritePath;
        }
        
        m_playerImageLabels.append(imageLabel);
        playerVLayout->addWidget(imageLabel);
        
        // 创建按钮
        QPushButton* button = new QPushButton(m_players[i].name, playerWidget);
        QFont buttonFont("Microsoft YaHei", 12, QFont::Bold);
        button->setFont(buttonFont);
        button->setFixedSize(150, 50);
        button->setStyleSheet(
            "QPushButton {"
            "background-color: #3a4a5a;"
            "color: white;"
            "border: 2px solid rgba(255,255,255,0.3);"
            "border-radius: 8px;"
            "}"
            "QPushButton:hover {"
            "background-color: #4a5a6a;"
            "border: 2px solid rgba(255,255,255,0.5);"
            "}"
            "QPushButton:pressed {"
            "background-color: #2a3a4a;"
            "}"
        );
        
        connect(button, &QPushButton::clicked, [this, i]() {
            onPlayerButtonClicked(i);
        });
        
        m_playerButtons.append(button);
        playerVLayout->addWidget(button);
        playerVLayout->addStretch();
        
        // 将容器添加到角色布局
        if (m_playerLayout) {
            m_playerLayout->addWidget(playerWidget);
        }
    }

    m_selectedIndex = -1;
    m_confirmButton->setEnabled(false);
    updatePlayerDisplay();
}

void PlayerSelectOverlay::onPlayerButtonClicked(int index)
{
    if (index < 0 || index >= m_players.size()) return;

    m_selectedIndex = index;
    
    // 更新按钮和图片样式
    for (int i = 0; i < m_playerButtons.size(); ++i) {
        if (i == index) {
            // 选中状态的按钮样式
            m_playerButtons[i]->setStyleSheet(
                "QPushButton {"
                "background-color: #4a6fa5;"
                "color: white;"
                "border: 3px solid #FFD700;"
                "border-radius: 8px;"
                "}"
                "QPushButton:hover {"
                "background-color: #5a7fb5;"
                "}"
            );
            // 选中状态的图片样式
            if (i < m_playerImageLabels.size()) {
                m_playerImageLabels[i]->setStyleSheet(
                    "QLabel {"
                    "background-color: rgba(100, 150, 255, 0.8);"
                    "border: 3px solid #FFD700;"
                    "border-radius: 10px;"
                    "}"
                );
            }
        } else {
            // 未选中状态的按钮样式
            m_playerButtons[i]->setStyleSheet(
                "QPushButton {"
                "background-color: #3a4a5a;"
                "color: white;"
                "border: 2px solid rgba(255,255,255,0.3);"
                "border-radius: 8px;"
                "}"
                "QPushButton:hover {"
                "background-color: #4a5a6a;"
                "border: 2px solid rgba(255,255,255,0.5);"
                "}"
            );
            // 未选中状态的图片样式
            if (i < m_playerImageLabels.size()) {
                m_playerImageLabels[i]->setStyleSheet(
                    "QLabel {"
                    "background-color: rgba(50, 50, 70, 0.6);"
                    "border: 2px solid rgba(255,255,255,0.3);"
                    "border-radius: 10px;"
                    "}"
                );
            }
        }
    }

    m_confirmButton->setEnabled(true);
    updatePlayerDisplay();
}

void PlayerSelectOverlay::onConfirmClicked()
{
    if (m_selectedIndex >= 0 && m_selectedIndex < m_players.size()) {
        emit playerSelected(m_selectedIndex);
    }
}

void PlayerSelectOverlay::onBackClicked()
{
    emit backClicked();
}

void PlayerSelectOverlay::updatePlayerDisplay()
{
    if (m_selectedIndex >= 0 && m_selectedIndex < m_players.size()) {
        m_descriptionLabel->setText(m_players[m_selectedIndex].description);
    } else {
        m_descriptionLabel->setText(UI_SELECT_CHARACTER_HINT);
    }
}

void PlayerSelectOverlay::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 绘制半透明背景
        painter.fillRect(rect(), QColor(0, 0, 0, 200));
        // 绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
    }
}

void PlayerSelectOverlay::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
}

void PlayerSelectOverlay::loadBackgroundImage()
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

