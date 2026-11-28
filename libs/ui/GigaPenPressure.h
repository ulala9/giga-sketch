/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_PEN_PRESSURE_H
#define GIGA_PEN_PRESSURE_H

#include <QObject>
#include <QTimer>

#include "kritaui_export.h"

/**
 * Giga Sketch: the pen pressure of the stroke being drawn, for the live dot
 * on the brush editor's pressure curves (KisCurveWidget::setGigaShowPenInput).
 *
 * KisPaintingInformationBuilder reports every painting event here (GUI
 * thread, a few assignments). Listeners get at most ~30 updates a second,
 * and nothing is emitted when nobody listens. Never touches the paint thread.
 */
class KRITAUI_EXPORT GigaPenPressure : public QObject
{
    Q_OBJECT
public:
    static GigaPenPressure *instance();

    /// @p raw: the pen's pressure; @p mapped: after the global tablet curve
    /// (what the brush's Pressure sensor gets).
    static void report(qreal raw, qreal mapped);

    qreal lastRaw() const { return m_raw; }
    qreal lastMapped() const { return m_mapped; }

Q_SIGNALS:
    void sigPressure(qreal raw, qreal mapped);

protected:
    void connectNotify(const QMetaMethod &signal) override;
    void disconnectNotify(const QMetaMethod &signal) override;

private:
    GigaPenPressure();
    void deliver();

    qreal m_raw {0.0};
    qreal m_mapped {0.0};
    bool m_pending {false};
    int m_listeners {0};
    QTimer m_timer;
};

#endif // GIGA_PEN_PRESSURE_H
