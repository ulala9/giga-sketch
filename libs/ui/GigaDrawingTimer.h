/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_DRAWING_TIMER_H
#define GIGA_DRAWING_TIMER_H

#include <QDate>
#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QObject>
#include <QThreadPool>
#include <QTimer>

#include "kritaui_export.h"

class KisCanvas2;
class KisDocument;

/**
 * Giga Sketch: counts the time really spent drawing (Drawing Timer panel).
 *
 * One per app; it keeps counting with the panel closed. Start arms it, then
 * it counts from the moment the pen (or mouse) uses a tool on the canvas
 * until pauseSeconds() after the last use, or until another app gets the
 * focus. Stop = nothing counts until Start.
 *
 * Every counted moment also goes to the brush, tool and layer in use. They
 * are noted once at pen down (KisToolInvocationAction), in the GUI thread;
 * the paint threads are never involved. While paused no timer runs.
 *
 * Saved as drawing-timer.json in the app's data folder. Files are written in
 * a background thread and never while the pen is down.
 */
class KRITAUI_EXPORT GigaDrawingTimer : public QObject
{
    Q_OBJECT
public:
    enum State { Stopped, Paused, Counting };

    /// One row of the listing.
    struct Item {
        QString name;
        QString document; ///< layers only
        qint64 ms {0};
        int strokes {0};
    };

    /// Everything counted over some period.
    struct Tally {
        qint64 ms {0};
        int strokes {0};
        int undos {0};
        qint64 longest {0}; ///< longest stretch without a pause
        QMap<QString, Item> brushes;
        QMap<QString, Item> tools;
        QMap<QString, Item> layers; ///< key: document + newline + layer id
    };

    /// A finished session, or one day.
    struct Summary {
        QDateTime start;
        QDateTime end;
        qint64 ms {0};
        int strokes {0};
    };

    static GigaDrawingTimer *instance();

    State state() const { return m_state; }
    const Tally &session() const { return m_session; }
    const Tally &today();
    const Tally &total() const { return m_total; }
    const QList<Summary> &pastSessions() const { return m_sessions; }
    qint64 dayMs(const QDate &date);

    int pauseSeconds() const { return m_pauseSeconds; }
    void setPauseSeconds(int seconds);

    void start();
    void stop();
    void reset();

    /// The tool on the canvas starts / ends being used.
    void penDown(KisCanvas2 *canvas);
    void penUp();
    void undoUsed();

    /// Another app got the focus (or ours is back). Public for the self-test.
    void setAppActive(bool active);

    /// Wait for a background save and write the file now.
    void saveNow();
    static QString filePath();
    void load();

Q_SIGNALS:
    /// The clock moved on by a second, or the state or numbers changed.
    void changed();

private:
    explicit GigaDrawingTimer(QObject *parent);

    void tick();
    void settle(qint64 upTo);
    void credit(qint64 ms);
    void pause();
    void setState(State state);
    void checkDay();
    QString documentName(KisDocument *doc);
    void renameDocument(KisDocument *doc, const QString &from, const QString &to);
    QByteArray serialize();
    void saveInBackground();

    template<typename F> void forAll(F f)
    {
        f(m_session);
        f(m_today);
        f(m_total);
    }

    State m_state {Stopped};
    bool m_penDown {false};
    int m_pauseSeconds {5};

    QElapsedTimer m_clock;
    qint64 m_settled {0}; ///< counted up to this moment (m_clock ms)
    qint64 m_lastUse {0};
    qint64 m_stretch {0};
    qint64 m_shownSecond {-1};
    QTimer m_tick;

    // In use since the last pen down
    QString m_brushKey;
    QString m_toolKey;
    QString m_layerKey;
    Item m_brush;
    Item m_tool;
    Item m_layer;

    QDateTime m_sessionStart;
    Tally m_session;
    QDate m_todayDate;
    Tally m_today;
    Tally m_total;
    QMap<QDate, Summary> m_days;
    QList<Summary> m_sessions;

    QThreadPool m_writer;
    bool m_dirty {false};
    qint64 m_lastSave {0};
};

#endif
