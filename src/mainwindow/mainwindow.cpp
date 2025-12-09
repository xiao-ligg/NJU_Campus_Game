#include "mainwindow.h"
#include <QPainter>
#include <QDebug>
#include <QTime>
#include <QMouseEvent>
#include <QPoint>
#include <QUrl>
#include <QFile>
#include <QPushButton>
#include <QEvent>
#include "../events/eventfactory.h"
#include "../events/eventbase.h"
#include "../events/dialogue/dialogueevent.h"
#include "../events/minigame/reactiongame.h"
#include "../events/minigame/rungame.h"
#include "../events/minigame/strengthgame.h"
#include "../map/map.h"
#include "../../core/eventtimeconfig.h"
#include "tutorialoverlay.h"

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent), m_lastTime(0)
{
    setWindowTitle(GAME_WINDOW_TITLE);
    setFixedSize(MAINWINDOW_SIZE_X, MAINWINDOW_SIZE_Y);
    setFocusPolicy(Qt::StrongFocus);

    // 初始化主菜单
    m_mainMenu = new MainMenuOverlay(this);
    m_mainMenu->setGeometry(rect());
    m_mainMenu->setBackgroundImage(MAIN_MENU_BACKGROUND_PATH);
    m_mainMenu->setTitleImage(MAIN_MENU_TITLE_IMAGE_PATH);  // 设置标题图片
    connect(m_mainMenu, &MainMenuOverlay::startGameClicked,
            this, &MainWindow::onStartGameClicked);
    connect(m_mainMenu, &MainMenuOverlay::exitClicked,
            this, &MainWindow::onExitClicked);
    m_mainMenu->show();
    m_mainMenu->raise();

    // 初始化玩家选择界面
    m_playerSelect = new PlayerSelectOverlay(this);
    m_playerSelect->setGeometry(rect());
    m_playerSelect->hide();
    connect(m_playerSelect, &PlayerSelectOverlay::playerSelected,
            this, &MainWindow::onPlayerSelected);
    connect(m_playerSelect, &PlayerSelectOverlay::backClicked,
            this, &MainWindow::onPlayerSelectBackClicked);

    // 初始化教程界面
    m_tutorial = new TutorialOverlay(this);
    m_tutorial->setGeometry(rect());
    m_tutorial->setBackgroundImage(MAIN_MENU_BACKGROUND_PATH);
    m_tutorial->hide();
    connect(m_tutorial, &TutorialOverlay::startGameClicked,
            this, &MainWindow::onTutorialStartGame);
    connect(m_tutorial, &TutorialOverlay::skipClicked,
            this, &MainWindow::onTutorialSkip);

    // 初始化结束界面
    m_ending = new EndingOverlay(this);
    m_ending->setGeometry(rect());
    m_ending->setBackgroundImage(MAIN_MENU_BACKGROUND_PATH);
    m_ending->hide();
    connect(m_ending, &EndingOverlay::returnToMenuClicked,
            this, &MainWindow::onEndingReturnToMenu);
    connect(m_ending, &EndingOverlay::exitClicked,
            this, &MainWindow::onEndingExit);

    // 设置玩家选项
    QVector<PlayerInfo> players;
    
    // 玩家1: 琪亚娜
    PlayerInfo kiana;
    kiana.name = PLAYER_KIANA_NAME;
    kiana.idlePath = PLAYER_KIANA_IDLE_PATH;
    kiana.idleFrameCount = PLAYER_KIANA_IDLE_FRAME_COUNT;
    kiana.walkPath = PLAYER_KIANA_WALK_PATH;
    kiana.walkFrameCount = PLAYER_KIANA_WALK_FRAME_COUNT;
    kiana.description = PLAYER_KIANA_DESCRIPTION;
    players.append(kiana);
    
    // 玩家2: Khaslana
    PlayerInfo khaslana;
    khaslana.name = PLAYER_KHASLANA_NAME;
    khaslana.idlePath = PLAYER1_KIANA_IDLE_PATH;
    khaslana.idleFrameCount = PLAYER1_KIANA_IDLE_FRAME_COUNT;
    khaslana.walkPath = PLAYER1_KIANA_WALK_PATH;
    khaslana.walkFrameCount = PLAYER1_KIANA_WALK_FRAME_COUNT;
    khaslana.description = PLAYER_KHASLANA_DESCRIPTION;
    players.append(khaslana);

    m_playerSelect->setPlayers(players);

    // 创建设置按钮（始终显示在右上角）
    m_settingsButton = new SettingsButton(this);
    m_settingsButton->setParent(this);
    connect(m_settingsButton, &SettingsButton::returnToMenuClicked,
            this, &MainWindow::onSettingsReturnToMenu);
    connect(m_settingsButton, &SettingsButton::exitGameClicked,
            this, &MainWindow::onSettingsExitGame);
    connect(m_settingsButton, &SettingsButton::musicToggled,
            this, &MainWindow::onMusicToggled);
    updateSettingsButtonPosition();
    m_settingsButton->show();
    m_settingsButton->raise();

    connect(&m_timer, &QTimer::timeout, this, &MainWindow::gameLoop);
    m_timer.start(TIME_SPAN); // 约 60 FPS
    m_lastTime = QTime::currentTime().msecsSinceStartOfDay();
    
    // 初始化点击音效播放器
    m_clickSoundOutput = new QAudioOutput(this);
    m_clickSoundPlayer = new QMediaPlayer(this);
    m_clickSoundPlayer->setAudioOutput(m_clickSoundOutput);
    m_clickSoundOutput->setVolume(0.7);  // 设置音量（0.0-1.0）
    
    // 初始化主菜单BGM播放器
    m_menuBGMOutput = new QAudioOutput(this);
    m_menuBGMPlayer = new QMediaPlayer(this);
    m_menuBGMPlayer->setAudioOutput(m_menuBGMOutput);
    m_menuBGMPlayer->setLoops(QMediaPlayer::Infinite);  // 循环播放
    m_menuBGMOutput->setVolume(0.5);  // 设置音量（0.0-1.0）
    
    // 安装事件过滤器，用于捕获所有按钮点击
    installEventFilter(this);
    
    // 初始化时间系统
    setupTimeSystem();
    
    // 初始化任务菜单
    m_questMenu = new QuestMenu(this);
    m_questMenu->setGeometry((width() - 500) / 2, (height() - 600) / 2, 500, 600);
    m_questMenu->hide();
    connect(m_questMenu, &QuestMenu::closed, this, &MainWindow::hideQuestMenu);
    
    // 播放主菜单BGM
    playMenuBGM();
}

void MainWindow::initializeGame(int mapIndex) {
    if (!m_game) {
        m_game = new Game(this);
    }

    // 通过索引初始化地图
    if (!m_game->initialize(mapIndex)) {
        qWarning() << "Failed to initialize game/map at index" << mapIndex;
        return;
    }
    
    // 重新加载事件时间配置（确保使用最新的配置）
    if (m_eventTimeConfig) {
        if (m_eventTimeConfig->reloadFromJson("data/events/event_times.json")) {
            // qDebug() << "MainWindow: Event time config reloaded";
            // 重新设置为第一个事件的日期
            int firstMonth, firstDay;
            GameTimeSystem::TimePeriod firstPeriod;
            if (m_eventTimeConfig->getFirstEventTime(firstMonth, firstDay, firstPeriod)) {
                if (m_timeSystem) {
                    m_timeSystem->setTime(firstMonth, firstDay, firstPeriod);
                    // qDebug() << "MainWindow: Time reset to first event:" << firstMonth << "月" << firstDay << "日" << static_cast<int>(firstPeriod);
                }
            }
        }
    }
    
    // 设置时间系统和事件时间配置到Game类
    if (m_game && m_timeSystem) {
        m_game->setTimeSystem(m_timeSystem);
    }
    if (m_game && m_eventTimeConfig) {
        m_game->setEventTimeConfig(m_eventTimeConfig);
    }
}

void MainWindow::gameLoop() {
    // 如果显示菜单或玩家选择界面，不更新游戏逻辑
    if (m_mainMenuVisible || m_playerSelectVisible || m_tutorialVisible || m_endingVisible) {
        update();
        return;
    }

    if (!m_game) return;
    
    // 更新地图索引（用于其他用途，不再用于时间推进）
    if (m_game) {
        int currentMapIndex = m_game->getCurrentMapIndex();
        if (currentMapIndex != m_lastMapIndex && m_lastMapIndex >= 0) {
            m_lastMapIndex = currentMapIndex;
        }
    }

    qint64 now = QTime::currentTime().msecsSinceStartOfDay();
    float deltaTime = (now - m_lastTime) / 1000.0f;
    m_lastTime = now;

    if (deltaTime > 0.1f) deltaTime = 0.1f;

    if (!m_statsVisible && !m_eventDialogVisible && !m_worldMapVisible && !m_teleportConfirmVisible) {
        m_game->update(deltaTime);
    } else if (m_eventDialogVisible) {
        // 如果事件显示，更新事件逻辑（用于反应力游戏等需要持续更新的游戏）
        EventBase* currentEvent = EventFactory::instance()->currentEvent();
        if (currentEvent) {
            currentEvent->update(deltaTime);
        }
    }

    if (m_statsWindow && m_statsWindow->isVisible()) {
        m_statsWindow->updateStats();
    }

    update();
}

void MainWindow::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    
    // 如果显示菜单或玩家选择界面，不渲染游戏
    if (m_mainMenuVisible || m_playerSelectVisible || m_tutorialVisible || m_endingVisible) {
        QPainter painter(this);
        painter.fillRect(rect(), QColor(20, 20, 30));
        return;
    }

    if (!m_game) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    m_game->render(painter);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_statsWindow && m_statsVisible) {
        m_statsWindow->move(width() - m_statsWindow->width() - 20, 20);
    }
    if (m_eventDialog) {
        m_eventDialog->setGeometry(rect());
    }
    if (m_eventDispatcher) {
        m_eventDispatcher->setGeometry(rect());
    }
    if (m_worldMapOverlay) {
        m_worldMapOverlay->setGeometry(rect());
    }
    if (m_teleportConfirmDialog) {
        m_teleportConfirmDialog->setGeometry(rect());
    }
    if (m_mainMenu) {
        m_mainMenu->setGeometry(rect());
    }
    if (m_playerSelect) {
        m_playerSelect->setGeometry(rect());
    }
    if (m_tutorial) {
        m_tutorial->setGeometry(rect());
    }
    if (m_ending) {
        m_ending->setGeometry(rect());
    }
    // 更新时间组件位置
    if (m_timeClock) {
        m_timeClock->move(20, 20);
    }
    if (m_calendar) {
        m_calendar->move(20, 100);
    }
    // 更新任务菜单位置
    if (m_questMenu) {
        m_questMenu->setGeometry((width() - 500) / 2, (height() - 600) / 2, 500, 600);
    }
    updateSettingsButtonPosition();
    updateBubblePositions();
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (!m_game) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_M && !event->isAutoRepeat()) {
        if (!m_eventDialogVisible)
            toggleWorldMapOverlay();
        event->accept();
        return;
    }

    if (m_questMenuVisible) {
        // 任务菜单打开时，只处理J键关闭，其他按键传递给任务菜单
        if (event->key() == Qt::Key_J && !event->isAutoRepeat()) {
            hideQuestMenu();
            event->accept();
            return;
        }
        // 其他按键传递给任务菜单处理
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_eventDialogVisible) {
        // 检查是否是反应力游戏或跑步游戏，如果是则传递按键
        if (m_eventDispatcher) {
            EventBase* currentEvent = EventFactory::instance()->currentEvent();
            if (currentEvent && currentEvent->getType() == EventType::MiniGame) {
                // 尝试转换为ReactionGame
                ReactionGame* reactionGame = qobject_cast<ReactionGame*>(currentEvent);
                if (reactionGame) {
                    reactionGame->handleKeyPress(event->key());
                    event->accept();
                    return;
                }
                
                // 尝试转换为RunGame
                RunGame* runGame = qobject_cast<RunGame*>(currentEvent);
                if (runGame) {
                    runGame->handleKeyPress(event->key());
                    event->accept();
                    return;
                }
                
                // 尝试转换为StrengthGame
                StrengthGame* strengthGame = qobject_cast<StrengthGame*>(currentEvent);
                if (strengthGame) {
                    strengthGame->handleKeyPress(event->key());
                    event->accept();
                    return;
                }
            }
        }
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_teleportConfirmVisible) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_worldMapVisible) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_P && !event->isAutoRepeat()) {
        togglePlayerStatsWindow();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_J && !event->isAutoRepeat()) {
        toggleQuestMenu();
        event->accept();
        return;
    }

    // 调试功能：按 E 键直接跳转到结束界面
    if (event->key() == Qt::Key_E && !event->isAutoRepeat()) {
        if (m_game && m_game->getPlayer() && !m_endingVisible) {
            showEnding();
            event->accept();
            return;
        }
    }

    Player* player = m_game->getPlayer();
    if (player) {
        player->handleKeyInput(event->key(), true);
    }

    QWidget::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    // 如果显示菜单或玩家选择界面，不处理游戏按键
    if (m_mainMenuVisible || m_playerSelectVisible || m_tutorialVisible || m_endingVisible) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (!m_game) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (event->key() == Qt::Key_M && !event->isAutoRepeat()) {
        event->accept();
        return;
    }

    if (m_questMenuVisible) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (m_eventDialogVisible) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (m_teleportConfirmVisible) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (m_worldMapVisible) {
        QWidget::keyReleaseEvent(event);
        return;
    }

    if (event->key() == Qt::Key_P && !event->isAutoRepeat()) {
        event->accept();
        return;
    }

    Player* player = m_game->getPlayer();
    if (player) {
        player->handleKeyInput(event->key(), false);
    }

    QWidget::keyReleaseEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    // 每次鼠标点击都播放点击音效
    playClickSound();
    
    // 如果显示菜单或玩家选择界面，不处理游戏鼠标事件
    if (m_mainMenuVisible || m_playerSelectVisible || m_tutorialVisible || m_endingVisible) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (!m_game) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (m_eventDialogVisible) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (m_teleportConfirmVisible) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (m_worldMapVisible) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 暂时保留接口，将来可以让玩家点击触发事件或菜单
    Player* player = m_game->getPlayer();
    if (player) {
        // 例如：根据 event->pos() 来触发游戏内事件
        // qDebug() << "Mouse clicked at:" << event->pos();
    }

    QWidget::mousePressEvent(event);
}

void MainWindow::togglePlayerStatsWindow()
{
    if (m_eventDialogVisible || m_worldMapVisible)
        return;

    if (!m_statsWindow) {
        m_statsWindow = new PlayerStatsWindow(this);
        m_statsWindow->setFocusPolicy(Qt::NoFocus);
        m_statsWindow->hide();
    }

    m_statsVisible = !m_statsVisible;

    if (m_statsVisible && m_game) {
        m_statsWindow->setPlayer(m_game->getPlayer());
        m_statsWindow->move(width() - m_statsWindow->width() - 20, 20);
        m_statsWindow->show();
        m_statsWindow->raise();
    } else {
        m_statsWindow->hide();
    }
}

void MainWindow::onGameEventTriggered(const MapEvent* ev)
{
    if (!ev) return;

    if (m_statsVisible && m_statsWindow) {
        m_statsWindow->hide();
        m_statsVisible = false;
    }

    if (m_questMenuVisible && m_questMenu) {
        m_questMenu->hide();
        m_questMenuVisible = false;
    }

    // 使用新的事件分发器
    if (!m_eventDispatcher) {
        m_eventDispatcher = new EventDispatcher(this);
        connect(m_eventDispatcher, &EventDispatcher::eventConfirmed,
                this, &MainWindow::onEventConfirmed);
        connect(m_eventDispatcher, &EventDispatcher::eventRejected,
                this, &MainWindow::onEventRejected);
        connect(m_eventDispatcher, &EventDispatcher::eventCompleted,
                this, &MainWindow::onEventCompleted);
    }

    m_eventDispatcher->setGeometry(rect());
    m_eventDispatcher->showEventConfirmation(ev);
    m_eventDialogVisible = true;
    update();
}

void MainWindow::onEventDialogAccepted()
{
    hideEventDialog();
    if (m_game)
        m_game->handleEventDialogClosed(true);
}

void MainWindow::onEventDialogRejected()
{
    hideEventDialog();
    if (m_game)
        m_game->handleEventDialogClosed(false);
}

void MainWindow::hideEventDialog()
{
    if (!m_eventDialogVisible || !m_eventDialog)
        return;

    m_eventDialog->hide();
    m_eventDialogVisible = false;
}

void MainWindow::toggleWorldMapOverlay()
{
    if (!m_game || m_eventDialogVisible)
        return;

    if (!m_worldMapOverlay) {
        m_worldMapOverlay = new WorldMapOverlay(this);
        m_worldMapOverlay->hide();
        connect(m_worldMapOverlay, &WorldMapOverlay::closed,
                this, &MainWindow::onWorldMapClosed);
        connect(m_worldMapOverlay, &WorldMapOverlay::mapJumpRequested,
                this, &MainWindow::onWorldMapJumpRequested);
        connect(m_worldMapOverlay, &WorldMapOverlay::mapJumpConfirmationRequested,
                this, &MainWindow::onWorldMapJumpConfirmationRequested);
    }

    if (m_worldMapVisible) {
        hideWorldMapOverlay();
        return;
    }

    Map* overview = m_game->getWorldMap();
    if (!overview) {
        qWarning() << "World overview map is not available.";
        return;
    }

    if (m_statsVisible && m_statsWindow) {
        m_statsWindow->hide();
        m_statsVisible = false;
    }

    m_worldMapOverlay->setGeometry(rect());
    m_worldMapOverlay->setWorldMap(overview);
    m_worldMapOverlay->setCurrentMapIndex(m_game->getCurrentMapIndex());
    m_worldMapOverlay->show();
    m_worldMapOverlay->raise();
    m_worldMapOverlay->setFocus();
    m_worldMapVisible = true;
    update();
}

void MainWindow::hideWorldMapOverlay()
{
    if (!m_worldMapVisible || !m_worldMapOverlay)
        return;

    m_worldMapOverlay->hide();
    m_worldMapVisible = false;
    update();
}

void MainWindow::onWorldMapClosed()
{
    hideWorldMapOverlay();
}

void MainWindow::onWorldMapJumpRequested(int mapIndex)
{
    if (!m_game) {
        hideWorldMapOverlay();
        return;
    }
    
    m_lastMapIndex = mapIndex;

    if (!m_game->changeMap(mapIndex)) {
        qWarning() << "Failed to change map to index" << mapIndex;
    }

    hideWorldMapOverlay();
}

void MainWindow::onWorldMapJumpConfirmationRequested(int mapIndex)
{
    if (!m_game) {
        return;
    }

    m_pendingTeleportMapIndex = mapIndex;

    if (!m_teleportConfirmDialog) {
        m_teleportConfirmDialog = new TeleportConfirmDialog(this);
        connect(m_teleportConfirmDialog, &TeleportConfirmDialog::accepted,
                this, &MainWindow::onTeleportConfirmed);
        connect(m_teleportConfirmDialog, &TeleportConfirmDialog::rejected,
                this, &MainWindow::onTeleportRejected);
    }

    m_teleportConfirmDialog->setMapIndex(mapIndex);
    m_teleportConfirmDialog->setGeometry(rect());
    m_teleportConfirmDialog->show();
    m_teleportConfirmDialog->raise();
    m_teleportConfirmDialog->setFocus();
    m_teleportConfirmVisible = true;
    update();
}

void MainWindow::onTeleportConfirmed()
{
    if (!m_game || m_pendingTeleportMapIndex < 0) {
        m_teleportConfirmVisible = false;
        if (m_teleportConfirmDialog) {
            m_teleportConfirmDialog->hide();
        }
        return;
    }
    
    m_lastMapIndex = m_pendingTeleportMapIndex;

    if (!m_game->changeMap(m_pendingTeleportMapIndex)) {
        qWarning() << "Failed to change map to index" << m_pendingTeleportMapIndex;
    }

    m_teleportConfirmVisible = false;
    m_pendingTeleportMapIndex = -1;
    if (m_teleportConfirmDialog) {
        m_teleportConfirmDialog->hide();
    }

    hideWorldMapOverlay();
    update();
}

void MainWindow::onTeleportRejected()
{
    m_teleportConfirmVisible = false;
    m_pendingTeleportMapIndex = -1;
    if (m_teleportConfirmDialog) {
        m_teleportConfirmDialog->hide();
    }
    // 停留在主地图界面，不关闭世界地图
    update();
}

void MainWindow::onStartGameClicked()
{
    playClickSound();
    hideMainMenu();
    showPlayerSelect();
}

void MainWindow::onExitClicked()
{
    playClickSound();
    close();
}

void MainWindow::onPlayerSelected(int playerIndex)
{
    if (!m_playerSelect) return;

    const QVector<PlayerInfo>& players = m_playerSelect->getPlayers();
    if (playerIndex < 0 || playerIndex >= players.size()) return;

    playClickSound();

    // 保存选中的玩家信息（在教程完成后使用）
    m_selectedPlayerIndex = playerIndex;
    const PlayerInfo& selectedPlayer = players[playerIndex];
    m_selectedPlayer = selectedPlayer;

    // 隐藏玩家选择界面，显示教程界面
    hidePlayerSelect();
    showTutorial();
    update();
}

void MainWindow::onPlayerSelectBackClicked()
{
    playClickSound();
    hidePlayerSelect();
    showMainMenu();
}

void MainWindow::showMainMenu()
{
    if (!m_mainMenu) return;
    m_mainMenu->setGeometry(rect());
    m_mainMenu->show();
    m_mainMenu->raise();
    m_mainMenuVisible = true;
    
    // 播放主菜单BGM
    playMenuBGM();
    
    update();
}

void MainWindow::hideMainMenu()
{
    if (!m_mainMenu || !m_mainMenuVisible) return;
    m_mainMenu->hide();
    m_mainMenuVisible = false;
    update();
}

void MainWindow::showPlayerSelect()
{
    if (!m_playerSelect) return;
    m_playerSelect->setGeometry(rect());
    m_playerSelect->show();
    m_playerSelect->raise();
    m_playerSelectVisible = true;
    
    // 播放主菜单BGM（玩家选择界面使用相同的BGM）
    playMenuBGM();
    
    update();
}

void MainWindow::hidePlayerSelect()
{
    if (!m_playerSelect || !m_playerSelectVisible) return;
    m_playerSelect->hide();
    m_playerSelectVisible = false;
    update();
}

void MainWindow::showTutorial()
{
    if (!m_tutorial) return;
    m_tutorial->setGeometry(rect());
    m_tutorial->show();
    m_tutorial->raise();
    m_tutorialVisible = true;
    
    // 继续播放主菜单BGM
    playMenuBGM();
    
    update();
}

void MainWindow::hideTutorial()
{
    if (!m_tutorial || !m_tutorialVisible) return;
    m_tutorial->hide();
    m_tutorialVisible = false;
    
    // 停止主菜单BGM（进入游戏）
    if (m_menuBGMPlayer && m_menuBGMPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_menuBGMPlayer->stop();
    }
    
    update();
}

void MainWindow::onTutorialStartGame()
{
    playClickSound();
    hideTutorial();
    startGameWithSelectedPlayer();
}

void MainWindow::onTutorialSkip()
{
    playClickSound();
    hideTutorial();
    startGameWithSelectedPlayer();
}

void MainWindow::startGameWithSelectedPlayer()
{
    if (m_selectedPlayerIndex < 0) return;
    
    // 初始化游戏并设置选中的玩家（默认从宿舍开始，索引1）
    initializeGameWithPlayer(1, m_selectedPlayer.idlePath, m_selectedPlayer.idleFrameCount,
                             m_selectedPlayer.walkPath, m_selectedPlayer.walkFrameCount);

    if (m_game) {
        connect(m_game, &Game::eventTriggered,
                this, &MainWindow::onGameEventTriggered);
    }
    
    update();
}

void MainWindow::checkAllTasksCompleted()
{
    if (!m_eventTimeConfig || !m_game || !m_game->getPlayer()) {
        return;
    }
    
    // 重新加载配置（确保使用最新配置）
    m_eventTimeConfig->reloadFromJson("data/events/event_times.json");
    
    // 获取任务进度
    const PlayerStats& stats = m_game->getPlayer()->getStats();
    const QMap<QString, int>& taskProgress = stats.task_progress;
    
    // 检查所有任务是否都已完成
    if (m_eventTimeConfig->areAllTasksCompleted(taskProgress)) {
        // 所有任务完成，显示结束界面
        showEnding();
    }
}

void MainWindow::showEnding()
{
    if (!m_ending || m_endingVisible) return;
    
    // 设置玩家统计信息
    if (m_game && m_game->getPlayer()) {
        PlayerStats& stats = m_game->getPlayer()->getStats();
        
        // 在显示结束界面之前，重新计算grade以确保显示最新值
        stats.calculateGrade();
        
        m_ending->setPlayerStats(
            stats.mastery,
            stats.strength,
            stats.spirit,
            stats.mood,
            stats.grade
        );
    }
    
    // 设置现实世界时间
    m_ending->setRealWorldTime();
    
    // 调用LLM生成个性化结语
    if (m_game && m_game->getPlayer()) {
        const PlayerStats& stats = m_game->getPlayer()->getStats();
        m_ending->generateEndingMessage(
            stats.mastery,
            stats.strength,
            stats.spirit,
            stats.mood,
            stats.grade
        );
    }
    
    m_ending->setGeometry(rect());
    m_ending->show();
    m_ending->raise();
    m_endingVisible = true;
    
    // 停止游戏BGM
    if (m_game) {
        m_game->stopBGM();
    }
    
    update();
}

void MainWindow::hideEnding()
{
    if (!m_ending || !m_endingVisible) return;
    m_ending->hide();
    m_endingVisible = false;
    update();
}

void MainWindow::onEndingReturnToMenu()
{
    playClickSound();
    hideEnding();
    
    // 清理游戏状态
    if (m_game) {
        m_game->stopBGM();
        // 可以在这里添加更多清理逻辑
    }
    
    // 返回主菜单
    showMainMenu();
}

void MainWindow::onEndingExit()
{
    playClickSound();
    close();
}

void MainWindow::initializeGameWithPlayer(int mapIndex, const QString& playerIdlePath, int playerIdleFrameCount,
                                          const QString& playerWalkPath, int playerWalkFrameCount)
{
    if (!m_game) {
        m_game = new Game(this);
    }

    // 通过索引初始化地图并设置玩家
    if (!m_game->initialize(mapIndex, playerIdlePath, playerIdleFrameCount,
                           playerWalkPath, playerWalkFrameCount)) {
        qWarning() << "Failed to initialize game/map at index" << mapIndex;
        return;
    }
    
    // 重新加载事件时间配置（确保使用最新的配置）
    if (m_eventTimeConfig) {
        if (m_eventTimeConfig->reloadFromJson("data/events/event_times.json")) {
            // qDebug() << "MainWindow: Event time config reloaded";
            // 重新设置为第一个事件的日期
            int firstMonth, firstDay;
            GameTimeSystem::TimePeriod firstPeriod;
            if (m_eventTimeConfig->getFirstEventTime(firstMonth, firstDay, firstPeriod)) {
                if (m_timeSystem) {
                    m_timeSystem->setTime(firstMonth, firstDay, firstPeriod);
                    // qDebug() << "MainWindow: Time reset to first event:" << firstMonth << "月" << firstDay << "日" << static_cast<int>(firstPeriod);
                }
            }
        } else {
            qWarning() << "MainWindow: Failed to reload event time config";
        }
    }
    
    // 设置时间系统和事件时间配置到Game类（用于事件时间检查）
    if (m_game && m_timeSystem) {
        m_game->setTimeSystem(m_timeSystem);
    }
    if (m_game && m_eventTimeConfig) {
        m_game->setEventTimeConfig(m_eventTimeConfig);
    }
    
    // 记录初始地图索引
    m_lastMapIndex = mapIndex;
    
    // 显示时钟和日历（游戏开始时显示）
    if (m_timeClock) {
        m_timeClock->show();
        m_timeClock->raise();
    }
    if (m_calendar) {
        m_calendar->show();
        m_calendar->raise();
    }
}

void MainWindow::onSettingsReturnToMenu()
{
    playClickSound();
    
    // 如果游戏正在运行，需要清理游戏状态
    if (m_game) {
        // 停止BGM
        if (m_game) {
            m_game->stopBGM();
        }
        // 可以在这里添加清理游戏状态的代码
        // 例如：保存游戏进度等
    }
    
    // 隐藏所有游戏相关界面
    if (m_statsWindow) m_statsWindow->hide();
    if (m_eventDialog) m_eventDialog->hide();
    if (m_worldMapOverlay) m_worldMapOverlay->hide();
    if (m_teleportConfirmDialog) m_teleportConfirmDialog->hide();
    
    m_statsVisible = false;
    m_eventDialogVisible = false;
    m_worldMapVisible = false;
    m_teleportConfirmVisible = false;
    
    // 显示主菜单
    showMainMenu();
}

void MainWindow::onSettingsExitGame()
{
    playClickSound();
    close();
}

void MainWindow::onMusicToggled(bool enabled)
{
    m_musicEnabled = enabled;
    
    if (enabled) {
        // 开启音乐：恢复BGM播放
        if (m_mainMenuVisible || m_playerSelectVisible || m_tutorialVisible || m_endingVisible) {
            playMenuBGM();
        } else if (m_game) {
            // 恢复游戏BGM
            int currentMapIndex = m_game->getCurrentMapIndex();
            if (currentMapIndex >= 0) {
                m_game->playBGMForMap(currentMapIndex);
            }
        }
        if (m_game) {
            m_game->setMusicEnabled(true);
        }
    } else {
        // 关闭音乐：停止所有BGM
        if (m_menuBGMPlayer && m_menuBGMPlayer->playbackState() == QMediaPlayer::PlayingState) {
            m_menuBGMPlayer->stop();
        }
        if (m_game) {
            m_game->setMusicEnabled(false);
        }
    }
}

void MainWindow::updateSettingsButtonPosition()
{
    if (!m_settingsButton) return;
    
    // 将按钮放在右上角，留出一些边距
    const int margin = 10;
    const int buttonSize = 40;
    m_settingsButton->move(width() - buttonSize - margin, margin);
    m_settingsButton->raise();
}

// === 新事件系统槽函数实现 ===

void MainWindow::onEventConfirmed(const MapEvent* ev)
{
    if (!ev || !m_game) return;
    
    // qDebug() << "MainWindow: Event confirmed, creating event instance";
    
    // 时间推进现在基于事件完成情况自动进行，不再需要地图切换标记
    
    // 事件已被确认并开始执行，清空 Game 中的 m_activeEvent
    // 这样玩家可以继续移动和对话，事件的实际执行由 EventDispatcher 管理
    if (m_game) {
        m_game->handleEventDialogClosed(true);
    }
    
    // 通过工厂创建事件实例
    EventBase* event = EventFactory::instance()->createEvent(ev);
    if (!event) {
        qWarning() << "Failed to create event instance";
        onEventRejected();
        return;
    }
    
    // 如果是对话事件，设置玩家对象并连接子事件信号
    if (event->getType() == EventType::Dialogue) {
        DialogueEvent* dialogueEvent = qobject_cast<DialogueEvent*>(event);
        if (dialogueEvent) {
            if (m_game && m_game->getPlayer()) {
                dialogueEvent->setPlayer(m_game->getPlayer());
                // qDebug() << "MainWindow: Player set for dialogue event";
            } else {
                qWarning() << "MainWindow: Cannot set player for dialogue event, game or player is null";
            }
            // 连接触发子事件的信号
            connect(dialogueEvent, &DialogueEvent::triggerSubEvent,
                    this, &MainWindow::onDialogueTriggerSubEvent);
        }
    }
    
    // 连接属性变化信号
    connect(event, &EventBase::attributeChanged,
            this, &MainWindow::onAttributeChanged);
    
    // 启动事件
    m_eventDispatcher->startEvent(event);
}

void MainWindow::onEventRejected()
{
    // qDebug() << "MainWindow: Event rejected";
    m_eventDialogVisible = false;
    
    // 清理所有属性变化气泡
    for (AttributeChangeBubble* bubble : m_attributeBubbles) {
        if (bubble) {
            bubble->deleteLater();
        }
    }
    m_attributeBubbles.clear();
    m_bubbleYOffset = 0;
    
    if (m_game) {
        m_game->handleEventDialogClosed(false);
    }
    
    update();
}

void MainWindow::onEventCompleted(EventResult result)
{
    // qDebug() << "=== MainWindow::onEventCompleted START ===";
    // qDebug() << "Event result:" << static_cast<int>(result);
    // qDebug() << "m_eventDialogVisible before:" << m_eventDialogVisible;
    // qDebug() << "m_game pointer:" << (void*)m_game;
    // qDebug() << "m_eventDispatcher pointer:" << (void*)m_eventDispatcher;
    
    // 在清空事件之前，先保存当前事件的信息（用于时间更新）
    QString savedCurrentPlot;
    QString savedCurrentDialogueFile;
    const MapEvent* savedActiveEvent = nullptr;
    if (m_game) {
        savedActiveEvent = m_game->getActiveEvent();
    }
    if (!savedActiveEvent) {
        EventBase* currentEvent = EventFactory::instance()->currentEvent();
        if (currentEvent) {
            savedActiveEvent = currentEvent->getMapEvent();
        }
    }
    if (savedActiveEvent) {
        for (const auto& prop : savedActiveEvent->props) {
            QString propKeyLower = prop.first.toLower();
            if (propKeyLower == "plot") {
                savedCurrentPlot = prop.second.toString();
            } else if (propKeyLower == "dialoguefile") {
                savedCurrentDialogueFile = prop.second.toString();
            }
        }
        // qDebug() << "MainWindow: Saved event info - plot:" << savedCurrentPlot << "dialogueFile:" << savedCurrentDialogueFile;
    }
    
    m_eventDialogVisible = false;
    // qDebug() << "m_eventDialogVisible set to false";
    
    // 清理所有属性变化气泡
    for (AttributeChangeBubble* bubble : m_attributeBubbles) {
        if (bubble) {
            bubble->deleteLater();
        }
    }
    m_attributeBubbles.clear();
    m_bubbleYOffset = 0;
    
    // 检查事件是否有任务进度更新
    // 只有在任务进度真正更新时（首次完成），才推进时间
    bool taskProgressUpdated = false;
    // qDebug() << "Checking for task progress updates...";
    if (m_game && m_game->getPlayer()) {
        // qDebug() << "Game and player are valid";
        EventBase* currentEvent = EventFactory::instance()->currentEvent();
        // qDebug() << "Current event pointer:" << (void*)currentEvent;
        if (currentEvent) {
            const MapEvent* mapEvent = currentEvent->getMapEvent();
            // qDebug() << "MapEvent pointer:" << (void*)mapEvent;
            if (mapEvent) {
                // 检查是否有 taskAdvance 属性（完成任务后版本号+1）
                auto taskAdvanceIt = mapEvent->props.find("taskAdvance");
                if (taskAdvanceIt != mapEvent->props.end()) {
                    QString taskId = taskAdvanceIt->second.toString();
                    if (!taskId.isEmpty()) {
                        // 获取更新前的版本
                        int oldVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                        // 更新任务进度
                        m_game->getPlayer()->getStats().advanceTaskProgress(taskId);
                        int newVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                        
                        // 只有在版本真正增加时，才标记为任务进度已更新
                        if (newVersion > oldVersion) {
                            taskProgressUpdated = true;
                            qDebug() << "MainWindow: Task" << taskId 
                                     << "progress advanced from version" << oldVersion 
                                     << "to version" << newVersion;
                            
                            // 检查是否是期中、期末或体测任务，如果是则计算成绩并更新grade
                            PlayerStats& stats = m_game->getPlayer()->getStats();
                            if (taskId == "classroom_PS_midterm" && stats.midtermScore < 0) {
                                // 期中考试完成，计算期中成绩
                                stats.midtermScore = stats.calculateMidtermScore();
                                qDebug() << "MainWindow: Midterm score calculated:" << stats.midtermScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            } else if (taskId == "classroom_Opt_final" && stats.finalScore < 0) {
                                // 期末考试完成，计算期末成绩
                                stats.finalScore = stats.calculateFinalScore();
                                qDebug() << "MainWindow: Final score calculated:" << stats.finalScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            } else if (taskId == "playground_test" && stats.fitnessScore < 0) {
                                // 体测完成，计算体测成绩
                                stats.fitnessScore = stats.calculateFitnessScore();
                                qDebug() << "MainWindow: Fitness score calculated:" << stats.fitnessScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            }
                        } else {
                            qDebug() << "MainWindow: Task" << taskId 
                                     << "progress not updated (already at version" << oldVersion << ")";
                        }
                        
                        // 更新任务菜单
                        if (m_questMenu) {
                            m_questMenu->updateQuests();
                        }
                    }
                }
                
                // 或者直接设置任务进度（taskProgress: "task1:2" 表示task1设为版本2）
                auto taskProgressIt = mapEvent->props.find("taskProgress");
                if (taskProgressIt != mapEvent->props.end()) {
                    QString taskProgressStr = taskProgressIt->second.toString();
                    // 格式："task1:2" 表示task1设为版本2
                    QStringList parts = taskProgressStr.split(":");
                    if (parts.size() == 2) {
                        QString taskId = parts[0].trimmed();
                        bool ok;
                        int targetVersion = parts[1].toInt(&ok);
                        if (ok) {
                            // 获取更新前的版本
                            int oldVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                            // 设置任务进度
                            m_game->getPlayer()->getStats().setTaskProgress(taskId, targetVersion);
                            
                            // 只有在版本真正增加时，才标记为任务进度已更新
                            if (targetVersion > oldVersion) {
                                taskProgressUpdated = true;
                            // qDebug() << "MainWindow: Task" << taskId 
                            //          << "progress set from version" << oldVersion 
                            //          << "to version" << targetVersion;
                            } else {
                            // qDebug() << "MainWindow: Task" << taskId 
                            //          << "progress not updated (already at version" << oldVersion 
                            //          << ", target was" << targetVersion << ")";
                            }
                            
                            // 更新任务菜单
                            if (m_questMenu) {
                                m_questMenu->updateQuests();
                            }
                        }
                    }
                }
            }
        }
    }
    
    // 事件已完成，确保 Game 状态已清理
    // 注意：m_activeEvent 在事件确认时就已经清空，这里主要是确保状态一致
    // qDebug() << "Cleaning up game state...";
    if (m_game) {
        // 由于在确认时已经调用了 handleEventDialogClosed，这里不再重复调用
        // 但如果还有其他需要清理的状态，可以在这里处理
        // qDebug() << "Game state cleanup completed";
    }
    
    // 只有在任务进度真正更新时（首次完成），才检查并更新时间
    if (taskProgressUpdated && m_timeSystem && m_eventTimeConfig && m_game && m_game->getPlayer()) {
        // 重新加载配置（确保使用最新配置）
        m_eventTimeConfig->reloadFromJson("data/events/event_times.json");
        
        // 获取当前时间
        int currentMonth = m_timeSystem->getCurrentMonth();
        int currentDay = m_timeSystem->getCurrentDay();
        GameTimeSystem::TimePeriod currentPeriod = m_timeSystem->getCurrentPeriod();
        
        // 获取任务进度
        const PlayerStats& stats = m_game->getPlayer()->getStats();
        const QMap<QString, int>& taskProgress = stats.task_progress;
        
        // 检查当前时间点的所有事件是否都已完成
        bool allCompleted = m_eventTimeConfig->areAllEventsCompletedAtTime(
            currentMonth, currentDay, currentPeriod, taskProgress);
        
        if (allCompleted) {
            // 当前时间点的所有事件都已完成，查找下一个有事件的时间点
            int nextMonth, nextDay;
            GameTimeSystem::TimePeriod nextPeriod;
            
            if (m_eventTimeConfig->getNextEventTimePoint(currentMonth, currentDay, currentPeriod,
                                                        nextMonth, nextDay, nextPeriod)) {
                // 找到下一个时间点，跳转过去
                m_timeSystem->setTime(nextMonth, nextDay, nextPeriod);
                
                QString periodStr;
                switch (nextPeriod) {
                    case GameTimeSystem::TimePeriod::Morning: periodStr = "Morning"; break;
                    case GameTimeSystem::TimePeriod::Afternoon: periodStr = "Afternoon"; break;
                    case GameTimeSystem::TimePeriod::Evening: periodStr = "Evening"; break;
                    case GameTimeSystem::TimePeriod::Night: periodStr = "Night"; break;
                }
                qDebug() << "MainWindow: All events at current time completed, advancing to next event time:"
                         << nextMonth << "月" << nextDay << "日" << periodStr;
            } else {
                // 没有找到下一个事件，检查是否所有任务都已完成
                checkAllTasksCompleted();
            }
        } else {
            // 当前时间点还有未完成的事件，不推进时间
            // qDebug() << "MainWindow: Not all events at current time completed, keeping current time";
        }
        
        updateTimeDisplay();
    } else if (!taskProgressUpdated) {
        // qDebug() << "Task progress not updated, skipping time advancement";
    }
    
    // 每次任务更新后都检查是否所有任务完成
    if (taskProgressUpdated) {
        checkAllTasksCompleted();
    }
    
    // qDebug() << "Calling update()...";
    update();
    // qDebug() << "=== MainWindow::onEventCompleted END ===";
}

void MainWindow::onDialogueTriggerSubEvent(const QString& eventType, const QMap<QString, QVariant>& eventProps)
{
    if (!m_eventDispatcher) {
        qWarning() << "MainWindow: EventDispatcher not initialized";
        return;
    }
    
    // qDebug() << "MainWindow: Triggering sub-event" << eventType << "with props:" << eventProps;
    
    // 找到当前正在进行的对话事件
    DialogueEvent* currentDialogue = nullptr;
    // 通过信号发送者获取对话事件
    currentDialogue = qobject_cast<DialogueEvent*>(sender());
    
    if (!currentDialogue) {
        qWarning() << "MainWindow: Could not find current dialogue event";
        return;
    }
    
    // 创建一个虚拟的 MapEvent 对象
    MapEvent virtualEvent;
    virtualEvent.type = "SubEvent";
    virtualEvent.position = QPointF(0, 0);
    virtualEvent.size = QSizeF(0, 0);
    virtualEvent.props["eventType"] = eventType;
    
    // 添加事件属性（包括从JSON读取的taskId和requiredTasks_vN）
    for (auto it = eventProps.begin(); it != eventProps.end(); ++it) {
        virtualEvent.props[it.key()] = it.value();
    }
    
    // 如果游戏存在，先进行版本选择（支持前置条件检查）
    const MapEvent* selectedEvent = &virtualEvent;
    if (m_game) {
        selectedEvent = m_game->selectEventVersion(&virtualEvent);
        if (!selectedEvent) {
            qWarning() << "MainWindow: Failed to select event version";
            return;
        }
        // qDebug() << "MainWindow: Event version selected, using version with props:" << selectedEvent->props;
    }
    
    // 通过工厂创建事件实例（使用选择后的版本）
    EventBase* subEvent = EventFactory::instance()->createEvent(selectedEvent);
    if (!subEvent) {
        qWarning() << "MainWindow: Failed to create sub-event" << eventType;
        return;
    }
    
    // qDebug() << "MainWindow: Created sub-event" << eventType
             //<< "message:" << (eventProps.contains("message") ? eventProps["message"].toString() : "N/A");
    
    // 设置当前事件（用于按键事件传递）
    EventFactory::instance()->setCurrentEvent(subEvent);
    
    // 如果是小游戏，设置玩家对象
    if (subEvent->getType() == EventType::MiniGame && m_game && m_game->getPlayer()) {
        // MiniGameBase 可能需要玩家对象，但当前实现可能不需要
        // 如果需要，可以在这里添加
    }
    
    // 连接属性变化信号
    connect(subEvent, &EventBase::attributeChanged,
            this, &MainWindow::onAttributeChanged);
    
    // 启动子事件（不通过 startEvent，避免触发完整清理）
    subEvent->start();
    
    // 获取子事件的 widget
    QWidget* subEventWidget = subEvent->getWidget();
    if (!subEventWidget) {
        qWarning() << "MainWindow: Sub-event has no widget";
        subEvent->deleteLater();
        return;
    }
    
    // 手动将子事件 widget 添加到堆栈（不通过 startEvent，避免连接 onEventFinished）
    if (m_eventDispatcher) {
        // qDebug() << "MainWindow: Adding sub-event widget to stack";
        m_eventDispatcher->addSubEventWidget(subEventWidget);
        // 确保 EventDispatcher 可见
        m_eventDispatcher->show();
        m_eventDispatcher->raise();
    } else {
        qWarning() << "MainWindow: EventDispatcher is null, cannot add sub-event widget";
    }
    
    // 连接事件完成信号，当子事件完成后继续对话
    connect(subEvent, &EventBase::eventFinished, this, [this, subEvent, subEventWidget, currentDialogue](EventResult result) {
        // qDebug() << "MainWindow: Sub-event finished, result:" << static_cast<int>(result);
        
        // 检查子事件是否有任务进度更新
        // 只有在任务进度真正更新时（首次完成），才推进时间
        bool subTaskProgressUpdated = false;
        if (m_game && m_game->getPlayer() && result == EventResult::Success) {
            const MapEvent* subEventMapEvent = subEvent->getMapEvent();
            if (subEventMapEvent) {
                // 检查是否有 taskAdvance 属性（完成任务后版本号+1）
                auto taskAdvanceIt = subEventMapEvent->props.find("taskAdvance");
                if (taskAdvanceIt != subEventMapEvent->props.end()) {
                    QString taskId = taskAdvanceIt->second.toString();
                    if (!taskId.isEmpty()) {
                        // 获取更新前的版本
                        int oldVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                        // 更新任务进度
                        m_game->getPlayer()->getStats().advanceTaskProgress(taskId);
                        int newVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                        
                        // 只有在版本真正增加时，才标记为任务进度已更新
                        if (newVersion > oldVersion) {
                            subTaskProgressUpdated = true;
                            // qDebug() << "MainWindow: Sub-event task" << taskId 
                                     //<< "progress advanced from version" << oldVersion
                                     //<< "to version" << newVersion;
                            
                            // 检查是否是期中、期末或体测任务，如果是则计算成绩并更新grade
                            PlayerStats& stats = m_game->getPlayer()->getStats();
                            if (taskId == "classroom_PS_midterm" && stats.midtermScore < 0) {
                                // 期中考试完成，计算期中成绩
                                stats.midtermScore = stats.calculateMidtermScore();
                                qDebug() << "MainWindow: Midterm score calculated:" << stats.midtermScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            } else if (taskId == "classroom_Opt_final" && stats.finalScore < 0) {
                                // 期末考试完成，计算期末成绩
                                stats.finalScore = stats.calculateFinalScore();
                                qDebug() << "MainWindow: Final score calculated:" << stats.finalScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            } else if (taskId == "playground_test" && stats.fitnessScore < 0) {
                                // 体测完成，计算体测成绩
                                stats.fitnessScore = stats.calculateFitnessScore();
                                qDebug() << "MainWindow: Fitness score calculated:" << stats.fitnessScore;
                                // 重新计算grade
                                stats.calculateGrade();
                                qDebug() << "MainWindow: Grade updated to:" << stats.grade;
                            }
                        } else {
                            // qDebug() << "MainWindow: Sub-event task" << taskId 
                                     //<< "progress not updated (already at version" << oldVersion << ")";
                        }
                        
                        // 更新任务菜单
                        if (m_questMenu) {
                            m_questMenu->updateQuests();
                        }
                    }
                }
                
                // 或者直接设置任务进度（taskProgress: "task1:2" 表示task1设为版本2）
                auto taskProgressIt = subEventMapEvent->props.find("taskProgress");
                if (taskProgressIt != subEventMapEvent->props.end()) {
                    QString taskProgressStr = taskProgressIt->second.toString();
                    // 格式："task1:2" 表示task1设为版本2
                    QStringList parts = taskProgressStr.split(":");
                    if (parts.size() == 2) {
                        QString taskId = parts[0].trimmed();
                        bool ok;
                        int targetVersion = parts[1].toInt(&ok);
                        if (ok) {
                            // 获取更新前的版本
                            int oldVersion = m_game->getPlayer()->getStats().getTaskProgress(taskId);
                            // 设置任务进度
                            m_game->getPlayer()->getStats().setTaskProgress(taskId, targetVersion);
                            
                            // 只有在版本真正增加时，才标记为任务进度已更新
                            if (targetVersion > oldVersion) {
                                subTaskProgressUpdated = true;
                                // qDebug() << "MainWindow: Sub-event task" << taskId 
                                         //<< "progress set from version" << oldVersion
                                         //<< "to version" << targetVersion;
                            } else {
                                // qDebug() << "MainWindow: Sub-event task" << taskId 
                                         //<< "progress not updated (already at version" << oldVersion
                                         //<< ", target was" << targetVersion << ")";
                            }
                            
                            // 更新任务菜单
                            if (m_questMenu) {
                                m_questMenu->updateQuests();
                            }
                        }
                    }
                }
            }
        }
        
        // 只有在子事件任务进度真正更新时，才检查并更新时间
        if (subTaskProgressUpdated && m_timeSystem && m_eventTimeConfig && m_game && m_game->getPlayer()) {
            // 重新加载配置（确保使用最新配置）
            m_eventTimeConfig->reloadFromJson("data/events/event_times.json");
            
            // 获取当前时间
            int currentMonth = m_timeSystem->getCurrentMonth();
            int currentDay = m_timeSystem->getCurrentDay();
            GameTimeSystem::TimePeriod currentPeriod = m_timeSystem->getCurrentPeriod();
            
            // 获取任务进度
            const PlayerStats& stats = m_game->getPlayer()->getStats();
            const QMap<QString, int>& taskProgress = stats.task_progress;
            
            // 检查当前时间点的所有事件是否都已完成
            bool allCompleted = m_eventTimeConfig->areAllEventsCompletedAtTime(
                currentMonth, currentDay, currentPeriod, taskProgress);
            
            if (allCompleted) {
                // 当前时间点的所有事件都已完成，查找下一个有事件的时间点
                int nextMonth, nextDay;
                GameTimeSystem::TimePeriod nextPeriod;
                
                if (m_eventTimeConfig->getNextEventTimePoint(currentMonth, currentDay, currentPeriod,
                                                            nextMonth, nextDay, nextPeriod)) {
                    // 找到下一个时间点，跳转过去
                    m_timeSystem->setTime(nextMonth, nextDay, nextPeriod);
                    
                    QString periodStr;
                    switch (nextPeriod) {
                        case GameTimeSystem::TimePeriod::Morning: periodStr = "Morning"; break;
                        case GameTimeSystem::TimePeriod::Afternoon: periodStr = "Afternoon"; break;
                        case GameTimeSystem::TimePeriod::Evening: periodStr = "Evening"; break;
                        case GameTimeSystem::TimePeriod::Night: periodStr = "Night"; break;
                    }
                    qDebug() << "MainWindow: Sub-event completed, all events at current time completed, advancing to next event time:"
                             << nextMonth << "月" << nextDay << "日" << periodStr;
            } else {
                // 没有找到下一个事件，检查是否所有任务都已完成
                checkAllTasksCompleted();
            }
        }
        
        // 更新主窗口的时间显示
        updateTimeDisplay();
    } else if (!subTaskProgressUpdated) {
        // qDebug() << "Sub-event task progress not updated, skipping time advancement";
    }
    
    // 每次子任务更新后都检查是否所有任务完成
    if (subTaskProgressUpdated) {
        checkAllTasksCompleted();
    }
        
        // 清理当前事件（如果是子事件）
        if (EventFactory::instance()->currentEvent() == subEvent) {
            EventFactory::instance()->clearCurrentEvent();
        }
        
        // 只移除子事件的 widget，保留对话的 widget
        if (subEventWidget && m_eventDispatcher) {
            m_eventDispatcher->removeEventWidget(subEventWidget);
        }
        
        // 子事件完成后，继续对话
        if (currentDialogue) {
            // 延迟一点，确保子事件UI已经从堆栈中移除
            QTimer::singleShot(100, currentDialogue, [currentDialogue]() {
                if (currentDialogue) {
                    currentDialogue->onSubEventFinished();
                }
            });
        }
        
        // 删除子事件对象
        subEvent->deleteLater();
    });
}

void MainWindow::onAttributeChanged(const QString& attr, int delta)
{
    if (!m_game || !m_game->getPlayer()) return;
    
    PlayerStats& stats = m_game->getPlayer()->getStats();
    
    // 应用属性变化
    if (attr == "mastery") {
        stats.mastery += 0.5*delta;
        stats.mastery = qBound(0, stats.mastery, 100);  // 限制在0-100之间
    } else if (attr == "strength") {
        stats.strength += 0.5*delta;
        stats.strength = qBound(0, stats.strength, 100);
    } else if (attr == "spirit") {
        stats.spirit += 0.5*delta;
        stats.spirit = qBound(0, stats.spirit, 100);
    } else if (attr == "mood") {
        stats.mood += 0.5*delta;
        stats.mood = qBound(0, stats.mood, 100);
    } else if (attr == "grade") {
        // grade可以直接修改（某些剧情选项会直接影响grade）
        stats.grade += 0.5*delta;
        stats.grade = qBound(0, stats.grade, 100);
        // 显示grade变化气泡
        if (m_eventDialogVisible) {
            showAttributeChangeBubble("grade", delta);
        }
        // 更新状态窗口
        if (m_statsWindow && m_statsVisible) {
            m_statsWindow->updateStats();
        }
        return;
    }
    
    // qDebug() << "MainWindow: Applied attribute change:" << attr << delta;
    // qDebug() << "Current stats - mastery:" << stats.mastery << "strength:" << stats.strength 
             //<< "spirit:" << stats.spirit << "mood:" << stats.mood << "grade:" << stats.grade;
    
    // 显示属性变化气泡（仅在剧情进行时显示，即事件对话框可见时）
    if (m_eventDialogVisible) {
        showAttributeChangeBubble(attr, delta);
    }
    
    // 更新状态窗口（如果显示）
    if (m_statsWindow && m_statsVisible) {
        m_statsWindow->updateStats();
    }
}

void MainWindow::showAttributeChangeBubble(const QString& attr, int delta)
{
    // 创建新的气泡
    AttributeChangeBubble* bubble = new AttributeChangeBubble(attr, delta, this);
    
    // 计算气泡位置（右上角，多个气泡堆叠显示）
    const int margin = 20;
    const int bubbleHeight = 80;
    const int bubbleSpacing = 10;
    
    // 计算当前气泡的Y位置（从顶部开始，每个气泡向下偏移）
    int yPos = margin + m_bubbleYOffset;
    
    // 设置气泡位置
    bubble->move(width() - bubble->width() - margin, yPos);
    
    // 连接气泡完成信号，用于清理
    connect(bubble, &AttributeChangeBubble::finished, this, [this, bubble]() {
        m_attributeBubbles.removeAll(bubble);
        // 重新计算所有气泡的位置
        updateBubblePositions();
    });
    
    // 添加到列表
    m_attributeBubbles.append(bubble);
    
    // 更新Y偏移量，为下一个气泡预留空间
    m_bubbleYOffset += bubbleHeight + bubbleSpacing;
    
    // 显示气泡
    bubble->showBubble();
    bubble->raise();
}

void MainWindow::updateBubblePositions()
{
    // 重新计算所有气泡的位置
    m_bubbleYOffset = 0;
    const int margin = 20;
    const int bubbleHeight = 80;
    const int bubbleSpacing = 10;
    
    for (AttributeChangeBubble* bubble : m_attributeBubbles) {
        if (bubble && bubble->isVisible()) {
            int yPos = margin + m_bubbleYOffset;
            bubble->move(width() - bubble->width() - margin, yPos);
            m_bubbleYOffset += bubbleHeight + bubbleSpacing;
        }
    }
}

void MainWindow::playClickSound()
{
    // 如果音乐已关闭，不播放音效
    if (!m_musicEnabled) {
        return;
    }
    
    if (!m_clickSoundPlayer || !m_clickSoundOutput) {
        return;
    }
    
    // 检查文件是否存在
    if (!QFile::exists(SFX_CLICK_PATH)) {
        qWarning() << "Click sound file not found:" << SFX_CLICK_PATH;
        return;
    }
    
    // 如果正在播放，先停止
    if (m_clickSoundPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_clickSoundPlayer->stop();
    }
    
    // 设置并播放音效
    m_clickSoundPlayer->setSource(QUrl::fromLocalFile(SFX_CLICK_PATH));
    m_clickSoundPlayer->play();
}

void MainWindow::playMenuBGM()
{
    // 如果音乐已关闭，不播放BGM
    if (!m_musicEnabled) {
        return;
    }
    
    if (!m_menuBGMPlayer || !m_menuBGMOutput) {
        return;
    }
    
    // 检查文件是否存在
    if (!QFile::exists(BGM_MAIN_MENU_PATH)) {
        qWarning() << "Main menu BGM file not found:" << BGM_MAIN_MENU_PATH;
        return;
    }
    
    // 如果已经在播放主菜单BGM，则继续播放
    if (m_menuBGMPlayer->source().toString() == QUrl::fromLocalFile(BGM_MAIN_MENU_PATH).toString() &&
        m_menuBGMPlayer->playbackState() == QMediaPlayer::PlayingState) {
        return;
    }
    
    // 停止当前播放
    if (m_menuBGMPlayer->playbackState() == QMediaPlayer::PlayingState) {
        m_menuBGMPlayer->stop();
    }
    
    // 设置并播放主菜单BGM
    m_menuBGMPlayer->setSource(QUrl::fromLocalFile(BGM_MAIN_MENU_PATH));
    m_menuBGMPlayer->play();
    
    // qDebug() << "Playing main menu BGM:" << BGM_MAIN_MENU_PATH;
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    // 捕获所有QPushButton的点击事件
    if (event->type() == QEvent::MouseButtonPress) {
        QPushButton* button = qobject_cast<QPushButton*>(obj);
        if (button) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                // 播放点击音效
                playClickSound();
            }
        }
    }
    
    // 继续正常的事件处理
    return QWidget::eventFilter(obj, event);
}

void MainWindow::setupTimeSystem() {
    // 创建时间系统
    m_timeSystem = new GameTimeSystem(this);
    m_timeSystem->reset();
    
    // 创建事件时间配置管理器
    m_eventTimeConfig = new EventTimeConfig(this);
    // 加载事件时间配置文件
    if (!m_eventTimeConfig->loadFromJson("data/events/event_times.json")) {
        qWarning() << "MainWindow: Failed to load event time config, events will not have time restrictions";
    } else {
        // 设置为第一个事件的日期
        int firstMonth, firstDay;
        GameTimeSystem::TimePeriod firstPeriod;
        if (m_eventTimeConfig->getFirstEventTime(firstMonth, firstDay, firstPeriod)) {
            m_timeSystem->setTime(firstMonth, firstDay, firstPeriod);
            // qDebug() << "MainWindow: Time initialized to first event:" << firstMonth << "月" << firstDay << "日" << static_cast<int>(firstPeriod);
        }
    }
    
    // 连接时间系统信号
    connect(m_timeSystem, &GameTimeSystem::periodChanged,
            this, &MainWindow::onTimePeriodChanged);
    connect(m_timeSystem, &GameTimeSystem::dayChanged,
            this, &MainWindow::onDayChanged);
    
    // 创建时钟组件（初始隐藏，只在游戏运行时显示）
    m_timeClock = new TimeClockWidget(this);
    m_timeClock->setParent(this);
    m_timeClock->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_timeClock->move(20, 20);
    m_timeClock->hide();  // 初始隐藏
    
    // 创建日历组件（初始隐藏，只在游戏运行时显示）
    m_calendar = new CalendarWidget(this);
    m_calendar->setParent(this);
    m_calendar->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_calendar->move(20, 100);  // 在时钟下方
    m_calendar->hide();  // 初始隐藏
    
    // 初始化显示
    updateTimeDisplay();
}

void MainWindow::updateTimeDisplay() {
    if (!m_timeSystem || !m_timeClock || !m_calendar) return;
    
    m_timeClock->updateTime(
        m_timeSystem->getCurrentPeriod(),
        m_timeSystem->getCurrentTimeString()
    );
    
    // 更新日历显示（需要月份和日期）
    m_calendar->updateDate(m_timeSystem->getCurrentMonth(), m_timeSystem->getCurrentDay());
}

void MainWindow::onTimePeriodChanged(GameTimeSystem::TimePeriod newPeriod) {
    Q_UNUSED(newPeriod);
    updateTimeDisplay();
}

void MainWindow::onDayChanged(int newDay) {
    Q_UNUSED(newDay);
    updateTimeDisplay();
}

void MainWindow::toggleQuestMenu()
{
    if (m_eventDialogVisible || m_worldMapVisible || m_teleportConfirmVisible)
        return;

    if (!m_questMenu) {
        m_questMenu = new QuestMenu(this);
        m_questMenu->setGeometry((width() - 500) / 2, (height() - 600) / 2, 500, 600);
        connect(m_questMenu, &QuestMenu::closed, this, &MainWindow::hideQuestMenu);
    }

    m_questMenuVisible = !m_questMenuVisible;

    if (m_questMenuVisible && m_game) {
        // 重新加载事件时间配置（确保使用最新配置）
        if (m_eventTimeConfig) {
            if (m_eventTimeConfig->reloadFromJson("data/events/event_times.json")) {
                // qDebug() << "MainWindow: Event time config reloaded when opening quest menu";
                // 如果时间系统存在，检查是否需要更新时间
                if (m_timeSystem) {
                    // 获取第一个事件的时间
                    int firstMonth, firstDay;
                    GameTimeSystem::TimePeriod firstPeriod;
                    if (m_eventTimeConfig->getFirstEventTime(firstMonth, firstDay, firstPeriod)) {
                        // 如果当前时间早于第一个事件的时间，则重置为第一个事件的时间
                        if (!m_timeSystem->isTimeReached(firstMonth, firstDay, firstPeriod)) {
                            m_timeSystem->setTime(firstMonth, firstDay, firstPeriod);
                            updateTimeDisplay();
                            qDebug() << "MainWindow: Time reset to first event:" << firstMonth << "月" << firstDay << "日";
                        }
                    }
                }
            }
        }
        
        m_questMenu->setPlayer(m_game->getPlayer());
        if (m_eventTimeConfig) {
            m_questMenu->setEventTimeConfig(m_eventTimeConfig);
        }
        m_questMenu->updateQuests();
        m_questMenu->setGeometry((width() - 500) / 2, (height() - 600) / 2, 500, 600);
        m_questMenu->show();
        m_questMenu->raise();
        m_questMenu->setFocus();  // 设置焦点以便接收按键事件
    } else {
        m_questMenu->hide();
    }
}

void MainWindow::hideQuestMenu()
{
    if (!m_questMenu || !m_questMenuVisible) return;
    m_questMenu->hide();
    m_questMenuVisible = false;
    update();
}
