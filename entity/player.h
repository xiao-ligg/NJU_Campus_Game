#pragma once
#include <QObject>
#include <QGraphicsPixmapItem>
#include <QSet>
#include <QKeyEvent>
#include <QPointF>
#include <QTimer>
#include <vector>
#include <map>
#include <QString>
#include <QPixmap>
#include <QPainter>
#include <QSize>
#include <QMap>
#include "../CONSTANTS.h"

enum class PlayerStates {
    Idle, Walking, Running, Jumping, Falling, Dead
};


//mastery strength spirit mood -> grade
struct PlayerStats {
    int mastery = 50;      // 对课程的掌握程度
    int strength = 50;      // 身体素质
    int spirit = 50;        // 精神状态
    int mood = 50;         // 心情
    int grade = 0;         // 得分（由期中、期末、体测成绩按权值计算）
    
    // 考试成绩
    int midtermScore = -1;  // 期中成绩（-1表示未完成）
    int finalScore = -1;    // 期末成绩（-1表示未完成）
    int fitnessScore = -1;  // 体测成绩（-1表示未完成）
    
    // 任务进度：任务ID -> 版本号（0=版本0, 1=版本1, 2=版本2...）
    QMap<QString, int> task_progress;
    
    // 计算特定考试的成绩（基于当前属性）
    int calculateMidtermScore() const {
        // 期中考试主要看mastery和spirit
        return (mastery  + spirit * 20 +  10* mood) / 100;
    }
    
    int calculateFinalScore() const {
        // 期末考试主要看mastery，也考虑spirit和mood
        return (mastery * 80 + spirit * 20 + mood * 20) / 100;
    }
    
    int calculateFitnessScore() const {
        // 体测主要看strength，也考虑spirit
        return (strength * 80 + spirit * 20 +10*mood) / 100;
    }
    
    // 计算grade的方法（由期中、期末、体测成绩按权值计算）
    // 权值：期中30%，期末50%，体测20%
    void calculateGrade() {
        int totalWeight = 0;
        int weightedSum = 0;
        
        if (midtermScore >= 0) {
            weightedSum += midtermScore * 30;
            totalWeight += 30;
        }
        
        if (finalScore >= 0) {
            weightedSum += finalScore * 50;
            totalWeight += 50;
        }
        
        if (fitnessScore >= 0) {
            weightedSum += fitnessScore * 20;
            totalWeight += 20;
        }
        
        if (totalWeight > 0) {
            grade = weightedSum / totalWeight;
        } else {
            // 如果还没有任何考试成绩，grade保持为0
            grade = 0;
        }
    }
    
    // 任务进度辅助方法
    int getTaskProgress(const QString& taskId) const {
        return task_progress.value(taskId, 0);  // 默认版本0
    }
    
    void setTaskProgress(const QString& taskId, int version) {
        task_progress[taskId] = version;
    }
    
    void advanceTaskProgress(const QString& taskId) {
        task_progress[taskId] = task_progress.value(taskId, 0) + 1;  // 版本号+1
    }
};

class Player : public QObject, public QGraphicsPixmapItem {
    Q_OBJECT
public:
    explicit Player(QObject* parent = nullptr);
    ~Player() override = default;

    bool initialize(const QString& spritePath, int frameWidth, int frameHeight, int frameCount, PlayerStates state = PlayerStates::Idle);

    void update(float deltaTime);
    void draw(QPainter* painter, const QPointF& offset = QPointF(0.f, 0.f),
              float scaleX = 1.0f, float scaleY = 1.0f);

    void handleKeyInput(int key, bool pressed);
    void clearInputs();

    const PlayerStats& getStats() const { return m_stats; }
    PlayerStats& getStats() { return m_stats; }

    QPointF getPosition() const { return m_position; }
    void setPosition(const QPointF& pos) {
        m_position = pos;
        setPos(m_position);
    }
    QSize getSpriteSize() const { return m_spriteSize; }
    QPointF getFeetPosition() const;

    PlayerStates getState() const { return m_state; }
    void setState(PlayerStates state) { m_state = state; }

private:
    PlayerStats m_stats;
    QPointF m_position;
    QPointF m_previousPosition;
    PlayerStates m_state = PlayerStates::Idle;
    PlayerStates m_lastState = PlayerStates::Idle;
    QSet<int> m_pressedKeys;

    std::map<PlayerStates, std::vector<QPixmap>> m_animations;
    int m_currentFrame = 0;
    float m_frameTimer = 0.0f;
    float m_animationSpeed = PLAYER_ANIMATION_SPEED;
    QSize m_spriteSize {32,32};
    bool m_flipHorizontal = false;

    void updateMovement(float deltaTime);
    void updateAnimation(float deltaTime);
};
