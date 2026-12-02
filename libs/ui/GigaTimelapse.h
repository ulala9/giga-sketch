/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_TIMELAPSE_H
#define GIGA_TIMELAPSE_H

#include <QObject>
#include <QPointer>
#include <QImage>
#include <QSize>
#include <QHash>
#include <QElapsedTimer>
#include <QThreadPool>
#include <QTimer>
#include <atomic>
#include <map>
#include <memory>

#include "kritaui_export.h"
#include "KisIdleTasksManager.h"

class KisDocument;
class KisViewManager;
class QProcess;
class KisImage;
struct GigaTimelapseEncoder;

/**
 * Giga Sketch timelapse recorder (feature/timelapse-button).
 *
 * How it works, in short:
 * - One frame is taken each time the image settles after a change (usually:
 *   after each stroke). With Detail "Show lines being drawn" (default), frames
 *   are also taken every 0.25 s while a stroke is running, so lines grow in
 *   the video instead of appearing whole (see onSnapshotTimer). It is read by an idle-task stroke, the same safe
 *   background mechanism the Overview and Check View panels use, already
 *   shrunk to the video size. Nothing runs on the paint thread and the image
 *   is never locked by us.
 * - Frames go straight into an ffmpeg process (raw pixels on its stdin) that
 *   writes a Matroska (.mkv) part file. Each part has a small writer thread
 *   that feeds ffmpeg (blocking pipe writes), so the GUI thread only hands
 *   over the finished frame. ffmpeg is a separate process: if Giga Sketch
 *   crashes, ffmpeg sees the end of its input and still closes the file.
 * - Each recording session is a new part file in
 *   <app data>/timelapse/<document id>/. The id is saved in the .kra
 *   (document info tag "giga-timelapse-id"), so the recording continues when
 *   the document is opened again.
 * - Export joins the parts into one .mp4 (full length at the chosen playback
 *   speed, or fitted into 30 s) and holds the final picture for 3 s.
 *
 * Lives for the whole app (instance()). GUI thread only.
 */
class KRITAUI_EXPORT GigaTimelapse : public QObject
{
    Q_OBJECT
public:
    enum ExportLength { FullLength, ThirtySeconds };
    /// Playback speed of an export, in recorded frames (≈ strokes) per second.
    /// (The stored value; what it means depends on the part's Detail, see framesPerSecond.)
    enum Speed { SlowSpeed = 5, NormalSpeed = 12, FastSpeed = 30 };
    /// What gets recorded: a frame per finished stroke, or also frames while drawing.
    enum Detail { WholeStrokes = 0, LinesBeingDrawn = 1 };

    static GigaTimelapse *instance();

    /// Connects a window's view manager (frames are taken for its current view).
    void attachViewManager(KisViewManager *viewManager);

    bool isRecording(KisDocument *doc) const;
    /// Returns false (and shows why) if recording can't start (no ffmpeg).
    bool setRecording(KisDocument *doc, bool on, QWidget *messageParent = nullptr);

    /// Frames recorded for this document so far (all sessions).
    int frameCount(KisDocument *doc) const;
    /// Length of the full-length video at the current playback speed, in seconds.
    qreal videoSeconds(KisDocument *doc) const;
    /// Time spent recording this document since the app started (ms).
    qint64 recordingTimeMs(KisDocument *doc) const;

    bool isExporting() const;
    /// Starts an export in the background. Progress and the result come
    /// through exportProgress / exportFinished.
    bool exportVideo(KisDocument *doc, ExportLength length, QWidget *messageParent = nullptr);
    QString lastExportPath() const;

    QString recordingFolder(KisDocument *doc) const;
    /// Removes this document's recording (asks first).
    void deleteRecording(KisDocument *doc, QWidget *messageParent);

    static QString ffmpegPath();
    static QString recordingsRoot();
    static int frameRate() { return 30; }

    /// Settings (KisConfig keys gigaTimelapseSize / gigaTimelapseAutoRecord).
    static int videoLongSide();
    static void setVideoLongSide(int pixels);
    static int playbackSpeed();
    static void setPlaybackSpeed(int strokesPerSecond);
    static Detail detail();
    /// Starts a new part in every recording, so each part has one Detail.
    static void setDetail(Detail detail);
    /// Snapshot interval while drawing (Detail LinesBeingDrawn).
    static int captureIntervalMs() { return 250; }
    /// Recorded frames per second of video for a part, at a playback speed.
    /// Whole strokes: the speed itself (strokes per second). Lines being drawn
    /// (4 frames per second of drawing): 12 / 24 / 48, i.e. about 3x / 6x / 12x
    /// your drawing speed, pauses cut out.
    static double framesPerSecond(int speed, bool drawing);
    static bool autoRecordNewDocuments();
    static void setAutoRecordNewDocuments(bool on);

    /// For the self-test: frames dropped because they matched the last one.
    int skippedDuplicates() const { return m_skippedDuplicates; }
    /// For the self-test: frames taken while a stroke was running.
    int drawingFrames() const { return m_drawingFrames; }
    /// For the self-test: GUI-thread cost of the last snapshot copy (µs) and
    /// the pool thread's shrinking time (ms).
    qint64 lastSnapshotCopyUs() const { return m_lastCopyUs; }
    qint64 lastSnapshotShrinkMs() const { return m_lastShrinkMs.load(); }

Q_SIGNALS:
    /// Recording turned on/off or a frame was added.
    void stateChanged(KisDocument *doc);
    void frameAdded(KisDocument *doc);
    /// 0..100 while exporting.
    void exportProgress(int percent);
    void exportFinished(bool ok, const QString &pathOrError);

private:
    explicit GigaTimelapse(QObject *parent = nullptr);
    ~GigaTimelapse() override;

    struct Segment {
        QString file;
        int frames = 0;
        QSize size;
        bool drawing = false;         // recorded with Detail LinesBeingDrawn
    };
    struct Session {
        QPointer<KisDocument> doc;
        QString id;
        QString dir;
        bool recording = false;
        QList<Segment> segments;      // all parts, from info.ini
        std::shared_ptr<GigaTimelapseEncoder> encoder; // the part being written right now
        QSize frameSize;              // size of the part being written
        quint64 lastFrameHash = 0;
        qint64 recordedMs = 0;        // earlier recording periods (this app session)
        qint64 startedAtMs = 0;       // when the current period started (wall clock)
        QString encoderError;
        qint64 lastFrameTakenAt = -1; // m_clock time the newest frame was taken
        // Set from the image's worker threads (sigImageUpdated), read here.
        std::shared_ptr<std::atomic<bool>> changed = std::make_shared<std::atomic<bool>>(false);
        QMetaObject::Connection imageConnection;
        bool snapshotBusy = false;    // one snapshot being shrunk at a time
    };

    Session *sessionFor(KisDocument *doc, bool create);
    QString documentId(KisDocument *doc, bool create);
    void loadInfo(Session *s);
    void saveInfo(Session *s);
    void updateIdleTask(KisViewManager *viewManager);
    bool addFrame(QPointer<KisDocument> doc, const QImage &thumbnail, qint64 takenAt);
    void watchImage(Session *s, bool on);
    void onSnapshotTimer();
    void updateSnapshotTimer();
    bool startSegment(Session *s, const QSize &size);
    void finishSegment(Session *s);
    QSize targetFrameSize(const QSize &imageSize) const;
    void slotDocumentDestroyed(QObject *doc);
    void maybeAutoRecord(KisViewManager *viewManager);
    static QString encoderForParts();
    static QStringList encoderArgsForParts(const QString &encoder);
    /// Waits (up to timeoutMs) until every finished part's ffmpeg has closed its file.
    static void waitForClosingParts(int timeoutMs);

    std::map<KisViewManager *, std::unique_ptr<KisIdleTasksManager::TaskGuard>> m_tasks;
    QHash<KisDocument *, Session *> m_sessions;
    QList<QPointer<KisDocument>> m_seenDocuments;
    QProcess *m_exporter = nullptr;
    int m_exportExpectedFrames = 1;
    QString m_exportPath;
    QString m_lastExportPath;
    QString m_exportLog;
    int m_skippedDuplicates = 0;
    int m_drawingFrames = 0;
    qint64 m_lastCopyUs = 0;
    std::atomic<qint64> m_lastShrinkMs{0};
    QTimer m_snapshotTimer;
    QThreadPool m_snapshotPool;       // shrinks snapshots off the GUI thread
    QElapsedTimer m_clock;
};

#endif
