/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_HANDLE_LOOK_H
#define GIGA_HANDLE_LOOK_H

#include "kritaglobal_export.h"

#include <QColor>
#include <QPainterPath>
#include <QPointF>

class QPainter;

/**
 * Giga Sketch: the look of on-canvas handles (Transform, Crop, shape and
 * gradient handles): filled, slightly rounded squares and round dots with a
 * soft dark rim, in white with an accent-colored edge (the active/hovered one
 * filled with the accent), and frames drawn as a thin accent line over a dark
 * one so they show on any picture. Same sizes and hit areas as Krita's, only
 * the drawing changes.
 *
 * Everything takes view (widget) coordinates. Lives in kritaglobal so the
 * shared KisHandlePainterHelper and the tool plugins can use it; the on/off
 * switch is set by the UI from Preferences > Display "Handle look"
 * (config key gigaHandleLook, default on).
 */
namespace GigaHandleLook
{
KRITAGLOBAL_EXPORT bool enabled();
KRITAGLOBAL_EXPORT void setEnabled(bool on);

/// The theme's accent (palette Highlight).
KRITAGLOBAL_EXPORT QColor accent();

/// A square handle of half-size `half` around `center`, turned by `angleRad`
/// (so it lines up with a rotated box). `active` = hovered/selected look.
KRITAGLOBAL_EXPORT QPainterPath squareShape(const QPointF &center, qreal half, qreal angleRad = 0.0);
KRITAGLOBAL_EXPORT QPainterPath circleShape(const QPointF &center, qreal radius);

/// Draws a handle shape: dark rim, fill, accent (or white when active) edge.
KRITAGLOBAL_EXPORT void paintHandle(QPainter *painter, const QPainterPath &shape, bool active = false);
/// Draws a frame / guide path: dark 3 px under a 1.25 px accent line.
KRITAGLOBAL_EXPORT void paintFrame(QPainter *painter, const QPainterPath &path, qreal thickness = 1.0);
}

#endif // GIGA_HANDLE_LOOK_H
