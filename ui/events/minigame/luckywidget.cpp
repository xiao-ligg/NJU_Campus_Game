#include "luckywidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

LuckyWidget::LuckyWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void LuckyWidget::setupUI() {
    // 半透明背景
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建游戏面板
    m_panel = new QWidget(this);
    m_panel->setObjectName("luckyPanel");
    m_panel->setStyleSheet(
        "#luckyPanel {"
        "background-color: rgba(31, 31, 31, 240);"
        "border-radius: 16px;"
        "border: 2px solid rgba(255, 215, 0, 0.6);"
        "}"
    );
    
    auto* panelLayout = new QVBoxLayout(m_panel);
    panelLayout->setContentsMargins(40, 40, 40, 40);
    panelLayout->setSpacing(25);
    
    // 标题
    m_titleLabel = new QLabel("🍀 幸运游戏 🍀", m_panel);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 8);
    titleFont.setBold(true);
    titleFont.setFamily("Microsoft YaHei");
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet("color: #FFD700;");
    m_titleLabel->setAlignment(Qt::AlignCenter);
    
    // 说明文字
    m_instructionLabel = new QLabel("选择赌注金额，测试你的运气！", m_panel);
    QFont instructionFont = m_instructionLabel->font();
    instructionFont.setPointSize(instructionFont.pointSize() + 2);
    instructionFont.setFamily("Microsoft YaHei");
    m_instructionLabel->setFont(instructionFont);
    m_instructionLabel->setStyleSheet("color: #E0E0E0; padding: 10px;");
    m_instructionLabel->setAlignment(Qt::AlignCenter);
    
    // 赌注选择
    auto* betLayout = new QHBoxLayout();
    betLayout->setSpacing(15);
    
    auto* betLabel = new QLabel("赌注金额:", m_panel);
    QFont betFont = betLabel->font();
    betFont.setPointSize(betFont.pointSize() + 2);
    betFont.setFamily("Microsoft YaHei");
    betLabel->setFont(betFont);
    betLabel->setStyleSheet("color: #E0E0E0;");
    
    m_betSpinBox = new QSpinBox(m_panel);
    m_betSpinBox->setMinimum(10);
    m_betSpinBox->setMaximum(100);
    m_betSpinBox->setValue(50);
    m_betSpinBox->setSingleStep(10);
    m_betSpinBox->setStyleSheet(
        "QSpinBox {"
        "background-color: #2a2a2a;"
        "color: white;"
        "border: 2px solid rgba(255, 255, 255, 0.3);"
        "border-radius: 6px;"
        "padding: 8px;"
        "font-size: 16px;"
        "font-family: 'Microsoft YaHei';"
        "min-width: 120px;"
        "}"
        "QSpinBox::up-button, QSpinBox::down-button {"
        "width: 20px;"
        "background-color: #4a6fa5;"
        "border: 1px solid rgba(255, 255, 255, 0.3);"
        "}"
        "QSpinBox::up-button:hover, QSpinBox::down-button:hover {"
        "background-color: #5a7fb5;"
        "}"
    );
    
    betLayout->addStretch();
    betLayout->addWidget(betLabel);
    betLayout->addWidget(m_betSpinBox);
    betLayout->addStretch();
    
    // 开始按钮
    m_playButton = new QPushButton("开始游戏", m_panel);
    m_playButton->setStyleSheet(
        "QPushButton {"
        "background-color: #d4af37;"
        "color: white;"
        "border: 3px solid rgba(255, 215, 0, 0.8);"
        "border-radius: 10px;"
        "padding: 15px 30px;"
        "font-size: 18px;"
        "font-weight: bold;"
        "font-family: 'Microsoft YaHei';"
        "}"
        "QPushButton:hover {"
        "background-color: #f4cf57;"
        "border: 3px solid rgba(255, 215, 0, 1.0);"
        "}"
        "QPushButton:pressed {"
        "background-color: #b49027;"
        "}"
        "QPushButton:disabled {"
        "background-color: #555555;"
        "border: 3px solid rgba(100, 100, 100, 0.5);"
        "color: #888888;"
        "}"
    );
    m_playButton->setMinimumHeight(60);
    m_playButton->setCursor(Qt::PointingHandCursor);
    
    connect(m_playButton, &QPushButton::clicked, 
            this, &LuckyWidget::onPlayButtonClicked);
    
    // 结果显示
    m_resultLabel = new QLabel(m_panel);
    QFont resultFont = m_resultLabel->font();
    resultFont.setPointSize(resultFont.pointSize() + 4);
    resultFont.setBold(true);
    resultFont.setFamily("Microsoft YaHei");
    m_resultLabel->setFont(resultFont);
    m_resultLabel->setAlignment(Qt::AlignCenter);
    m_resultLabel->setMinimumHeight(80);
    m_resultLabel->hide();
    
    // 添加到面板
    panelLayout->addWidget(m_titleLabel);
    panelLayout->addWidget(m_instructionLabel);
    panelLayout->addSpacing(20);
    panelLayout->addLayout(betLayout);
    panelLayout->addSpacing(20);
    panelLayout->addWidget(m_playButton, 0, Qt::AlignCenter);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_resultLabel);
    panelLayout->addStretch();
    
    // 将面板居中
    mainLayout->addStretch();
    mainLayout->addWidget(m_panel, 0, Qt::AlignCenter);
    mainLayout->addStretch();
    
    // 适应 800x600 的主窗口
    m_panel->setMinimumSize(450, 500);
    m_panel->setMaximumSize(650, 600);
}

void LuckyWidget::setBetRange(int min, int max) {
    m_betSpinBox->setMinimum(min);
    m_betSpinBox->setMaximum(max);
    m_betSpinBox->setValue((min + max) / 2);
}

void LuckyWidget::showResult(bool won, int payout) {
    m_playButton->setEnabled(false);
    m_betSpinBox->setEnabled(false);
    
    if (won) {
        m_resultLabel->setText(QString("🎉 恭喜获胜！\n获得 %1 分！").arg(payout));
        m_resultLabel->setStyleSheet("color: #00FF00; background-color: rgba(0, 255, 0, 0.1); padding: 20px; border-radius: 8px;");
    } else {
        m_resultLabel->setText("😢 很遗憾，输了...");
        m_resultLabel->setStyleSheet("color: #FF6666; background-color: rgba(255, 0, 0, 0.1); padding: 20px; border-radius: 8px;");
    }
    
    m_resultLabel->show();
}

void LuckyWidget::reset() {
    m_playButton->setEnabled(true);
    m_betSpinBox->setEnabled(true);
    m_resultLabel->hide();
    m_resultLabel->clear();
}

void LuckyWidget::onPlayButtonClicked() {
    int betAmount = m_betSpinBox->value();
    emit betPlaced(betAmount);
    emit playRequested();
    
    m_playButton->setEnabled(false);
    m_betSpinBox->setEnabled(false);
}

