/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SMART_GUIDES_H
#define GIGA_SMART_GUIDES_H

#include <QLineF>
#include <QRectF>
#include <QString>
#include <QVector>

#include "kis_types.h"
#include "kritaui_export.h"

class QPainter;
class QTransform;

/**
 * Giga Sketch: smart guides while moving or transforming (Photoshop habit).
 *
 * While a layer or selection is dragged, its left/center/right and
 * top/middle/bottom snap to the same lines of the canvas and of the other
 * visible layers when they come within a few screen pixels; a colored line shows
 * what it lines up with. Ctrl while dragging turns snapping off for the moment.
 * Used by the Move tool and the Transform tool (free transform, move).
 *
 * Targets are collected once at the start of a drag (interface thread): the
 * canvas plus the exact bounds of up to kMaxLayers visible layers that are not
 * being moved. Exact bounds are cached by Krita's paint devices; the moved layers
 * (and their groups) are skipped, and nothing is written, so this never waits
 * on the paint thread.
 */
namespace GigaSmartGuides
{
constexpr int kMaxLayers = 64;
constexpr qreal kSnapScreenPx = 6.0;

/// Preference, Preferences > General > Tools (config key gigaSmartGuides), default on.
KRITAUI_EXPORT bool enabled();
KRITAUI_EXPORT void setEnabled(bool on);

struct Targets {
    QRectF canvas;
    QVector<QRectF> rects; ///< canvas first, then other layers' bounds (image pixels)
    bool isEmpty() const { return rects.isEmpty(); }
};

struct Snap {
    QPointF offset;          ///< add this to the moving thing (image pixels)
    QVector<QLineF> lines;   ///< what it lines up with (image pixels)
    bool snappedX {false};
    bool snappedY {false};
};

/// Canvas + bounds of visible layers that are not in `moving` (or inside / around them).
KRITAUI_EXPORT Targets collect(KisImageSP image, const KisNodeList &moving);

/// Snap `moving` (image pixels) to `targets`. `threshold` in image pixels.
/// `allowX` / `allowY` = false keeps that axis unsnapped (Shift axis lock).
KRITAUI_EXPORT Snap snap(const QRectF &moving, const Targets &targets, qreal threshold,
                         bool allowX = true, bool allowY = true);

/// Whether snapping is on right now (preference and Ctrl not held).
KRITAUI_EXPORT bool activeNow();

/// Draw `snap.lines`; `imageToView` maps image pixels to the painter's coordinates.
KRITAUI_EXPORT void paintLines(QPainter &gc, const Snap &snap, const QTransform &imageToView);

/// A small dark rounded label with its top-left near `viewPos` (painter coordinates).
KRITAUI_EXPORT void paintLabel(QPainter &gc, const QPointF &viewPos, const QString &text);

/// "+12 px" / "−3 px" style text for an offset.
KRITAUI_EXPORT QString signedPx(qreal value);
}

#endif // GIGA_SMART_GUIDES_H
