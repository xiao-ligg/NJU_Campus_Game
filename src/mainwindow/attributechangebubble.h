#pragma once

#include <QWidget>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QLabel>

class AttributeChangeBubble : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)

public:
    explicit AttributeChangeBubble(const QString& attributeName, int delta, QWidget* parent = nullptr);
    ~AttributeChangeBubble() override = default;

    qreal opacity() const { return m_opacity; }
    void setOpacity(qreal opacity);

    void showBubble();

signals:
    void finished();

private slots:
    void startFadeOut();

private:
    void setupUI();
    QString formatAttributeName(const QString& attr) const;
    QString formatDelta(int delta) const;

    QString m_attributeName;
    int m_delta;
    qreal m_opacity = 1.0;
    
    QLabel* m_textLabel = nullptr;
    QGraphicsOpacityEffect* m_opacityEffect = nullptr;
    QPropertyAnimation* m_fadeAnimation = nullptr;
    QTimer* m_displayTimer = nullptr;
    
    static constexpr int DISPLAY_DURATION_MS = 3000;  // 显示3秒
    static constexpr int FADE_DURATION_MS = 500;      // 淡出500毫秒
};

