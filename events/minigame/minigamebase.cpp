#include "minigamebase.h"
#include <QDebug>

MiniGameBase::MiniGameBase(QObject* parent)
    : EventBase(parent)
    , m_difficulty(1)
{
}

void MiniGameBase::endGame(bool won) {
    if (won) {
        applyReward(m_winReward);
        emit gameWon();
        emit eventFinished(EventResult::Success);
    } else {
        applyReward(m_loseReward);
        emit gameLost();
        emit eventFinished(EventResult::Failure);
    }
    
    // qDebug() << "MiniGame ended, won:" << won;
}

void MiniGameBase::applyReward(const MiniGameReward& reward) {
    // 发射属性变化信号
    for (auto it = reward.attributeChanges.begin(); 
         it != reward.attributeChanges.end(); ++it) {
        emit attributeChanged(it.key(), it.value());
        // qDebug() << "Applied reward:" << it.key() << it.value();
    }
}

