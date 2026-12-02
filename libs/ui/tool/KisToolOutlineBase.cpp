/*
 *  SPDX-FileCopyrightText: 2000 John Califf <jcaliff@compuzone.net>
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2004 Boudewijn Rempt <boud@valdyas.org>
 *  SPDX-FileCopyrightText: 2007 Sven Langkamp <sven.langkamp@gmail.com>
 *  SPDX-FileCopyrightText: 2015 Michael Abrahams <miabraha@gmail.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <QAction>
#include <QElapsedTimer>
#include <QTimer>

#include <KoPointerEvent.h>
#include <KoShapeController.h>
#include <KoViewConverter.h>
#include <KisViewManager.h>
#include <KoCanvasBase.h>
#include <kis_icon.h>
#include <kis_canvas2.h>
#include <input/kis_input_manager.h>

#include "KisToolOutlineBase.h"
#include "input/KisInputActionGroup.h"
#include "GigaLassoSmoother.h"

/**
 * Giga Sketch lasso stabilizer.
 *
 * Everything here runs on the GUI thread: the lasso only collects points
 * while it is drawn, and the selection (or fill) is made once, after the pen
 * lifts. So smoothing can't block painting. While a segment is being dragged
 * a GigaLassoSmoother turns raw pen positions into smoothed points, which go
 * into m_points just like raw ones would. A 15 ms timer lets the line catch up
 * while the pen rests (Stabilizer, Smooth Curve). Ctrl+click points are not
 * smoothed: each drag is its own segment, starting at the clicked point.
 */
struct KisToolOutlineBase::GigaSmoothing {
    static constexpr int REST_INTERVAL_MS = 15;

    bool enabled {false};
    QScopedPointer<GigaLassoSmoother> smoother; ///< the segment being dragged
    bool showLagLine {false};
    QTimer restTimer;
    QElapsedTimer clock;
    qint64 lastSampleMs {0};
    int updatedPoints {0};     ///< m_points already covered by a canvas update
    QRectF lastPreviewRect;    ///< view rect of the pending line + lag line
};

KisToolOutlineBase::KisToolOutlineBase(KoCanvasBase * canvas, ToolType type, const QCursor & cursor)
    : KisToolShape(canvas, cursor)
    , m_continuedMode(false)
    , m_type(type)
    , m_numberOfContinuedModePoints(0)
    , m_hasUserInteractionRunning(false)
    , m_giga(new GigaSmoothing)
{
    m_giga->restTimer.setInterval(GigaSmoothing::REST_INTERVAL_MS);
    connect(&m_giga->restTimer, &QTimer::timeout, this, [this]() { gigaRestTick(); });
}

KisToolOutlineBase::~KisToolOutlineBase()
{}

void KisToolOutlineBase::keyPressEvent(QKeyEvent *event)
{
    // Allow to enter continued mode only if we started drawing the shape
    if (mode() == PAINT_MODE && event->key() == Qt::Key_Control) {
        m_continuedMode = true;
        installBlockActionGuard();
    }
    KisToolShape::keyPressEvent(event);
}

void KisToolOutlineBase::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control ||
        !(event->modifiers() & Qt::ControlModifier)) {
        m_continuedMode = false;
        if (mode() != PAINT_MODE) {
            endStroke();
        }
    }
    KisToolShape::keyReleaseEvent(event);
}

void KisToolOutlineBase::mouseMoveEvent(KoPointerEvent *event)
{
    if (m_continuedMode && mode() != PAINT_MODE) {
        updateContinuedMode();
        m_lastCursorPos = convertToPixelCoordAndSnap(event);
    } else {
        m_lastCursorPos = convertToPixelCoord(event);
    }
    if (mode() == PAINT_MODE) {
        KisToolShape::requestUpdateOutline(event->point, event);
    }

    KisToolShape::mouseMoveEvent(event);
}

void KisToolOutlineBase::activate(const QSet<KoShape *> &shapes)
{
    KisToolShape::activate(shapes);
    connect(action("undo_polygon_selection"), SIGNAL(triggered()), SLOT(undoLastPoint()), Qt::UniqueConnection);

    KisInputManager *inputManager = (static_cast<KisCanvas2*>(canvas()))->globalInputManager();
    if (inputManager) {
        inputManager->attachPriorityEventFilter(this);
    }
}

void KisToolOutlineBase::deactivate()
{
    cancelStroke();
    
    KisCanvas2 * kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);
    kisCanvas->updateCanvas();

    m_continuedMode = false;

    KisInputManager *inputManager = kisCanvas->globalInputManager();
    if (inputManager) {
        inputManager->detachPriorityEventFilter(this);
    }

    KisToolShape::deactivate();
}

KisPopupWidgetInterface* KisToolOutlineBase::popupWidget()
{
    return !m_points.isEmpty() || m_type == SELECT ? nullptr : KisToolShape::popupWidget();
}

// Install an event filter to catch right-click events.
// The simplest way to accommodate the popup palette binding.
bool KisToolOutlineBase::eventFilter(QObject *obj, QEvent *event)
{
    Q_UNUSED(obj);

    if (m_points.isEmpty()) {
        return false;
    }
    if (event->type() == QEvent::MouseButtonPress ||
        event->type() == QEvent::MouseButtonDblClick) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        if (mouseEvent->button() == Qt::RightButton) {
            undoLastPoint();
            return true;
        }
    } else if (event->type() == QEvent::TabletPress) {
        QTabletEvent *tabletEvent = static_cast<QTabletEvent*>(event);
        if (tabletEvent->button() == Qt::RightButton) {
            undoLastPoint();
            return true;
        }
    }
    return false;
}

void KisToolOutlineBase::undoLastPoint()
{
    if(!m_points.isEmpty() && m_continuedMode && mode() != PAINT_MODE && m_numberOfContinuedModePoints > 0) {
        // Initialize with the dragging segment's rect
        QRectF updateRect = dragBoundingRect();

        if (m_points.size() > 1) {
            // Add the rect for the last segment
            const QRectF lastSegmentRect =
                pixelToView(QRectF(m_points.last(), m_points.at(m_points.size() - 2)).normalized())
                .adjusted(-FEEDBACK_LINE_WIDTH, -FEEDBACK_LINE_WIDTH, FEEDBACK_LINE_WIDTH, FEEDBACK_LINE_WIDTH);
            updateRect = updateRect.united(lastSegmentRect);

            m_points.pop_back();
            --m_numberOfContinuedModePoints;
        }

        // Add the new dragging segment's rect
        updateRect = updateRect.united(dragBoundingRect());
        updateCanvasViewRect(updateRect);
    }
}

void KisToolOutlineBase::beginPrimaryAction(KoPointerEvent *event)
{
    NodePaintAbility paintability = nodePaintAbility();
    if ((m_type == PAINT && (!nodeEditable() || paintability == UNPAINTABLE || paintability  == KisToolPaint::CLONE || paintability == KisToolPaint::MYPAINTBRUSH_UNPAINTABLE)) || (m_type == SELECT && !selectionEditable())) {

        if (paintability == KisToolPaint::CLONE){
            KisCanvas2 * kiscanvas = static_cast<KisCanvas2*>(canvas());
            QString message = i18n("This tool cannot paint on clone layers.  Please select a paint or vector layer or mask.");
            kiscanvas->viewManager()->showFloatingMessage(message, koIcon("object-locked"));
        }

        if (paintability == KisToolPaint::MYPAINTBRUSH_UNPAINTABLE) {
            KisCanvas2 * kiscanvas = static_cast<KisCanvas2*>(canvas());
            QString message = i18n("The MyPaint Brush Engine is not available for this colorspace");
            kiscanvas->viewManager()->showFloatingMessage(message, koIcon("object-locked"));
        }

        event->ignore();
        return;
    }

    setMode(KisTool::PAINT_MODE);

    if (!m_continuedMode || m_points.isEmpty()) {
        m_hasUserInteractionRunning = true;
        beginShape();
    }

    QPointF point;
    if (m_continuedMode) {
        point = convertToPixelCoordAndSnap(event);
        ++m_numberOfContinuedModePoints;
    } else {
        m_numberOfContinuedModePoints = 0;
        point = convertToPixelCoord(event);
    }

    if (m_giga->enabled
            && GigaLassoSmoothingSettings::instance()->values().mode != GigaLassoSmoothingSettings::None) {
        gigaBeginSegment(point); // appends the point
    } else {
        m_points.append(point);
    }
}

void KisToolOutlineBase::continuePrimaryAction(KoPointerEvent *event)
{
    CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);

    QPointF point = convertToPixelCoord(event);
    if (m_giga->smoother) {
        gigaAddSample(point);
        return;
    }
    m_points.append(point);
    updateFeedback();
}

void KisToolOutlineBase::endPrimaryAction(KoPointerEvent *event)
{
    CHECK_MODE_SANITY_OR_RETURN(KisTool::PAINT_MODE);
    // Giga Sketch: the dragged segment ends here (reaches the pen if set).
    gigaEndSegment();
    setMode(KisTool::HOVER_MODE);
    if (!m_continuedMode) {
        // If the event was not originated by the user releasing the button
        // (for example due to the canvas loosing focus), then we just cancel
        // the operation. This prevents some issues with shapes being added
        // after the image was closed while the shape was being made
        if (event->spontaneous()) {
            endStroke();
        } else {
            cancelStroke();
        }
        event->accept();
    }
}

void KisToolOutlineBase::paint(QPainter& gc, const KoViewConverter &converter)
{
    if ((mode() == KisTool::PAINT_MODE || m_continuedMode) && !m_points.isEmpty()) {
        QPainterPath outline;
        outline.moveTo(pixelToView(m_points.first()));
        for (qint32 i = 1; i < m_points.size(); ++i) {
            outline.lineTo(pixelToView(m_points[i]));
        }
        // Giga Sketch: the smoothed part that isn't settled yet.
        if (m_giga->smoother) {
            const QPolygonF pending = m_giga->smoother->pendingPath();
            for (const QPointF &p : pending) {
                outline.lineTo(pixelToView(p));
            }
        }
        if (m_continuedMode && mode() != KisTool::PAINT_MODE) {
            outline.lineTo(pixelToView(m_lastCursorPos));
        }
        paintToolOutline(&gc, outline);

        // Giga Sketch: thin lag line from the smoothed line to the pen.
        if (m_giga->smoother && m_giga->showLagLine) {
            const QPointF head = pixelToView(m_giga->smoother->head());
            const QPointF pen = pixelToView(m_giga->smoother->pen());
            if (QLineF(head, pen).length() > 1.0) {
                gc.save();
                QPen lagPen(QColor(160, 160, 160, 170), 1.0, Qt::DashLine);
                lagPen.setCosmetic(true);
                gc.setPen(lagPen);
                gc.setRenderHint(QPainter::Antialiasing, true);
                gc.drawLine(head, pen);
                gc.restore();
            }
        }
    }

    KisToolShape::paint(gc, converter);
}

void KisToolOutlineBase::updateFeedback()
{
    if (m_points.count() > 1) {
        qint32 lastPointIndex = m_points.count() - 1;

        QRectF updateRect = QRectF(m_points[lastPointIndex - 1], m_points[lastPointIndex]).normalized();
        updateRect = kisGrowRect(updateRect, FEEDBACK_LINE_WIDTH);

        updateCanvasPixelRect(updateRect);
    }
}

QRectF KisToolOutlineBase::dragBoundingRect()
{
    QRectF updateRect = pixelToView(QRectF(m_points.last(), m_lastCursorPos).normalized());
    updateRect = kisGrowRect(updateRect, FEEDBACK_LINE_WIDTH);
    return updateRect;
}

void KisToolOutlineBase::updateContinuedMode()
{
    if (!m_points.isEmpty()) {
        updateCanvasViewRect(dragBoundingRect());
    }
}

bool KisToolOutlineBase::hasUserInteractionRunning() const
{
    return m_hasUserInteractionRunning;
}

void KisToolOutlineBase::endStroke()
{
    if (!hasUserInteractionRunning()) {
        return;
    }
    uninstallBlockActionGuard();
    // Giga Sketch: a stroke ended while dragging (e.g. tool switch) keeps
    // its smoothed points.
    gigaEndSegment();
    setMode(KisTool::HOVER_MODE);
    m_hasUserInteractionRunning = false;

    finishOutline(m_points);
    m_points.clear();
    endShape();
}

void KisToolOutlineBase::cancelStroke()
{
    if (!hasUserInteractionRunning()) {
        return;
    }
    uninstallBlockActionGuard();
    gigaReset();
    setMode(KisTool::HOVER_MODE);
    m_hasUserInteractionRunning = false;

    m_points.clear();
    endShape();
}

void KisToolOutlineBase::requestStrokeEnd()
{
    endStroke();
}

void KisToolOutlineBase::requestStrokeCancellation()
{
    cancelStroke();
}

void KisToolOutlineBase::installBlockActionGuard()
{
    if (m_blockModifyingActionsGuard)
        return;
    m_blockModifyingActionsGuard.reset(new KisInputActionGroupsMaskGuard(
        static_cast<KisCanvas2*>(canvas())->inputActionGroupsMaskInterface(),
                                 ViewTransformActionGroup | ToolInvoactionActionGroup
                                ));
}

void KisToolOutlineBase::uninstallBlockActionGuard()
{
    m_blockModifyingActionsGuard.reset();
}

// ---------------------------------------------------------------------------
// Giga Sketch lasso stabilizer
// ---------------------------------------------------------------------------

void KisToolOutlineBase::setGigaSmoothingEnabled(bool enabled)
{
    if (!enabled) {
        gigaReset();
    }
    m_giga->enabled = enabled;
}

void KisToolOutlineBase::gigaBeginSegment(const QPointF &pos)
{
    const GigaLassoSmoothingSettings::Values &values = GigaLassoSmoothingSettings::instance()->values();

    // Screen pixels per image pixel, so the settings feel the same at any zoom.
    const qreal zoom = QLineF(pixelToView(QPointF(0, 0)), pixelToView(QPointF(1, 0))).length();

    m_giga->smoother.reset(new GigaLassoSmoother(values, zoom));
    m_giga->showLagLine = values.showLagLine && values.mode != GigaLassoSmoothingSettings::Basic;
    m_giga->clock.start();
    m_giga->lastSampleMs = 0;
    m_giga->updatedPoints = m_points.size();
    m_giga->lastPreviewRect = QRectF();

    m_giga->smoother->begin(pos, 0, m_points);

    if (m_giga->smoother->needsRestSteps()) {
        m_giga->restTimer.start();
    }
}

void KisToolOutlineBase::gigaAddSample(const QPointF &pos)
{
    if (!m_giga->smoother) return;
    const QPointF oldPen = m_giga->smoother->pen();
    m_giga->lastSampleMs = m_giga->clock.elapsed();
    m_giga->smoother->addSample(pos, int(m_giga->lastSampleMs), m_points);
    gigaUpdatePreview(QRectF(oldPen, pos).normalized());
}

void KisToolOutlineBase::gigaRestTick()
{
    if (!m_giga->smoother) {
        m_giga->restTimer.stop();
        return;
    }
    const qint64 now = m_giga->clock.elapsed();
    // Only when the pen really rests; moving pens are handled per event.
    if (now - m_giga->lastSampleMs < GigaSmoothing::REST_INTERVAL_MS) return;
    m_giga->smoother->restStep(int(now), m_points);
    gigaUpdatePreview(QRectF());
}

void KisToolOutlineBase::gigaEndSegment()
{
    if (!m_giga->smoother) return;
    m_giga->restTimer.stop();
    m_giga->smoother->end(m_points);
    // Drop the smoother first so the preview no longer has a pending line,
    // then repaint the old pending/lag area plus the new points.
    m_giga->smoother.reset();
    gigaUpdatePreview(QRectF());
    m_giga->lastPreviewRect = QRectF();
}

void KisToolOutlineBase::gigaReset()
{
    m_giga->restTimer.stop();
    if (m_giga->smoother) {
        m_giga->smoother.reset();
        if (!m_giga->lastPreviewRect.isEmpty()) {
            updateCanvasViewRect(m_giga->lastPreviewRect);
        }
    }
    m_giga->lastPreviewRect = QRectF();
}

void KisToolOutlineBase::gigaUpdatePreview(const QRectF &extraPixelRect)
{
    // Repaint: new points since the last update (plus the point before them,
    // for the joining segment), the pending line, the lag line, and wherever
    // the pending/lag line was last time (so it gets erased).
    QPolygonF pixelPoints;
    const int from = qMax(0, m_giga->updatedPoints - 1);
    for (int i = from; i < m_points.size(); i++) {
        pixelPoints << m_points[i];
    }
    m_giga->updatedPoints = m_points.size();

    QPolygonF livePoints;
    if (m_giga->smoother) {
        livePoints = m_giga->smoother->pendingPath();
        if (!m_points.isEmpty()) livePoints << m_points.last();
        livePoints << m_giga->smoother->head() << m_giga->smoother->pen();
    }

    // pixelToView of a rect under rotation gives its bounding box, which is
    // what we want. Grow for the line width and antialiasing (this also keeps
    // a single point from being an empty rect).
    const qreal grow = FEEDBACK_LINE_WIDTH + 2;
    auto viewRect = [this, grow](const QRectF &pixelRect) {
        return pixelToView(pixelRect).adjusted(-grow, -grow, grow, grow);
    };

    QRectF update = m_giga->lastPreviewRect;
    auto add = [&update](const QRectF &r) {
        update = update.isEmpty() ? r : update.united(r);
    };
    if (!pixelPoints.isEmpty()) add(viewRect(pixelPoints.boundingRect()));
    if (!extraPixelRect.isNull() || !extraPixelRect.topLeft().isNull()) add(viewRect(extraPixelRect));

    QRectF liveRect;
    if (!livePoints.isEmpty()) {
        liveRect = viewRect(livePoints.boundingRect());
        add(liveRect);
    }
    m_giga->lastPreviewRect = liveRect;

    if (!update.isEmpty()) {
        updateCanvasViewRect(update);
    }
}
