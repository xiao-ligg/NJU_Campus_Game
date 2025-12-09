#include "luckygame.h"
#include "../../ui/events/minigame/luckywidget.h"
#include "../../map/map.h"
#include <QDebug>
#include <QRandomGenerator>
#include <QTimer>

LuckyGame::LuckyGame(QObject* parent)
    : MiniGameBase(parent)
    , m_widget(nullptr)
    , m_betAmount(0)
    , m_winRate(0.5f)
{
}

LuckyGame::~LuckyGame() {
    if (m_widget) {
        m_widget->deleteLater();
    }
}

void LuckyGame::initialize(const MapEvent* mapEvent) {
    if (!mapEvent) return;
    
    m_mapEvent = mapEvent;
    m_eventName = mapEvent->type.isEmpty() ? "幸运游戏" : mapEvent->type;
    
    // 从 props 读取配置
    auto descIt = mapEvent->props.find("description");
    if (descIt != mapEvent->props.end()) {
        m_description = descIt->second.toString();
    } else {
        m_description = "一个测试运气的小游戏！";
    }
    
    auto winRateIt = mapEvent->props.find("winRate");
    if (winRateIt != mapEvent->props.end()) {
        m_winRate = winRateIt->second.toFloat();
    }
    
    auto minBetIt = mapEvent->props.find("minBet");
    if (minBetIt != mapEvent->props.end()) {
        m_minBet = minBetIt->second.toInt();
    }
    
    auto maxBetIt = mapEvent->props.find("maxBet");
    if (maxBetIt != mapEvent->props.end()) {
        m_maxBet = maxBetIt->second.toInt();
    }
    
    // 设置奖励
    m_winReward.attributeChanges["mood"] = 0;  // 动态计算（获胜增加心情）
    m_winReward.message = "恭喜获胜！";
    
    m_loseReward.attributeChanges["mood"] = 0;  // 动态计算（失败降低心情）
    m_loseReward.attributeChanges["spirit"] = -5;  // 失败降低精神状态
    m_loseReward.message = "很遗憾，输了...";
    
    // qDebug() << "LuckyGame initialized, winRate:" << m_winRate;
}

void LuckyGame::start() {
    if (!m_widget) {
        m_widget = new LuckyWidget();
        connect(m_widget, &LuckyWidget::betPlaced,
                this, &LuckyGame::onBetPlaced);
        connect(m_widget, &LuckyWidget::playRequested,
                this, &LuckyGame::onPlayRequested);
    }
    
    m_widget->setBetRange(m_minBet, m_maxBet);
    m_widget->reset();
    
    // qDebug() << "LuckyGame started";
}

void LuckyGame::startGame() {
    start();
}

QWidget* LuckyGame::getWidget() {
    if (!m_widget) {
        start();
    }
    return m_widget;
}

void LuckyGame::placeBet(int amount) {
    if (amount < m_minBet || amount > m_maxBet) {
        qWarning() << "Invalid bet amount:" << amount;
        return;
    }
    
    m_betAmount = amount;
    // qDebug() << "Bet placed:" << m_betAmount;
}

void LuckyGame::play() {
    if (m_betAmount <= 0) {
        qWarning() << "No bet placed";
        return;
    }
    
    // 随机判断输赢
    float random = QRandomGenerator::global()->generateDouble();
    bool won = random < m_winRate;
    
    int payout = 0;
    if (won) {
        payout = m_betAmount * 2;  // 双倍奖励
        m_winReward.attributeChanges["mood"] = m_betAmount / 10;  // 获胜增加心情（根据赌注）
    } else {
        payout = 0;
        m_loseReward.attributeChanges["mood"] = -m_betAmount / 10;  // 失败降低心情（根据赌注）
    }
    
    // 显示结果
    if (m_widget) {
        m_widget->showResult(won, payout);
    }
    
    // qDebug() << "Play result: won=" << won << ", payout=" << payout;
    
    // 结束游戏（延迟触发，让玩家看到结果）
    QTimer::singleShot(2000, this, [this, won]() {
        endGame(won);
    });
}

void LuckyGame::onBetPlaced(int amount) {
    placeBet(amount);
}

void LuckyGame::onPlayRequested() {
    play();
}

