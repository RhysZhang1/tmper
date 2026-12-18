#include "spectrum_item.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

SpectrumItem::SpectrumItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setOpaquePainting(false);

    m_animTimer.setInterval(16);
    connect(&m_animTimer, &QTimer::timeout, this, &SpectrumItem::onAnimationTick);
}

void SpectrumItem::setBars(const QVariantList &bars) {
    m_rawBars = bars;
    const int n = static_cast<int>(bars.size());
    if (m_target.size() != n) {
        m_target.fill(0.0, n);
        m_current.resize(n);
        m_peaks.resize(n);
        m_peakHold.resize(n);
    }
    for (int i = 0; i < n; ++i) {
        m_target[i] = qBound(0.0, bars.at(i).toDouble(), 1.0);
    }
    if (n > 0 && !m_animTimer.isActive()) {
        m_animTimer.start();
    }
    emit barsChanged();
    update();
}

void SpectrumItem::setLowColor(const QColor &color) {
    if (m_lowColor != color) {
        m_lowColor = color;
        emit colorsChanged();
        update();
    }
}

void SpectrumItem::setMidColor(const QColor &color) {
    if (m_midColor != color) {
        m_midColor = color;
        emit colorsChanged();
        update();
    }
}

void SpectrumItem::setHighColor(const QColor &color) {
    if (m_highColor != color) {
        m_highColor = color;
        emit colorsChanged();
        update();
    }
}

void SpectrumItem::setActive(bool active) {
    if (m_active != active) {
        m_active = active;
        if (!m_active && !m_target.isEmpty()) {
            m_target.fill(0.0);
            if (!m_animTimer.isActive()) {
                m_animTimer.start();
            }
        }
        emit activeChanged();
        update();
    }
}

void SpectrumItem::setBarRadius(qreal radius) {
    if (!qFuzzyCompare(m_barRadius, radius)) {
        m_barRadius = radius;
        emit styleChanged();
        update();
    }
}

void SpectrumItem::onAnimationTick() {
    bool moving = false;
    for (int i = 0; i < m_current.size(); ++i) {
        const double target = m_active ? m_target[i] : 0.0;
        const double cur = m_current[i];
        const double speed = (target > cur) ? 0.45 : 0.20;
        const double next = cur + (target - cur) * speed;
        m_current[i] = (next < 0.004 && target == 0.0) ? 0.0 : next;

        if (m_current[i] >= m_peaks[i]) {
            m_peaks[i] = m_current[i];
            m_peakHold[i] = 10;
        } else if (m_peakHold[i] > 0) {
            --m_peakHold[i];
        } else {
            m_peaks[i] = qMax(m_current[i], m_peaks[i] - 0.018);
        }

        if (m_current[i] > 0.004 || m_peaks[i] > 0.004 || qAbs(target - m_current[i]) > 0.004) {
            moving = true;
        }
    }

    if (!moving) {
        m_animTimer.stop();
    }
    update();
}

void SpectrumItem::paint(QPainter *painter) {
    const qreal w = width();
    const qreal h = height();
    if (w <= 2.0 || h <= 2.0) {
        return;
    }

    const int count = static_cast<int>(m_current.size());
    if (count == 0) {
        return;
    }

    painter->setRenderHint(QPainter::Antialiasing, true);

    const qreal gap = qBound(2.0, w / (count * 3.8), 6.0);
    const qreal totalGaps = gap * qMax(0, count - 1);
    const qreal barW = qMax(2.0, (w - totalGaps) / count);
    const qreal usedW = barW * count + totalGaps;
    const qreal startX = qMax(0.0, (w - usedW) * 0.5);
    const qreal radius = qMin(m_barRadius, barW * 0.45);

    QLinearGradient grad(0.0, h, 0.0, 0.0);
    grad.setColorAt(0.0, m_lowColor);
    grad.setColorAt(0.55, m_midColor);
    grad.setColorAt(1.0, m_highColor);

    for (int i = 0; i < count; ++i) {
        const qreal x = startX + i * (barW + gap);
        const qreal val = qBound(0.0, m_current[i], 1.0);
        const qreal barH = qMax(val > 0.005 ? 3.0 : 2.0, val * (h - 6.0));
        const qreal y = h - barH;

        QRectF rect(x, y, barW, barH);
        QPainterPath path;
        path.addRoundedRect(rect, radius, radius);
        if (val > 0.005) {
            painter->fillPath(path, grad);
        } else {
            QColor idle(m_lowColor);
            idle.setAlphaF(0.18);
            painter->fillPath(path, idle);
        }

        const qreal peak = qBound(0.0, m_peaks[i], 1.0);
        if (peak > val + 0.025 && peak > 0.02) {
            const qreal py = qMax(1.0, h - peak * (h - 6.0) - 2.0);
            QColor capColor = m_highColor;
            capColor.setAlphaF(0.85);
            painter->fillRect(QRectF(x, py, barW, 2.0), capColor);
        }
    }
}
