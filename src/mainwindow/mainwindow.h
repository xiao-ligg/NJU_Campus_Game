#pragma once

#include <QWidget>
#include <QTimer>
#include <QSet>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QMediaPlayer>
#include <QAudioOutput>
#include "../core/game.h"
#include "../CONSTANTS.h"
#include "playerstatswindow.h"
#include "eventdialogoverlay.h"
#include "worldmapoverlay.h"
#include "teleportconfirmdialog.h"
#include "mainmenuoverlay.h"
#include "playerselectoverlay.h"
#include "tutorialoverlay.h"
#include "endingoverlay.h"
#include "settingsbutton.h"
#include "attributechangebubble.h"
#include "../../ui/events/eventdispatcher.h"
#include "timeclockwidget.h"
#include "calendarwidget.h"
#include "questmenu.h"
#include "../../core/gametimesystem.h"
#include "../../core/eventtimeconfig.h"

class MainWindow : public QWidget {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void gameLoop();
    void onGameEventTriggered(const MapEvent* ev);
    void onEventDialogAccepted();
    void onEventDialogRejected();
    void onWorldMapClosed();
    void onWorldMapJumpRequested(int mapIndex);
    void onWorldMapJumpConfirmationRequested(int mapIndex);
    void onTeleportConfirmed();
    void onTeleportRejected();
    void onStartGameClicked();
    void onExitClicked();
    void onPlayerSelected(int playerIndex);
    void onPlayerSelectBackClicked();
    void onTutorialStartGame();
    void onTutorialSkip();
    void startGameWithSelectedPlayer();
    void onEndingReturnToMenu();
    void onEndingExit();
    void onSettingsReturnToMenu();
    void onSettingsExitGame();
    void onMusicToggled(bool enabled);
    
    // 新事件系统槽函数
    void onEventConfirmed(const MapEvent* ev);
    void onEventRejected();
    void onEventCompleted(EventResult result);
    void onAttributeChanged(const QString& attr, int delta);
    void onDialogueTriggerSubEvent(const QString& eventType, const QMap<QString, QVariant>& eventProps);

private:
    Game* m_game = nullptr;
    QTimer m_timer;
    qint64 m_lastTime;
    PlayerStatsWindow* m_statsWindow = nullptr;
    EventDialogOverlay* m_eventDialog = nullptr;
    WorldMapOverlay* m_worldMapOverlay = nullptr;
    TeleportConfirmDialog* m_teleportConfirmDialog = nullptr;
    MainMenuOverlay* m_mainMenu = nullptr;
    PlayerSelectOverlay* m_playerSelect = nullptr;
    TutorialOverlay* m_tutorial = nullptr;
    EndingOverlay* m_ending = nullptr;
    SettingsButton* m_settingsButton = nullptr;
    EventDispatcher* m_eventDispatcher = nullptr;  // 新事件系统
    GameTimeSystem* m_timeSystem = nullptr;  // 时间系统
    EventTimeConfig* m_eventTimeConfig = nullptr;  // 事件时间配置
    TimeClockWidget* m_timeClock = nullptr;  // 时钟组件
    CalendarWidget* m_calendar = nullptr;    // 日历组件
    QuestMenu* m_questMenu = nullptr;        // 任务菜单
    bool m_statsVisible = false;
    bool m_eventDialogVisible = false;
    bool m_worldMapVisible = false;
    bool m_teleportConfirmVisible = false;
    bool m_mainMenuVisible = true;  // 初始显示主菜单
    bool m_playerSelectVisible = false;
    bool m_tutorialVisible = false;  // 教程界面可见性
    bool m_questMenuVisible = false;  // 任务菜单可见性
    bool m_endingVisible = false;  // 结束界面可见性
    int m_pendingTeleportMapIndex = -1;
    int m_lastMapIndex = -1;  // 记录上次地图索引，用于检测地图切换
    int m_selectedPlayerIndex = -1;  // 选中的玩家索引
    PlayerInfo m_selectedPlayer;  // 选中的玩家信息

    void initializeGame(int mapIndex = 0); // 支持通过索引选择地图
    void initializeGameWithPlayer(int mapIndex, const QString& playerIdlePath, int playerIdleFrameCount,
                                   const QString& playerWalkPath, int playerWalkFrameCount);
    void togglePlayerStatsWindow();
    void hideEventDialog();
    void toggleWorldMapOverlay();
    void hideWorldMapOverlay();
    void showMainMenu();
    void hideMainMenu();
    void showPlayerSelect();
    void hidePlayerSelect();
    void showTutorial();
    void hideTutorial();
    void showEnding();
    void hideEnding();
    void checkAllTasksCompleted();  // 检查所有任务是否完成
    void toggleQuestMenu();
    void hideQuestMenu();
    void updateSettingsButtonPosition();
    void showAttributeChangeBubble(const QString& attr, int delta);
    void updateBubblePositions();
    void playClickSound();  // 播放点击音效
    void playMenuBGM();     // 播放主菜单BGM
    void setupTimeSystem();  // 初始化时间系统
    void updateTimeDisplay();  // 更新时间显示
    void onTimePeriodChanged(GameTimeSystem::TimePeriod newPeriod);  // 时间段变化
    void onDayChanged(int newDay);  // 日期变化
    
    QList<AttributeChangeBubble*> m_attributeBubbles;  // 管理所有属性变化气泡
    int m_bubbleYOffset = 0;  // 气泡垂直偏移，用于堆叠显示
    
    // 音效播放器
    QMediaPlayer* m_clickSoundPlayer = nullptr;
    QAudioOutput* m_clickSoundOutput = nullptr;
    
    // 主菜单BGM播放器
    QMediaPlayer* m_menuBGMPlayer = nullptr;
    QAudioOutput* m_menuBGMOutput = nullptr;
    
    bool m_musicEnabled = true;  // 音乐开关状态（默认开启）
    
    bool eventFilter(QObject* obj, QEvent* event) override;  // 事件过滤器，用于捕获所有按钮点击
};
