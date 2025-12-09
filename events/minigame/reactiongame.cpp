#include "reactiongame.h"
#include "../../ui/events/minigame/reactionwidget.h"
#include "../../map/map.h"
#include "../../CONSTANTS.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QTimer>
#include <Qt>

ReactionGame::ReactionGame(QObject* parent)
    : MiniGameBase(parent)
    , m_widget(nullptr)
    , m_gameState(GameState::Waiting)
    , m_gameDuration(15.0f)
    , m_remainingTime(0.0f)
    , m_spawnInterval(1.5f)
    , m_spawnTimer(0.0f)
    , m_hasCurrentDirection(false)
    , m_directionSpawnTime(0.0f)
    , m_score(0)
    , m_correctCount(0)
    , m_wrongCount(0)
{
    initializeKeyMapping();
}

ReactionGame::~ReactionGame() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void ReactionGame::initializeKeyMapping() {
    // 映射WASD和方向键到方向
    m_keyToDirection[Qt::Key_W] = Direction::Up;
    m_keyToDirection[Qt::Key_Up] = Direction::Up;
    m_keyToDirection[Qt::Key_S] = Direction::Down;
    m_keyToDirection[Qt::Key_Down] = Direction::Down;
    m_keyToDirection[Qt::Key_A] = Direction::Left;
    m_keyToDirection[Qt::Key_Left] = Direction::Left;
    m_keyToDirection[Qt::Key_D] = Direction::Right;
    m_keyToDirection[Qt::Key_Right] = Direction::Right;
}

void ReactionGame::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) return;
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type.isEmpty() ? "反应力游戏" : mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    } else {
        m_description = "测试你的反应力！根据屏幕上的方向标记按下对应按键！";
    }
    
    // 读取游戏时长（秒）
    auto durationIt = mapEvent->props.find("gameDuration");
    if (durationIt != mapEvent->props.end()) {
        m_gameDuration = durationIt->second.toFloat();
        if (m_gameDuration <= 0) {
            m_gameDuration = 15.0f;  // 默认15秒
        }
    }
    
    // 读取生成间隔
    auto intervalIt = mapEvent->props.find("spawnInterval");
    if (intervalIt != mapEvent->props.end()) {
        m_spawnInterval = intervalIt->second.toFloat();
        if (m_spawnInterval <= 0) {
            m_spawnInterval = 1.5f;  // 默认1.5秒
        }
    }
    
    // qDebug() << "ReactionGame initialized, duration:" << m_gameDuration
             //<< "seconds, spawnInterval:" << m_spawnInterval;
}

void ReactionGame::start() {
    if (!m_widget) {
        m_widget = new ReactionWidget();
        connect(m_widget, &ReactionWidget::gameFinished,
                this, &ReactionGame::onGameFinished);
    }
    
    // 重置游戏状态
    m_gameState = GameState::Waiting;
    m_score = 0;
    m_correctCount = 0;
    m_wrongCount = 0;
    m_hasCurrentDirection = false;
    m_remainingTime = m_gameDuration;
    m_spawnTimer = 0.0f;
    
    m_widget->reset();
    m_widget->setGameDuration(m_gameDuration);
    m_widget->updateScore(m_score);
    m_widget->updateTime(m_remainingTime);
    
    // 自动开始游戏（延迟一点，让UI有时间显示）
    QTimer::singleShot(500, this, [this]() {
        startGame();
    });
    
    // qDebug() << "ReactionGame started";
}

void ReactionGame::startGame() {
    m_gameState = GameState::Playing;
    if (m_widget) {
        m_widget->startGame();
    }
    // qDebug() << "ReactionGame: Game started!";
}

QWidget* ReactionGame::getWidget() {
    return m_widget;
}

void ReactionGame::update(float deltaTime) {
    if (m_gameState != GameState::Playing) {
        return;
    }
    
    // 更新剩余时间
    m_remainingTime -= deltaTime;
    if (m_remainingTime <= 0.0f) {
        m_remainingTime = 0.0f;
        // 游戏结束
        m_gameState = GameState::Finished;
        if (m_widget) {
            m_widget->finishGame(m_score);
        }
        return;
    }
    
    // 更新UI
    if (m_widget) {
        m_widget->updateTime(m_remainingTime);
    }
    
    // 更新生成计时器
    m_spawnTimer += deltaTime;
    
    // 检查当前标记是否超时
    if (m_hasCurrentDirection) {
        // m_remainingTime是递减的，所以用spawnTime减去remainingTime得到已过时间
        float directionAge = m_directionSpawnTime - m_remainingTime;
        if (directionAge >= REACTION_GAME_DIRECTION_TIMEOUT) {
            // 超时，清除标记，不得分但不扣分，并准备生成下一个
            m_hasCurrentDirection = false;
            if (m_widget) {
                m_widget->showDirection(-1, false);
            }
            m_spawnTimer = 0.0f;  // 重置计时器，准备生成下一个
            // qDebug() << "ReactionGame: Direction timeout (" << REACTION_GAME_DIRECTION_TIMEOUT << " second), no score";
        }
    }
    
    // 如果没有当前标记，且间隔时间到了，生成新标记
    if (!m_hasCurrentDirection && m_spawnTimer >= m_spawnInterval) {
        spawnNewDirection();
        m_spawnTimer = 0.0f;
    }
}

void ReactionGame::spawnNewDirection() {
    // 确保没有未处理的标记（应该已经被超时逻辑清除）
    if (m_hasCurrentDirection) {
        m_hasCurrentDirection = false;
        if (m_widget) {
            m_widget->showDirection(-1, false);
        }
    }
    
    // 随机生成方向
    int random = QRandomGenerator::global()->bounded(4);
    m_currentDirection = static_cast<Direction>(random);
    m_hasCurrentDirection = true;
    m_directionSpawnTime = m_remainingTime;
    
    if (m_widget) {
        m_widget->showDirection(static_cast<int>(m_currentDirection), true);
    }
    
    // qDebug() << "ReactionGame: Spawned direction" << static_cast<int>(m_currentDirection) 
             //<< "at time" << m_remainingTime;
}

void ReactionGame::handleKeyPress(int key) {
    if (m_gameState != GameState::Playing || !m_hasCurrentDirection) {
        return;
    }
    
    // 检查是否已经超时
    float directionAge = m_directionSpawnTime - m_remainingTime;
    if (directionAge >= REACTION_GAME_DIRECTION_TIMEOUT) {
        // 已经超时，不处理按键
        m_hasCurrentDirection = false;
        if (m_widget) {
            m_widget->showDirection(-1, false);
        }
        // qDebug() << "ReactionGame: Key pressed but direction already timeout";
        return;
    }
    
    // 检查按键是否匹配
    bool correct = checkKeyMatch(key);
    
    if (correct) {
        // 计算反应时间（必须在超时时间内）
        float reactionTime = directionAge;
        if (reactionTime < 0) reactionTime = 0;
        if (reactionTime > REACTION_GAME_DIRECTION_TIMEOUT) {
            // 超过超时时间，不得分
            m_hasCurrentDirection = false;
            if (m_widget) {
                m_widget->showDirection(-1, false);
            }
            qDebug() << "ReactionGame: Correct but too slow (>" << REACTION_GAME_DIRECTION_TIMEOUT << "s), no score";
            return;
        }
        
        // 计算得分
        int points = calculateScore(reactionTime);
        m_score += points;
        m_correctCount++;
        
        // 清除当前标记
        m_hasCurrentDirection = false;
        m_spawnTimer = 0.0f;  // 重置计时器，准备生成下一个
        
        if (m_widget) {
            m_widget->showDirection(-1, false);
            m_widget->updateScore(m_score);  // 只更新总得分，不显示单次得分反馈
        }
        
        // qDebug() << "ReactionGame: Correct! Reaction time:" << reactionTime 
                 //<< "Score:" << points << "Total:" << m_score;
    } else {
        // 错误按键 - 清除标记，不得分，准备生成下一个
        m_hasCurrentDirection = false;
        m_spawnTimer = 0.0f;  // 重置计时器，准备生成下一个
        
        if (m_widget) {
            m_widget->showDirection(-1, false);
            // 不显示反馈
        }
        // qDebug() << "ReactionGame: Wrong key pressed, no score";
    }
}

bool ReactionGame::checkKeyMatch(int key) {
    if (!m_keyToDirection.contains(key)) {
        return false;
    }
    
    Direction pressedDirection = m_keyToDirection[key];
    return pressedDirection == m_currentDirection;
}

int ReactionGame::calculateScore(float reactionTime) {
    // 反应时间越短，得分越高
    // 每个箭头只出现REACTION_GAME_DIRECTION_TIMEOUT秒，必须在此时间内做出正确选择才能得分
    // 理想反应时间：0.05秒 = 100分
    // 最大反应时间：REACTION_GAME_DIRECTION_TIMEOUT = 20分
    // 超过超时时间 = 0分（不应该到达这里，因为已经检查过）
    
    float timeout = REACTION_GAME_DIRECTION_TIMEOUT;
    float quarter = timeout * 0.25f;
    float half = timeout * 0.5f;
    float threeQuarter = timeout * 0.75f;
    
    if (reactionTime <= quarter) {
        return 100;
    } else if (reactionTime <= half) {
        return 80;
    } else if (reactionTime <= threeQuarter) {
        return 60;
    } else if (reactionTime <= timeout * 0.9f) {
        return 40;
    } else if (reactionTime <= timeout) {
        return 20;
    } else {
        return 0;  // 超过超时时间不得分
    }
}

void ReactionGame::onGameFinished(int finalScore) {
    m_score = finalScore;
    calculateRewards(m_score);
    
    // 判断是否获胜（得分大于0）
    bool won = m_score > 0;
    
    // qDebug() << "ReactionGame finished, score:" << m_score 
             //<< "correct:" << m_correctCount << "wrong:" << m_wrongCount;
    
    // 延迟结束，让玩家看到结果
    QTimer::singleShot(2000, this, [this, won]() {
        endGame(won);
    });
}

void ReactionGame::calculateRewards(int score) {
    // 根据得分计算属性变化
    // 得分越高，属性提升越多
    // 调整后：玩家需要玩约3次才能让strength从50提升到60
    
    // 判断是否是高难度模式（生成间隔小于1.0秒）
    bool isHardMode = m_spawnInterval < 1.0f;
    
    // 基础奖励（即使得分低也有少量提升）
    int baseStrength = 1;
    int baseBodyHealth = 1;
    int baseMood = 1;
    
    // 高难度模式额外基础奖励
    if (isHardMode) {
        baseStrength += 1;
        baseBodyHealth += 1;
        baseMood += 1;
    }
    
    // 根据得分计算额外奖励
    // 普通模式：满分约1500分（15秒，每1.5秒一个，每个100分）
    // 高难度模式：满分约2500分（20秒，每0.8秒一个，每个100分）
    // 优秀：1000分以上（普通）/ 1500分以上（高难度）
    // 良好：500-1000分（普通）/ 1000-1500分（高难度）
    // 一般：200-500分（普通）/ 500-1000分（高难度）
    // 较差：200分以下（普通）/ 500分以下（高难度）
    
    int extraStrength = 0;
    int extraBodyHealth = 0;
    int extraMood = 0;
    
    // 根据难度调整得分阈值
    int excellentThreshold = isHardMode ? 1500 : 1000;
    int goodThreshold = isHardMode ? 1000 : 500;
    int normalThreshold = isHardMode ? 500 : 200;
    
    if (score >= excellentThreshold) {
        // 优秀
        extraStrength = isHardMode ? 6 : 4;  // 高难度模式奖励更高
        extraBodyHealth = isHardMode ? 5 : 3;
        extraMood = isHardMode ? 4 : 3;
        m_winReward.message = QString("太棒了！你的反应力非常出色！得分：%1").arg(score);
    } else if (score >= goodThreshold) {
        // 良好
        extraStrength = isHardMode ? 5 : 3;
        extraBodyHealth = isHardMode ? 4 : 2;
        extraMood = isHardMode ? 3 : 2;
        m_winReward.message = QString("不错的表现！得分：%1").arg(score);
    } else if (score >= normalThreshold) {
        // 一般
        extraStrength = isHardMode ? 3 : 2;
        extraBodyHealth = isHardMode ? 2 : 1;
        extraMood = isHardMode ? 2 : 1;
        m_winReward.message = QString("还可以，继续努力！得分：%1").arg(score);
    } else {
        // 较差
        extraStrength = isHardMode ? 2 : 1;
        extraBodyHealth = isHardMode ? 2 : 1;
        extraMood = isHardMode ? 1 : 0;
        m_winReward.message = QString("需要多练习！得分：%1").arg(score);
    }
    
    // 设置奖励
    // 普通模式：最高strength +5 (1+4)，最低strength +2 (1+1)
    // 高难度模式：最高strength +8 (2+6)，最低strength +4 (2+2)
    m_winReward.attributeChanges["strength"] = baseStrength + extraStrength;
    m_winReward.attributeChanges["bodyHealth"] = baseBodyHealth + extraBodyHealth;
    m_winReward.attributeChanges["mood"] = baseMood + extraMood;
    
    // 失败奖励（如果得分太低）
    m_loseReward.attributeChanges["mood"] = -1;
    m_loseReward.message = "运动需要坚持，不要放弃！";
}

