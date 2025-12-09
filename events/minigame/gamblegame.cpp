#include "gamblegame.h"
#include "../../ui/events/minigame/gamblewidget.h"
#include "../../map/map.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QTimer>
#include <algorithm>

GambleGame::GambleGame(QObject* parent)
    : MiniGameBase(parent)
    , m_widget(nullptr)
    , m_playerTotalScore(0)
    , m_aiTotalScore(0)
    , m_currentRound(1)
    , m_maxRounds(3)
    , m_playerRoundScore(0)
    , m_aiRoundScore(0)
    , m_playerRollsThisRound(0)
    , m_aiRollsThisRound(0)
    , m_isPlayerTurn(true)
    , m_isPlayerRoundActive(false)
    , m_isAiRoundActive(false)
    , m_aiAggressiveness(0.6f)
{
}

GambleGame::~GambleGame() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void GambleGame::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) return;
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type.isEmpty() ? "骰子游戏" : mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    } else {
        m_description = "策略与运气的骰子游戏！选择保还是搏？";
    }
    
    auto maxRoundsIt = mapEvent->props.find("maxRounds");
    if (maxRoundsIt != mapEvent->props.end()) {
        QVariant maxRoundsVar = maxRoundsIt->second;
        // 尝试多种方式转换
        if (maxRoundsVar.typeId() == QMetaType::Int || maxRoundsVar.typeId() == QMetaType::Double) {
            m_maxRounds = maxRoundsVar.toInt();
        } else {
            bool ok;
            int rounds = maxRoundsVar.toString().toInt(&ok);
            if (ok) {
                m_maxRounds = rounds;
            }
        }
        // qDebug() << "GambleGame: maxRounds set to" << m_maxRounds << "from" << maxRoundsVar.toString();
    } else {
        // qDebug() << "GambleGame: maxRounds not found in props, using default" << m_maxRounds;
    }
    
    auto aiAggressivenessIt = mapEvent->props.find("aiAggressiveness");
    if (aiAggressivenessIt != mapEvent->props.end()) {
        m_aiAggressiveness = std::max(0.0f, std::min(1.0f, aiAggressivenessIt->second.toFloat()));
    }
    
    // 设置奖励
    m_winReward.attributeChanges["mood"] = 10;
    m_winReward.message = "恭喜获胜！你的策略更胜一筹！";
    
    m_loseReward.attributeChanges["mood"] = -5;
    m_loseReward.attributeChanges["spirit"] = -3;
    m_loseReward.message = "很遗憾，这次运气不在你这边...";
    
    // qDebug() << "GambleGame initialized, maxRounds:" << m_maxRounds << ", aiAggressiveness:" << m_aiAggressiveness;
}

void GambleGame::start() {
    if (!m_widget) {
        m_widget = new GambleWidget();
        connect(m_widget, &GambleWidget::playerRollRequested,
                this, &GambleGame::onPlayerRollRequested);
        connect(m_widget, &GambleWidget::playerHoldRequested,
                this, &GambleGame::onPlayerHoldRequested);
        connect(m_widget, &GambleWidget::diceAnimationFinished,
                this, &GambleGame::onDiceAnimationFinished);
    }
    
    // 重置游戏状态
    m_playerTotalScore = 0;
    m_aiTotalScore = 0;
    m_currentRound = 1;
    m_playerRoundScore = 0;
    m_aiRoundScore = 0;
    m_playerRollsThisRound = 0;
    m_aiRollsThisRound = 0;
    m_isPlayerTurn = true;
    m_isPlayerRoundActive = false;
    m_isAiRoundActive = false;
    
    m_widget->reset();
    m_widget->updateScores(m_playerTotalScore, m_aiTotalScore, m_currentRound, m_maxRounds);
    m_widget->setPlayerTurn(true);
    
    // qDebug() << "GambleGame started";
}

void GambleGame::startGame() {
    start();
}

QWidget* GambleGame::getWidget() {
    return m_widget;
}

int GambleGame::rollDice() {
    return QRandomGenerator::global()->bounded(1, 7); // 1-6
}

void GambleGame::playerRoll() {
    if (!m_isPlayerTurn || m_isPlayerRoundActive || m_playerRollsThisRound >= 3) {
        return;
    }
    
    m_isPlayerRoundActive = true;
    m_playerRollsThisRound++;
    
    // 先确定骰子值，然后显示动画
    int diceValue = rollDice();
    if (m_widget) {
        m_widget->startDiceAnimation(true, diceValue);
    }
    
    // 保存骰子值，等动画完成后使用
    m_pendingDiceValue = diceValue;
}

void GambleGame::onDiceAnimationFinished() {
    // 使用之前确定的骰子值
    int diceValue = m_pendingDiceValue;
    
    if (m_isPlayerRoundActive) {
        // 玩家掷骰子结果
        if (diceValue == 1) {
            // 掷出1，本轮得分清零
            m_playerRoundScore = 0;
            m_isPlayerRoundActive = false;
            m_playerRollsThisRound = 0;
            
            if (m_widget) {
                m_widget->showDiceResult(true, diceValue, m_playerRoundScore, true);
                m_widget->setPlayerTurn(false);
            }
            
            // 玩家本轮结束，轮到AI
            QTimer::singleShot(1500, this, [this]() {
                m_isPlayerTurn = false;
                aiTurn();
            });
        } else {
            // 累加得分
            m_playerRoundScore += diceValue;
            
            if (m_widget) {
                bool canContinue = m_playerRollsThisRound < 3;
                m_widget->showDiceResult(true, diceValue, m_playerRoundScore, false);
                m_widget->setPlayerTurn(true);
                m_widget->enablePlayerActions(canContinue);
            }
            
            m_isPlayerRoundActive = false;
            
            // 如果已经掷了3次，自动停止
            if (m_playerRollsThisRound >= 3) {
                QTimer::singleShot(1000, this, [this]() {
                    playerHold();
                });
            }
        }
    } else if (m_isAiRoundActive) {
        // AI掷骰子结果
        if (diceValue == 1) {
            // 掷出1，本轮得分清零
            m_aiRoundScore = 0;
            m_isAiRoundActive = false;
            m_aiRollsThisRound = 0;
            
            if (m_widget) {
                m_widget->showDiceResult(false, diceValue, m_aiRoundScore, true);
            }
            
            // AI本轮结束，开始新轮或结束游戏
            QTimer::singleShot(1500, this, [this]() {
                finishRound();
            });
        } else {
            // 累加得分（注意：m_aiRollsThisRound在aiTurn()中已经增加了）
            m_aiRoundScore += diceValue;
            
            if (m_widget) {
                m_widget->showDiceResult(false, diceValue, m_aiRoundScore, false);
            }
            
            // 如果已经掷了3次，必须停止
            if (m_aiRollsThisRound >= 3) {
                m_isAiRoundActive = false;
                QTimer::singleShot(1000, this, [this]() {
                    finishRound();
                });
                return;
            }
            
            // AI决策：是否继续
            bool shouldContinue = aiShouldContinue(m_aiRoundScore, m_aiRollsThisRound, 
                                                   m_aiTotalScore, m_playerTotalScore);
            
            if (shouldContinue) {
                // 继续掷
                m_isAiRoundActive = false;  // 先重置状态，等待下次aiTurn()
                QTimer::singleShot(1000, this, [this]() {
                    aiTurn();
                });
            } else {
                // 停止
                m_isAiRoundActive = false;
                QTimer::singleShot(1000, this, [this]() {
                    finishRound();
                });
            }
        }
    }
}

void GambleGame::playerHold() {
    if (!m_isPlayerTurn || m_isPlayerRoundActive) {
        return;
    }
    
    // 玩家选择"保"，将本轮得分加入总分
    m_playerTotalScore += m_playerRoundScore;
    m_playerRoundScore = 0;
    m_playerRollsThisRound = 0;
    
    if (m_widget) {
        m_widget->updateScores(m_playerTotalScore, m_aiTotalScore, m_currentRound, m_maxRounds);
        m_widget->setPlayerTurn(false);
    }
    
    // 轮到AI
    m_isPlayerTurn = false;
    QTimer::singleShot(1000, this, [this]() {
        aiTurn();
    });
}

void GambleGame::aiTurn() {
    // 检查是否可以继续
    if (m_isPlayerTurn || m_aiRollsThisRound >= 3) {
        // qDebug() << "GambleGame: aiTurn() blocked - isPlayerTurn:" << m_isPlayerTurn << ", rolls:" << m_aiRollsThisRound;
        return;
    }
    
    // 如果AI回合还在进行中，不应该再次调用（这种情况不应该发生）
    if (m_isAiRoundActive) {
        qWarning() << "GambleGame: aiTurn() called while m_isAiRoundActive is true, this should not happen";
        return;
    }
    
    m_isAiRoundActive = true;
    m_aiRollsThisRound++;
    // qDebug() << "GambleGame: aiTurn() - starting roll" << m_aiRollsThisRound << "of 3";
    
    // 先确定骰子值，然后显示动画
    int diceValue = rollDice();
    if (m_widget) {
        m_widget->startDiceAnimation(false, diceValue);
    }
    
    // 保存骰子值，等动画完成后使用
    m_pendingDiceValue = diceValue;
}

bool GambleGame::aiShouldContinue(int currentRoundScore, int rollsThisRound, 
                                   int totalScore, int playerTotalScore) {
    // AI决策算法：平衡难度
    
    // 如果已经掷了3次，必须停止
    if (rollsThisRound >= 3) {
        return false;
    }
    
    // 如果本轮得分已经很高（>=15），倾向于停止
    if (currentRoundScore >= 15) {
        float stopChance = 0.7f - m_aiAggressiveness * 0.3f;
        return QRandomGenerator::global()->generateDouble() > stopChance;
    }
    
    // 如果本轮得分中等（8-14），根据激进程度和总分差决定
    if (currentRoundScore >= 8) {
        int scoreDiff = playerTotalScore - totalScore;
        
        // 如果落后，更激进
        if (scoreDiff > 10) {
            float continueChance = 0.4f + m_aiAggressiveness * 0.4f;
            return QRandomGenerator::global()->generateDouble() < continueChance;
        }
        
        // 如果领先，更保守
        if (scoreDiff < -10) {
            float continueChance = 0.2f + m_aiAggressiveness * 0.2f;
            return QRandomGenerator::global()->generateDouble() < continueChance;
        }
        
        // 分数接近，根据激进程度决定
        float continueChance = 0.3f + m_aiAggressiveness * 0.3f;
        return QRandomGenerator::global()->generateDouble() < continueChance;
    }
    
    // 如果本轮得分较低（<8），通常继续
    float continueChance = 0.5f + m_aiAggressiveness * 0.3f;
    return QRandomGenerator::global()->generateDouble() < continueChance;
}

void GambleGame::finishRound() {
    // AI本轮结束，将得分加入总分
    m_aiTotalScore += m_aiRoundScore;
    m_aiRoundScore = 0;
    m_aiRollsThisRound = 0;
    
    if (m_widget) {
        m_widget->updateScores(m_playerTotalScore, m_aiTotalScore, m_currentRound, m_maxRounds);
    }
    
    // qDebug() << "GambleGame: Round" << m_currentRound << "finished. Player:" << m_playerTotalScore << ", AI:" << m_aiTotalScore;
    
    // 检查是否所有轮次结束
    // 注意：当前轮次已经完成，如果当前轮次已经达到最大轮次，就结束游戏
    // 例如：3轮游戏，第3轮结束后，m_currentRound=3，3>=3为true，应该结束
    // qDebug() << "GambleGame: finishRound - currentRound:" << m_currentRound << ", maxRounds:" << m_maxRounds;
    if (m_currentRound >= m_maxRounds) {
        // 游戏结束
        // qDebug() << "GambleGame: All rounds finished, ending game";
        checkGameEnd();
    } else {
        // 开始新的一轮
        // qDebug() << "GambleGame: Starting new round" << (m_currentRound + 1);
        startNewRound();
    }
}

void GambleGame::startNewRound() {
    m_currentRound++;
    m_playerRoundScore = 0;
    m_aiRoundScore = 0;
    m_playerRollsThisRound = 0;
    m_aiRollsThisRound = 0;
    m_isPlayerTurn = true;
    m_isPlayerRoundActive = false;
    m_isAiRoundActive = false;
    
    // qDebug() << "GambleGame: Started round" << m_currentRound << "of" << m_maxRounds;
    
    if (m_widget) {
        m_widget->updateScores(m_playerTotalScore, m_aiTotalScore, m_currentRound, m_maxRounds);
        m_widget->setPlayerTurn(true);
        m_widget->enablePlayerActions(true);
    }
}

void GambleGame::checkGameEnd() {
    bool playerWon = m_playerTotalScore > m_aiTotalScore;
    
    if (m_widget) {
        m_widget->showFinalResult(playerWon, m_playerTotalScore, m_aiTotalScore);
    }
    
    // qDebug() << "Game ended. Player:" << m_playerTotalScore << ", AI:" << m_aiTotalScore;
    
    // 延迟结束游戏，让玩家看到结果
    QTimer::singleShot(3000, this, [this, playerWon]() {
        endGame(playerWon);
    });
}

void GambleGame::onPlayerRollRequested() {
    playerRoll();
}

void GambleGame::onPlayerHoldRequested() {
    playerHold();
}

