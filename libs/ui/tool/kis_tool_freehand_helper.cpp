/*
 *  SPDX-FileCopyrightText: 2011 Dmitry Kazakov <dimula73@gmail.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kis_tool_freehand_helper.h"
#include "KisQuickShapeRecognizer.h"
#include "GigaLastStroke.h"
#include <brushengine/GigaTaper.h>
#include <QGuiApplication>

#include <QTimer>
#include <QElapsedTimer>
#include <QQueue>
#include <QPainterPath>

#include <klocalizedstring.h>

#include <KoPointerEvent.h>
#include <KoCanvasResourceProvider.h>

#include "kis_algebra_2d.h"
#include "kis_distance_information.h"
#include "kis_painting_information_builder.h"
#include "kis_image.h"
#include "kis_painter.h"
#include <brushengine/kis_paintop_preset.h>
#include <brushengine/kis_paintop_utils.h>

#include "kis_update_time_monitor.h"
#include "kis_stabilized_events_sampler.h"
#include "KisStabilizerDelayedPaintHelper.h"
#include "kis_config.h"

#include "kis_random_source.h"
#include "KisPerStrokeRandomSource.h"

#include "strokes/freehand_stroke.h"
#include "strokes/KisFreehandStrokeInfo.h"
#include "KisAsynchronousStrokeUpdateHelper.h"
#include "kis_canvas_resource_provider.h"
#include <KisOptimizedBrushOutline.h>

#include <math.h>

//#define DEBUG_BEZIER_CURVES

// Factor by which to scale the airbrush timer's interval, relative to the actual airbrushing rate.
// Setting this less than 1 makes the timer-generated pseudo-events happen faster than the desired
// airbrush rate, which can improve responsiveness.
const qreal AIRBRUSH_INTERVAL_FACTOR = 0.5;

// The amount of time, in milliseconds, to allow between updates of the spacing information. Only
// used when spacing updates between dabs are enabled.
const qreal SPACING_UPDATE_INTERVAL = 50.0;

// The amount of time, in milliseconds, to allow between updates of the timing information. Only
// used when airbrushing.
const qreal TIMING_UPDATE_INTERVAL = 50.0;

struct KisToolFreehandHelper::Private
{
    KoCanvasResourceProvider *resourceManager;
    KisPaintingInformationBuilder *infoBuilder;
    KisStrokesFacade *strokesFacade;
    KisAsynchronousStrokeUpdateHelper asyncUpdateHelper;

    KUndo2MagicString transactionText;

    bool haveTangent;
    QPointF previousTangent;

    bool hasPaintAtLeastOnce;

    QElapsedTimer strokeTime;
    QTimer strokeTimeoutTimer;

    QVector<KisFreehandStrokeInfo*> strokeInfos;
    KisResourcesSnapshotSP resources;
    KisStrokeId strokeId;

    KisPaintInformation previousPaintInformation;
    // Used only by basic, weighted and pixel smoothing.
    KisPaintInformation olderPaintInformation;
    // Used only by pixel smoothing.
    KisPaintInformation tentativePaintInformation;

    QPoint lastDrawnPixel;
    QPoint tentativePixel;
    bool hasLastDrawnPixel;
    bool hasTentativePixel;

    KisSmoothingOptionsSP smoothingOptions;

    // fake random sources for hovering outline *only*
    KisRandomSourceSP fakeDabRandomSource;
    KisPerStrokeRandomSourceSP fakeStrokeRandomSource;

    // Timer used to generate paint updates periodically even without input events. This is only
    // used for paintops that depend on timely updates even when the cursor is not moving, e.g. for
    // airbrushing effects.
    QTimer airbrushingTimer;

    QList<KisPaintInformation> history;
    QList<qreal> distanceHistory;

    // Keeps track of past cursor positions. This is used to determine the drawing angle when
    // drawing the brush outline or starting a stroke.
    KisPaintOpUtils::PositionHistory lastCursorPos;

    // Stabilizer data
    bool usingStabilizer;
    QQueue<KisPaintInformation> stabilizerDeque;
    QTimer stabilizerPollTimer;
    KisStabilizedEventsSampler stabilizedSampler;
    KisStabilizerDelayedPaintHelper stabilizerDelayedPaintHelper;

    // Giga Sketch "Smooth Curve" data. Everything here is only touched on the
    // GUI thread (pointer events and a GUI-thread QTimer), so no locking.
    bool usingCurveSmoother {false};
    KisCurveSmoother curveSmoother;
    QTimer curveRestTimer;         // lets the line catch up while the pen rests
    int lastCurveEventTime {0};    // ms since stroke start, last real pen event
    // Pen lifted, line still gliding in; the stroke ends when it lands.
    bool curveTailPending {false};
    QTimer curveTailTimer;

    // Giga Sketch brush taper (brushengine/GigaTaper.h). GUI thread only.
    GigaTaperSettings taper;           // read from the preset when a stroke starts
    qreal taperStartPx {0.0};          // start taper length, image px (0 = off)
    qreal taperEndPx {0.0};            // end taper length, image px (0 = off)
    QVector<qreal> taperDistance;      // per stroke info (mirror hands): length sent so far
    qreal taperEnd1 {1.0};             // end-taper ramps of the job being sent
    qreal taperEnd2 {1.0};
    bool taperHoldsEnd {false};        // Smooth Curve + end taper: hold back the line's end
    struct TaperSegment {
        KisCurveSmoother::Segment segment;
        qreal length {0.0};
        qreal end1 {1.0};
        qreal end2 {1.0};
        int time {0};                  // tail playback time (ms since stroke start)
    };
    QVector<TaperSegment> taperHeld;   // segments not painted yet, oldest first
    qreal taperHeldLength {0.0};
    bool taperTailActive {false};      // pen lifted: playing back a precomputed tail
    int taperTailIndex {0};
    KisCurveSmoother taperTailFinalState; // the smoother after the tail landed

    /// End-taper ramps of the held segments, from their distance to the
    /// stroke's end (walking backward from the tip).
    void assignTaperEndRamps() {
        qreal toEnd = 0.0;
        for (int i = taperHeld.size() - 1; i >= 0; i--) {
            TaperSegment &held = taperHeld[i];
            held.end2 = GigaTaperSettings::ramp(toEnd, taperEndPx);
            toEnd += held.length;
            held.end1 = GigaTaperSettings::ramp(toEnd, taperEndPx);
        }
    }

    static qreal segmentLength(const KisCurveSmoother::Segment &s) {
        // Average of chord and control polygon: close to the Bézier's length.
        const QPointF p1 = s.p1.pos(), p2 = s.p2.pos();
        const qreal chord = kisDistance(p1, p2);
        const qreal poly = kisDistance(p1, s.control1) + kisDistance(s.control1, s.control2)
                         + kisDistance(s.control2, p2);
        return 0.5 * (chord + poly);
    }

    // Giga Sketch QuickShape: hold the pen still at the end of a stroke and
    // it snaps to a line/arc/ellipse/rectangle/polygon (Procreate-style).
    bool quickShapeEnabled {false};
    bool quickShapeDone {false};       // snapped: ignore the rest of the stroke
    bool quickShapeRepainting {false}; // starting the replacement stroke
    QVector<QPointF> quickShapePoints; // raw pen positions of this stroke
    QVector<qreal> quickShapePressures;
    KisPaintInformation quickShapeLastInfo;
    QPointF quickShapeHoldPos;
    QTimer quickShapeTimer;
    // What the stroke was started with, to start the replacement stroke.
    KisImageWSP quickShapeImage;
    KisNodeSP quickShapeNode;
    KisStrokesFacade *quickShapeFacade {nullptr};
    KisNodeSP quickShapeOverrideNode;
    KisDefaultBoundsBaseSP quickShapeBounds;
    bool quickShapeNeedsModifier {true}; // only snap while Ctrl is held
    // Editing after the snap: drag to rotate/scale before lifting.
    QPainterPath quickShapePath;        // the shape as recognized
    QPointF quickShapeAnchor;           // fixed point (start, or center if closed)
    QPointF quickShapeGrab;             // pen position when it snapped
    QPointF quickShapePen;              // latest pen position
    bool quickShapeIsLine {false};
    qreal quickShapePressure {1.0};
    QTimer quickShapeRepaintTimer;      // limits repaints to ~30 per second

    qreal effectiveSmoothnessDistance(qreal speed) const;

    bool isTentativePixel(const QPoint &currentPixelPos) const
    {
        return abs(currentPixelPos.x() - lastDrawnPixel.x()) <= 1 && abs(currentPixelPos.y() - lastDrawnPixel.y()) <= 1;
    }

    static QPoint toPixelPos(const QPointF &pos)
    {
        // Don't replace this with QPointF::toPoint, that rounds! Flooring is
        // the correct operation here.
        return QPoint(qFloor(pos.x()), qFloor(pos.y()));
    }

    static void setPaintInfoPixelPos(KisPaintInformation &info, const QPoint &pixelPos)
    {
        // Offset the position to the center of the pixel.
        info.setPos(QPointF(qreal(pixelPos.x()) + 0.5, qreal(pixelPos.y()) + 0.5));
    }
};


KisToolFreehandHelper::KisToolFreehandHelper(KisPaintingInformationBuilder *infoBuilder,
                                             KoCanvasResourceProvider *resourceManager,
                                             const KUndo2MagicString &transactionText,
                                             KisSmoothingOptions *smoothingOptions)
    : m_d(new Private())
{
    m_d->resourceManager = resourceManager;
    m_d->infoBuilder = infoBuilder;
    m_d->transactionText = transactionText;
    m_d->smoothingOptions = KisSmoothingOptionsSP(
                smoothingOptions ? smoothingOptions : new KisSmoothingOptions());

    m_d->fakeDabRandomSource = new KisRandomSource();
    m_d->fakeStrokeRandomSource = new KisPerStrokeRandomSource();

    m_d->strokeTimeoutTimer.setSingleShot(true);
    connect(&m_d->strokeTimeoutTimer, SIGNAL(timeout()), SLOT(finishStroke()));
    connect(&m_d->airbrushingTimer, SIGNAL(timeout()), SLOT(doAirbrushing()));
    connect(&m_d->stabilizerPollTimer, SIGNAL(timeout()), SLOT(stabilizerPollAndPaint()));
    connect(m_d->smoothingOptions.data(), SIGNAL(sigSmoothingTypeChanged()), SLOT(slotSmoothingTypeChanged()));

    // ~60 Hz: often enough for a smooth catch-up, cheap when idle.
    m_d->curveRestTimer.setInterval(16);
    connect(&m_d->curveRestTimer, SIGNAL(timeout()), SLOT(curveRestTimeout()));
    m_d->curveTailTimer.setInterval(8); // ~120 Hz, smooth on high refresh screens
    m_d->quickShapeTimer.setSingleShot(true);
    connect(&m_d->quickShapeTimer, SIGNAL(timeout()), SLOT(quickShapeTimeout()));
    m_d->quickShapeRepaintTimer.setSingleShot(true);
    m_d->quickShapeRepaintTimer.setInterval(33);
    connect(&m_d->quickShapeRepaintTimer, SIGNAL(timeout()), SLOT(quickShapeRepaintTimeout()));
    connect(&m_d->curveTailTimer, SIGNAL(timeout()), SLOT(curveTailTimeout()));

    m_d->stabilizerDelayedPaintHelper.setPaintLineCallback(
                [this](const KisPaintInformation &pi1, const KisPaintInformation &pi2) {
                    paintLine(pi1, pi2);
                });
    m_d->stabilizerDelayedPaintHelper.setUpdateOutlineCallback(
                [this]() {
                    Q_EMIT requestExplicitUpdateOutline();
                });
}

KisToolFreehandHelper::~KisToolFreehandHelper()
{
    // Never leave a stroke open behind us.
    finishPendingTail();
    delete m_d;
}

void KisToolFreehandHelper::setSmoothness(KisSmoothingOptionsSP smoothingOptions)
{
    m_d->smoothingOptions = smoothingOptions;
}

KisSmoothingOptionsSP KisToolFreehandHelper::smoothingOptions() const
{
    return m_d->smoothingOptions;
}

KisOptimizedBrushOutline KisToolFreehandHelper::paintOpOutline(const QPointF &savedCursorPos,
                                                               const KoPointerEvent *event,
                                                               const KisPaintOpSettingsSP globalSettings,
                                                               KisPaintOpSettings::OutlineMode mode) const
{
    KisPaintOpSettingsSP settings = globalSettings;
    QPointF prevPoint = m_d->lastCursorPos.pushThroughHistory(savedCursorPos, currentZoom());
    qreal startAngle = KisAlgebra2D::directionBetweenPoints(prevPoint, savedCursorPos, 0);
    KisDistanceInformation distanceInfo(prevPoint, startAngle);

    KisPaintInformation info;

    // Giga Sketch: while a Smooth Curve tail glides in, the pen has already
    // lifted. Draw the outline at the hovering pen (the branch below), not
    // at the tail, or the cursor seems stuck until the tail lands.
    if (!m_d->strokeInfos.isEmpty() && !m_d->curveTailPending) {
        settings = m_d->resources->currentPaintOpPreset()->settings();
        if (m_d->stabilizerDelayedPaintHelper.running() &&
                m_d->stabilizerDelayedPaintHelper.hasLastPaintInformation()) {
            info = m_d->stabilizerDelayedPaintHelper.lastPaintInformation();
        } else {
            info = m_d->previousPaintInformation;
        }

        /**
         * When LoD mode is active it may happen that the helper has
         * already started a stroke, but it painted noting, because
         * all the work is being calculated by the scaled-down LodN
         * stroke. So at first we try to fetch the data from the lodN
         * stroke ("buddy") and then check if there is at least
         * something has been painted with this distance information
         * object.
         */
        KisDistanceInformation *buddyDistance =
            m_d->strokeInfos.first()->buddyDragDistance();

        if (buddyDistance) {
            /**
             * Tiny hack alert: here we fetch the distance information
             * directly from the LodN stroke. Ideally, we should
             * upscale its data, but here we just override it with our
             * local copy of the coordinates.
             */
            distanceInfo = *buddyDistance;
            distanceInfo.overrideLastValues(prevPoint, startAngle);

        } else if (m_d->strokeInfos.first()->dragDistance->isStarted()) {
            distanceInfo = *m_d->strokeInfos.first()->dragDistance;
        }
    } else {
        // (Before Giga Sketch this branch only ran with no stroke, so the
        // last argument was always false; keep it false during the tail.)
        info = m_d->infoBuilder->hover(savedCursorPos, event, false);
    }

    KisPaintInformation::DistanceInformationRegistrar registrar =
        info.registerDistanceInformation(&distanceInfo);

    info.setRandomSource(m_d->fakeDabRandomSource);
    info.setPerStrokeRandomSource(m_d->fakeStrokeRandomSource);

    KisOptimizedBrushOutline outline = settings->brushOutline(info, mode, currentPhysicalZoom());

    // Giga Sketch: Smooth Curve "lag line" preview. A thin line from where
    // the paint has reached to the pen, drawn with the brush outline (a
    // canvas decoration, not pixels).
    // With an end taper the held-back end of the line is shown the same way,
    // even when "Show Lag Line" is off: it is paint that hasn't landed yet.
    if ((m_d->usingCurveSmoother && m_d->smoothingOptions->curveShowLagLine())
            || (m_d->taperHoldsEnd && (m_d->usingCurveSmoother || m_d->taperTailActive))) {
        QPolygonF pending = taperHeldPath();
        if (!m_d->taperTailActive) {
            const QPolygonF rest = m_d->curveSmoother.pendingPath();
            for (const QPointF &pt : rest) {
                if (pending.isEmpty() || pending.last() != pt) pending << pt;
            }
        }
        if (pending.size() >= 2) {
            QPainterPath lagLine;
            lagLine.addPolygon(pending);
            outline.addPath(lagLine);
        }
    }

    if (m_d->resources &&
        m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::STABILIZER &&
        m_d->smoothingOptions->useDelayDistance()) {

        const qreal R = m_d->smoothingOptions->delayDistance() /
            m_d->resources->effectiveZoom();

        outline.addEllipse(info.pos(), R, R);
    }

    return outline;
}

void KisToolFreehandHelper::cursorMoved(const QPointF &cursorPos)
{
    m_d->lastCursorPos.pushThroughHistory(cursorPos, currentZoom());
}

void KisToolFreehandHelper::initPaint(KoPointerEvent *event,
                                      const QPointF &pixelCoords,
                                      KisImageWSP image, KisNodeSP currentNode,
                                      KisStrokesFacade *strokesFacade,
                                      KisNodeSP overrideNode,
                                      KisDefaultBoundsBaseSP bounds)
{
    // When using touch drawing, we only get coordinates when the finger is
    // actually pressed down, never when the finger is in the air. That means we
    // have to clear the distance and speed information in this case, otherwise
    // strokes start in a state depending on where the last stroke left off,
    // which is useless. Resetting these at least makes it predictable. This
    // can't sensibly be done in endPaint since there can be stylus or mouse
    // events in the meantime, whose distance and speed is also unrelated.
    // Giga Sketch: finish the previous stroke's catch-up tail first.
    finishPendingTail();

    if (event->isTouchEvent()) {
        m_d->lastCursorPos.reset(pixelCoords);
        m_d->infoBuilder->reset();
    }

    QPointF prevPoint = m_d->lastCursorPos.pushThroughHistory(pixelCoords, currentZoom());
    m_d->strokeTime.start();
    KisPaintInformation pi =
        m_d->infoBuilder->startStroke(event, elapsedStrokeTime(), m_d->resourceManager);
    qreal startAngle = KisAlgebra2D::directionBetweenPoints(prevPoint, pixelCoords, 0.0);

    // Giga Sketch QuickShape: record this stroke (freehand strokes only).
    {
        KisConfig cfg(true);
        m_d->quickShapeEnabled = cfg.readEntry<bool>("gigaQuickShape", true);
        m_d->quickShapeTimer.setInterval(qBound(150, cfg.readEntry<int>("gigaQuickShapeDelay", 300), 3000));
        m_d->quickShapeNeedsModifier = cfg.readEntry<bool>("gigaQuickShapeNeedsCtrl", true);
    }
    m_d->quickShapeDone = false;
    m_d->quickShapePoints.clear();
    m_d->quickShapePressures.clear();
    m_d->quickShapePoints << pi.pos();
    m_d->quickShapePressures << pi.pressure();
    m_d->quickShapeLastInfo = pi;
    m_d->quickShapeHoldPos = pi.pos();
    m_d->quickShapeImage = image;
    m_d->quickShapeNode = currentNode;
    m_d->quickShapeFacade = strokesFacade;
    m_d->quickShapeOverrideNode = overrideNode;
    m_d->quickShapeBounds = bounds;

    initPaintImpl(startAngle,
                  pi,
                  m_d->resourceManager,
                  image,
                  currentNode,
                  strokesFacade,
                  overrideNode,
                  bounds);
}

bool KisToolFreehandHelper::isRunning() const
{
    // While a Smooth Curve tail is gliding in, the user has already lifted
    // the pen: as far as the tool is concerned the stroke is over.
    return bool(m_d->strokeId) && !m_d->curveTailPending;
}

void KisToolFreehandHelper::initPaintImpl(qreal startAngle,
                                          const KisPaintInformation &pi,
                                          KoCanvasResourceProvider *resourceManager,
                                          KisImageWSP image,
                                          KisNodeSP currentNode,
                                          KisStrokesFacade *strokesFacade,
                                          KisNodeSP overrideNode,
                                          KisDefaultBoundsBaseSP bounds)
{
    // Giga Sketch: subclasses may call this directly (e.g. the line tool).
    finishPendingTail();

    m_d->strokesFacade = strokesFacade;

    m_d->haveTangent = false;
    m_d->previousTangent = QPointF();

    m_d->hasPaintAtLeastOnce = false;

    m_d->previousPaintInformation = pi;

    m_d->resources = new KisResourcesSnapshot(image,
                                              currentNode,
                                              resourceManager,
                                              bounds);
    if(overrideNode) {
        m_d->resources->setCurrentNode(overrideNode);
    }

    const bool airbrushing = m_d->resources->needsAirbrushing();
    const bool useSpacingUpdates = m_d->resources->needsSpacingUpdates();

    KisDistanceInitInfo startDistInfo(m_d->previousPaintInformation.pos(),
                                      startAngle,
                                      useSpacingUpdates ? SPACING_UPDATE_INTERVAL : LONG_TIME,
                                      airbrushing ? TIMING_UPDATE_INTERVAL : LONG_TIME,
                                      0);
    KisDistanceInformation startDist = startDistInfo.makeDistInfo();

    createPainters(m_d->strokeInfos,
                   startDist);

    KisStrokeStrategy *stroke =
        new FreehandStrokeStrategy(m_d->resources,
                                   m_d->strokeInfos,
                                   m_d->transactionText,
                                   FreehandStrokeStrategy::SupportsContinuedInterstrokeData |
                                   FreehandStrokeStrategy::SupportsTimedMergeId);

    // Giga Sketch (Transform Last Stroke): start recording this stroke so it
    // can be painted again later on its own. Everything recorded here is a
    // copy, taken on the GUI thread before the paint thread sees the stroke.
    {
        GigaLastStrokeRecordSP rec(new GigaLastStrokeRecord);
        rec->image = image;
        rec->node = m_d->resources->currentNode();
        rec->resources = m_d->resources;
        rec->selection = m_d->resources->activeSelection();
        Q_FOREACH (KisFreehandStrokeInfo *info, m_d->strokeInfos) {
            rec->startDistances.append(*info->dragDistance);
        }
        if (FreehandStrokeStrategy *freehand = dynamic_cast<FreehandStrokeStrategy*>(stroke)) {
            rec->randomSource = freehand->gigaRandomSourceCopy();
        }
        rec->name = m_d->transactionText;
        rec->startTime = QTime::currentTime();
        GigaLastStroke::begin(rec);
    }

    m_d->strokeId = m_d->strokesFacade->startStroke(stroke);

    taperBegin(); // Giga Sketch: read this brush's taper

    m_d->history.clear();
    m_d->distanceHistory.clear();
    m_d->hasLastDrawnPixel = false;
    m_d->hasTentativePixel = false;

    if (airbrushing) {
        m_d->airbrushingTimer.setInterval(computeAirbrushTimerInterval());
        m_d->airbrushingTimer.start();
    } else if (m_d->resources->presetNeedsAsynchronousUpdates()) {
        m_d->asyncUpdateHelper.startUpdateStream(m_d->strokesFacade, m_d->strokeId);
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::STABILIZER && !m_d->quickShapeRepainting) {
        stabilizerStart(m_d->previousPaintInformation);
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::CURVE_SMOOTHING && !m_d->quickShapeRepainting) {
        curveStart(m_d->previousPaintInformation);
    }

    // If airbrushing, paint an initial dab immediately. This is a workaround for an issue where
    // some paintops (Dyna, Particle, Sketch) might never initialize their spacing/timing
    // information until paintAt is called.
    if (airbrushing) {
        paintAt(pi);
    }
}

KoCanvasResourceProvider *KisToolFreehandHelper::resourceManager() const
{
    return m_d->resourceManager;
}

void KisToolFreehandHelper::paintBezierSegment(KisPaintInformation pi1, KisPaintInformation pi2,
                                               QPointF tangent1, QPointF tangent2)
{
    if (tangent1.isNull() || tangent2.isNull()) return;

    const qreal maxSanePoint = 1e6;

    QPointF controlTarget1;
    QPointF controlTarget2;

    // Shows the direction in which control points go
    QPointF controlDirection1 = pi1.pos() + tangent1;
    QPointF controlDirection2 = pi2.pos() - tangent2;

    // Lines in the direction of the control points
    QLineF line1(pi1.pos(), controlDirection1);
    QLineF line2(pi2.pos(), controlDirection2);

    // Lines to check whether the control points lay on the opposite
    // side of the line
    QLineF line3(controlDirection1, controlDirection2);
    QLineF line4(pi1.pos(), pi2.pos());

    QPointF intersection;
    if (line3.intersects(line4, &intersection) == QLineF::BoundedIntersection) {
        qreal controlLength = line4.length() / 2;

        line1.setLength(controlLength);
        line2.setLength(controlLength);

        controlTarget1 = line1.p2();
        controlTarget2 = line2.p2();
    } else {
        QLineF::IntersectType type = line1.intersects(line2, &intersection);

        if (type == QLineF::NoIntersection ||
            intersection.manhattanLength() > maxSanePoint) {

            intersection = 0.5 * (pi1.pos() + pi2.pos());
//            dbgKrita << "WARNING: there is no intersection point "
//                     << "in the basic smoothing algorithms";
        }

        controlTarget1 = intersection;
        controlTarget2 = intersection;
    }

    // shows how near to the controlTarget the value raises
    qreal coeff = 0.8;

    qreal velocity1 = QLineF(QPointF(), tangent1).length();
    qreal velocity2 = QLineF(QPointF(), tangent2).length();

    if (velocity1 == 0.0 || velocity2 == 0.0) {
        velocity1 = 1e-6;
        velocity2 = 1e-6;
        warnKrita << "WARNING: Basic Smoothing: Velocity is Zero! Please report a bug:" << ppVar(velocity1) << ppVar(velocity2);
    }

    qreal similarity = qMin(velocity1/velocity2, velocity2/velocity1);

    // the controls should not differ more than 50%
    similarity = qMax(similarity, qreal(0.5));

    // when the controls are symmetric, their size should be smaller
    // to avoid corner-like curves
    coeff *= 1 - qMax(qreal(0.0), similarity - qreal(0.8));

    Q_ASSERT(coeff > 0);


    QPointF control1;
    QPointF control2;

    if (velocity1 > velocity2) {
        control1 = pi1.pos() * (1.0 - coeff) + coeff * controlTarget1;
        coeff *= similarity;
        control2 = pi2.pos() * (1.0 - coeff) + coeff * controlTarget2;
    } else {
        control2 = pi2.pos() * (1.0 - coeff) + coeff * controlTarget2;
        coeff *= similarity;
        control1 = pi1.pos() * (1.0 - coeff) + coeff * controlTarget1;
    }

    paintBezierCurve(pi1,
                     control1,
                     control2,
                     pi2);
}

qreal KisToolFreehandHelper::Private::effectiveSmoothnessDistance(qreal speed) const
{
    qreal zoomingCoeff = 1.0;

    /// stabilizer has inverted meaning of the "scalable distance", because
    /// it measures "samples", but not "distance"

    if ((smoothingOptions->smoothingType() == KisSmoothingOptions::STABILIZER) ^
         smoothingOptions->useScalableDistance()) {

        zoomingCoeff = 1.0 / resources->effectiveZoom();
    }

    return zoomingCoeff * ((1.0 - speed) * smoothingOptions->smoothnessDistanceMax() + speed * smoothingOptions->smoothnessDistanceMin());
}

void KisToolFreehandHelper::paintEvent(KoPointerEvent *event)
{
    KisPaintInformation info =
            m_d->infoBuilder->continueStroke(event,
                                             elapsedStrokeTime());
    KisUpdateTimeMonitor::instance()->reportMouseMove(info.pos());

    paint(info);
}


void KisToolFreehandHelper::paint(KisPaintInformation &info)
{
    // Giga Sketch QuickShape.
    if (m_d->quickShapeDone) {
        // The shape is drawn; moving the pen now adjusts it (rotate/scale).
        m_d->quickShapePen = info.pos();
        if (!m_d->quickShapeRepaintTimer.isActive()) {
            m_d->quickShapeRepaintTimer.start();
        }
        return;
    }
    if (m_d->quickShapeEnabled && m_d->strokeId) {
        m_d->quickShapePoints << info.pos();
        m_d->quickShapePressures << info.pressure();
        m_d->quickShapeLastInfo = info;
        // Restart the "held still" countdown whenever the pen really moves
        // (tablets keep sending events while resting, with tiny jitter).
        const qreal moveThreshold = 3.0 / qMax(currentZoom(), 1e-3); // 3 screen px
        if (QLineF(info.pos(), m_d->quickShapeHoldPos).length() > moveThreshold
                || !m_d->quickShapeTimer.isActive()) {
            m_d->quickShapeHoldPos = info.pos();
            m_d->quickShapeTimer.start();
        }
    }

    /**
     * Smooth the coordinates out using the history and the
     * distance. This is a heavily modified version of an algo used in
     * Gimp and described in https://bugs.kde.org/show_bug.cgi?id=281267 and
     * https://w.atwiki.jp/sigetch_2007/pages/17.html.  The main
     * differences are:
     *
     * 1) It uses 'distance' instead of 'velocity', since time
     *    measurements are too unstable in realworld environment
     *
     * 2) There is no 'Quality' parameter, since the number of samples
     *    is calculated automatically
     *
     * 3) 'Tail Aggressiveness' is used for controlling the end of the
     *    stroke
     *
     * 4) The formula is a little bit different: 'Distance' parameter
     *    stands for $3 \Sigma$
     */

    KisPaintInformation lastUsedPaintInformation;

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::WEIGHTED_SMOOTHING
        && (m_d->smoothingOptions->smoothnessDistanceMin() > 0.0
            || m_d->smoothingOptions->smoothnessDistanceMax() > 0.0)) {

        { // initialize current distance
            QPointF prevPos;

            if (!m_d->history.isEmpty()) {
                const KisPaintInformation &prevPi = m_d->history.last();
                prevPos = prevPi.pos();
            } else {
                prevPos = m_d->previousPaintInformation.pos();
            }

            qreal currentDistance = QVector2D(info.pos() - prevPos).length();
            m_d->distanceHistory.append(currentDistance);
        }

        m_d->history.append(info);

        qreal x = 0.0;
        qreal y = 0.0;

        if (m_d->history.size() > 3) {
            const qreal sigma = m_d->effectiveSmoothnessDistance(m_d->previousPaintInformation.drawingSpeed()) / 3.0; // '3.0' for (3 * sigma) range

            qreal gaussianWeight = 1 / (sqrt(2 * M_PI) * sigma);
            qreal gaussianWeight2 = sigma * sigma;
            qreal distanceSum = 0.0;
            qreal scaleSum = 0.0;
            qreal pressure = 0.0;
            qreal baseRate = 0.0;

            Q_ASSERT(m_d->history.size() == m_d->distanceHistory.size());

            for (int i = m_d->history.size() - 1; i >= 0; i--) {
                qreal rate = 0.0;

                const KisPaintInformation nextInfo = m_d->history.at(i);
                double distance = m_d->distanceHistory.at(i);
                Q_ASSERT(distance >= 0.0);

                qreal pressureGrad = 0.0;
                if (i < m_d->history.size() - 1) {
                    pressureGrad = nextInfo.pressure() - m_d->history.at(i + 1).pressure();

                    const qreal tailAggressiveness = 40.0 * m_d->smoothingOptions->tailAggressiveness();

                    if (pressureGrad > 0.0 ) {
                        pressureGrad *= tailAggressiveness * (1.0 - nextInfo.pressure());
                        distance += pressureGrad * 3.0 * sigma; // (3 * sigma) --- holds > 90% of the region
                    }
                }

                if (gaussianWeight2 != 0.0) {
                    distanceSum += distance;
                    rate = gaussianWeight * exp(-distanceSum * distanceSum / (2 * gaussianWeight2));
                }

                if (m_d->history.size() - i == 1) {
                    baseRate = rate;
                } else if (baseRate / rate > 100) {
                    break;
                }

                scaleSum += rate;
                x += rate * nextInfo.pos().x();
                y += rate * nextInfo.pos().y();

                if (m_d->smoothingOptions->smoothPressure()) {
                    pressure += rate * nextInfo.pressure();
                }
            }

            if (scaleSum != 0.0) {
                x /= scaleSum;
                y /= scaleSum;

                if (m_d->smoothingOptions->smoothPressure()) {
                    pressure /= scaleSum;
                }
            }

            if ((x != 0.0 && y != 0.0) || (x == info.pos().x() && y == info.pos().y())) {
                info.setPos(QPointF(x, y));
                if (m_d->smoothingOptions->smoothPressure()) {
                    info.setPressure(pressure);
                }
                m_d->history.last() = info;
            }
        }
    }
 
    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::SIMPLE_SMOOTHING
            || m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::WEIGHTED_SMOOTHING)
        {
            // Now paint between the coordinates, using the bezier curve interpolation
            if (!m_d->haveTangent) {
                m_d->haveTangent = true;
                m_d->previousTangent =
                    (info.pos() - m_d->previousPaintInformation.pos()) /
                    qMax(qreal(1.0), info.currentTime() - m_d->previousPaintInformation.currentTime());
            } else {
                QPointF newTangent = (info.pos() - m_d->olderPaintInformation.pos()) /
                    qMax(qreal(1.0), info.currentTime() - m_d->olderPaintInformation.currentTime());

                if (newTangent.isNull() || m_d->previousTangent.isNull())
                {
                    paintLine(m_d->previousPaintInformation, info);
                } else {
                    paintBezierSegment(m_d->olderPaintInformation, m_d->previousPaintInformation,
                                    m_d->previousTangent, newTangent);
                }

                m_d->previousTangent = newTangent;
            }
            m_d->olderPaintInformation = m_d->previousPaintInformation;

            // Enable stroke timeout only when not airbrushing.
            if (!m_d->airbrushingTimer.isActive()) {
                m_d->strokeTimeoutTimer.start(100);
            }
        }

    else if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::NO_SMOOTHING){
        paintLine(m_d->previousPaintInformation, info);
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::PIXEL_PERFECT) {
        QPoint currentPixelPos = Private::toPixelPos(info.pos());

        // First pixel is always perfect.
        if (!m_d->hasLastDrawnPixel) {
            Private::setPaintInfoPixelPos(info, currentPixelPos);
            paintLine(info, info);
            m_d->lastDrawnPixel = currentPixelPos;
            m_d->hasLastDrawnPixel = true;
            m_d->hasTentativePixel = false;
            m_d->olderPaintInformation = info;

        } else {
            // Check if we need to flush a currently stashed tentative pixel.
            bool lastTentative = m_d->isTentativePixel(currentPixelPos);
            if (m_d->hasTentativePixel && !lastTentative) {
                Private::setPaintInfoPixelPos(m_d->tentativePaintInformation, m_d->tentativePixel);
                paintLine(m_d->olderPaintInformation, m_d->tentativePaintInformation);
                m_d->hasTentativePixel = false;
                m_d->lastDrawnPixel = m_d->tentativePixel;
                m_d->olderPaintInformation = m_d->tentativePaintInformation;
                lastTentative = m_d->isTentativePixel(currentPixelPos);
            }

            // If this pixel is too close to the previously drawn one, we mark
            // it as tentative and wait for further movements to make sure we
            // don't put it down in a place that generates a jag. If there is
            // already a tentative pixel, it will be clobbered.
            if (lastTentative) {
                m_d->hasTentativePixel = true;
                m_d->tentativePixel = currentPixelPos;
                m_d->tentativePaintInformation = info;
            } else {
                Private::setPaintInfoPixelPos(info, currentPixelPos);
                paintLine(m_d->olderPaintInformation, info);
                m_d->lastDrawnPixel = currentPixelPos;
                m_d->olderPaintInformation = info;
                // Don't need to fiddle with hasLastTentativePixel here, it can
                // only ever be false here due to the previous condition.
            }
        }
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::CURVE_SMOOTHING) {
        if (!m_d->usingCurveSmoother) {
            curveStart(m_d->previousPaintInformation);
        }
        QVector<KisCurveSmoother::Segment> segments;
        m_d->curveSmoother.addSample(info, segments);
        curvePaintSegments(segments);
        m_d->lastCurveEventTime = elapsedStrokeTime();
        // The line (not the pen) is where painting continues from.
        m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::STABILIZER) {
        m_d->stabilizedSampler.addEvent(info);
        if (m_d->stabilizerDelayedPaintHelper.running()) {
            // Paint here so we don't have to rely on the timer
            // This is just a tricky source for a relatively stable 7ms "timer"
            m_d->stabilizerDelayedPaintHelper.paintSome();
        }
    } else if (m_d->smoothingOptions->smoothingType() != KisSmoothingOptions::CURVE_SMOOTHING) {
        m_d->previousPaintInformation = info;
    }

    if(m_d->airbrushingTimer.isActive()) {
        m_d->airbrushingTimer.start();
    }
}

void KisToolFreehandHelper::endPaint()
{
    if (m_d->curveTailPending) return; // already ending

    // QuickShape: make sure the last adjustment is painted before committing.
    if (m_d->quickShapeDone && m_d->quickShapeRepaintTimer.isActive()) {
        m_d->quickShapeRepaintTimer.stop();
        quickShapeRepaintTimeout();
    }

    // Smooth Curve: paint the rest of the line (with catch-up) before the
    // generic end-of-stroke handling in endPaintImpl().
    if (m_d->usingCurveSmoother) {
        const int tailTime = m_d->smoothingOptions->curveCatchUpTime();

        // Animate only on a real canvas image. The stroke stays open while
        // the tail glides in, so the strokes facade must be the image that
        // our resources snapshot keeps alive (not, e.g., the scratch pad).
        const bool onCanvasImage = m_d->resources && m_d->resources->image() &&
            m_d->strokesFacade == static_cast<KisStrokesFacade*>(m_d->resources->image().data());

        if (m_d->smoothingOptions->curveCatchUp() && tailTime > 0 && onCanvasImage &&
                m_d->curveSmoother.lagInScreenPixels() > 0.5) {

            m_d->curveRestTimer.stop();
            if (m_d->airbrushingTimer.isActive()) {
                m_d->airbrushingTimer.stop();
            }
            if (!taperStartTail(elapsedStrokeTime(), tailTime)) {
                m_d->curveSmoother.startTail(elapsedStrokeTime(), tailTime);
            }
            m_d->curveTailPending = true;
            m_d->curveTailTimer.start();
            return; // endPaintImpl() runs when the tail lands
        }
        curveEnd();
    }

    endPaintImpl();
}

void KisToolFreehandHelper::endPaintImpl()
{
    m_d->quickShapeTimer.stop();

    if (!m_d->hasPaintAtLeastOnce) {
        paintAt(m_d->previousPaintInformation);
    } else if (m_d->smoothingOptions->smoothingType() != KisSmoothingOptions::NO_SMOOTHING) {
        finishStroke();
    }
    m_d->strokeTimeoutTimer.stop();

    if(m_d->airbrushingTimer.isActive()) {
        m_d->airbrushingTimer.stop();
    }

    if (m_d->smoothingOptions->smoothingType() == KisSmoothingOptions::STABILIZER) {
        stabilizerEnd();
    }

    if (m_d->asyncUpdateHelper.isActive()) {
        m_d->asyncUpdateHelper.endUpdateStream();
    }

    /**
     * There might be some timer events still pending, so
     * we should cancel them. Use this flag for the purpose.
     * Please note that we are not in MT here, so no mutex
     * is needed
     */
    m_d->strokeInfos.clear();

    // last update to complete rendering if there is still something pending
    m_d->strokesFacade->addJob(m_d->strokeId,
       new KisAsynchronousStrokeUpdateHelper::UpdateData(true));

    m_d->strokesFacade->endStroke(m_d->strokeId);
    m_d->strokeId.clear();
    m_d->infoBuilder->reset();

    GigaLastStroke::finish(); // Giga Sketch: this is now "the last stroke"
}

void KisToolFreehandHelper::cancelPaint()
{
    if (!m_d->strokeId) return;

    // The pen already lifted; don't throw that stroke away, just finish it.
    if (m_d->curveTailPending) {
        finishPendingTail();
        return;
    }

    m_d->strokeTimeoutTimer.stop();

    if (m_d->airbrushingTimer.isActive()) {
        m_d->airbrushingTimer.stop();
    }

    if (m_d->asyncUpdateHelper.isActive()) {
        m_d->asyncUpdateHelper.cancelUpdateStream();
    }

    if (m_d->stabilizerPollTimer.isActive()) {
        m_d->stabilizerPollTimer.stop();
    }

    if (m_d->stabilizerDelayedPaintHelper.running()) {
        m_d->stabilizerDelayedPaintHelper.cancel();
    }

    m_d->quickShapeTimer.stop();
    m_d->quickShapeRepaintTimer.stop();

    // Smooth Curve: drop the pending tail, nothing more gets painted.
    m_d->curveRestTimer.stop();
    m_d->usingCurveSmoother = false;
    m_d->taperHeld.clear(); // Giga Sketch taper: held-back end is dropped too
    m_d->taperHeldLength = 0.0;
    m_d->taperHoldsEnd = false;
    m_d->taperTailActive = false;

    // see a comment in endPaint()
    m_d->strokeInfos.clear();

    m_d->strokesFacade->cancelStroke(m_d->strokeId);
    m_d->strokeId.clear();

    GigaLastStroke::abort(); // Giga Sketch: nothing was painted
}

int KisToolFreehandHelper::elapsedStrokeTime() const
{
    return m_d->strokeTime.elapsed();
}

void KisToolFreehandHelper::stabilizerStart(KisPaintInformation firstPaintInfo)
{
    m_d->usingStabilizer = true;
    // FIXME: Ugly hack, this is no a "distance" in any way
    int sampleSize = qRound(m_d->effectiveSmoothnessDistance(firstPaintInfo.drawingSpeed()));
    sampleSize = qMax(3, sampleSize);

    // Fill the deque with the current value repeated until filling the sample
    m_d->stabilizerDeque.clear();
    for (int i = sampleSize; i > 0; i--) {
        m_d->stabilizerDeque.enqueue(firstPaintInfo);
    }

    // Poll and draw regularly
    KisConfig cfg(true);
    int stabilizerSampleSize = cfg.stabilizerSampleSize();
    m_d->stabilizerPollTimer.setInterval(stabilizerSampleSize);
    m_d->stabilizerPollTimer.start();

    bool delayedPaintEnabled = cfg.stabilizerDelayedPaint();
    if (delayedPaintEnabled) {
        m_d->stabilizerDelayedPaintHelper.start(firstPaintInfo);
    }

    m_d->stabilizedSampler.clear();
    m_d->stabilizedSampler.addEvent(firstPaintInfo);
}

KisPaintInformation
KisToolFreehandHelper::getStabilizedPaintInfo(const QQueue<KisPaintInformation> &queue,
                                              const KisPaintInformation &lastPaintInfo)
{
    KisPaintInformation result(lastPaintInfo.pos(),
                               lastPaintInfo.pressure(),
                               lastPaintInfo.xTilt(),
                               lastPaintInfo.yTilt(),
                               lastPaintInfo.rotation(),
                               lastPaintInfo.tangentialPressure(),
                               lastPaintInfo.perspective(),
                               elapsedStrokeTime(),
                               lastPaintInfo.drawingSpeed());

    result.setCanvasRotation(lastPaintInfo.canvasRotation());
    result.setCanvasMirroredH(lastPaintInfo.canvasMirroredH());
    result.setCanvasMirroredV(lastPaintInfo.canvasMirroredV());

    if (queue.size() > 1) {
        QQueue<KisPaintInformation>::const_iterator it = queue.constBegin();
        QQueue<KisPaintInformation>::const_iterator end = queue.constEnd();

        /**
         * The first point is going to be overridden by lastPaintInfo, skip it.
         */
        it++;
        int i = 2;

        if (m_d->smoothingOptions->stabilizeSensors()) {
            while (it != end) {
                qreal k = qreal(i - 1) / i; // coeff for uniform averaging
                result.KisPaintInformation::mixOtherWithoutTime(k, *it);
                it++;
                i++;
            }
        } else{
            while (it != end) {
                qreal k = qreal(i - 1) / i; // coeff for uniform averaging
                result.KisPaintInformation::mixOtherOnlyPosition(k, *it);
                it++;
                i++;
            }
        }
    }

    return result;
}

void KisToolFreehandHelper::stabilizerPollAndPaint()
{
    KisStabilizedEventsSampler::iterator it;
    KisStabilizedEventsSampler::iterator end;
    std::tie(it, end) = m_d->stabilizedSampler.range();
    QVector<KisPaintInformation> delayedPaintTodoItems;

    for (; it != end; ++it) {
        KisPaintInformation sampledInfo = *it;

        bool canPaint = true;

        if (m_d->smoothingOptions->useDelayDistance()) {
            const qreal R = m_d->smoothingOptions->delayDistance() /
                    m_d->resources->effectiveZoom();

            QPointF diff = sampledInfo.pos() - m_d->previousPaintInformation.pos();
            qreal dx = sqrt(pow2(diff.x()) + pow2(diff.y()));

            if (!(dx > R)) {
                if (m_d->resources->needsAirbrushing()) {
                    sampledInfo.setPos(m_d->previousPaintInformation.pos());
                }
                else {
                    canPaint = false;
                }
            }
        }

        if (canPaint) {
            KisPaintInformation newInfo = getStabilizedPaintInfo(m_d->stabilizerDeque, sampledInfo);

            if (m_d->stabilizerDelayedPaintHelper.running()) {
                delayedPaintTodoItems.append(newInfo);
            } else {
                paintLine(m_d->previousPaintInformation, newInfo);
            }
            m_d->previousPaintInformation = newInfo;

            // Push the new entry through the queue
            m_d->stabilizerDeque.dequeue();
            m_d->stabilizerDeque.enqueue(sampledInfo);
        } else if (m_d->stabilizerDeque.head().pos() != m_d->previousPaintInformation.pos()) {
            QQueue<KisPaintInformation>::iterator it = m_d->stabilizerDeque.begin();
            QQueue<KisPaintInformation>::iterator end = m_d->stabilizerDeque.end();

            while (it != end) {
                *it = m_d->previousPaintInformation;
                ++it;
            }
        }
    }

    m_d->stabilizedSampler.clear();

    if (m_d->stabilizerDelayedPaintHelper.running()) {
        m_d->stabilizerDelayedPaintHelper.update(delayedPaintTodoItems);
    } else {
        Q_EMIT requestExplicitUpdateOutline();
    }
}

void KisToolFreehandHelper::stabilizerEnd()
{
    // Stop the timer
    m_d->stabilizerPollTimer.stop();

    // Finish the line
    if (m_d->smoothingOptions->finishStabilizedCurve()) {
        // Process all the existing events first
        stabilizerPollAndPaint();

        // Draw the finish line with pending events and a time override
        m_d->stabilizedSampler.addFinishingEvent(m_d->stabilizerDeque.size());
        stabilizerPollAndPaint();
    }

    if (m_d->stabilizerDelayedPaintHelper.running()) {
        m_d->stabilizerDelayedPaintHelper.end();
    }
    m_d->usingStabilizer = false;
}

void KisToolFreehandHelper::slotSmoothingTypeChanged()
{
    if (!isRunning()) {
        return;
    }
    KisSmoothingOptions::SmoothingType currentSmoothingType =
            m_d->smoothingOptions->smoothingType();
    if (m_d->usingStabilizer
            && (currentSmoothingType != KisSmoothingOptions::STABILIZER)) {
        stabilizerEnd();
    } else if (!m_d->usingStabilizer
            && (currentSmoothingType == KisSmoothingOptions::STABILIZER)) {
        stabilizerStart(m_d->previousPaintInformation);
    }

    if (m_d->curveTailPending) {
        finishPendingTail();
        return;
    }

    // Smooth Curve switched off mid-stroke: finish its pending tail.
    // (Switched on mid-stroke: paint() starts it on the next event.)
    if (m_d->usingCurveSmoother
            && currentSmoothingType != KisSmoothingOptions::CURVE_SMOOTHING) {
        curveEnd();
    }
}

void KisToolFreehandHelper::curveStart(const KisPaintInformation &firstPaintInfo)
{
    KisCurveSmoother::Params params;
    params.amount = m_d->smoothingOptions->curveAmount();
    params.speedInfluence = m_d->smoothingOptions->curveSpeedInfluence();
    params.pressureInfluence = m_d->smoothingOptions->curvePressureInfluence();
    params.zoom = m_d->resources ? m_d->resources->effectiveZoom() : currentZoom();

    m_d->curveSmoother.begin(firstPaintInfo, params);
    m_d->usingCurveSmoother = true;
    // Giga Sketch taper: the end taper needs the end of the line held back
    // until the pen lifts (only this mode can do that).
    m_d->taperHoldsEnd = m_d->taperEndPx > 0.0;
    m_d->taperHeld.clear();
    m_d->taperHeldLength = 0.0;
    m_d->taperTailActive = false;
    m_d->lastCurveEventTime = elapsedStrokeTime();

    if (m_d->smoothingOptions->curveCatchUp()) {
        m_d->curveRestTimer.start();
    }
}

void KisToolFreehandHelper::curveEnd()
{
    m_d->curveRestTimer.stop();
    if (!m_d->usingCurveSmoother) return;

    QVector<KisCurveSmoother::Segment> segments;
    m_d->curveSmoother.end(m_d->smoothingOptions->curveCatchUp(), segments);
    if (m_d->taperHoldsEnd) {
        taperFlushEnd(segments); // Giga Sketch: paint the held end, tapered
    } else {
        curvePaintSegments(segments);
    }
    m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
    m_d->usingCurveSmoother = false;
}

void KisToolFreehandHelper::quickShapeTimeout()
{
    if (!m_d->strokeId || m_d->quickShapeDone || m_d->curveTailPending || !m_d->quickShapeFacade) return;
    if (m_d->quickShapePoints.size() < 5) return;

    // Only snap on purpose: Ctrl held (unless "Require Ctrl" is off).
    // Shift as well = "perfect" (circle, square, 15-degree lines).
    const Qt::KeyboardModifiers mods = QGuiApplication::queryKeyboardModifiers();
    if (m_d->quickShapeNeedsModifier && !mods.testFlag(Qt::ControlModifier)) return;
    const bool perfect = mods.testFlag(Qt::ShiftModifier);

    const KisQuickShapeRecognizer::Result shape = KisQuickShapeRecognizer::recognize(m_d->quickShapePoints, perfect);
    if (!shape.isValid()) return; // keep the stroke as drawn

    m_d->quickShapeDone = true;

    // Pressure for the shape: the stroke's typical (median) pressure.
    QVector<qreal> pressures = m_d->quickShapePressures;
    std::sort(pressures.begin(), pressures.end());
    m_d->quickShapePressure = pressures.isEmpty() ? 1.0 : pressures[pressures.size() / 2];

    // Remember what's needed to adjust the shape while the pen stays down.
    m_d->quickShapePath = shape.path;
    m_d->quickShapeIsLine = shape.type == KisQuickShapeRecognizer::Line;
    const bool closed = shape.type == KisQuickShapeRecognizer::Ellipse
                     || shape.type == KisQuickShapeRecognizer::Rectangle
                     || shape.type == KisQuickShapeRecognizer::Polygon;
    m_d->quickShapeAnchor = closed ? shape.path.boundingRect().center()
                                   : QPointF(shape.path.elementAt(0));
    m_d->quickShapeGrab = m_d->quickShapeLastInfo.pos();
    m_d->quickShapePen = m_d->quickShapeGrab;

    // Stop all smoothing machinery of the freehand stroke.
    m_d->strokeTimeoutTimer.stop();
    m_d->curveRestTimer.stop();
    m_d->usingCurveSmoother = false;
    m_d->taperHoldsEnd = false; // Giga Sketch taper: the stroke is replaced anyway
    m_d->taperHeld.clear();
    m_d->taperHeldLength = 0.0;
    m_d->haveTangent = false;
    if (m_d->stabilizerPollTimer.isActive()) m_d->stabilizerPollTimer.stop();
    if (m_d->stabilizerDelayedPaintHelper.running()) m_d->stabilizerDelayedPaintHelper.cancel();
    m_d->usingStabilizer = false;
    if (m_d->airbrushingTimer.isActive()) m_d->airbrushingTimer.stop();

    quickShapeReplaceStroke(shape.path);
}

void KisToolFreehandHelper::quickShapeRepaintTimeout()
{
    if (!m_d->quickShapeDone || !m_d->strokeId) return;

    // Similarity transform about the anchor that carries the grab point to
    // the pen: the end of a line follows the pen; closed shapes scale and
    // rotate around their center.
    const QPointF from = m_d->quickShapeGrab - m_d->quickShapeAnchor;
    QPointF to = m_d->quickShapePen - m_d->quickShapeAnchor;
    const qreal fromLength = std::hypot(from.x(), from.y());
    qreal toLength = std::hypot(to.x(), to.y());
    if (fromLength < 1e-3 || toLength < 1e-3) return;

    qreal angle = std::atan2(to.y(), to.x()) - std::atan2(from.y(), from.x());
    if (m_d->quickShapeIsLine && QGuiApplication::queryKeyboardModifiers().testFlag(Qt::ShiftModifier)) {
        // Perfect line: snap its absolute direction to 15-degree steps.
        const QPointF lineDir = QPointF(m_d->quickShapePath.elementAt(1)) - QPointF(m_d->quickShapePath.elementAt(0));
        const qreal step = M_PI / 12.0;
        const qreal absolute = std::atan2(lineDir.y(), lineDir.x()) + angle;
        angle += std::round(absolute / step) * step - absolute;
    }

    QTransform t;
    t.translate(m_d->quickShapeAnchor.x(), m_d->quickShapeAnchor.y());
    t.rotateRadians(angle);
    t.scale(toLength / fromLength, toLength / fromLength);
    t.translate(-m_d->quickShapeAnchor.x(), -m_d->quickShapeAnchor.y());

    quickShapeReplaceStroke(t.map(m_d->quickShapePath));
}

void KisToolFreehandHelper::quickShapeReplaceStroke(const QPainterPath &path)
{
    if (!m_d->strokeId || !m_d->quickShapeFacade || path.elementCount() == 0) return;

    // 1. Cancel the current stroke: Krita rolls back everything it painted
    //    (the same path as pressing Esc mid-stroke).
    if (m_d->asyncUpdateHelper.isActive()) m_d->asyncUpdateHelper.cancelUpdateStream();
    m_d->strokeInfos.clear();
    m_d->strokesFacade->cancelStroke(m_d->strokeId);
    m_d->strokeId.clear();

    // 2. Start a fresh stroke and paint the path with the same brush.
    const qreal pressure = m_d->quickShapePressure;
    auto infoAt = [this, pressure](const QPointF &pos) {
        KisPaintInformation pi = m_d->quickShapeLastInfo;
        pi.setPos(pos);
        pi.setPressure(pressure);
        return pi;
    };
    const QPointF startPos = path.elementAt(0);

    m_d->quickShapeRepainting = true;
    initPaintImpl(0.0, infoAt(startPos), m_d->resourceManager, m_d->quickShapeImage, m_d->quickShapeNode,
                  m_d->quickShapeFacade, m_d->quickShapeOverrideNode, m_d->quickShapeBounds);
    m_d->quickShapeRepainting = false;
    // Airbrush-type brushes restart their timer in initPaintImpl; it would
    // feed the shape's end point back in as if it were the pen. The shape
    // is painted explicitly, so it isn't needed.
    m_d->airbrushingTimer.stop();

    QPointF current = startPos;
    for (int i = 0; i < path.elementCount(); i++) {
        const QPainterPath::Element e = path.elementAt(i);
        if (e.isMoveTo()) {
            current = e;
        } else if (e.isLineTo()) {
            paintLine(infoAt(current), infoAt(e));
            current = e;
        } else if (e.isCurveTo() && i + 2 < path.elementCount()) {
            const QPointF c1 = e;
            const QPointF c2 = path.elementAt(i + 1);
            const QPointF end = path.elementAt(i + 2);
            paintBezierCurve(infoAt(current), c1, c2, infoAt(end));
            current = end;
            i += 2;
        }
    }
    m_d->previousPaintInformation = infoAt(current);
    Q_EMIT requestExplicitUpdateOutline();
}

void KisToolFreehandHelper::curveTailTimeout()
{
    if (!m_d->curveTailPending) {
        m_d->curveTailTimer.stop();
        return;
    }

    bool landed = false;
    if (m_d->taperTailActive) {
        landed = taperTailStep(elapsedStrokeTime(), false); // Giga Sketch taper
    } else {
        QVector<KisCurveSmoother::Segment> segments;
        landed = m_d->curveSmoother.tailStep(elapsedStrokeTime(), segments);
        curvePaintSegments(segments);
        m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
    }
    Q_EMIT requestExplicitUpdateOutline();

    if (landed) {
        m_d->curveTailTimer.stop();
        m_d->curveTailPending = false;
        m_d->usingCurveSmoother = false;
        endPaintImpl();
    }
}

bool KisToolFreehandHelper::isTailPending() const
{
    return m_d->curveTailPending;
}

void KisToolFreehandHelper::finishPendingTail()
{
    if (!m_d->curveTailPending) return;

    m_d->curveTailTimer.stop();
    if (m_d->taperTailActive) {
        taperTailStep(elapsedStrokeTime(), true); // Giga Sketch taper: paint the rest now
    } else {
        QVector<KisCurveSmoother::Segment> segments;
        m_d->curveSmoother.end(true, segments); // jump the rest of the way
        curvePaintSegments(segments);
        m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
    }
    m_d->curveTailPending = false;
    m_d->usingCurveSmoother = false;
    endPaintImpl();
}

void KisToolFreehandHelper::curvePaintSegments(const QVector<KisCurveSmoother::Segment> &segments)
{
    // Each segment becomes one Bézier job. The brush engine stamps dabs
    // along it on its worker threads, exactly like the Basic smoothing mode.
    if (!m_d->taperHoldsEnd) {
        for (const KisCurveSmoother::Segment &segment : segments) {
            paintBezierCurve(segment.p1, segment.control1, segment.control2, segment.p2);
        }
        return;
    }

    // Giga Sketch taper: keep the last taperEndPx of the line unpainted
    // (shown as a thin line) so it can be tapered when the pen lifts.
    for (const KisCurveSmoother::Segment &segment : segments) {
        Private::TaperSegment held;
        held.segment = segment;
        held.length = Private::segmentLength(segment);
        m_d->taperHeld.append(held);
        m_d->taperHeldLength += held.length;
    }
    while (!m_d->taperHeld.isEmpty() &&
           m_d->taperHeldLength - m_d->taperHeld.first().length >= m_d->taperEndPx) {
        const Private::TaperSegment front = m_d->taperHeld.takeFirst();
        m_d->taperHeldLength -= front.length;
        taperPaintSegment(front.segment, 1.0, 1.0);
    }
}

void KisToolFreehandHelper::taperBegin()
{
    m_d->taper = GigaTaperSettings();
    m_d->taperStartPx = 0.0;
    m_d->taperEndPx = 0.0;
    m_d->taperDistance.clear();
    m_d->taperEnd1 = m_d->taperEnd2 = 1.0;
    m_d->taperHoldsEnd = false;
    m_d->taperHeld.clear();
    m_d->taperHeldLength = 0.0;
    m_d->taperTailActive = false;

    KisPaintOpPresetSP preset = m_d->resources ? m_d->resources->currentPaintOpPreset() : KisPaintOpPresetSP();
    if (!preset || !preset->settings()) return;

    m_d->taper = GigaTaperSettings::read(preset->settings().data());
    if (!m_d->taper.isActive()) return;

    // Lengths are in brush sizes, so a taper looks the same on a thin liner
    // and on a big brush.
    const qreal diameter = qMax(qreal(1.0), preset->settings()->paintOpSize());
    m_d->taperStartPx = m_d->taper.startLength * diameter;
    m_d->taperEndPx = m_d->taper.endLength * diameter;
}

void KisToolFreehandHelper::taperApply(int strokeInfoId, KisPaintInformation &pi1,
                                       KisPaintInformation *pi2, qreal length)
{
    if (!m_d->taper.isActive()) return;

    if (m_d->taperDistance.size() <= strokeInfoId) {
        m_d->taperDistance.resize(strokeInfoId + 1);
    }
    qreal &distance = m_d->taperDistance[strokeInfoId];

    // A single dab at the very start (a tap) is never tapered away.
    if (!pi2 && distance <= 0.0) return;

    const qreal start1 = GigaTaperSettings::ramp(distance, m_d->taperStartPx);
    const qreal r1 = start1 * m_d->taperEnd1;
    pi1.setGigaTaper(m_d->taper.sizeFactor(r1, pi1.pressure()),
                     m_d->taper.opacityFactor(r1, pi1.pressure()));

    if (pi2) {
        distance += qMax(qreal(0.0), length);
        const qreal start2 = GigaTaperSettings::ramp(distance, m_d->taperStartPx);
        const qreal r2 = start2 * m_d->taperEnd2;
        pi2->setGigaTaper(m_d->taper.sizeFactor(r2, pi2->pressure()),
                          m_d->taper.opacityFactor(r2, pi2->pressure()));
    }
}

void KisToolFreehandHelper::taperPaintSegment(const KisCurveSmoother::Segment &segment,
                                              qreal end1, qreal end2)
{
    // The end ramps are picked up by the low-level paintBezierCurve(), also
    // for every hand of the multibrush (it overrides the high-level call).
    m_d->taperEnd1 = end1;
    m_d->taperEnd2 = end2;
    paintBezierCurve(segment.p1, segment.control1, segment.control2, segment.p2);
    m_d->taperEnd1 = m_d->taperEnd2 = 1.0;
    m_d->previousPaintInformation = segment.p2;
}

void KisToolFreehandHelper::taperFlushEnd(const QVector<KisCurveSmoother::Segment> &finalSegments)
{
    for (const KisCurveSmoother::Segment &segment : finalSegments) {
        Private::TaperSegment held;
        held.segment = segment;
        held.length = Private::segmentLength(segment);
        m_d->taperHeld.append(held);
        m_d->taperHeldLength += held.length;
    }

    m_d->assignTaperEndRamps();

    for (const Private::TaperSegment &held : std::as_const(m_d->taperHeld)) {
        taperPaintSegment(held.segment, held.end1, held.end2);
    }
    m_d->taperHeld.clear();
    m_d->taperHeldLength = 0.0;
    m_d->taperHoldsEnd = false;
}

bool KisToolFreehandHelper::taperStartTail(int nowMs, int durationMs)
{
    if (!m_d->taperHoldsEnd) return false;

    // The tail's path is decided by the smoother alone (easing toward the
    // pen-up point), so run it to the end right away on a copy. Then the
    // whole rest of the line is known and the end taper can be exact; the
    // segments are played back over time like the normal tail.
    KisCurveSmoother sim = m_d->curveSmoother;
    sim.startTail(nowMs, durationMs);

    const int step = 8; // same rate as curveTailTimer
    int t = nowMs;
    bool landed = false;
    for (int i = 0; i < 2000 && !landed; i++) {
        t += step;
        QVector<KisCurveSmoother::Segment> segments;
        landed = sim.tailStep(t, segments);
        for (const KisCurveSmoother::Segment &segment : segments) {
            Private::TaperSegment held;
            held.segment = segment;
            held.length = Private::segmentLength(segment);
            held.time = t;
            m_d->taperHeld.append(held);
            m_d->taperHeldLength += held.length;
        }
    }
    if (!landed) {
        QVector<KisCurveSmoother::Segment> segments;
        sim.end(true, segments);
        for (const KisCurveSmoother::Segment &segment : segments) {
            Private::TaperSegment held;
            held.segment = segment;
            held.length = Private::segmentLength(segment);
            held.time = t;
            m_d->taperHeld.append(held);
            m_d->taperHeldLength += held.length;
        }
    }

    m_d->assignTaperEndRamps();

    m_d->taperTailFinalState = sim;
    m_d->taperTailActive = true;
    m_d->taperTailIndex = 0;
    return true;
}

bool KisToolFreehandHelper::taperTailStep(int nowMs, bool finishNow)
{
    // Segments held back before the lift have time 0: they go out at once.
    while (m_d->taperTailIndex < m_d->taperHeld.size() &&
           (finishNow || m_d->taperHeld[m_d->taperTailIndex].time <= nowMs)) {
        const Private::TaperSegment &held = m_d->taperHeld[m_d->taperTailIndex];
        taperPaintSegment(held.segment, held.end1, held.end2);
        m_d->taperTailIndex++;
    }

    if (m_d->taperTailIndex < m_d->taperHeld.size()) return false;

    m_d->curveSmoother = m_d->taperTailFinalState;
    m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
    m_d->taperHeld.clear();
    m_d->taperHeldLength = 0.0;
    m_d->taperTailActive = false;
    m_d->taperHoldsEnd = false;
    return true;
}

QPolygonF KisToolFreehandHelper::taperHeldPath() const
{
    QPolygonF path;
    for (int i = m_d->taperTailActive ? m_d->taperTailIndex : 0; i < m_d->taperHeld.size(); i++) {
        const KisCurveSmoother::Segment &s = m_d->taperHeld[i].segment;
        if (path.isEmpty()) path << s.p1.pos();
        // a few points along the curve, enough for a thin preview line
        for (int k = 1; k <= 4; k++) {
            const qreal t = k / 4.0, u = 1.0 - t;
            path << u*u*u * s.p1.pos() + 3*u*u*t * s.control1 + 3*u*t*t * s.control2 + t*t*t * s.p2.pos();
        }
    }
    return path;
}

void KisToolFreehandHelper::curveRestTimeout()
{
    // Runs on the GUI thread. If the pen has been still for a moment, pull
    // the line one step toward it, so it doesn't stay stuck behind.
    if (!m_d->usingCurveSmoother || m_d->strokeInfos.isEmpty()) return;

    const int now = elapsedStrokeTime();
    if (now - m_d->lastCurveEventTime < m_d->curveRestTimer.interval()) {
        return; // the pen is moving; real events will move the line
    }

    QVector<KisCurveSmoother::Segment> segments;
    m_d->curveSmoother.catchUpStep(now, segments);
    if (!segments.isEmpty()) {
        curvePaintSegments(segments);
        m_d->previousPaintInformation = m_d->curveSmoother.lastSmoothedInfo();
        Q_EMIT requestExplicitUpdateOutline();
    }
}

void KisToolFreehandHelper::finishStroke()
{
    if (m_d->haveTangent) {
        m_d->haveTangent = false;

        QPointF newTangent = (m_d->previousPaintInformation.pos() - m_d->olderPaintInformation.pos()) /
            qMax(qreal(1.0), m_d->previousPaintInformation.currentTime() - m_d->olderPaintInformation.currentTime());

        paintBezierSegment(m_d->olderPaintInformation,
                           m_d->previousPaintInformation,
                           m_d->previousTangent,
                           newTangent);
    }
    
}

void KisToolFreehandHelper::doAirbrushing()
{
    // Check that the stroke hasn't ended.
    if (!m_d->strokeInfos.isEmpty()) {

        // Add a new painting update at a point identical to the previous one, except for the time
        // and speed information.
        // Smooth Curve: the pen is at the last raw sample; the line
        // (previousPaintInformation) lags behind it.
        const KisPaintInformation prevPaint = m_d->usingCurveSmoother
            ? m_d->curveSmoother.lastRawInfo()
            : m_d->previousPaintInformation;
        KisPaintInformation nextPaint(prevPaint.pos(),
                                      prevPaint.pressure(),
                                      prevPaint.xTilt(),
                                      prevPaint.yTilt(),
                                      prevPaint.rotation(),
                                      prevPaint.tangentialPressure(),
                                      prevPaint.perspective(),
                                      elapsedStrokeTime(),
                                      0.0);
        nextPaint.setCanvasRotation(prevPaint.canvasRotation());
        nextPaint.setCanvasMirroredH(prevPaint.canvasMirroredH());
        nextPaint.setCanvasMirroredV(prevPaint.canvasMirroredV());
        paint(nextPaint);
    }
}

int KisToolFreehandHelper::computeAirbrushTimerInterval() const
{
    qreal realInterval = m_d->resources->airbrushingInterval() * AIRBRUSH_INTERVAL_FACTOR;
    return qMax(1, qFloor(realInterval));
}

qreal KisToolFreehandHelper::currentZoom() const
{
    return m_d->resourceManager ? m_d->resourceManager->resource(KoCanvasResource::EffectiveZoom).toReal() : 1.0;
}

qreal KisToolFreehandHelper::currentPhysicalZoom() const
{
    return m_d->resourceManager ? m_d->resourceManager->resource(KoCanvasResource::EffectivePhysicalZoom).toReal() : 1.0;
}

void KisToolFreehandHelper::paintAt(int strokeInfoId,
                                    const KisPaintInformation &piIn)
{
    KisPaintInformation pi(piIn);
    taperApply(strokeInfoId, pi, nullptr, 0.0); // Giga Sketch taper

    m_d->hasPaintAtLeastOnce = true;
    m_d->strokesFacade->addJob(m_d->strokeId,
                               new FreehandStrokeStrategy::Data(strokeInfoId, pi));

    GigaLastStrokeRecord::Job job; // Giga Sketch: record for Transform Last Stroke
    job.type = GigaLastStrokeRecord::Point;
    job.strokeInfoId = strokeInfoId;
    job.pi1 = pi;
    GigaLastStroke::addJob(job);

}

void KisToolFreehandHelper::paintLine(int strokeInfoId,
                                      const KisPaintInformation &pi1In,
                                      const KisPaintInformation &pi2In)
{
    KisPaintInformation pi1(pi1In);
    KisPaintInformation pi2(pi2In);
    taperApply(strokeInfoId, pi1, &pi2, kisDistance(pi1.pos(), pi2.pos())); // Giga Sketch taper

    m_d->hasPaintAtLeastOnce = true;
    m_d->strokesFacade->addJob(m_d->strokeId,
                               new FreehandStrokeStrategy::Data(strokeInfoId, pi1, pi2));

    GigaLastStrokeRecord::Job job; // Giga Sketch: record for Transform Last Stroke
    job.type = GigaLastStrokeRecord::Line;
    job.strokeInfoId = strokeInfoId;
    job.pi1 = pi1;
    job.pi2 = pi2;
    GigaLastStroke::addJob(job);

}

void KisToolFreehandHelper::paintBezierCurve(int strokeInfoId,
                                             const KisPaintInformation &pi1In,
                                             const QPointF &control1,
                                             const QPointF &control2,
                                             const KisPaintInformation &pi2In)
{
    // Giga Sketch taper
    KisPaintInformation pi1(pi1In);
    KisPaintInformation pi2(pi2In);
    if (m_d->taper.isActive()) {
        KisCurveSmoother::Segment s{pi1, control1, control2, pi2};
        taperApply(strokeInfoId, pi1, &pi2, Private::segmentLength(s));
    }

#ifdef DEBUG_BEZIER_CURVES
    KisPaintInformation tpi1;
    KisPaintInformation tpi2;

    tpi1 = pi1;
    tpi2 = pi2;

    tpi1.setPressure(0.3);
    tpi2.setPressure(0.3);

    paintLine(tpi1, tpi2);

    tpi1.setPressure(0.6);
    tpi2.setPressure(0.3);

    tpi1.setPos(pi1.pos());
    tpi2.setPos(control1);
    paintLine(tpi1, tpi2);

    tpi1.setPos(pi2.pos());
    tpi2.setPos(control2);
    paintLine(tpi1, tpi2);
#endif

    m_d->hasPaintAtLeastOnce = true;
    m_d->strokesFacade->addJob(m_d->strokeId,
                               new FreehandStrokeStrategy::Data(strokeInfoId,
                                                                pi1, control1, control2, pi2));

    GigaLastStrokeRecord::Job job; // Giga Sketch: record for Transform Last Stroke
    job.type = GigaLastStrokeRecord::Curve;
    job.strokeInfoId = strokeInfoId;
    job.pi1 = pi1;
    job.pi2 = pi2;
    job.control1 = control1;
    job.control2 = control2;
    GigaLastStroke::addJob(job);

}

void KisToolFreehandHelper::createPainters(QVector<KisFreehandStrokeInfo*> &strokeInfos,
                                           const KisDistanceInformation &startDist)
{
    strokeInfos << new KisFreehandStrokeInfo(startDist);
}

void KisToolFreehandHelper::paintAt(const KisPaintInformation &pi)
{
    paintAt(0, pi);
}

void KisToolFreehandHelper::paintLine(const KisPaintInformation &pi1,
                                      const KisPaintInformation &pi2)
{
    paintLine(0, pi1, pi2);
}

void KisToolFreehandHelper::paintBezierCurve(const KisPaintInformation &pi1,
                                             const QPointF &control1,
                                             const QPointF &control2,
                                             const KisPaintInformation &pi2)
{
    paintBezierCurve(0, pi1, control1, control2, pi2);
}
