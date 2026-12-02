/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaLassoSmoother.h"

#include <QtMath>

#include "KisCurveSmoother.h"
#include "kis_config.h"

namespace {

constexpr qreal EPSILON = 1e-6;

// Output points closer than this (screen px) are skipped. The selection
// outline doesn't need more detail, and fewer points keep the preview fast.
constexpr qreal MIN_OUTPUT_SPACING = 0.75;

// Bézier segments are flattened into straight pieces about this long (screen px).
constexpr qreal FLATTEN_STEP = 2.0;

// Basic mode = Smooth Curve with these fixed settings: the curve through your
// points, with only a very light filter.
constexpr qreal BASIC_AMOUNT = 0.05;
constexpr qreal BASIC_SPEED_INFLUENCE = 0.5;

// Weighted smoothing stops summing once a point weighs 100x less than the newest.
constexpr qreal WEIGHT_RATIO_LIMIT = 100.0;
constexpr int MAX_HISTORY = 2000;

// The stabilizer stops catching up when the line is this close to the pen.
constexpr qreal REST_DONE_DISTANCE = 0.5; // screen px

qreal length(const QPointF &p)
{
    return std::sqrt(p.x() * p.x() + p.y() * p.y());
}

QPointF bezierPoint(const QPointF &p0, const QPointF &c1, const QPointF &c2, const QPointF &p1, qreal t)
{
    const qreal u = 1.0 - t;
    return u * u * u * p0 + 3 * u * u * t * c1 + 3 * u * t * t * c2 + t * t * t * p1;
}

KisPaintInformation infoAt(const QPointF &pos, int timeMs)
{
    // Pressure 1: the lasso has no pressure, and KisCurveSmoother's pressure
    // influence is set to 0 anyway.
    return KisPaintInformation(pos, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, timeMs, 0.0);
}

const char *KEY_MODE = "GigaLassoSmoothingMode";
const char *KEY_WEIGHTED = "GigaLassoSmoothingWeightedDistance";
const char *KEY_SAMPLES = "GigaLassoSmoothingStabilizerSamples";
const char *KEY_DELAY = "GigaLassoSmoothingStabilizerDelay";
const char *KEY_AMOUNT = "GigaLassoSmoothingCurveAmount";
const char *KEY_SPEED = "GigaLassoSmoothingCurveSpeedInfluence";
const char *KEY_FINISH = "GigaLassoSmoothingFinishAtPen";
const char *KEY_LAG = "GigaLassoSmoothingShowLagLine";

GigaLassoSmoothingSettings::Mode sanitizeMode(int value)
{
    switch (value) {
    case GigaLassoSmoothingSettings::Basic:
    case GigaLassoSmoothingSettings::Weighted:
    case GigaLassoSmoothingSettings::Stabilizer:
    case GigaLassoSmoothingSettings::SmoothCurve:
        return GigaLassoSmoothingSettings::Mode(value);
    default:
        return GigaLassoSmoothingSettings::None;
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------

GigaLassoSmoothingSettings *GigaLassoSmoothingSettings::instance()
{
    static GigaLassoSmoothingSettings *s = new GigaLassoSmoothingSettings();
    return s;
}

GigaLassoSmoothingSettings::GigaLassoSmoothingSettings()
{
    KisConfig cfg(true);
    Values v;
    v.mode = sanitizeMode(cfg.readEntry<int>(KEY_MODE, int(v.mode)));
    v.weightedDistance = qBound(1.0, cfg.readEntry<qreal>(KEY_WEIGHTED, v.weightedDistance), 500.0);
    v.stabilizerSamples = qBound(3, cfg.readEntry<int>(KEY_SAMPLES, v.stabilizerSamples), 200);
    v.stabilizerDelay = qBound(0.0, cfg.readEntry<qreal>(KEY_DELAY, v.stabilizerDelay), 200.0);
    v.curveAmount = qBound(0.0, cfg.readEntry<qreal>(KEY_AMOUNT, v.curveAmount), 1.0);
    v.curveSpeedInfluence = qBound(0.0, cfg.readEntry<qreal>(KEY_SPEED, v.curveSpeedInfluence), 1.0);
    v.finishAtPen = cfg.readEntry<bool>(KEY_FINISH, v.finishAtPen);
    v.showLagLine = cfg.readEntry<bool>(KEY_LAG, v.showLagLine);
    m_values = v;
}

void GigaLassoSmoothingSettings::setValues(const Values &values)
{
    m_values = values;
    m_values.mode = sanitizeMode(int(values.mode));

    KisConfig cfg(false);
    cfg.writeEntry<int>(KEY_MODE, int(m_values.mode));
    cfg.writeEntry<qreal>(KEY_WEIGHTED, m_values.weightedDistance);
    cfg.writeEntry<int>(KEY_SAMPLES, m_values.stabilizerSamples);
    cfg.writeEntry<qreal>(KEY_DELAY, m_values.stabilizerDelay);
    cfg.writeEntry<qreal>(KEY_AMOUNT, m_values.curveAmount);
    cfg.writeEntry<qreal>(KEY_SPEED, m_values.curveSpeedInfluence);
    cfg.writeEntry<bool>(KEY_FINISH, m_values.finishAtPen);
    cfg.writeEntry<bool>(KEY_LAG, m_values.showLagLine);

    Q_EMIT changed();
}

// ---------------------------------------------------------------------------
// Smoother
// ---------------------------------------------------------------------------

struct GigaLassoSmoother::PendingSegments {
    QVector<KisCurveSmoother::Segment> segments;
};

GigaLassoSmoother::GigaLassoSmoother(const GigaLassoSmoothingSettings::Values &values, qreal zoom)
    : m_values(values)
    , m_zoom(qMax(zoom, 1e-3))
    , m_segments(new PendingSegments)
{
}

GigaLassoSmoother::~GigaLassoSmoother()
{
}

bool GigaLassoSmoother::needsRestSteps() const
{
    return m_values.mode == GigaLassoSmoothingSettings::Stabilizer
        || m_values.mode == GigaLassoSmoothingSettings::SmoothCurve
        || m_values.mode == GigaLassoSmoothingSettings::Basic;
}

void GigaLassoSmoother::appendPoint(const QPointF &p, QVector<QPointF> &out, bool force)
{
    const qreal spacing = length(p - m_lastOut) * m_zoom;
    if (spacing < EPSILON) return;
    if (!force && spacing < MIN_OUTPUT_SPACING) return;
    out.append(p);
    m_lastOut = p;
}

void GigaLassoSmoother::begin(const QPointF &pos, int timeMs, QVector<QPointF> &out)
{
    m_pen = pos;
    m_lastOut = pos;
    out.append(pos);

    m_history.clear();
    m_distances.clear();
    m_queue.clear();
    m_curve.reset();
    m_segments->segments.clear();

    switch (m_values.mode) {
    case GigaLassoSmoothingSettings::Weighted:
        m_history.append(pos);
        m_distances.append(0.0);
        break;
    case GigaLassoSmoothingSettings::Stabilizer:
        // Like the brush: the queue starts full of the first point.
        for (int i = 0; i < m_values.stabilizerSamples; i++) {
            m_queue.enqueue(pos);
        }
        break;
    case GigaLassoSmoothingSettings::Basic:
    case GigaLassoSmoothingSettings::SmoothCurve: {
        KisCurveSmoother::Params params;
        const bool basic = m_values.mode == GigaLassoSmoothingSettings::Basic;
        params.amount = basic ? BASIC_AMOUNT : m_values.curveAmount;
        params.speedInfluence = basic ? BASIC_SPEED_INFLUENCE : m_values.curveSpeedInfluence;
        params.pressureInfluence = 0.0;
        params.zoom = m_zoom;
        m_curve.reset(new KisCurveSmoother);
        m_curve->begin(infoAt(pos, timeMs), params);
        break;
    }
    case GigaLassoSmoothingSettings::None:
        break;
    }
}

void GigaLassoSmoother::addSample(const QPointF &pos, int timeMs, QVector<QPointF> &out)
{
    const QPointF previousPen = m_pen;
    m_pen = pos;

    switch (m_values.mode) {
    case GigaLassoSmoothingSettings::None:
        appendPoint(pos, out, true);
        break;
    case GigaLassoSmoothingSettings::Weighted:
        m_distances.append(length(pos - previousPen));
        m_history.append(pos);
        if (m_history.size() > MAX_HISTORY) {
            m_history.removeFirst();
            m_distances.removeFirst();
        }
        appendPoint(weightedAverage(), out);
        break;
    case GigaLassoSmoothingSettings::Stabilizer:
        stabilizerFeed(pos, out);
        break;
    case GigaLassoSmoothingSettings::Basic:
    case GigaLassoSmoothingSettings::SmoothCurve:
        curveFeed(pos, timeMs, out);
        break;
    }
}

bool GigaLassoSmoother::restStep(int timeMs, QVector<QPointF> &out)
{
    switch (m_values.mode) {
    case GigaLassoSmoothingSettings::Stabilizer:
        // Like the brush's stabilizer: with no new events, the last pen
        // position is sampled again, so the average walks toward the pen.
        stabilizerFeed(m_pen, out);
        return length(head() - m_pen) * m_zoom > REST_DONE_DISTANCE;
    case GigaLassoSmoothingSettings::Basic:
    case GigaLassoSmoothingSettings::SmoothCurve: {
        if (!m_curve) return false;
        const bool more = m_curve->catchUpStep(timeMs, m_segments->segments);
        flushCurveSegments(out);
        return more;
    }
    default:
        return false;
    }
}

void GigaLassoSmoother::end(QVector<QPointF> &out)
{
    switch (m_values.mode) {
    case GigaLassoSmoothingSettings::None:
        break;
    case GigaLassoSmoothingSettings::Weighted:
        if (m_values.finishAtPen) {
            appendPoint(m_pen, out, true);
        }
        break;
    case GigaLassoSmoothingSettings::Stabilizer:
        if (m_values.finishAtPen) {
            // Brush "Finish line": sample the pen-up point once per queue slot.
            for (int i = 0; i < m_values.stabilizerSamples; i++) {
                stabilizerFeed(m_pen, out);
            }
            appendPoint(m_pen, out, true);
        }
        break;
    case GigaLassoSmoothingSettings::Basic:
    case GigaLassoSmoothingSettings::SmoothCurve:
        if (m_curve) {
            m_curve->end(m_values.finishAtPen, m_segments->segments);
            flushCurveSegments(out);
            m_curve.reset();
        }
        break;
    }
}

QPointF GigaLassoSmoother::head() const
{
    if (m_curve && m_curve->isActive()) {
        return m_curve->lastSmoothedInfo().pos();
    }
    return m_lastOut;
}

QPolygonF GigaLassoSmoother::pendingPath() const
{
    QPolygonF path;
    if (!m_curve || !m_curve->isActive()) return path;
    path = m_curve->pendingPath();
    // KisCurveSmoother's path ends at the pen; the tool draws that part as
    // the lag line instead.
    if (path.size() > 1 && path.last() == m_curve->lastRawInfo().pos()) {
        path.removeLast();
    }
    return path;
}

QPointF GigaLassoSmoother::weightedAverage() const
{
    // Like Krita's weighted smoothing (kis_tool_freehand_helper.cpp, paint()):
    // a Gaussian over the distance walked back along the line. "Distance"
    // is 3 sigma. Here the distance is in screen pixels, so the feel doesn't
    // change with zoom.
    if (m_history.size() <= 3) {
        return m_history.last();
    }
    const qreal sigma = (m_values.weightedDistance / m_zoom) / 3.0;
    const qreal gaussianWeight = 1.0 / (std::sqrt(2 * M_PI) * sigma);
    const qreal sigma2 = sigma * sigma;

    qreal distanceSum = 0.0;
    qreal scaleSum = 0.0;
    qreal baseRate = 0.0;
    qreal x = 0.0;
    qreal y = 0.0;

    // Unlike the brush, the distance is measured back from the newest point
    // (which gets the full weight). The brush also counts the newest point's
    // own step, which with widely spaced samples (fast moves, mouse) leaves
    // almost all the weight on the newest point, i.e. no smoothing.
    for (int i = m_history.size() - 1; i >= 0; i--) {
        const qreal rate = gaussianWeight * std::exp(-distanceSum * distanceSum / (2 * sigma2));
        distanceSum += m_distances.at(i); // step from point i-1 to point i
        if (i == m_history.size() - 1) {
            baseRate = rate;
        } else if (rate <= EPSILON || baseRate / rate > WEIGHT_RATIO_LIMIT) {
            break;
        }
        scaleSum += rate;
        x += rate * m_history.at(i).x();
        y += rate * m_history.at(i).y();
    }
    if (scaleSum <= EPSILON) {
        return m_history.last();
    }
    return QPointF(x / scaleSum, y / scaleSum);
}

void GigaLassoSmoother::stabilizerFeed(const QPointF &sample, QVector<QPointF> &out)
{
    if (m_queue.isEmpty()) {
        appendPoint(sample, out, true);
        return;
    }

    // Dead zone: while the pen stays within the delay radius of the line,
    // the line waits (and the queue is reset to the line so it doesn't jump).
    if (m_values.stabilizerDelay > 0.0) {
        const qreal radius = m_values.stabilizerDelay / m_zoom;
        if (length(sample - m_lastOut) <= radius) {
            for (QPointF &p : m_queue) {
                p = m_lastOut;
            }
            return;
        }
    }

    // Uniform average of the new sample and all queued samples but the
    // oldest (the one that is about to leave the queue), as in the brush.
    QPointF sum = sample;
    int count = 1;
    for (int i = 1; i < m_queue.size(); i++) {
        sum += m_queue.at(i);
        count++;
    }
    m_queue.dequeue();
    m_queue.enqueue(sample);
    appendPoint(sum / count, out);
}

void GigaLassoSmoother::curveFeed(const QPointF &pos, int timeMs, QVector<QPointF> &out)
{
    if (!m_curve) return;
    m_curve->addSample(infoAt(pos, timeMs), m_segments->segments);
    flushCurveSegments(out);
}

void GigaLassoSmoother::flushCurveSegments(QVector<QPointF> &out)
{
    for (const KisCurveSmoother::Segment &s : m_segments->segments) {
        const QPointF p0 = s.p1.pos();
        const QPointF p1 = s.p2.pos();
        // Control polygon length bounds the curve length.
        const qreal approxLength = (length(s.control1 - p0) + length(s.control2 - s.control1)
                                    + length(p1 - s.control2)) * m_zoom;
        const int steps = qBound(1, int(std::ceil(approxLength / FLATTEN_STEP)), 256);
        for (int i = 1; i <= steps; i++) {
            appendPoint(bezierPoint(p0, s.control1, s.control2, p1, qreal(i) / steps), out, i == steps);
        }
    }
    m_segments->segments.clear();
}
