/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSmartGuides.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QSet>
#include <QTransform>

#include <klocalizedstring.h>

#include "kis_config.h"
#include "kis_group_layer.h"
#include "kis_image.h"
#include "kis_layer.h"
#include "kis_node.h"

namespace
{
const char kConfigKey[] = "gigaSmartGuides";

bool isInsideOrAround(KisNodeSP node, const QSet<KisNode *> &moving)
{
    // The node itself, or a group around it / inside it, is being moved.
    for (KisNodeSP n = node; n; n = n->parent()) {
        if (moving.contains(n.data())) return true;
    }
    return false;
}

void collectLeaves(KisNodeSP node, const QSet<KisNode *> &moving, QVector<QRectF> &out)
{
    for (KisNodeSP child = node->lastChild(); child && out.size() < GigaSmartGuides::kMaxLayers + 1;
         child = child->prevSibling()) {
        if (!child->visible()) continue;
        if (!qobject_cast<KisLayer *>(child.data())) continue; // masks: their layer counts
        if (qobject_cast<KisGroupLayer *>(child.data())) {
            // Skip a group that contains a moving layer as a whole, but look inside it.
            collectLeaves(child, moving, out);
            continue;
        }
        if (isInsideOrAround(child, moving)) continue;
        // A moving group above this layer?
        bool movingChild = false;
        Q_FOREACH (KisNode *m, moving) {
            for (KisNodeSP p = m; p; p = p->parent()) {
                if (p == child) { movingChild = true; break; }
            }
            if (movingChild) break;
        }
        if (movingChild) continue;
        const QRect r = child->exactBounds();
        if (!r.isEmpty()) out << QRectF(r);
    }
}

struct Best {
    qreal distance {std::numeric_limits<qreal>::max()};
    qreal delta {0};
    qreal value {0};      ///< the target line's coordinate
    QRectF target;
};

/// Positions along one axis: start, middle, end.
inline void edges(const QRectF &r, bool xAxis, qreal out[3])
{
    out[0] = xAxis ? r.left() : r.top();
    out[1] = xAxis ? r.center().x() : r.center().y();
    out[2] = xAxis ? r.right() : r.bottom();
}

Best bestFor(const QRectF &moving, const QVector<QRectF> &targets, bool xAxis, qreal threshold)
{
    Best best;
    qreal m[3];
    edges(moving, xAxis, m);
    for (const QRectF &t : targets) {
        qreal e[3];
        edges(t, xAxis, e);
        for (qreal mv : m) {
            for (qreal tv : e) {
                const qreal d = qAbs(tv - mv);
                if (d <= threshold && d < best.distance - 1e-6) {
                    best.distance = d;
                    best.delta = tv - mv;
                    best.value = tv;
                    best.target = t;
                }
            }
        }
    }
    return best;
}
} // namespace

bool GigaSmartGuides::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaSmartGuides::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

bool GigaSmartGuides::activeNow()
{
    return enabled() && !(QGuiApplication::queryKeyboardModifiers() & Qt::ControlModifier);
}

GigaSmartGuides::Targets GigaSmartGuides::collect(KisImageSP image, const KisNodeList &moving)
{
    Targets t;
    if (!image) return t;
    t.canvas = QRectF(image->bounds());
    t.rects << t.canvas;
    QSet<KisNode *> set;
    Q_FOREACH (KisNodeSP n, moving) set.insert(n.data());
    collectLeaves(image->root(), set, t.rects);
    return t;
}

GigaSmartGuides::Snap GigaSmartGuides::snap(const QRectF &moving, const Targets &targets, qreal threshold,
                                            bool allowX, bool allowY)
{
    Snap s;
    if (moving.isEmpty() || targets.isEmpty()) return s;
    const Best bx = allowX ? bestFor(moving, targets.rects, true, threshold) : Best();
    const Best by = allowY ? bestFor(moving, targets.rects, false, threshold) : Best();
    s.snappedX = bx.distance <= threshold;
    s.snappedY = by.distance <= threshold;
    s.offset = QPointF(s.snappedX ? bx.delta : 0.0, s.snappedY ? by.delta : 0.0);
    const QRectF placed = moving.translated(s.offset);
    if (s.snappedX) {
        const qreal top = qMin(placed.top(), bx.target.top());
        const qreal bottom = qMax(placed.bottom(), bx.target.bottom());
        s.lines << QLineF(bx.value, top, bx.value, bottom);
    }
    if (s.snappedY) {
        const qreal left = qMin(placed.left(), by.target.left());
        const qreal right = qMax(placed.right(), by.target.right());
        s.lines << QLineF(left, by.value, right, by.value);
    }
    return s;
}

void GigaSmartGuides::paintLines(QPainter &gc, const Snap &snap, const QTransform &imageToView)
{
    if (snap.lines.isEmpty()) return;
    gc.save();
    gc.setRenderHint(QPainter::Antialiasing, false);
    QPen pen(QColor(255, 48, 170)); // magenta, readable on most art
    pen.setCosmetic(true);
    pen.setWidthF(1.0);
    gc.setPen(pen);
    for (const QLineF &l : snap.lines) gc.drawLine(imageToView.map(l));
    gc.restore();
}

void GigaSmartGuides::paintLabel(QPainter &gc, const QPointF &viewPos, const QString &text)
{
    gc.save();
    gc.setRenderHint(QPainter::Antialiasing, true);
    QFont f = gc.font();
    f.setPointSizeF(qMax<qreal>(9.0, f.pointSizeF()));
    gc.setFont(f);
    const QFontMetricsF fm(f);
    const QRectF r(viewPos, QSizeF(fm.horizontalAdvance(text) + 14, fm.height() + 6));
    gc.setPen(Qt::NoPen);
    gc.setBrush(QColor(20, 20, 20, 215));
    gc.drawRoundedRect(r, 5, 5);
    gc.setPen(QColor(240, 240, 240));
    gc.drawText(r, Qt::AlignCenter, text);
    gc.restore();
}

QString GigaSmartGuides::signedPx(qreal value)
{
    const int v = qRound(value);
    return v > 0 ? QStringLiteral("+%1").arg(v) : v < 0 ? QStringLiteral("−%1").arg(-v) : QStringLiteral("0");
}
