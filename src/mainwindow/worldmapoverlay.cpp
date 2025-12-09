#include "worldmapoverlay.h"

#include <QPainter>
#include <QMouseEvent>
#include <QFont>
#include <QVariant>

#include "../../map/map.h"

WorldMapOverlay::WorldMapOverlay(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setAutoFillBackground(false);
    hide();
}

void WorldMapOverlay::setWorldMap(Map* map)
{
    m_worldMap = map;
    update();
}

void WorldMapOverlay::setCurrentMapIndex(int index)
{
    m_currentMapIndex = index;
    update();
}

void WorldMapOverlay::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, 180));

    if (!m_worldMap) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, tr("No overview map loaded."));
        return;
    }

    updateRenderRect();

    QSize renderSize = m_mapRenderRect.size().toSize();
    if (renderSize.width() <= 0 || renderSize.height() <= 0) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, tr("Invalid overview map size."));
        return;
    }

    QImage buffer(renderSize, QImage::Format_ARGB32_Premultiplied);
    buffer.fill(Qt::transparent);

    QPainter bufferPainter(&buffer);
    m_worldMap->renderMap(&bufferPainter, QPointF(0, 0), m_mapRenderRect.size(), true);
    bufferPainter.end();

    painter.drawImage(m_mapRenderRect.topLeft(), buffer);

    painter.setPen(QColor(255, 255, 255, 200));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(m_mapRenderRect);

    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setPointSize(font.pointSize() + 1);
    painter.setFont(font);
    painter.drawText(QRectF(rect().left(), rect().bottom() - 60, rect().width(), 30),
                     Qt::AlignCenter,
                     tr("Click an event to travel. Press M to exit."));
}

void WorldMapOverlay::mousePressEvent(QMouseEvent* event)
{
    if (!m_worldMap) {
        emit closed();
        return;
    }

    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (!m_mapRenderRect.contains(event->pos())) {
        emit closed();
        return;
    }

    QPointF worldPos = screenToWorld(event->pos());
    const auto& events = m_worldMap->events();
    const float defaultRadius = static_cast<float>(m_worldMap->tileWidth());

    for (const auto& ev : events) {
        float radius = static_cast<float>(std::max(ev.size.width(), ev.size.height()));
        if (radius <= 0.f) radius = defaultRadius;

        float dx = worldPos.x() - ev.position.x();
        float dy = worldPos.y() - ev.position.y();
        if (dx * dx + dy * dy <= radius * radius) {
            auto it = ev.props.find("Sequence");
            if (it != ev.props.end()) {
                bool ok = false;
                int seq = it->second.toInt(&ok);
                if (ok) {
                    emit mapJumpConfirmationRequested(seq);
                    return;
                }
            }
        }
    }
}

void WorldMapOverlay::updateRenderRect()
{
    const int margin = 40;
    m_mapRenderRect = rect().adjusted(margin, margin, -margin, -margin - 50);
    if (!m_worldMap) {
        m_scaleX = m_scaleY = 1.f;
        return;
    }

    float mapPixelW = static_cast<float>(m_worldMap->widthInTiles() * m_worldMap->tileWidth());
    float mapPixelH = static_cast<float>(m_worldMap->heightInTiles() * m_worldMap->tileHeight());

    if (mapPixelW <= 0.f || mapPixelH <= 0.f) {
        m_scaleX = m_scaleY = 1.f;
        return;
    }

    m_scaleX = m_mapRenderRect.width() / mapPixelW;
    m_scaleY = m_mapRenderRect.height() / mapPixelH;
}

QPointF WorldMapOverlay::screenToWorld(const QPointF& pos) const
{
    QPointF rel = pos - m_mapRenderRect.topLeft();
    float worldX = rel.x() / (m_scaleX <= 0.f ? 1.f : m_scaleX);
    float worldY = rel.y() / (m_scaleY <= 0.f ? 1.f : m_scaleY);
    return QPointF(worldX, worldY);
}

