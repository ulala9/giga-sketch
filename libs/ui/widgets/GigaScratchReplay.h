/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SCRATCH_REPLAY_H
#define GIGA_SCRATCH_REPLAY_H

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVector>

#include <kis_types.h>
#include "kritaui_export.h"

class KisScratchPad;
class KoPointerEvent;
class QToolButton;

/**
 * Giga Sketch: the brush editor's scratchpad paints your last test stroke
 * again after every brush change (150 ms after the last one), so you see
 * what a setting does without scribbling again.
 *
 * It records the pen events of the last stroke drawn on the pad (position,
 * pressure, tilt, rotation, timing) and a copy of the pad from just before
 * it. To replay, the pad goes back to that copy and the events are sent
 * again through the pad's own stroke code, at their original pace, so
 * speed, smoothing and pressure act as they did. Drawing on the pad stops a
 * replay. A small toggle in the pad's top-right corner turns it off
 * (remembered). GUI thread only; the painting itself runs on the pad's own
 * image like any scratchpad stroke.
 */
class KRITAUI_EXPORT GigaScratchReplay : public QObject
{
    Q_OBJECT
public:
    explicit GigaScratchReplay(KisScratchPad *pad);
    ~GigaScratchReplay() override;

    enum Phase { Press, Move, Release };
    /// Called by the pad for every real stroke event (not for replayed ones).
    void record(Phase phase, KoPointerEvent *event);
    /// The pad is about to be filled or cleared: end a running replay now
    /// (its stroke must finish, or the fill's lock waits forever), and
    /// replay later on top of the new background.
    void padChanging();

    bool isEnabled() const;
    void setEnabled(bool on);
    bool isReplaying() const { return m_replaying; }
    int recordedEvents() const { return m_events.size(); }
    QToolButton *toggleButton() const { return m_toggle; }

public Q_SLOTS:
    /// A brush setting changed: replay soon.
    void scheduleReplay();
    /// Replay right now (tests).
    void replayNow();

private Q_SLOTS:
    void tick();
    void slotPresetChanged();

private:
    struct Sample {
        Phase phase;
        QPointF point;          // document coordinates of the pad
        qreal pressure;
        qreal xTilt;
        qreal yTilt;
        qreal rotation;
        qreal tangentialPressure;
        int ms;                 // since the press
        bool tablet;
    };
    void send(const Sample &s);
    void stopReplay();
    void placeToggle();
    bool eventFilter(QObject *watched, QEvent *event) override;

    KisScratchPad *m_pad;
    QVector<Sample> m_events;
    KisPaintDeviceSP m_before;  // the pad just before the recorded stroke
    QElapsedTimer m_recordClock;
    QElapsedTimer m_replayClock;
    QTimer m_debounce;
    QTimer m_ticker;
    int m_next {0};
    bool m_replaying {false};
    bool m_recording {false};
    bool m_sending {false};   // inside send(): events are ours, not the user's
    bool m_replayOnShow {false}; // a replay was due while the pad was hidden
    QToolButton *m_toggle {nullptr};
    QMetaObject::Connection m_presetConnection;
};

#endif // GIGA_SCRATCH_REPLAY_H
