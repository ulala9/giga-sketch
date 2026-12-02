/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_LASSO_SMOOTHER_H
#define GIGA_LASSO_SMOOTHER_H

#include <QObject>
#include <QPointF>
#include <QPolygonF>
#include <QQueue>
#include <QScopedPointer>
#include <QVector>

#include <kritaui_export.h>

class KisCurveSmoother;

/**
 * Giga Sketch: settings of the lasso stabilizer, shared by the Freehand
 * Selection tool and the Lasso Fill tool, and separate from the brush's
 * smoothing settings. One instance for the whole app (instance()), GUI thread
 * only. Each setter saves to the config right away and emits changed(), so
 * the Tool Options of both tools stay in sync.
 */
class KRITAUI_EXPORT GigaLassoSmoothingSettings : public QObject
{
    Q_OBJECT
public:
    /// Values match KisSmoothingOptions::SmoothingType (Pixel is not offered).
    enum Mode {
        None = 0,
        Basic = 1,
        Weighted = 2,
        Stabilizer = 3,
        SmoothCurve = 5
    };

    struct Values {
        Mode mode = None;
        qreal weightedDistance = 50.0;   ///< screen px
        int stabilizerSamples = 20;      ///< 3..200
        qreal stabilizerDelay = 0.0;     ///< screen px, 0 = off
        qreal curveAmount = 0.5;         ///< 0..1
        qreal curveSpeedInfluence = 0.5; ///< 0..1
        bool finishAtPen = true;         ///< the line reaches the pen on release
        bool showLagLine = true;         ///< thin line from the smoothed head to the pen
    };

    static GigaLassoSmoothingSettings *instance();

    const Values &values() const { return m_values; }
    void setValues(const Values &values);

Q_SIGNALS:
    void changed();

private:
    GigaLassoSmoothingSettings();
    Values m_values;
};

/**
 * Giga Sketch: smooths the points of a freehand lasso while it is drawn.
 * Raw pen positions go in (image pixels), smoothed points come out. The
 * modes follow the brush's smoothing modes:
 *  - Basic: a curve through your points with very light smoothing;
 *  - Weighted: a distance-weighted average of recent points (Krita's
 *    weighted smoothing, without the pressure parts);
 *  - Stabilizer: the average of the last N pen positions, optionally with a
 *    dead zone; a resting pen keeps pulling the line in (restStep());
 *  - Smooth Curve: KisCurveSmoother (1€ filter + centripetal Catmull-Rom),
 *    its Bézier segments flattened into points.
 *
 * Math only, no timers or widgets, GUI thread only. The lasso never paints
 * on a worker thread, so nothing here can block painting.
 */
class KRITAUI_EXPORT GigaLassoSmoother
{
public:
    GigaLassoSmoother(const GigaLassoSmoothingSettings::Values &values, qreal zoom);
    ~GigaLassoSmoother();

    /// Start at the pen-down point. Appends it to @p out.
    void begin(const QPointF &pos, int timeMs, QVector<QPointF> &out);

    /// One raw pen sample. Appends the new smoothed points to @p out.
    void addSample(const QPointF &pos, int timeMs, QVector<QPointF> &out);

    /// The pen rests (no sample for a while): let the line catch up.
    /// @return true while the line is still visibly behind the pen.
    bool restStep(int timeMs, QVector<QPointF> &out);

    /// The pen lifted: appends the remaining points (reaching the pen when
    /// finishAtPen is on).
    void end(QVector<QPointF> &out);

    /// Not yet committed part of the line, from the last output point to the
    /// smoothed head (pen excluded). Only Smooth Curve/Basic have one.
    QPolygonF pendingPath() const;

    /// Where the smoothed line currently is.
    QPointF head() const;
    /// The last raw pen position.
    QPointF pen() const { return m_pen; }

    bool needsRestSteps() const;

private:
    void appendPoint(const QPointF &p, QVector<QPointF> &out, bool force = false);
    QPointF weightedAverage() const;
    void stabilizerFeed(const QPointF &sample, QVector<QPointF> &out);
    void curveFeed(const QPointF &pos, int timeMs, QVector<QPointF> &out);
    void flushCurveSegments(QVector<QPointF> &out);

private:
    GigaLassoSmoothingSettings::Values m_values;
    qreal m_zoom {1.0};
    QPointF m_pen;
    QPointF m_lastOut;

    // Weighted
    QVector<QPointF> m_history;
    QVector<qreal> m_distances;

    // Stabilizer
    QQueue<QPointF> m_queue;

    // Smooth Curve / Basic
    QScopedPointer<KisCurveSmoother> m_curve;
    struct PendingSegments;
    QScopedPointer<PendingSegments> m_segments;
};

#endif // GIGA_LASSO_SMOOTHER_H
