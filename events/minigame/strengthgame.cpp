#include "strengthgame.h"
#include "../../ui/events/minigame/strengthwidget.h"
#include "../../map/map.h"
#include <QDebug>
#include <QTimer>
#include <Qt>
#include <cmath>

StrengthGame::StrengthGame(QObject* parent)
    : MiniGameBase(parent)
    , m_widget(nullptr)
    , m_isRunning(false)
    , m_currentProgress(0.0f)
    , m_completedRounds(0)
    , m_targetRounds(3)
    , m_progressIncreasePerPress(0.05f)
    , m_progressDecayRate(0.3f)
    , m_minPressInterval(0.15f)
    , m_lastPressTime(0.0f)
    , m_totalPresses(0)
    , m_effectivePresses(0)
{
}

StrengthGame::~StrengthGame() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void StrengthGame::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) return;
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type.isEmpty() ? "力量训练" : mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    } else {
        m_description = "不断按H键来填满圆环！需要完成3轮！";
    }
    
    // 读取目标轮数
    auto roundsIt = mapEvent->props.find("targetRounds");
    if (roundsIt != mapEvent->props.end()) {
        m_targetRounds = std::max(1, std::min(10, roundsIt->second.toInt()));
    }
    
    // 读取进度参数（作为基础值）
    auto increaseIt = mapEvent->props.find("progressIncreasePerPress");
    if (increaseIt != mapEvent->props.end()) {
        m_baseProgressIncreasePerPress = std::max(0.01f, std::min(0.2f, increaseIt->second.toFloat()));
    }
    m_progressIncreasePerPress = m_baseProgressIncreasePerPress;
    
    auto decayIt = mapEvent->props.find("progressDecayRate");
    if (decayIt != mapEvent->props.end()) {
        m_baseProgressDecayRate = std::max(0.1f, std::min(1.0f, decayIt->second.toFloat()));
    }
    m_progressDecayRate = m_baseProgressDecayRate;
    
    auto intervalIt = mapEvent->props.find("minPressInterval");
    if (intervalIt != mapEvent->props.end()) {
        m_baseMinPressInterval = std::max(0.05f, std::min(0.5f, intervalIt->second.toFloat()));
    }
    m_minPressInterval = m_baseMinPressInterval;
    
    // 设置奖励
    m_winReward.attributeChanges["strength"] = 15;
    m_winReward.attributeChanges["bodyHealth"] = 10;
    m_winReward.attributeChanges["mentalHealth"] = 5;
    m_winReward.message = "力量训练完成！你的身体素质得到了提升！";
    
    m_loseReward.attributeChanges["strength"] = 5;
    m_loseReward.attributeChanges["bodyHealth"] = 3;
    m_loseReward.message = "继续努力，多练习会更好！";
    
    // // qDebug() << "StrengthGame initialized, targetRounds:" << m_targetRounds
    //          << ", progressIncreasePerPress:" << m_progressIncreasePerPress
    //          << ", progressDecayRate:" << m_progressDecayRate
    //          << ", minPressInterval:" << m_minPressInterval;
}

void StrengthGame::start() {
    if (m_widget) {
        m_widget->reset();
        m_widget->startGame();
    }
    
    // 延迟500ms后开始游戏
    QTimer::singleShot(500, this, [this]() {
        startGame();
    });
}

void StrengthGame::startGame() {
    m_isRunning = true;
    m_currentProgress = 0.0f;
    m_completedRounds = 0;
    m_gameTime = 0.0f;
    m_lastPressTime = -1.0f;  // 初始化为-1，表示还没有按键
    m_totalPresses = 0;
    m_effectivePresses = 0;
    
    // 重置难度参数为初始值
    m_progressIncreasePerPress = m_baseProgressIncreasePerPress;
    m_progressDecayRate = m_baseProgressDecayRate;
    m_minPressInterval = m_baseMinPressInterval;
    
    if (m_widget) {
        m_widget->updateProgress(m_currentProgress);
        m_widget->updateRounds(m_completedRounds, m_targetRounds);
    }
    
    // qDebug() << "StrengthGame started";
}

QWidget* StrengthGame::getWidget() {
    if (!m_widget) {
        m_widget = new StrengthWidget();
        connect(m_widget, &StrengthWidget::gameFinished, this, &StrengthGame::onGameFinished);
        connect(m_widget, &StrengthWidget::giveUpRequested, this, &StrengthGame::onGiveUp);
    }
    return m_widget;
}

void StrengthGame::update(float deltaTime) {
    if (!m_isRunning) return;
    
    m_gameTime += deltaTime;
    
    // 更新进度衰减
    // 如果距离上次按键时间超过最小间隔，开始衰减
    if (m_lastPressTime >= 0.0f) {  // 如果已经按过键
        float timeSinceLastPress = m_gameTime - m_lastPressTime;
        
        if (timeSinceLastPress > m_minPressInterval && m_currentProgress > 0.0f) {
            // 进度衰减
            float decayAmount = m_progressDecayRate * deltaTime;
            m_currentProgress = std::max(0.0f, m_currentProgress - decayAmount);
            
            if (m_widget) {
                m_widget->updateProgress(m_currentProgress);
            }
        }
    }
}

void StrengthGame::handleKeyPress(int key) {
    if (!m_isRunning) return;
    
    if (key != Qt::Key_H) return;
    
    float timeSinceLastPress = (m_lastPressTime >= 0.0f) ? (m_gameTime - m_lastPressTime) : 999.0f;
    
    m_totalPresses++;
    
    // 检查是否在有效间隔内
    bool isEffective = (timeSinceLastPress >= m_minPressInterval * 0.5f);  // 至少间隔一半时间才算有效
    
    if (isEffective) {
        m_effectivePresses++;
        
        // 增加进度
        m_currentProgress = std::min(1.0f, m_currentProgress + m_progressIncreasePerPress);
        
        // 检查是否填满圆环
        if (m_currentProgress >= 1.0f) {
            m_completedRounds++;
            m_currentProgress = 0.0f;  // 重置进度
            
            // 增加难度（除了最后一轮）
            if (m_completedRounds < m_targetRounds) {
                adjustDifficultyForRound();
            }
            
            if (m_widget) {
                m_widget->updateProgress(m_currentProgress);
                m_widget->updateRounds(m_completedRounds, m_targetRounds);
                m_widget->onRoundComplete(m_completedRounds);
            }
            
            // 检查是否完成所有轮数
            if (m_completedRounds >= m_targetRounds) {
                finishGame(false);
                return;
            }
        } else {
            if (m_widget) {
                m_widget->updateProgress(m_currentProgress);
                m_widget->onKeyPress();
            }
        }
    } else {
        // 按键太频繁，给予反馈但不增加进度
        if (m_widget) {
            m_widget->onKeyPressTooFast();
        }
    }
    
    m_lastPressTime = m_gameTime;
}

void StrengthGame::finishGame(bool isGiveUp) {
    if (!m_isRunning) return;
    
    m_isRunning = false;
    
    // 计算最终得分
    float efficiency = m_totalPresses > 0 ? (float)m_effectivePresses / m_totalPresses : 0.0f;
    
    // qDebug() << "StrengthGame: Game finished" << (isGiveUp ? "(Give Up)" : "");
    // qDebug() << "  Completed rounds:" << m_completedRounds;
    // qDebug() << "  Total presses:" << m_totalPresses;
    // qDebug() << "  Effective presses:" << m_effectivePresses;
    // qDebug() << "  Efficiency:" << efficiency * 100.0f << "%";
    
    if (m_widget) {
        m_widget->showFinalResult(m_completedRounds, m_totalPresses, efficiency);
    }
    
    // 如果是放弃，应用一半的奖励
    if (isGiveUp) {
        // 将奖励减半
        MiniGameReward halfReward;
        for (auto it = m_winReward.attributeChanges.begin(); 
             it != m_winReward.attributeChanges.end(); ++it) {
            halfReward.attributeChanges[it.key()] = it.value() / 2;
        }
        halfReward.message = "你放弃了训练，只获得了部分奖励。";
        
        // 应用一半奖励
        applyReward(halfReward);
        
        // 延迟3秒后再结束游戏
        QTimer::singleShot(3000, this, [this]() {
            emit gameLost();  // 放弃算失败
            endGame(false);
        });
    } else {
        // 根据表现判断胜负（完成所有轮数算胜利）
        bool won = m_completedRounds >= m_targetRounds;
        
        // 延迟3秒后再结束游戏，让玩家有时间查看得分
        QTimer::singleShot(3000, this, [this, won]() {
            if (won) {
                emit gameWon();
            } else {
                emit gameLost();
            }
            endGame(won);
        });
    }
}

void StrengthGame::onGameFinished() {
    // Widget 触发的游戏结束（如果需要）
    finishGame(false);
}

void StrengthGame::onGiveUp() {
    // 玩家选择放弃
    if (m_isRunning) {
        finishGame(true);
    }
}

void StrengthGame::adjustDifficultyForRound() {
    // 每完成一轮，难度递增（降低第三轮难度）：
    // 1. 衰减速度增加（但第三轮增幅较小）
    // 2. 每次按键增加进度减少（但第三轮减少幅度较小）
    // 3. 最小按键间隔减少（但第三轮减少幅度较小）
    
    // 使用更温和的难度曲线，第三轮不会太难
    float roundIndex = m_completedRounds;  // 0, 1, 2 (对应第1, 2, 3轮)
    float difficultyMultiplier;
    
    if (roundIndex == 0) {
        // 第2轮：1.3x
        difficultyMultiplier = 1.3f;
    } else if (roundIndex == 1) {
        // 第3轮：1.6x（之前是2.0x，现在降低）
        difficultyMultiplier = 1.6f;
    } else {
        // 后续轮次（如果有）：1.8x
        difficultyMultiplier = 1.8f;
    }
    
    // 增加衰减速度（让进度掉得更快）
    m_progressDecayRate = m_baseProgressDecayRate * difficultyMultiplier;
    
    // 减少每次按键增加的进度（需要更多按键）
    // 使用更温和的减少幅度
    float decreaseFactor;
    if (roundIndex == 0) {
        decreaseFactor = 0.85f;  // 第2轮：减少15%
    } else if (roundIndex == 1) {
        decreaseFactor = 0.75f;  // 第3轮：减少25%（之前是减少47%）
    } else {
        decreaseFactor = 0.65f;  // 后续轮次
    }
    m_progressIncreasePerPress = m_baseProgressIncreasePerPress * decreaseFactor;
    
    // 减少最小按键间隔（要求更快的按键频率）
    // 使用更温和的减少幅度
    float intervalFactor;
    if (roundIndex == 0) {
        intervalFactor = 0.85f;  // 第2轮：减少15%
    } else if (roundIndex == 1) {
        intervalFactor = 0.75f;  // 第3轮：减少25%（之前是减少54%）
    } else {
        intervalFactor = 0.65f;  // 后续轮次
    }
    m_minPressInterval = m_baseMinPressInterval * intervalFactor;
    
    // 确保最小值
    m_progressIncreasePerPress = std::max(0.01f, m_progressIncreasePerPress);
    m_progressDecayRate = std::min(2.0f, m_progressDecayRate);  // 最大衰减速度限制
    m_minPressInterval = std::max(0.05f, m_minPressInterval);
    
    // qDebug() << "StrengthGame: Difficulty adjusted for round" << (m_completedRounds + 1)
    //          << ", decayRate:" << m_progressDecayRate
    //          << ", increasePerPress:" << m_progressIncreasePerPress
    //          << ", minInterval:" << m_minPressInterval;
}

