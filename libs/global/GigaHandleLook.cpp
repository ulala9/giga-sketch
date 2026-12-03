/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaHandleLook.h"

#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <QTransform>
#include <QtMath>

#include <atomic>

namespace
{
std::atomic<bool> s_enabled {true};
} // namespace

bool GigaHandleLook::enabled()
{
    return s_enabled.load(std::memory_order_relaxed);
}

void GigaHandleLook::setEnabled(bool on)
{
    s_enabled.store(on, std::memory_order_relaxed);
}

QColor GigaHandleLook::accent()
{
    QColor c = QGuiApplication::palette().color(QPalette::Highlight);
    // A gray theme highlight would make the handles look disabled.
    if (c.saturation() < 40) c = QColor(56, 150, 255);
    return c;
}

QPainterPath GigaHandleLook::squareShape(const QPointF &center, qreal half, qreal angleRad)
{
    QPainterPath p;
    const qreal corner = qMax(1.5, half * 0.35);
    p.addRoundedRect(QRectF(-half, -half, 2 * half, 2 * half), corner, corner);
    QTransform t;
    t.translate(center.x(), center.y());
    if (!qFuzzyIsNull(angleRad)) t.rotateRadians(angleRad);
    return t.map(p);
}

QPainterPath GigaHandleLook::circleShape(const QPointF &center, qreal radius)
{
    QPainterPath p;
    p.addEllipse(center, radius, radius);
    return p;
}

void GigaHandleLook::paintHandle(QPainter *painter, const QPainterPath &shape, bool active)
{
    if (!painter) return;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const QColor acc = accent();

    // Soft dark rim so a white handle shows on a white picture.
    QPen rim(QColor(0, 0, 0, 110), 3.2);
    rim.setCosmetic(true);
    rim.setJoinStyle(Qt::RoundJoin);
    painter->setPen(rim);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(shape);

    QPen edge(active ? QColor(Qt::white) : acc, 1.4);
    edge.setCosmetic(true);
    edge.setJoinStyle(Qt::RoundJoin);
    painter->setPen(edge);
    painter->setBrush(active ? acc : QColor(Qt::white));
    painter->drawPath(shape);
    painter->restore();
}

void GigaHandleLook::paintFrame(QPainter *painter, const QPainterPath &path, qreal thickness)
{
    if (!painter) return;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    QPen under(QColor(0, 0, 0, 120), 3.0 * thickness);
    under.setCosmetic(true);
    under.setJoinStyle(Qt::RoundJoin);
    painter->setPen(under);
    painter->drawPath(path);
    QPen over(accent(), 1.25 * thickness);
    over.setCosmetic(true);
    over.setJoinStyle(Qt::RoundJoin);
    painter->setPen(over);
    painter->drawPath(path);
    painter->restore();
}
