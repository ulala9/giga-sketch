/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSelectionEdge.h"

#include <QApplication>
#include <QAtomicInt>
#include <QPainter>
#include <QPainterPath>
#include <QSharedPointer>
#include <QVariantAnimation>
#include <QtMath>

#include <klocalizedstring.h>

#include "GigaAccent.h"
#include "GigaMotion.h"
#include "KisView.h"
#include "KisViewManager.h"
#include "canvas/kis_canvas2.h"
#include "canvas/kis_coordinates_converter.h"
#include "commands/KisDeselectActiveSelectionCommand.h"
#include "commands_new/kis_transaction_based_command.h"
#include "kis_command_utils.h"
#include "kis_config.h"
#include "kis_image.h"
#include "kis_node.h"
#include "kis_painter.h"
#include "kis_pixel_selection.h"
#include "kis_processing_applicator.h"
#include "kis_random_accessor_ng.h"
#include "kis_selection.h"
#include "kis_selection_filters.h"
#include "kis_transaction.h"
#include "kis_selection_tool_helper.h"

#include <QMenu>

namespace {

const QString kDecorationId = QStringLiteral("gigaSelectionEdge");
const int kMaxRadius = 500;            // image pixels
const int kMaxPreviewSide = 1536;      // preview pixels, long side
const qreal kHandleRadius = 11.0;      // screen pixels
const qreal kHandleOffset = 16.0;      // from the selection's corner, screen pixels
const qreal kHandleGap = 2 * 11.0 + 6; // move handle center -> feather handle center (to the left)
const qreal kRevealDistance = 60.0;    // the handle fades in inside this distance
const qreal kTintStrength = 0.55;      // darkness outside the selection in the preview
const qreal kEdgeTolerance = 12.0;     // screen pixels each side of the ants (Krita's handle radius is smaller)
const char *kEdgeModeKey = "gigaSelectionFeatherEdge";

// -1 = not read yet. Interface thread only.
int s_edgeMode = -1;

/**
 * The commit: put the hard edge back, then feather it with Krita's own filter
 * (KisFeatherSelectionFilter, the one Select > Feather Selection uses). Runs on
 * the image's worker threads inside a KisProcessingApplicator, like Krita's
 * KisFilterSelectionOperation::runFilter (libs/ui/operations); it is a copy of
 * that command plus the "restore" step and the sequence number record.
 */
struct RestoreAndFeatherCommand : public KisTransactionBasedCommand {
    RestoreAndFeatherCommand(KisImageSP image, KisSelectionSP selection, KisPixelSelectionSP hard, int radius,
                             QSharedPointer<QAtomicInt> resultSequence)
        : m_image(image), m_selection(selection), m_hard(hard), m_radius(radius), m_resultSequence(resultSequence)
    {
    }

    KUndo2Command *paint() override
    {
        KisPixelSelectionSP ps = m_selection->pixelSelection();
        KisTransaction transaction(ps);

        // Everything the old (maybe already soft) selection or the new one can touch.
        QRect rect = ps->selectedExactRect() | m_hard->selectedExactRect();
        rect = rect.adjusted(-m_radius, -m_radius, m_radius, m_radius);

        if (!rect.isEmpty()) {
            KisPainter::copyAreaOptimized(rect.topLeft(), m_hard, ps, rect);
            if (m_radius > 0) {
                // (radius 0 would divide by zero inside the filter: just the restore then)
                KisFeatherSelectionFilter filter(m_radius);
                filter.process(ps, rect);
            }
        }
        KUndo2Command *command = transaction.endAndTake();
        ps->setDirty(rect);

        if (m_selection->selectedExactRect().isEmpty() || ps->outline().isEmpty()) {
            KisCommandUtils::CompositeCommand *composite = new KisCommandUtils::CompositeCommand();
            composite->addCommand(command);
            composite->addCommand(new KisDeselectActiveSelectionCommand(m_selection, m_image));
            command = composite;
        }

        // What the selection looks like right after us: a later drag may only
        // reuse the hard edge if nothing changed it since (GigaSelectionEdge::Memo).
        m_resultSequence->storeRelease(ps->sequenceNumber());
        return command;
    }

    KisImageSP m_image;
    KisSelectionSP m_selection;
    KisPixelSelectionSP m_hard;
    int m_radius;
    QSharedPointer<QAtomicInt> m_resultSequence;
};

/// Two box blurs per direction (a cheap stand-in for Krita's Gaussian), 8-bit gray.
/// `src` is read every `stride` bytes; `dst` is a plain line of `n` bytes.
void boxBlurLine(const quint8 *src, quint8 *dst, int n, int stride, int r)
{
    // Running sum with the ends repeated (Krita's feather uses BORDER_REPEAT too).
    const int window = 2 * r + 1;
    int sum = 0;
    for (int i = -r; i <= r; ++i) sum += src[qBound(0, i, n - 1) * stride];
    for (int i = 0; i < n; ++i) {
        dst[i] = quint8((sum + window / 2) / window);
        const int add = qMin(i + r + 1, n - 1);
        const int remove = qMax(i - r, 0);
        sum += src[add * stride] - src[remove * stride];
    }
}

void boxBlur(QImage &img, int r)
{
    if (r <= 0) return;
    const int w = img.width();
    const int h = img.height();
    QVector<quint8> line(qMax(w, h));
    for (int y = 0; y < h; ++y) {
        quint8 *row = img.scanLine(y);
        boxBlurLine(row, line.data(), w, 1, r);
        memcpy(row, line.constData(), w);
    }
    const int stride = img.bytesPerLine();
    quint8 *base = img.bits();
    for (int x = 0; x < w; ++x) {
        boxBlurLine(base + x, line.data(), h, stride, r);
        for (int y = 0; y < h; ++y) base[x + y * stride] = line[y];
    }
}

QColor accentColor()
{
    return qApp->palette().color(QPalette::Highlight);
}

/**
 * One handle (disc + symbol) painted into an image. The canvas is usually an
 * OpenGL widget without multisampling, where QPainter's Antialiasing hint does
 * nothing (jagged circles); Qt's software painter on a QImage does antialias,
 * so the handles are drawn here once and the canvas only blits the image.
 * `dpr` = the screen's device pixel ratio, so the image is pixel-exact.
 */
/// kind: 0 move, 1 feather, 2 menu (⋯)
QImage renderHandleImage(int kind, bool hot, const QColor &accent, qreal dpr)
{
    const qreal side = 2 * (kHandleRadius + 2); // a little room for the ring's pen
    QImage img(QSize(qCeil(side * dpr), qCeil(side * dpr)), QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QPointF c(0.5 * side, 0.5 * side);

    // Disc with an accent ring (filled with accent when the pointer is on it).
    p.setPen(QPen(accent, 1.5));
    p.setBrush(hot ? accent : QColor(28, 28, 28, 225));
    p.drawEllipse(c, kHandleRadius, kHandleRadius);
    const QColor ink = hot ? GigaAccent::textOn(accent) : QColor(235, 235, 235);

    if (kind == 2) {
        // Menu: three dots in a row.
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        for (int i = -1; i <= 1; ++i) p.drawEllipse(c + QPointF(i * 5.0, 0), 1.8, 1.8);
    } else if (kind == 0) {
        // Move: four-way arrow, drawn as lines (no icon file).
        p.setPen(QPen(ink, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        const qreal a = 6.5; // arm length
        const qreal h = 2.5; // arrow head
        p.drawLine(c - QPointF(a, 0), c + QPointF(a, 0));
        p.drawLine(c - QPointF(0, a), c + QPointF(0, a));
        const QPointF dirs[4] = {QPointF(1, 0), QPointF(-1, 0), QPointF(0, 1), QPointF(0, -1)};
        for (const QPointF &dir : dirs) {
            const QPointF tip = c + dir * a;
            const QPointF sideDir(dir.y(), dir.x());
            p.drawLine(tip, tip - dir * h + sideDir * h);
            p.drawLine(tip, tip - dir * h - sideDir * h);
        }
    } else {
        // Feather: a solid dot inside a dotted ring (like the feather cursor).
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        p.drawEllipse(c, 2.5, 2.5);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink, 1.3, Qt::DotLine, Qt::RoundCap));
        p.drawEllipse(c, 6.5, 6.5);
    }
    p.end();
    return img;
}

} // namespace

struct GigaSelectionEdge::Private {
    KisCanvas2 *canvas = nullptr;

    // Move handle
    qreal handleOpacity = 0.0;
    qreal handleTarget = 0.0;
    QVariantAnimation *fade = nullptr;
    bool moving = false;
    GigaSelectionEdge::Hit hot = GigaSelectionEdge::HitNone; // handle under the pointer
    bool featherFromHandle = false; // the running feather drag started on the feather handle

    // Handle images [feather][hot], remade when the accent color or screen scale changes.
    QImage handleImages[3][2];
    QColor handleImagesAccent;
    qreal handleImagesDpr = 0.0;

    const QImage &handleImage(int kind, bool hot, const QColor &accent, qreal dpr)
    {
        if (accent != handleImagesAccent || !qFuzzyCompare(dpr, handleImagesDpr)) {
            for (auto &row : handleImages) for (QImage &img : row) img = QImage();
            handleImagesAccent = accent;
            handleImagesDpr = dpr;
        }
        QImage &img = handleImages[qBound(0, kind, 2)][hot ? 1 : 0];
        if (img.isNull()) img = renderHandleImage(kind, hot, accent, dpr);
        return img;
    }

    // Feather drag
    bool feathering = false;
    KisSelectionWSP selection;
    KisPixelSelectionSP hard;  // the edge before any feather (copy-on-write copy)
    QRect region;              // image rect covered by the preview
    qreal scale = 1.0;         // preview pixels per image pixel
    QImage hardSmall;          // Grayscale8, the hard edge at preview size
    QImage tint;               // ARGB32_Premultiplied, what is drawn
    QPointF grab;              // image pixels
    QPointF outward;           // unit vector, or null: use the plain distance
    QPointF pointer;           // image pixels
    int startRadius = 0;
    int radius = 0;
    int tintRadius = -1;

    // What the last commit left, so a second drag can start from the hard edge again.
    struct Memo {
        KisSelectionWSP selection;
        KisPixelSelectionSP hard;
        int radius = 0;
        QSharedPointer<QAtomicInt> sequence; // -1 until the commit ran
    } memo;

    KisSelectionSP currentSelection() const
    {
        return canvas && canvas->viewManager() ? canvas->viewManager()->selection() : KisSelectionSP();
    }

    QPointF handleCenter() const
    {
        KisSelectionSP sel = currentSelection();
        if (!sel || !sel->outlineCacheValid()) return QPointF();
        const QPainterPath outline = sel->outlineCache(); // image pixels
        if (outline.isEmpty()) return QPointF();
        const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
        // boundingRect() is cached by QPainterPath; mapping its corners is cheap
        // (a little loose on a rotated canvas, which is fine for a handle).
        const QRectF box = conv->imageToWidgetTransform().mapRect(outline.boundingRect());
        QPointF c = box.bottomRight() + QPointF(kHandleOffset, kHandleOffset);
        const QRectF widget = QRectF(canvas->canvasWidget()->rect())
                                  .adjusted(kHandleRadius + 6, kHandleRadius + 6, -kHandleRadius - 6, -kHandleRadius - 6);
        if (widget.isValid()) {
            c.setX(qBound(widget.left(), c.x(), widget.right()));
            c.setY(qBound(widget.top(), c.y(), widget.bottom()));
        }
        return c;
    }

    QPointF featherHandleCenter() const
    {
        const QPointF c = handleCenter();
        if (c.isNull()) return c;
        // Left of the move handle; if the move handle is pushed against the
        // left side of the view, go right of it instead.
        const qreal minX = kHandleRadius + 6;
        return c.x() - kHandleGap >= minX ? c - QPointF(kHandleGap, 0) : c + QPointF(kHandleGap, 0);
    }

    QPointF menuHandleCenter() const
    {
        const QPointF c = handleCenter();
        if (c.isNull()) return c;
        // One more step in the feather handle's direction: menu, feather, move
        // from left to right; if there's no room on the left, go further right
        // (menu, then, ends up last).
        const qreal minX = kHandleRadius + 6;
        if (c.x() - 2 * kHandleGap >= minX) return c - QPointF(2 * kHandleGap, 0);
        const QPointF f = featherHandleCenter();
        return f.x() < c.x() ? c + QPointF(kHandleGap, 0) : c + QPointF(2 * kHandleGap, 0);
    }

    void setHandleTarget(qreal target)
    {
        if (qFuzzyCompare(target + 1, handleTarget + 1)) return;
        handleTarget = target;
        if (!GigaMotion::enabled()) {
            fade->stop();
            handleOpacity = target;
            canvas->updateCanvasDecorations();
            return;
        }
        fade->stop();
        fade->setStartValue(handleOpacity);
        fade->setEndValue(target);
        fade->setDuration(target > handleOpacity ? 120 : 180);
        fade->start();
    }

    bool memoValidFor(KisSelectionSP sel) const
    {
        if (!memo.hard || !memo.sequence || memo.selection.data() != sel.data()) return false;
        const int seq = memo.sequence->loadAcquire();
        return seq >= 0 && seq == sel->pixelSelection()->sequenceNumber();
    }

    void buildPreview()
    {
        const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
        const QRect visible = conv->widgetRectInImagePixels().toAlignedRect();
        const QRect hardRect = hard->selectedExactRect().adjusted(-kMaxRadius, -kMaxRadius, kMaxRadius, kMaxRadius);
        region = visible & hardRect;
        if (region.isEmpty()) region = visible;
        const int longSide = qMax(region.width(), region.height());
        scale = qMin(1.0, qMin(conv->effectiveZoom() * qApp->devicePixelRatio(), qreal(kMaxPreviewSide) / longSide));
        const QSize size(qMax(1, qRound(region.width() * scale)), qMax(1, qRound(region.height() * scale)));
        hardSmall = QImage(size, QImage::Format_Grayscale8);

        if (qint64(region.width()) * region.height() <= 24LL * 1024 * 1024) {
            // Read the region once and average it down (alpha8: one byte per pixel).
            QVector<quint8> full(region.width() * region.height());
            hard->readBytes(full.data(), region);
            const qreal inv = 1.0 / scale;
            for (int y = 0; y < size.height(); ++y) {
                const int y0 = qBound(0, int(y * inv), region.height() - 1);
                const int y1 = qBound(y0 + 1, int((y + 1) * inv), region.height());
                quint8 *out = hardSmall.scanLine(y);
                for (int x = 0; x < size.width(); ++x) {
                    const int x0 = qBound(0, int(x * inv), region.width() - 1);
                    const int x1 = qBound(x0 + 1, int((x + 1) * inv), region.width());
                    // At most 4x4 samples per preview pixel is plenty for a preview.
                    const int sx = qMax(1, (x1 - x0) / 4);
                    const int sy = qMax(1, (y1 - y0) / 4);
                    int sum = 0, count = 0;
                    for (int yy = y0; yy < y1; yy += sy) {
                        const quint8 *src = full.constData() + yy * region.width();
                        for (int xx = x0; xx < x1; xx += sx) { sum += src[xx]; ++count; }
                    }
                    out[x] = quint8(sum / qMax(1, count));
                }
            }
        } else {
            // Very zoomed out on a huge image: one sample per preview pixel.
            KisRandomConstAccessorSP acc = hard->createRandomConstAccessorNG();
            for (int y = 0; y < size.height(); ++y) {
                quint8 *out = hardSmall.scanLine(y);
                for (int x = 0; x < size.width(); ++x) {
                    acc->moveTo(region.x() + int((x + 0.5) / scale), region.y() + int((y + 0.5) / scale));
                    out[x] = *acc->rawDataConst();
                }
            }
        }
        tintRadius = -1;
    }

    /**
     * Which way is "out" at the grab point: down the slope of the selection
     * as it is now (hard, or soft after an earlier feather; the ants of a soft
     * selection run along its faint outer end). Samples a 13x13 grid around
     * the grab point, spaced to cover about 12 screen pixels. Falls back to
     * "away from the selection's center" on a flat spot.
     */
    void findOutward(KisPixelSelectionSP current, qreal zoom)
    {
        const int n = 6;
        const qreal step = qMax(1.0, 2.0 / zoom);
        KisRandomConstAccessorSP acc = current->createRandomConstAccessorNG();
        QVector<int> values;
        values.reserve((2 * n + 1) * (2 * n + 1));
        qreal mean = 0;
        for (int j = -n; j <= n; ++j) {
            for (int i = -n; i <= n; ++i) {
                acc->moveTo(qFloor(grab.x() + i * step), qFloor(grab.y() + j * step));
                values << *acc->rawDataConst();
                mean += values.last();
            }
        }
        mean /= values.size();
        QPointF in(0, 0);
        int k = 0;
        for (int j = -n; j <= n; ++j) {
            for (int i = -n; i <= n; ++i) {
                in += QPointF(i, j) * (values[k++] - mean);
            }
        }
        qreal len = std::hypot(in.x(), in.y());
        if (len > 1.0) {
            outward = -in / len;
            return;
        }
        const QPointF away = grab - QRectF(current->selectedExactRect()).center();
        len = std::hypot(away.x(), away.y());
        outward = len > 0.5 ? away / len : QPointF();
    }

    int radiusAt(const QPointF &imagePos) const
    {
        const QPointF delta = imagePos - grab;
        const qreal pulled = outward.isNull() ? std::hypot(delta.x(), delta.y())
                                              : delta.x() * outward.x() + delta.y() * outward.y();
        return qBound(0, qRound(startRadius + pulled), kMaxRadius);
    }

    void updateTint()
    {
        if (tintRadius == radius) return;
        tintRadius = radius;
        QImage soft = hardSmall.copy();
        // Krita's kernel is a Gaussian (sigma = radius) cut off at the radius;
        // two box blurs of 0.66 * radius have about the same spread.
        const int box = qRound(0.66 * radius * scale);
        boxBlur(soft, box);
        boxBlur(soft, box);
        if (tint.size() != soft.size()) tint = QImage(soft.size(), QImage::Format_ARGB32_Premultiplied);
        for (int y = 0; y < soft.height(); ++y) {
            const quint8 *src = soft.constScanLine(y);
            QRgb *dst = reinterpret_cast<QRgb *>(tint.scanLine(y));
            for (int x = 0; x < soft.width(); ++x) {
                const int a = qRound((255 - src[x]) * kTintStrength);
                dst[x] = qRgba(0, 0, 0, a); // premultiplied black
            }
        }
    }

    void resetFeather()
    {
        feathering = false;
        hard = nullptr;
        selection = nullptr;
        hardSmall = QImage();
        tint = QImage();
        tintRadius = -1;
    }
};

GigaSelectionEdge::GigaSelectionEdge(KisCanvas2 *canvas)
    : KisCanvasDecoration(kDecorationId, canvas->imageView())
    , d(new Private)
{
    d->canvas = canvas;
    // Above the selection outline, the grid, guides, assistants and notes (100).
    setPriority(110);
    d->fade = new QVariantAnimation(this);
    d->fade->setEasingCurve(QEasingCurve::OutCubic);
    connect(d->fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        d->handleOpacity = v.toReal();
        d->canvas->updateCanvasDecorations();
    });
}

GigaSelectionEdge::~GigaSelectionEdge()
{
}

GigaSelectionEdge *GigaSelectionEdge::forCanvas(KisCanvas2 *canvas)
{
    if (!canvas) return nullptr;
    KisCanvasDecorationSP existing = canvas->decoration(kDecorationId);
    if (existing) return qobject_cast<GigaSelectionEdge *>(existing.data());
    GigaSelectionEdge *edge = new GigaSelectionEdge(canvas);
    canvas->addDecoration(KisCanvasDecorationSP(edge));
    edge->setVisible(true);
    return edge;
}

GigaSelectionEdge::Hit GigaSelectionEdge::hitTest(const QPointF &imagePos, Qt::KeyboardModifiers modifiers,
                                                  qreal edgeTolerance) const
{
    KisSelectionSP sel = d->currentSelection();
    if (!sel || !sel->outlineCacheValid()) return HitNone;
    KisNodeSP parent = sel->parentNode();
    if (!parent || !parent->isEditable()) return HitNone;

    const KisCoordinatesConverter *conv = d->canvas->coordinatesConverter();
    const QPointF widgetPos = conv->imageToWidget(imagePos);
    const QPointF handle = d->handleCenter();
    // With a modifier held a press means add/subtract/... a new selection,
    // except Ctrl on the edge when the preference asks for it.
    if (modifiers == Qt::NoModifier && !handle.isNull()) {
        if (QLineF(widgetPos, handle).length() <= kHandleRadius + 3) return HitHandle;
        if (QLineF(widgetPos, d->featherHandleCenter()).length() <= kHandleRadius + 3) {
            return HitFeatherHandle;
        }
        if (QLineF(widgetPos, d->menuHandleCenter()).length() <= kHandleRadius + 3) {
            return HitMenuHandle;
        }
    }
    const EdgeMode mode = edgeMode();
    if (mode == EdgeOff) return HitNone;
    const Qt::KeyboardModifiers featherModifiers = mode == EdgeCtrlDrag ? Qt::ControlModifier : Qt::NoModifier;
    if (modifiers != featherModifiers) return HitNone;

    // Same test as Krita's KisToolSelectBase::locateSelectionMaskUnderCursor().
    // A vector selection works too: the commit's transaction on its pixels turns
    // it into a pixel selection (like Krita's own Feather / Convert to Raster).
    const qreal r = qMax(edgeTolerance, kEdgeTolerance) / conv->effectiveZoom();
    QPainterPath sample;
    sample.addEllipse(imagePos, r, r);
    const QPainterPath outline = sel->outlineCache();
    if (outline.intersects(sample) && !outline.contains(sample)) return HitEdge;
    return HitNone;
}

GigaSelectionEdge::Hit GigaSelectionEdge::hover(const QPointF &imagePos, Qt::KeyboardModifiers modifiers,
                                                qreal edgeTolerance)
{
    const Hit hit = hitTest(imagePos, modifiers, edgeTolerance);
    if (d->moving || d->feathering) return hit;
    const QPointF handle = d->handleCenter();
    bool near = false;
    if (!handle.isNull() && modifiers == Qt::NoModifier) {
        const QPointF widgetPos = d->canvas->coordinatesConverter()->imageToWidget(imagePos);
        near = QLineF(widgetPos, handle).length() <= kRevealDistance
               || QLineF(widgetPos, d->featherHandleCenter()).length() <= kRevealDistance
               || QLineF(widgetPos, d->menuHandleCenter()).length() <= kRevealDistance;
    }
    const Hit hot = (hit == HitHandle || hit == HitFeatherHandle || hit == HitMenuHandle) ? hit : HitNone;
    if (d->hot != hot) {
        d->hot = hot;
        d->canvas->updateCanvasDecorations();
    }
    d->setHandleTarget(near ? 1.0 : 0.0);
    return hit;
}

void GigaSelectionEdge::leave()
{
    if (d->feathering) cancelFeather();
    d->moving = false;
    d->hot = HitNone;
    d->setHandleTarget(0.0);
}

KisNodeSP GigaSelectionEdge::selectionNodeForMove() const
{
    KisSelectionSP sel = d->currentSelection();
    if (!sel) return nullptr;
    KisNodeSP parent = sel->parentNode();
    return parent && parent->isEditable() ? parent : nullptr;
}

void GigaSelectionEdge::setMoving(bool moving)
{
    d->moving = moving;
    if (moving) {
        d->fade->stop();
        d->handleOpacity = d->handleTarget = 1.0;
        d->hot = HitHandle;
    } else {
        d->hot = HitNone;
    }
    d->canvas->updateCanvasDecorations();
}

bool GigaSelectionEdge::beginFeather(const QPointF &imagePos, bool fromHandle)
{
    KisSelectionSP sel = d->currentSelection();
    KisImageSP image = d->canvas->image();
    if (!sel || !image || d->feathering) return false;

    // Copy the edge only while no background job is writing the image (a
    // feather still running, a fill...). The copy is copy-on-write, so cheap.
    if (!image->tryBarrierLock(true)) return false;
    // A vector selection draws its pixels from its shapes a little later in the
    // background; a quick grab after making it would copy an empty edge (and the
    // commit would then deselect). Draw them now: nothing else runs under the lock.
    if (sel->hasShapeSelection()) sel->updateProjection();
    const bool reuse = d->memoValidFor(sel);
    d->hard = reuse ? d->memo.hard : new KisPixelSelection(*sel->pixelSelection());
    d->startRadius = reuse ? d->memo.radius : 0;
    d->grab = d->pointer = imagePos;
    const KisCoordinatesConverter *conv = d->canvas->coordinatesConverter();
    if (fromHandle) {
        // "Softer" = to the right on screen, whatever the canvas rotation or mirroring.
        const QPointF right = conv->widgetToImage(conv->imageToWidget(imagePos) + QPointF(100, 0)) - imagePos;
        const qreal len = std::hypot(right.x(), right.y());
        d->outward = len > 0 ? right / len : QPointF(1, 0);
    } else {
        d->findOutward(sel->pixelSelection(), conv->effectiveZoom());
    }
    image->unlock();

    d->selection = sel;
    d->radius = d->startRadius;
    d->buildPreview();
    d->updateTint();
    d->feathering = true;
    d->featherFromHandle = fromHandle;
    d->fade->stop();
    // From the handle: it stays lit while dragging. From the edge: handles hide.
    d->handleOpacity = d->handleTarget = fromHandle ? 1.0 : 0.0;
    d->hot = fromHandle ? HitFeatherHandle : HitNone;
    d->canvas->updateCanvasDecorations();
    return true;
}

void GigaSelectionEdge::continueFeather(const QPointF &imagePos)
{
    if (!d->feathering) return;
    d->pointer = imagePos;
    d->radius = d->radiusAt(imagePos);
    d->updateTint();
    d->canvas->updateCanvasDecorations();
}

void GigaSelectionEdge::endFeather()
{
    if (!d->feathering) return;
    d->hot = HitNone;
    KisSelectionSP sel = d->selection;
    KisImageSP image = d->canvas->image();
    const int radius = d->radius;
    // Nothing to do: released where it started (or never pulled out).
    const bool unchanged = sel && radius == d->startRadius;
    if (sel && image && !unchanged && sel == d->currentSelection()) {
        QSharedPointer<QAtomicInt> sequence(new QAtomicInt(-1));
        KisProcessingApplicator applicator(image, KisNodeSP(), KisProcessingApplicator::NONE, KisImageSignalVector(),
                                           kundo2_i18n("Feather Selection"));
        applicator.applyCommand(new RestoreAndFeatherCommand(image, sel, d->hard, radius, sequence),
                                KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::NORMAL);
        applicator.end();
        d->memo.selection = sel;
        d->memo.hard = d->hard;
        d->memo.radius = radius;
        d->memo.sequence = sequence;
    }
    d->resetFeather();
    d->canvas->updateCanvasDecorations();
}

void GigaSelectionEdge::cancelFeather()
{
    if (!d->feathering) return;
    d->hot = HitNone;
    d->resetFeather();
    d->canvas->updateCanvasDecorations();
}

bool GigaSelectionEdge::isFeathering() const
{
    return d->feathering;
}

int GigaSelectionEdge::featherRadius() const
{
    return d->radius;
}

qreal GigaSelectionEdge::handleOpacity() const
{
    return d->handleOpacity;
}

QPointF GigaSelectionEdge::handleCenterInWidget() const
{
    return d->handleCenter();
}

QPointF GigaSelectionEdge::featherHandleCenterInWidget() const
{
    return d->featherHandleCenter();
}

QPointF GigaSelectionEdge::menuHandleCenterInWidget() const
{
    return d->menuHandleCenter();
}

void GigaSelectionEdge::openMenu()
{
    QWidget *widget = d->canvas ? d->canvas->canvasWidget() : nullptr;
    const QPointF center = d->menuHandleCenter();
    if (!widget || center.isNull()) return;
    QMenu *menu = KisSelectionToolHelper::getSelectionContextMenu(d->canvas);
    if (!menu) return;
    menu->setObjectName(QStringLiteral("GigaSelectionMenu"));
    menu->setAttribute(Qt::WA_DeleteOnClose); // the helper gives us a new, parentless menu
    // Just below the handle, its left edge at the handle's left edge.
    menu->popup(widget->mapToGlobal((center + QPointF(-kHandleRadius, kHandleRadius + 4)).toPoint()));
}

GigaSelectionEdge::EdgeMode GigaSelectionEdge::edgeMode()
{
    if (s_edgeMode < 0) s_edgeMode = qBound(0, KisConfig(true).readEntry<int>(kEdgeModeKey, int(EdgeOff)), 2);
    return EdgeMode(s_edgeMode);
}

void GigaSelectionEdge::setEdgeMode(EdgeMode mode)
{
    s_edgeMode = int(mode);
    KisConfig(false).writeEntry<int>(kEdgeModeKey, int(mode));
}

qreal GigaSelectionEdge::minimumEdgeTolerance()
{
    return kEdgeTolerance;
}

QCursor GigaSelectionEdge::featherCursor()
{
    // A hard dot inside a soft, dashed ring: "this edge gets softer".
    static QCursor cursor = []() {
        const qreal dpr = qApp->devicePixelRatio();
        const int size = 32;
        QPixmap pm(QSize(size, size) * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QPointF c(size / 2.0, size / 2.0);
        auto ring = [&](qreal r, Qt::PenStyle style) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(0, 0, 0, 200), 3.0, style, Qt::RoundCap));
            p.drawEllipse(c, r, r);
            p.setPen(QPen(QColor(255, 255, 255), 1.4, style, Qt::RoundCap));
            p.drawEllipse(c, r, r);
        };
        ring(4.0, Qt::SolidLine);
        ring(10.0, Qt::DotLine);
        p.end();
        return QCursor(pm, size / 2, size / 2);
    }();
    return cursor;
}

void GigaSelectionEdge::drawDecoration(QPainter &gc, const QRectF &updateArea, const KisCoordinatesConverter *converter,
                                       KisCanvas2 *canvas)
{
    Q_UNUSED(updateArea);
    Q_UNUSED(canvas);
    if (!converter) return;
    const QColor accent = accentColor();

    if (d->feathering && !d->tint.isNull()) {
        gc.save();
        QTransform previewToImage;
        previewToImage.translate(d->region.x(), d->region.y());
        previewToImage.scale(1.0 / d->scale, 1.0 / d->scale);
        gc.setTransform(previewToImage * converter->imageToWidgetTransform());
        gc.setRenderHint(QPainter::SmoothPixmapTransform, true);
        gc.drawImage(QPointF(0, 0), d->tint);
        gc.restore();

        // Readout next to the pointer, upright whatever the canvas rotation.
        const QString text = i18nc("Feather radius readout while dragging a selection edge", "Feather %1 px", d->radius);
        const QPointF at = converter->imageToWidget(d->pointer) + QPointF(18, 18);
        gc.save();
        gc.resetTransform();
        gc.setRenderHint(QPainter::Antialiasing, true);
        QFont f = gc.font();
        f.setPixelSize(12);
        gc.setFont(f);
        const QFontMetricsF fm(f);
        const QSizeF box(fm.horizontalAdvance(text) + 14, fm.height() + 6);
        const QRectF label(at, box);
        gc.setPen(Qt::NoPen);
        gc.setBrush(QColor(24, 24, 24, 210));
        gc.drawRoundedRect(label, 0.5 * box.height(), 0.5 * box.height());
        gc.setPen(QColor(240, 240, 240));
        gc.drawText(label, Qt::AlignCenter, text);
        gc.restore();
    }

    const bool showHandles = d->handleOpacity > 0.01 && (!d->feathering || d->featherFromHandle);
    if (showHandles) {
        const QPointF c = d->handleCenter();
        if (c.isNull()) return;
        const QPointF f = d->featherHandleCenter();
        gc.save();
        gc.resetTransform();
        gc.setOpacity(d->handleOpacity);
        const qreal dpr = d->canvas->canvasWidget() ? d->canvas->canvasWidget()->devicePixelRatioF() : 1.0;
        auto blit = [&](const QPointF &at, int kind, bool hot) {
            const QImage &img = d->handleImage(kind, hot, accent, dpr);
            const QSizeF size = QSizeF(img.size()) / dpr;
            // Top-left on a whole screen pixel, so the image is not resampled (blurry).
            const QPointF topLeft(qRound((at.x() - 0.5 * size.width()) * dpr) / dpr,
                                  qRound((at.y() - 0.5 * size.height()) * dpr) / dpr);
            gc.drawImage(topLeft, img);
        };
        blit(c, 0, d->hot == HitHandle);
        blit(f, 1, d->hot == HitFeatherHandle);
        // The menu handle only when the pointer is near, not during a feather drag.
        if (!d->feathering && !d->moving) blit(d->menuHandleCenter(), 2, d->hot == HitMenuHandle);
        gc.restore();
    }
}
