#pragma once

#include <QWidget>
#include <QRectF>

class Map;
class QLabel;

class WorldMapOverlay : public QWidget {
    Q_OBJECT
public:
    explicit WorldMapOverlay(QWidget* parent = nullptr);

    void setWorldMap(Map* map);
    void setCurrentMapIndex(int index);

signals:
    void closed();
    void mapJumpRequested(int mapIndex);
    void mapJumpConfirmationRequested(int mapIndex);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    Map* m_worldMap = nullptr;
    int m_currentMapIndex = -1;
    QRectF m_mapRenderRect;
    float m_scaleX = 1.0f;
    float m_scaleY = 1.0f;

    void updateRenderRect();
    QPointF screenToWorld(const QPointF& pos) const;
};

