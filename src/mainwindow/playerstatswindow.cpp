#include "playerstatswindow.h"

#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPaintEvent>
#include <QPainter>
#include <QFile>
#include <QFrame>

#include "../../entity/player.h"

PlayerStatsWindow::PlayerStatsWindow(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle(tr("Player Stats"));
    setFixedSize(320, 420);  // 增大窗口尺寸
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "PlayerStatsWindow {"
        "background-color: rgba(20, 20, 30, 240);"
        "border: 2px solid rgba(100, 150, 255, 0.6);"
        "border-radius: 12px;"
        "}"
    );
    initializeUi();
}

void PlayerStatsWindow::initializeUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    // 标题
    m_titleLabel = new QLabel(tr("玩家属性"), this);
    QFont titleFont("Microsoft YaHei", 18, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet(
        "color: #FFD700;"
        "background-color: rgba(100, 150, 255, 0.2);"
        "border-radius: 8px;"
        "padding: 8px;"
        "margin-bottom: 10px;"
    );
    mainLayout->addWidget(m_titleLabel);

    // 分隔线
    QFrame* line1 = new QFrame(this);
    line1->setFrameShape(QFrame::HLine);
    line1->setFrameShadow(QFrame::Sunken);
    line1->setStyleSheet("color: rgba(100, 150, 255, 0.5);");
    mainLayout->addWidget(line1);

    // 创建属性布局
    auto* statsLayout = new QVBoxLayout();
    statsLayout->setSpacing(10);

    // 为每个属性创建标签和值的组合
    auto createStatRow = [this, statsLayout](const QString& labelText, QLabel*& label, QLabel*& value) {
        auto* rowLayout = new QHBoxLayout();
        rowLayout->setContentsMargins(8, 4, 8, 4);
        
        label = new QLabel(labelText + ":", this);
        QFont labelFont("Microsoft YaHei", 11, QFont::Normal);
        label->setFont(labelFont);
        label->setStyleSheet("color: #B0C4DE; min-width: 120px;");
        
        value = new QLabel("0", this);
        QFont valueFont("Microsoft YaHei", 12, QFont::Bold);
        value->setFont(valueFont);
        value->setStyleSheet(
            "color: #87CEEB;"
            "background-color: rgba(100, 150, 255, 0.15);"
            "border-radius: 6px;"
            "padding: 4px 12px;"
            "min-width: 60px;"
        );
        value->setAlignment(Qt::AlignCenter);
        
        rowLayout->addWidget(label);
        rowLayout->addStretch();
        rowLayout->addWidget(value);
        statsLayout->addLayout(rowLayout);
    };

    createStatRow(tr("课程掌握"), m_masteryLabel, m_masteryValue);
    createStatRow(tr("身体素质"), m_strengthLabel, m_strengthValue);
    createStatRow(tr("精神状态"), m_spiritLabel, m_spiritValue);
    createStatRow(tr("心情"), m_moodLabel, m_moodValue);

    // 分隔线
    QFrame* line2 = new QFrame(this);
    line2->setFrameShape(QFrame::HLine);
    line2->setFrameShadow(QFrame::Sunken);
    line2->setStyleSheet("color: rgba(100, 150, 255, 0.5); margin: 8px 0;");
    statsLayout->addWidget(line2);

    createStatRow(tr("得分"), m_gradeLabel, m_gradeValue);

    mainLayout->addLayout(statsLayout);
    mainLayout->addStretch();
}

void PlayerStatsWindow::setPlayer(Player* player)
{
    m_player = player;
    updateStats();
}

void PlayerStatsWindow::updateStats()
{
    if (!m_player) {
        if (m_masteryValue) m_masteryValue->setText(tr("-"));
        if (m_strengthValue) m_strengthValue->setText(tr("-"));
        if (m_spiritValue) m_spiritValue->setText(tr("-"));
        if (m_moodValue) m_moodValue->setText(tr("-"));
        if (m_gradeValue) m_gradeValue->setText(tr("-"));
        return;
    }

    const PlayerStats& stats = m_player->getStats();
    if (m_masteryValue) m_masteryValue->setText(QString::number(stats.mastery));
    if (m_strengthValue) m_strengthValue->setText(QString::number(stats.strength));
    if (m_spiritValue) m_spiritValue->setText(QString::number(stats.spirit));
    if (m_moodValue) m_moodValue->setText(QString::number(stats.mood));
    if (m_gradeValue) m_gradeValue->setText(QString::number(stats.grade));
}

void PlayerStatsWindow::setBackgroundImage(const QString& imagePath)
{
    m_backgroundImagePath = imagePath;
    loadBackgroundImage();
}

void PlayerStatsWindow::setTitleFont(const QFont& font)
{
    if (m_titleLabel) {
        m_titleLabel->setFont(font);
    }
}

void PlayerStatsWindow::setLabelFont(const QFont& font)
{
    if (m_masteryLabel) m_masteryLabel->setFont(font);
    if (m_strengthLabel) m_strengthLabel->setFont(font);
    if (m_spiritLabel) m_spiritLabel->setFont(font);
    if (m_moodLabel) m_moodLabel->setFont(font);
    if (m_gradeLabel) m_gradeLabel->setFont(font);
}

void PlayerStatsWindow::setValueFont(const QFont& font)
{
    if (m_masteryValue) m_masteryValue->setFont(font);
    if (m_strengthValue) m_strengthValue->setFont(font);
    if (m_spiritValue) m_spiritValue->setFont(font);
    if (m_moodValue) m_moodValue->setFont(font);
    if (m_gradeValue) m_gradeValue->setFont(font);
}

void PlayerStatsWindow::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    
    if (!m_backgroundPixmap.isNull()) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 绘制半透明背景
        painter.fillRect(rect(), QColor(20, 20, 30, 240));
        // 绘制背景图片，缩放以适应窗口
        QRectF targetRect = rect();
        painter.drawPixmap(targetRect, m_backgroundPixmap, m_backgroundPixmap.rect());
    }
}

void PlayerStatsWindow::loadBackgroundImage()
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

