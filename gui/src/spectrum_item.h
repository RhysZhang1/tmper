#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QVariantList>
#include <QVector>

class SpectrumItem : public QQuickPaintedItem {
    Q_OBJECT

    Q_PROPERTY(QVariantList bars READ bars WRITE setBars NOTIFY barsChanged)
    Q_PROPERTY(QColor lowColor READ lowColor WRITE setLowColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor midColor READ midColor WRITE setMidColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor highColor READ highColor WRITE setHighColor NOTIFY colorsChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(qreal barRadius READ barRadius WRITE setBarRadius NOTIFY styleChanged)

public:
    explicit SpectrumItem(QQuickItem *parent = nullptr);

    QVariantList bars() const { return m_rawBars; }
    void setBars(const QVariantList &bars);

    QColor lowColor() const { return m_lowColor; }
    void setLowColor(const QColor &color);

    QColor midColor() const { return m_midColor; }
    void setMidColor(const QColor &color);

    QColor highColor() const { return m_highColor; }
    void setHighColor(const QColor &color);

    bool active() const { return m_active; }
    void setActive(bool active);

    qreal barRadius() const { return m_barRadius; }
    void setBarRadius(qreal radius);

    void paint(QPainter *painter) override;

signals:
    void barsChanged();
    void colorsChanged();
    void activeChanged();
    void styleChanged();

private slots:
    void onAnimationTick();

private:
    QVariantList m_rawBars;
    QVector<double> m_target;
    QVector<double> m_current;
    QVector<double> m_peaks;
    QVector<int> m_peakHold;

    QColor m_lowColor = QColor(QStringLiteral("#9ece6a"));
    QColor m_midColor = QColor(QStringLiteral("#7aa2f7"));
    QColor m_highColor = QColor(QStringLiteral("#bb9af7"));
    bool m_active = false;
    qreal m_barRadius = 3.0;
    QTimer m_animTimer;
};
