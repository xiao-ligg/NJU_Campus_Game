#include "Player.h"
#include <QPixmap>
#include <QDebug>
#include <Qt>
#include <QTransform>

Player::Player(QObject* parent)
    : QObject(parent)
    , QGraphicsPixmapItem(nullptr)
    , m_state(PlayerStates::Idle)
    , m_lastState(PlayerStates::Idle)
{
    m_position = QPointF(639,515);
    m_previousPosition = m_position;
    setPos(m_position);
}

bool Player::initialize(const QString& spritePath, int frameWidth, int frameHeight, int frameCount, PlayerStates state)
{
    QPixmap sheet(spritePath);
    if (sheet.isNull()) {
        // qDebug() << "Failed to load sprite:" << spritePath;
        return false;
    }

    std::vector<QPixmap> frames;
    for (int i = 0; i < frameCount; ++i) {
        QPixmap frame = sheet.copy(i*frameWidth,0,frameWidth,frameHeight);
        if (!frame.isNull()) frames.push_back(frame);
    }

    if (frames.empty()) {
        // qDebug() << "No valid frames extracted from sprite sheet";
        return false;
    }

    m_animations[state] = frames;
    m_state = state;
    m_lastState = state;
    setPixmap(frames[0]);
    m_currentFrame = 0;
    m_frameTimer = 0.0f;
    m_spriteSize = QSize(frameWidth, frameHeight);

    return true;
}

QPointF Player::getFeetPosition() const
{
    return m_position + QPointF(m_spriteSize.width() / 2.0f,
                                m_spriteSize.height());
}


void Player::draw(QPainter* painter, const QPointF& offset, float scaleX, float scaleY)
{
    //scaleX=scaleY=1;
    if (!painter) return;
    auto it = m_animations.find(m_state);
    if (it == m_animations.end() || it->second.empty()) return;

    const QPixmap& frame = it->second[m_currentFrame];
    const QPixmap* frameToDraw = &frame;
    QPixmap flippedFrame;
    // 如果之前向右移动过，在静止时也保持翻转
    if (m_flipHorizontal) {
        flippedFrame = frame.transformed(QTransform().scale(-1.0, 1.0));
        frameToDraw = &flippedFrame;
    }

    QPointF screenPos(
        m_position.x() * scaleX + offset.x(),
        m_position.y() * scaleY + offset.y()
        );

    QRectF targetRect(
        screenPos.x(),
        screenPos.y(),
        frame.width() * scaleX,
        frame.height() * scaleY
        );

    painter->drawPixmap(targetRect, *frameToDraw, frameToDraw->rect());
}

void Player::update(float deltaTime)
{
    m_previousPosition = m_position;
    updateMovement(deltaTime);

    if (m_state != m_lastState) {
        m_currentFrame = 0;
        m_frameTimer = 0.0f;

        auto it = m_animations.find(m_state);
        if (it != m_animations.end() && !it->second.empty()) {
            setPixmap(it->second[0]);
        }

        m_lastState = m_state;
    }

    updateAnimation(deltaTime);
}

void Player::handleKeyInput(int key, bool pressed)
{
    if (pressed) m_pressedKeys.insert(key);
    else m_pressedKeys.remove(key);
}

void Player::clearInputs()
{
    if (!m_pressedKeys.isEmpty()) {
        m_pressedKeys.clear();
    }
    m_state = PlayerStates::Idle;
    m_lastState = PlayerStates::Idle;
    m_currentFrame = 0;
    m_frameTimer = 0.0f;
}

void Player::updateMovement(float deltaTime)
{
    float dx = 0.0f, dy = 0.0f;
    bool isMoving = false;
    
    // 使用固定的移动速度
    float moveSpeed = PLAYER_MOVE_SPEED;

    if (m_pressedKeys.contains(Qt::Key_W)) { dy -= moveSpeed*deltaTime; isMoving = true; }
    if (m_pressedKeys.contains(Qt::Key_S)) { dy += moveSpeed*deltaTime; isMoving = true; }
    if (m_pressedKeys.contains(Qt::Key_A)) { dx -= moveSpeed*deltaTime; isMoving = true; }
    if (m_pressedKeys.contains(Qt::Key_D)) { dx += moveSpeed*deltaTime; isMoving = true; }

    if (isMoving) {
        m_state = PlayerStates::Walking;
        // 只有在有水平移动时才更新翻转状态
        if (dx > 0.0f) {
            m_flipHorizontal = true;  // 向右移动，翻转
        } else if (dx < 0.0f) {
            m_flipHorizontal = false; // 向左移动，恢复原始状态
        }
        // 如果 dx == 0（只上下移动），保持 m_flipHorizontal 不变
    } else {
        m_state = PlayerStates::Idle;
        // 保持之前的翻转状态，不重置为 false
    }

    m_position += QPointF(dx, dy); // 仅更新意图位置，Game 决定最终位置
}

void Player::updateAnimation(float deltaTime)
{
    auto it = m_animations.find(m_state);
    if (it == m_animations.end() || it->second.empty()) return;

    const auto& frames = it->second;
    if (m_currentFrame >= static_cast<int>(frames.size())) {
        m_currentFrame = 0;
    }

    m_frameTimer += deltaTime;
    float frameDuration = 1.0f/m_animationSpeed;

    if (m_frameTimer >= frameDuration) {
        m_frameTimer = 0.0f;
        m_currentFrame++;
        if (m_currentFrame >= (int)frames.size()) m_currentFrame = 0;
        setPixmap(frames[m_currentFrame]);
    }
}
