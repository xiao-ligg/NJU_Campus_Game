#include "rungame.h"
#include "../../ui/events/minigame/runwidget.h"
#include "../../map/map.h"
#include <QDebug>
#include <QTimer>
#include <Qt>
#include <cmath>

RunGame::RunGame(QObject* parent)
    : MiniGameBase(parent)
    , m_widget(nullptr)
    , m_isRunning(false)
    , m_expectingLeft(true)
    , m_gameTime(0.0f)
    , m_gameDuration(30.0f)
    , m_currentInterval(0.0f)
    , m_promptStartTime(0.0f)
    , m_promptDuration(0.3f)
    , m_promptActive(false)
    , m_totalDistance(0.0f)
    , m_correctHits(0)
    , m_totalHits(0)
    , m_perfectTimingCount(0)
    , m_minInterval(0.6f)
    , m_maxInterval(0.2f)
    , m_peakSpeedTime(0.4f)
    , m_fastSpeedDuration(0.6f)
{
}

RunGame::~RunGame() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void RunGame::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) return;
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type.isEmpty() ? "跑步小游戏" : mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    } else {
        m_description = "跟随节奏，交替按A和D键来跑步！";
    }
    
    // 读取游戏持续时间
    auto durationIt = mapEvent->props.find("gameDuration");
    if (durationIt != mapEvent->props.end()) {
        m_gameDuration = std::max(10.0f, std::min(60.0f, durationIt->second.toFloat()));
    }
    
    // 读取节奏参数
    auto minIntervalIt = mapEvent->props.find("minInterval");
    if (minIntervalIt != mapEvent->props.end()) {
        m_minInterval = std::max(0.2f, std::min(2.0f, minIntervalIt->second.toFloat()));
    }
    
    auto maxIntervalIt = mapEvent->props.find("maxInterval");
    if (maxIntervalIt != mapEvent->props.end()) {
        m_maxInterval = std::max(0.1f, std::min(1.0f, maxIntervalIt->second.toFloat()));
    }
    
    // 设置奖励
    m_winReward.attributeChanges["strength"] = 5;
    m_winReward.attributeChanges["spirit"] = 3;
    m_winReward.message = "跑步完成！你的体能得到了提升！";
    
    m_loseReward.attributeChanges["strength"] = 2;
    m_loseReward.message = "继续努力，多练习会更好！";
    
    // 计算预期总步数（根据节奏曲线估算）
    // 使用积分估算：从0到gameDuration，计算总步数
    float totalSteps = 0.0f;
    float timeStep = 0.1f;  // 每0.1秒计算一次
    for (float t = 0.0f; t < m_gameDuration; t += timeStep) {
        float progress = t / m_gameDuration;
        float interval = calculateInterval(progress);
        totalSteps += timeStep / interval;  // 在timeStep时间内，可以按多少次
    }
    m_expectedTotalSteps = totalSteps;
    
    // 计算基础每步距离
    // 要求：只有完美时机（timing=1.0）才能刚好到达终点，其他情况都到不了
    // 完美时机时，timing=1.0，每步距离 = baseStepDistance * (1.0 + 1.0 * 1.5) = baseStepDistance * 2.5
    // 总距离 = expectedTotalSteps * baseStepDistance * 2.5 = 1.0（刚好到终点）
    // 所以 baseStepDistance = 1.0 / (expectedTotalSteps * 2.5)
    // 这样，如果timing < 1.0，每步距离会更小，总距离 < 1.0，到不了终点
    m_baseStepDistance = 1.0f / (m_expectedTotalSteps * 2.5f);
    
    // // qDebug() << "RunGame initialized, duration:" << m_gameDuration
    //          << ", minInterval:" << m_minInterval
    //          << ", maxInterval:" << m_maxInterval
    //          << ", expectedTotalSteps:" << m_expectedTotalSteps
    //          << ", baseStepDistance:" << m_baseStepDistance;
}

void RunGame::start() {
    if (!m_widget) {
        m_widget = new RunWidget();
        connect(m_widget, &RunWidget::gameFinished, this, &RunGame::onGameFinished);
    }
    
    // 重置游戏状态
    m_isRunning = false;
    m_expectingLeft = true;
    m_gameTime = 0.0f;
    m_currentInterval = 0.0f;
    m_promptStartTime = 0.0f;
    m_promptActive = false;
    m_totalDistance = 0.0f;
    m_correctHits = 0;
    m_totalHits = 0;
    m_perfectTimingCount = 0;
    m_totalNormalizedDistance = 0.0f;
    
    if (m_widget) {
        m_widget->reset();
        m_widget->updateDistance(0.0f);
    }
    
    // 自动开始游戏（延迟一点，让UI有时间显示）
    QTimer::singleShot(500, this, [this]() {
        startGame();
    });
    
    // qDebug() << "RunGame started";
}

void RunGame::startGame() {
    if (!m_widget) return;
    
    m_isRunning = true;
    m_gameTime = 0.0f;
    m_expectingLeft = true;
    
    // 开始第一个提示
    startNextPrompt();
    
    if (m_widget) {
        m_widget->startGame();
    }
    
    // qDebug() << "RunGame: Game started";
}

void RunGame::update(float deltaTime) {
    if (!m_isRunning || !m_widget) return;
    
    m_gameTime += deltaTime;
    
    // 检查游戏是否结束
    if (m_gameTime >= m_gameDuration) {
        finishGame();
        return;
    }
    
    // 更新提示状态
    if (m_promptActive) {
        float elapsed = m_gameTime - m_promptStartTime;
        if (elapsed >= m_promptDuration) {
            // 提示时间结束，如果玩家还没按键，算作错误
            m_promptActive = false;
            if (m_widget) {
                // 清除当前提示（根据期望的按键方向）
                m_widget->setPromptActive(m_expectingLeft, false);
            }
        }
    }
    
    // 检查是否需要开始下一个提示
    if (!m_promptActive) {
        float elapsed = m_gameTime - m_promptStartTime;
        float progress = m_gameTime / m_gameDuration;
        float nextInterval = calculateInterval(progress);
        
        if (elapsed >= nextInterval) {
            startNextPrompt();
        }
    }
    
    // 更新UI
    if (m_widget) {
        float progress = m_gameTime / m_gameDuration;
        m_widget->updateProgress(progress);
        m_widget->updateDistance(m_totalDistance);
    }
}

void RunGame::handleKeyPress(int key) {
    if (!m_isRunning || !m_widget) return;
    
    bool isLeftKey = (key == Qt::Key_A);
    bool isRightKey = (key == Qt::Key_D);
    
    if (!isLeftKey && !isRightKey) {
        return;  // 不是A或D键，忽略
    }
    
    m_totalHits++;
    
    // 检查按键是否正确
    bool isCorrect = false;
    if (m_expectingLeft && isLeftKey) {
        isCorrect = true;
    } else if (!m_expectingLeft && isRightKey) {
        isCorrect = true;
    }
    
    if (isCorrect) {
        m_correctHits++;
        
        // 检查时机准确度
        float timing = checkKeyTiming(key);
        
        if (timing >= 0.9f) {
            m_perfectTimingCount++;
        }
        
        // 根据时机准确度计算距离增量（米）
        float distanceIncrement = 0.5f + timing * 1.5f;  // 基础0.5米 + 时机奖励最多1.5米
        m_totalDistance += distanceIncrement;
        
        // 计算归一化的移动距离（0-1，用于UI显示）
        // 完美时机时，timing=1.0，移动距离 = baseStepDistance * (1.0 + 1.0 * 1.5) = baseStepDistance * 2.5
        // 一般时机时，移动距离 = baseStepDistance * (1.0 + timing * 1.5)
        // 这样设计确保：只有完美时机才能刚好到终点，其他情况都到不了
        float normalizedDistance = m_baseStepDistance * (1.0f + timing * 1.5f);
        
        // 累计归一化距离
        m_totalNormalizedDistance += normalizedDistance;
        
        // 确保在游戏进行中不会超过1.0
        if (m_widget) {
            float currentX = m_widget->getRunnerPosition();
            
            // 如果累计距离达到或超过1.0，设置为1.0（正好到达终点）
            if (m_totalNormalizedDistance >= 1.0f) {
                normalizedDistance = 1.0f - currentX;
                m_totalNormalizedDistance = 1.0f;
            } else {
                // 如果当前位置加上移动距离超过1.0，限制到1.0
                float newX = currentX + normalizedDistance;
                if (newX > 1.0f) {
                    normalizedDistance = 1.0f - currentX;
                    m_totalNormalizedDistance = currentX + normalizedDistance;
                }
            }
        }
        
        // 更新动画
        if (m_widget) {
            m_widget->onCorrectKeyPress(isLeftKey, timing, normalizedDistance);
        }
        
        // 清除当前提示
        m_promptActive = false;
        if (m_widget) {
            m_widget->setPromptActive(m_expectingLeft, false);
        }
        
        // 切换到下一个提示
        m_expectingLeft = !m_expectingLeft;
        
        // 计算下一个提示的时间
        float progress = m_gameTime / m_gameDuration;
        m_currentInterval = calculateInterval(progress);
        m_promptStartTime = m_gameTime;
        
        // 延迟后开始下一个提示
        QTimer::singleShot(static_cast<int>(m_currentInterval * 1000), this, [this]() {
            if (m_isRunning) {
                startNextPrompt();
            }
        });
        
    } else {
        // 按键错误
        if (m_widget) {
            m_widget->onWrongKeyPress();
        }
    }
}

float RunGame::checkKeyTiming(int key) {
    if (!m_promptActive) {
        return 0.0f;  // 提示未激活，时机很差
    }
    
    float elapsed = m_gameTime - m_promptStartTime;
    float timing = 1.0f;
    
    // 计算时机准确度
    // 在提示开始后的前30%时间内为完美时机
    float perfectWindow = m_promptDuration * 0.3f;
    
    if (elapsed <= perfectWindow) {
        // 完美时机
        timing = 1.0f;
    } else if (elapsed <= m_promptDuration) {
        // 在提示窗口内，但不在完美窗口
        float lateRatio = (elapsed - perfectWindow) / (m_promptDuration - perfectWindow);
        timing = 1.0f - lateRatio * 0.5f;  // 最多减少50%
    } else {
        // 超出提示窗口
        timing = 0.3f;
    }
    
    return std::max(0.0f, std::min(1.0f, timing));
}

float RunGame::calculateInterval(float progress) {
    // 先慢后快再慢的节奏曲线，但增加快速节奏的持续时间
    // progress: 0 -> 1
    // 快速节奏持续 fastSpeedDuration 比例的时间（60%）
    // 加速阶段：前 (1 - fastSpeedDuration) / 2 = 20%
    // 快速阶段：中间 fastSpeedDuration = 60%
    // 减速阶段：后 (1 - fastSpeedDuration) / 2 = 20%
    
    float accelerationPhase = (1.0f - m_fastSpeedDuration) / 2.0f;  // 加速阶段比例（20%）
    float fastStartTime = accelerationPhase;  // 快速阶段开始时间（20%）
    float fastEndTime = fastStartTime + m_fastSpeedDuration;  // 快速阶段结束时间（80%）
    
    float interval;
    if (progress < fastStartTime) {
        // 加速阶段：从慢到快（前20%）
        float normalizedProgress = progress / fastStartTime;
        float curve = normalizedProgress * normalizedProgress;  // 二次曲线加速
        interval = m_minInterval + (m_maxInterval - m_minInterval) * curve;
    } else if (progress <= fastEndTime) {
        // 快速阶段：保持最快节奏（中间60%）
        interval = m_maxInterval;
    } else {
        // 减速阶段：从快到慢（后20%）
        float remainingProgress = (progress - fastEndTime) / (1.0f - fastEndTime);
        float curve = remainingProgress * remainingProgress;  // 二次曲线减速
        interval = m_maxInterval + (m_minInterval - m_maxInterval) * curve;
    }
    
    return interval;
}

void RunGame::startNextPrompt() {
    if (!m_isRunning) return;
    
    m_promptActive = true;
    m_promptStartTime = m_gameTime;
    
    if (m_widget) {
        m_widget->setPromptActive(m_expectingLeft, true);
    }
}

void RunGame::finishGame() {
    if (!m_isRunning) return;
    
    m_isRunning = false;
    
    // 计算最终得分
    float accuracy = m_totalHits > 0 ? (float)m_correctHits / m_totalHits : 0.0f;
    float perfectRatio = m_totalHits > 0 ? (float)m_perfectTimingCount / m_totalHits : 0.0f;
    
    // 根据累计的归一化距离决定是否到达终点
    // 如果累计距离达到或超过1.0，就设置为1.0（正好到达终点）
    if (m_widget) {
        float currentX = m_widget->getRunnerPosition();
        
        // 如果累计距离达到或超过1.0，设置为1.0
        if (m_totalNormalizedDistance >= 1.0f) {
            m_widget->setRunnerPosition(1.0f);
        } else {
            // 如果累计距离未达到1.0，保持在当前位置
            // 确保不超过1.0
            if (currentX > 1.0f) {
                m_widget->setRunnerPosition(1.0f);
            }
        }
    }
    
    // qDebug() << "RunGame: Game finished";
    // qDebug() << "  Total distance:" << m_totalDistance << "meters";
    // qDebug() << "  Accuracy:" << accuracy * 100.0f << "%";
    // qDebug() << "  Perfect timing:" << perfectRatio * 100.0f << "%";
    
    if (m_widget) {
        m_widget->showFinalResult(m_totalDistance, accuracy, perfectRatio);
    }
    
    // 根据表现判断胜负（可以设置阈值）
    bool won = m_totalDistance >= 20.0f;  // 至少跑20米算胜利
    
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

void RunGame::onGameFinished() {
    finishGame();
}

QWidget* RunGame::getWidget() {
    return m_widget;
}

