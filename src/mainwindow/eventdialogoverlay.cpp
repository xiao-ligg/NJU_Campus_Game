#include "eventdialogoverlay.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QFile>
#include <algorithm>

#include "../../map/map.h"

EventDialogOverlay::EventDialogOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet("background-color: rgba(0, 0, 0, 160);");
    initializeUi();
    hide();
}

void EventDialogOverlay::initializeUi()
{
    m_panel = new QWidget(this);
    m_panel->setObjectName("eventDialogPanel");
    m_panel->setStyleSheet(
        "#eventDialogPanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "}"
        "QPushButton {"
        "background-color: #4a6fa5;"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 8px;"
        "padding: 10px 20px;"
        "min-width: 100px;"
        "}"
        "QPushButton:hover {"
        "background-color: #5a7fb5;"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: #3a5f95;"
        "}");

    auto* layout = new QVBoxLayout(m_panel);
    layout->setContentsMargins(40, 40, 40, 40);  // 增大边距
    layout->setSpacing(24);  // 增大间距

    m_titleLabel = new QLabel(tr("Event Triggered"), m_panel);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 6);  // 增大字体
    titleFont.setBold(true);
    titleFont.setFamily("Microsoft YaHei");
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet("color: #FFD700;");  // 金色标题

    m_detailLabel = new QLabel(m_panel);
    m_detailLabel->setWordWrap(true);
    QFont detailFont = m_detailLabel->font();
    detailFont.setPointSize(detailFont.pointSize() + 2);  // 增大字体
    detailFont.setFamily("Microsoft YaHei");
    m_detailLabel->setFont(detailFont);
    m_detailLabel->setAlignment(Qt::AlignCenter);
    m_detailLabel->setStyleSheet("color: #E0E0E0; padding: 10px;");  // 浅灰色文字

    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(16);
    buttonLayout->addStretch();

    m_yesButton = new QPushButton(tr("Yes"), m_panel);
    m_noButton = new QPushButton(tr("No"), m_panel);
    m_yesButton->setFixedSize(120, 40);  // 增大按钮
    m_noButton->setFixedSize(120, 40);
    QFont buttonFont = m_yesButton->font();
    buttonFont.setPointSize(buttonFont.pointSize() + 2);
    buttonFont.setFamily("Microsoft YaHei");
    buttonFont.setBold(true);
    m_yesButton->setFont(buttonFont);
    m_noButton->setFont(buttonFont);

    buttonLayout->addWidget(m_yesButton);
    buttonLayout->addWidget(m_noButton);

    layout->addWidget(m_titleLabel);
    layout->addWidget(m_detailLabel);
    layout->addStretch();
    layout->addLayout(buttonLayout);

    connect(m_yesButton, &QPushButton::clicked, this, &EventDialogOverlay::accepted);
    connect(m_noButton, &QPushButton::clicked, this, &EventDialogOverlay::rejected);

    updatePanelGeometry();
}

void EventDialogOverlay::setEventInfo(const MapEvent* ev)
{
    if (!ev) {
        m_detailLabel->setText(tr("Unknown event."));
        return;
    }

    QString detail = tr("You have encountered event: %1.\nChoose Yes to proceed or No to return to the game.")
                         .arg(ev->type.isEmpty() ? tr("Unnamed") : ev->type);
    m_detailLabel->setText(detail);
}

void EventDialogOverlay::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updatePanelGeometry();
}

void EventDialogOverlay::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void EventDialogOverlay::setTitleFont(const QFont& font)
{
    if (m_titleLabel) {
        m_titleLabel->setFont(font);
    }
}

void EventDialogOverlay::setDetailFont(const QFont& font)
{
    if (m_detailLabel) {
        m_detailLabel->setFont(font);
    }
}

void EventDialogOverlay::setButtonFont(const QFont& font)
{
    if (m_yesButton) {
        m_yesButton->setFont(font);
    }
    if (m_noButton) {
        m_noButton->setFont(font);
    }
}

void EventDialogOverlay::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 绘制半透明背景
        painter.fillRect(rect(), QColor(0, 0, 0, 160));
        // 绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
    }
}

void EventDialogOverlay::loadBackgroundImage()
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

void EventDialogOverlay::updatePanelGeometry()
{
    if (!m_panel) return;
    QSize panelSize(width() * 0.65, height() * 0.45);  // 稍微增大对话框
    panelSize.setWidth(std::max(panelSize.width(), 400));  // 最小宽度增大
    panelSize.setHeight(std::max(panelSize.height(), 250));  // 最小高度增大

    QPoint topLeft(
        (width() - panelSize.width()) / 2,
        (height() - panelSize.height()) / 2
    );

    m_panel->setGeometry(QRect(topLeft, panelSize));
}

