#include "settingsbutton.h"

#include <QMenu>
#include <QAction>

SettingsButton::SettingsButton(QWidget* parent)
    : QPushButton(parent)
{
    setText(tr("⚙"));
    setFixedSize(40, 40);
    setStyleSheet(
        "QPushButton {"
        "background-color: rgba(50, 50, 70, 200);"
        "color: white;"
        "border: 2px solid rgba(255,255,255,0.4);"
        "border-radius: 6px;"
        "font-size: 20px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "background-color: rgba(70, 70, 90, 220);"
        "border: 2px solid rgba(255,255,255,0.6);"
        "}"
        "QPushButton:pressed {"
        "background-color: rgba(40, 40, 60, 240);"
        "}"
    );

    // 创建菜单
    m_menu = new QMenu(this);
    m_menu->setStyleSheet(
        "QMenu {"
        "background-color: rgba(30, 30, 40, 240);"
        "border: 2px solid rgba(100, 150, 255, 0.6);"
        "border-radius: 8px;"
        "padding: 5px;"
        "}"
        "QMenu::item {"
        "background-color: transparent;"
        "color: white;"
        "padding: 8px 20px;"
        "border-radius: 4px;"
        "font-family: 'Microsoft YaHei';"
        "font-size: 14px;"
        "}"
        "QMenu::item:selected {"
        "background-color: rgba(100, 150, 255, 0.5);"
        "}"
    );

    QAction* returnToMenuAction = new QAction(tr("返回主菜单"), this);
    m_musicAction = new QAction(tr("音乐：开启"), this);
    m_musicAction->setCheckable(true);
    m_musicAction->setChecked(true);  // 默认开启
    QAction* exitAction = new QAction(tr("退出游戏"), this);

    m_menu->addAction(returnToMenuAction);
    m_menu->addSeparator();
    m_menu->addAction(m_musicAction);
    m_menu->addSeparator();
    m_menu->addAction(exitAction);

    connect(returnToMenuAction, &QAction::triggered, this, &SettingsButton::onReturnToMenu);
    connect(m_musicAction, &QAction::toggled, this, &SettingsButton::onMusicToggled);
    connect(exitAction, &QAction::triggered, this, &SettingsButton::onExitGame);

    // 点击按钮显示菜单（在窗口中央）
    connect(this, &QPushButton::clicked, [this]() {
        if (!parentWidget()) return;
        
        // 确保菜单已经计算好大小
        m_menu->adjustSize();
        
        // 获取父窗口（MainWindow）的中心位置
        QWidget* parent = parentWidget();
        QSize menuSize = m_menu->sizeHint();
        QPoint centerPos = parent->mapToGlobal(QPoint(
            parent->width() / 2 - menuSize.width() / 2,
            parent->height() / 2 - menuSize.height() / 2
        ));
        
        m_menu->exec(centerPos);
    });
}

void SettingsButton::onReturnToMenu()
{
    emit returnToMenuClicked();
}

void SettingsButton::onExitGame()
{
    emit exitGameClicked();
}

void SettingsButton::onMusicToggled(bool enabled)
{
    if (m_musicAction) {
        m_musicAction->setText(enabled ? tr("音乐：开启") : tr("音乐：关闭"));
    }
    emit musicToggled(enabled);
}

void SettingsButton::setMusicEnabled(bool enabled)
{
    if (m_musicAction) {
        m_musicAction->setChecked(enabled);
        m_musicAction->setText(enabled ? tr("音乐：开启") : tr("音乐：关闭"));
    }
}

