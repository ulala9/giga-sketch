/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaTimelapse.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QThread>
#include <QDirIterator>
#include <QFileInfo>
#include <QMessageBox>
#include <QPainter>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
#include <QtMath>

#include <klocalizedstring.h>

#include <KoColorConversionTransformation.h>
#include <KoColorSpaceRegistry.h>
#include <KoColorSpace.h>
#include <KoDocumentInfo.h>

#include "KisDocument.h"
#include "KisImageThumbnailStrokeStrategy.h"
#include "KisPart.h"
#include "KisViewManager.h"
#include "kis_config.h"
#include "kis_image.h"
#include "kis_paint_device.h"

namespace {
const char *idTag = "giga-timelapse-id";
const char *recordingTag = "giga-timelapse-recording";
const QColor letterboxColor(0x2b, 0x2b, 0x2b);

// Encoders that may be missing in a given ffmpeg build are probed once.
QString s_encoderList;
bool s_encoderListLoaded = false;

QString encoderList()
{
    if (!s_encoderListLoaded) {
        s_encoderListLoaded = true;
        const QString ffmpeg = GigaTimelapse::ffmpegPath();
        if (!ffmpeg.isEmpty()) {
            QProcess p;
            p.start(ffmpeg, {QStringLiteral("-hide_banner"), QStringLiteral("-encoders")});
            // One short run (~50 ms), only the first time something is recorded.
            if (p.waitForFinished(5000)) {
                s_encoderList = QString::fromUtf8(p.readAllStandardOutput());
            }
        }
    }
    return s_encoderList;
}

bool hasEncoder(const QString &name)
{
    return encoderList().contains(QRegularExpression(QStringLiteral("\\s%1\\s").arg(QRegularExpression::escape(name))));
}

QSize evenSize(QSize s)
{
    return QSize(qMax(2, s.width() & ~1), qMax(2, s.height() & ~1));
}

}

/**
 * One part file being written: an ffmpeg process fed from its own thread.
 * The GUI thread only queues finished frames (QImage, shared, not copied);
 * the thread does the blocking pipe writes, so a slow ffmpeg never stalls
 * the GUI. Shared between the GUI thread and the writer thread.
 */
struct GigaTimelapseEncoder
{
    QThread *thread = nullptr;
    QObject *context = nullptr;      // lives in `thread`; work is queued on it
    QProcess *process = nullptr;     // created and used only in `thread`
    std::atomic<int> pendingFrames{0};
    std::atomic<bool> dead{false};   // ffmpeg failed or stopped by itself
    std::atomic<bool> closed{false}; // ffmpeg has exited (file complete)
    QString error;                   // written in `thread` before `closed`

    ~GigaTimelapseEncoder()
    {
        if (thread) {
            thread->quit();
            thread->wait();
            delete context;
            delete thread;
        }
    }

    void start(const QString &program, const QStringList &args)
    {
        thread = new QThread;
        thread->setObjectName(QStringLiteral("GigaTimelapseEncoder"));
        context = new QObject;
        context->moveToThread(thread);
        thread->start(QThread::LowPriority);
        QMetaObject::invokeMethod(context, [this, program, args]() {
            process = new QProcess;
            process->setStandardOutputFile(QProcess::nullDevice());
            process->start(program, args);
            if (!process->waitForStarted(10000)) {
                error = process->errorString();
                dead = true;
            }
        }, Qt::QueuedConnection);
    }

    void write(const QImage &frame)
    {
        ++pendingFrames;
        QMetaObject::invokeMethod(context, [this, frame]() {
            if (!dead && process && process->state() == QProcess::Running) {
                process->write(reinterpret_cast<const char *>(frame.constBits()), frame.sizeInBytes());
                while (process->bytesToWrite() > 0) {
                    if (!process->waitForBytesWritten(30000)) {
                        error = process->errorString() + QLatin1Char(' ') + QString::fromUtf8(process->readAllStandardError());
                        dead = true;
                        break;
                    }
                }
            } else {
                dead = true;
            }
            --pendingFrames;
        }, Qt::QueuedConnection);
    }

    /// Ends the input; ffmpeg finishes the file. Returns at once.
    void finish()
    {
        QMetaObject::invokeMethod(context, [this]() {
            if (process) {
                process->closeWriteChannel();
                process->waitForFinished(120000);
                const QString err = QString::fromUtf8(process->readAllStandardError()).trimmed();
                if (process->exitCode() != 0 && !err.isEmpty()) {
                    error = err;
                    qWarning() << "Giga timelapse: ffmpeg" << process->exitCode() << err;
                }
                delete process;
                process = nullptr;
            }
            closed = true;
        }, Qt::QueuedConnection);
    }
};

namespace {
// Parts whose ffmpeg is still finishing its file (kept alive until it has).
QList<std::shared_ptr<GigaTimelapseEncoder>> &closingParts()
{
    static QList<std::shared_ptr<GigaTimelapseEncoder>> list;
    return list;
}
}

void GigaTimelapse::waitForClosingParts(int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    // Copy: nothing else touches the list while we wait, but keep it simple.
    const QList<std::shared_ptr<GigaTimelapseEncoder>> parts = closingParts();
    for (const auto &part : parts) {
        while (!part->closed && timer.elapsed() < timeoutMs) {
            QThread::msleep(10);
        }
    }
    closingParts().erase(std::remove_if(closingParts().begin(), closingParts().end(),
                                        [](const std::shared_ptr<GigaTimelapseEncoder> &p) { return bool(p->closed); }),
                         closingParts().end());
}

GigaTimelapse *GigaTimelapse::instance()
{
    static GigaTimelapse *s_instance = nullptr;
    if (!s_instance) {
        s_instance = new GigaTimelapse(qApp);
    }
    return s_instance;
}

GigaTimelapse::GigaTimelapse(QObject *parent)
    : QObject(parent)
{
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this]() {
        for (Session *s : std::as_const(m_sessions)) {
            finishSegment(s);
        }
        // Let ffmpeg close the files properly (it only needs to flush).
        waitForClosingParts(10000);
        if (m_exporter) {
            m_exporter->kill();
            m_exporter->waitForFinished(2000);
        }
    });
}

GigaTimelapse::~GigaTimelapse()
{
    qDeleteAll(m_sessions);
}

// ---------------------------------------------------------------- settings

QString GigaTimelapse::ffmpegPath()
{
    // The ffmpeg picked in Krita's Recorder export / animation render dialogs
    // first, then the one on the PATH.
    const QString configured = KisConfig(true).ffmpegLocation();
    if (!configured.isEmpty() && QFileInfo(configured).isExecutable()) {
        return configured;
    }
    return QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
}

QString GigaTimelapse::recordingsRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/timelapse");
}

int GigaTimelapse::videoLongSide()
{
    KisConfig cfg(true);
    return qBound(640, cfg.readEntry<int>("gigaTimelapseSize", 1920), 3840);
}

void GigaTimelapse::setVideoLongSide(int pixels)
{
    KisConfig cfg(false);
    cfg.writeEntry<int>("gigaTimelapseSize", pixels);
}

int GigaTimelapse::playbackSpeed()
{
    KisConfig cfg(true);
    return qBound(1, cfg.readEntry<int>("gigaTimelapseSpeed", NormalSpeed), 60);
}

void GigaTimelapse::setPlaybackSpeed(int strokesPerSecond)
{
    KisConfig cfg(false);
    cfg.writeEntry<int>("gigaTimelapseSpeed", strokesPerSecond);
}

bool GigaTimelapse::autoRecordNewDocuments()
{
    KisConfig cfg(true);
    return cfg.readEntry<bool>("gigaTimelapseAutoRecord", false);
}

void GigaTimelapse::setAutoRecordNewDocuments(bool on)
{
    KisConfig cfg(false);
    cfg.writeEntry<bool>("gigaTimelapseAutoRecord", on);
}

// ---------------------------------------------------------------- sessions

QString GigaTimelapse::documentId(KisDocument *doc, bool create)
{
    if (!doc || !doc->documentInfo()) return QString();
    QString id = doc->documentInfo()->aboutInfo(QLatin1String(idTag));
    if (id.isEmpty() && create) {
        id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        doc->documentInfo()->setAboutInfo(QLatin1String(idTag), id);
    }
    return id;
}

GigaTimelapse::Session *GigaTimelapse::sessionFor(KisDocument *doc, bool create)
{
    if (!doc) return nullptr;
    if (Session *s = m_sessions.value(doc)) return s;
    const QString id = documentId(doc, create);
    if (id.isEmpty()) return nullptr;

    Session *s = new Session;
    s->doc = doc;
    s->id = id;
    s->dir = recordingsRoot() + QLatin1Char('/') + id;
    loadInfo(s);
    m_sessions.insert(doc, s);
    connect(doc, &QObject::destroyed, this, &GigaTimelapse::slotDocumentDestroyed, Qt::UniqueConnection);
    return s;
}

void GigaTimelapse::loadInfo(Session *s)
{
    s->segments.clear();
    QSettings info(s->dir + QStringLiteral("/info.ini"), QSettings::IniFormat);
    const int n = info.beginReadArray(QStringLiteral("segments"));
    for (int i = 0; i < n; ++i) {
        info.setArrayIndex(i);
        Segment seg;
        seg.file = info.value(QStringLiteral("file")).toString();
        seg.frames = info.value(QStringLiteral("frames")).toInt();
        seg.size = QSize(info.value(QStringLiteral("width")).toInt(), info.value(QStringLiteral("height")).toInt());
        if (!seg.file.isEmpty()) s->segments << seg;
    }
    info.endArray();
}

void GigaTimelapse::saveInfo(Session *s)
{
    QDir().mkpath(s->dir);
    QSettings info(s->dir + QStringLiteral("/info.ini"), QSettings::IniFormat);
    info.setValue(QStringLiteral("document"), s->doc ? s->doc->caption().trimmed() : QString());
    info.remove(QStringLiteral("segments"));
    info.beginWriteArray(QStringLiteral("segments"), s->segments.size());
    for (int i = 0; i < s->segments.size(); ++i) {
        info.setArrayIndex(i);
        info.setValue(QStringLiteral("file"), s->segments[i].file);
        info.setValue(QStringLiteral("frames"), s->segments[i].frames);
        info.setValue(QStringLiteral("width"), s->segments[i].size.width());
        info.setValue(QStringLiteral("height"), s->segments[i].size.height());
    }
    info.endArray();
    info.sync();
}

void GigaTimelapse::slotDocumentDestroyed(QObject *obj)
{
    // The object is half-destroyed: only use the pointer as a key.
    KisDocument *doc = static_cast<KisDocument *>(obj);
    Session *s = m_sessions.take(doc);
    if (s) {
        finishSegment(s);
        delete s;
    }
    m_seenDocuments.removeAll(nullptr);
}

bool GigaTimelapse::isRecording(KisDocument *doc) const
{
    Session *s = m_sessions.value(doc);
    return s && s->recording;
}

int GigaTimelapse::frameCount(KisDocument *doc) const
{
    Session *s = doc ? m_sessions.value(doc) : nullptr;
    if (!s) {
        // Not opened as a session yet: read the info file if there is one.
        const QString id = doc && doc->documentInfo() ? doc->documentInfo()->aboutInfo(QLatin1String(idTag)) : QString();
        if (id.isEmpty()) return 0;
        QSettings info(recordingsRoot() + QLatin1Char('/') + id + QStringLiteral("/info.ini"), QSettings::IniFormat);
        int total = 0;
        const int n = info.beginReadArray(QStringLiteral("segments"));
        for (int i = 0; i < n; ++i) {
            info.setArrayIndex(i);
            total += info.value(QStringLiteral("frames")).toInt();
        }
        info.endArray();
        return total;
    }
    int total = 0;
    for (const Segment &seg : s->segments) total += seg.frames;
    return total;
}

qreal GigaTimelapse::videoSeconds(KisDocument *doc) const
{
    return frameCount(doc) / qreal(playbackSpeed());
}

qint64 GigaTimelapse::recordingTimeMs(KisDocument *doc) const
{
    Session *s = doc ? m_sessions.value(doc) : nullptr;
    if (!s) return 0;
    return s->recordedMs + (s->recording ? QDateTime::currentMSecsSinceEpoch() - s->startedAtMs : 0);
}

QString GigaTimelapse::recordingFolder(KisDocument *doc) const
{
    const QString id = doc && doc->documentInfo() ? doc->documentInfo()->aboutInfo(QLatin1String(idTag)) : QString();
    return id.isEmpty() ? recordingsRoot() : recordingsRoot() + QLatin1Char('/') + id;
}

bool GigaTimelapse::setRecording(KisDocument *doc, bool on, QWidget *messageParent)
{
    if (!doc) return false;
    if (on && ffmpegPath().isEmpty()) {
        QMessageBox::warning(messageParent, i18n("Timelapse"),
                             i18n("Recording a timelapse needs ffmpeg, which was not found.\n\n"
                                  "Install it (for example: sudo dnf install ffmpeg-free) and try again."));
        return false;
    }
    Session *s = sessionFor(doc, on);
    if (!s) return !on;
    if (s->recording == on) return true;

    s->recording = on;
    if (doc->documentInfo()) {
        // Saved in the .kra: the recording continues when the file is opened again.
        doc->documentInfo()->setAboutInfo(QLatin1String(recordingTag), on ? QStringLiteral("1") : QStringLiteral("0"));
    }
    if (!on) {
        s->recordedMs += QDateTime::currentMSecsSinceEpoch() - s->startedAtMs;
        finishSegment(s);
    } else {
        s->startedAtMs = QDateTime::currentMSecsSinceEpoch();
        s->lastFrameHash = 0;
        s->encoderError.clear();
    }
    for (auto &task : m_tasks) {
        updateIdleTask(task.first);
    }
    Q_EMIT stateChanged(doc);
    return true;
}

void GigaTimelapse::deleteRecording(KisDocument *doc, QWidget *messageParent)
{
    if (!doc) return;
    if (QMessageBox::question(messageParent, i18n("Timelapse"),
                              i18n("Delete this document's timelapse recording? This cannot be undone.\n\n"
                                   "Videos you already exported are not affected."))
        != QMessageBox::Yes) {
        return;
    }
    const bool wasRecording = isRecording(doc);
    setRecording(doc, false);
    Session *s = sessionFor(doc, false);
    if (s) {
        waitForClosingParts(10000);
        QDir(s->dir).removeRecursively();
        s->segments.clear();
    }
    if (wasRecording) setRecording(doc, true);
    Q_EMIT stateChanged(doc);
}

// ---------------------------------------------------------------- capture

void GigaTimelapse::attachViewManager(KisViewManager *viewManager)
{
    if (!viewManager || m_tasks.count(viewManager)) return;
    m_tasks[viewManager] = nullptr;
    connect(viewManager, &KisViewManager::viewChanged, this, [this, viewManager]() {
        maybeAutoRecord(viewManager);
        updateIdleTask(viewManager);
        Q_EMIT stateChanged(viewManager->document());
    });
    connect(viewManager, &QObject::destroyed, this, [this, viewManager]() {
        auto it = m_tasks.find(viewManager);
        if (it != m_tasks.end()) {
            // The idle tasks manager dies with the view manager; drop the
            // guard without touching it (it holds a QPointer anyway).
            it->second.reset();
            m_tasks.erase(it);
        }
    });
}

void GigaTimelapse::maybeAutoRecord(KisViewManager *viewManager)
{
    KisDocument *doc = viewManager->document();
    if (!doc || m_seenDocuments.contains(doc)) return;
    m_seenDocuments << doc;
    m_seenDocuments.removeAll(nullptr);

    KoDocumentInfo *info = doc->documentInfo();
    if (!info) return;
    if (info->aboutInfo(QLatin1String(recordingTag)) == QLatin1String("1")
        && !info->aboutInfo(QLatin1String(idTag)).isEmpty()) {
        // It was recording when it was saved: carry on.
        setRecording(doc, true);
    } else if (autoRecordNewDocuments() && doc->localFilePath().isEmpty()
               && info->aboutInfo(QLatin1String(idTag)).isEmpty()) {
        setRecording(doc, true);
    }
}

QSize GigaTimelapse::targetFrameSize(const QSize &imageSize) const
{
    QSize size = imageSize;
    const int longSide = videoLongSide();
    if (qMax(size.width(), size.height()) > longSide) {
        size.scale(longSide, longSide, Qt::KeepAspectRatio);
    }
    return evenSize(size);
}

void GigaTimelapse::updateIdleTask(KisViewManager *viewManager)
{
    auto it = m_tasks.find(viewManager);
    if (it == m_tasks.end()) return;
    KisDocument *doc = viewManager->document();
    const bool want = doc && isRecording(doc) && viewManager->idleTasksManager();
    if (!want) {
        it->second.reset();
        return;
    }
    if (it->second) return; // already registered (the factory reads the current document)

    QPointer<KisViewManager> vm(viewManager);
    auto guard = viewManager->idleTasksManager()->addIdleTaskWithGuard([this, vm](KisImageSP image) {
        // Runs in the GUI thread when the image has been idle for a moment.
        // The strategy reads the projection in the background, shrunk.
        QPointer<KisDocument> doc = vm ? vm->document() : nullptr;
        QSize size;
        Session *s = doc ? m_sessions.value(doc.data()) : nullptr;
        const QSize frame = (s && s->encoder) ? s->frameSize : targetFrameSize(image->size());
        size = image->size();
        size.scale(frame, Qt::KeepAspectRatio);
        size = size.boundedTo(image->size()).expandedTo(QSize(1, 1));

        const KoColorSpace *srgb = KoColorSpaceRegistry::instance()->rgb8();
        KisImageThumbnailStrokeStrategy *strategy = new KisImageThumbnailStrokeStrategy(
            image->projection(), image->bounds(), size, false, srgb->profile(),
            KoColorConversionTransformation::internalRenderingIntent(),
            KoColorConversionTransformation::internalConversionFlags());
        connect(strategy, &KisImageThumbnailStrokeStrategy::thumbnailUpdated, this, [this, doc](QImage thumbnail) {
            addFrame(doc, thumbnail);
        });
        return strategy;
    });
    it->second.reset(new KisIdleTasksManager::TaskGuard(std::move(guard)));
}

void GigaTimelapse::addFrame(QPointer<KisDocument> doc, const QImage &thumbnail)
{
    if (!doc || thumbnail.isNull()) return;
    Session *s = m_sessions.value(doc.data());
    if (!s || !s->recording) return;

    if (s->encoder && s->encoder->dead) {
        // ffmpeg stopped on its own: close that part, carry on in a new one.
        qWarning() << "Giga timelapse: ffmpeg stopped while recording:" << s->encoder->error;
        finishSegment(s);
        s->lastFrameHash = 0;
    }

    KisImageSP image = doc->image();
    const QSize wanted = image ? targetFrameSize(image->size()) : evenSize(thumbnail.size());

    // Compose the frame: transparent areas on white, centered in the part's
    // fixed size (a canvas resized mid-recording gets bars, the video never breaks).
    QSize size = s->encoder ? s->frameSize : wanted;
    QImage frame(size, QImage::Format_ARGB32);
    frame.fill(letterboxColor);
    {
        QPainter p(&frame);
        QSize fitted = thumbnail.size();
        if (fitted.width() > size.width() || fitted.height() > size.height()) {
            fitted.scale(size, Qt::KeepAspectRatio);
        }
        const QRect target(QPoint((size.width() - fitted.width()) / 2, (size.height() - fitted.height()) / 2), fitted);
        p.fillRect(target, Qt::white);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(target, thumbnail);
    }

    // The idle task also runs after switching views or an undo that changes
    // nothing visible: don't repeat the same picture.
    const quint64 hash = qHashBits(frame.constBits(), size_t(frame.sizeInBytes()));
    if (hash == s->lastFrameHash) {
        ++m_skippedDuplicates;
        return;
    }

    if (!s->encoder && !startSegment(s, size)) {
        return;
    }
    // ffmpeg can't keep up (very unlikely at one frame per stroke): drop
    // this frame instead of piling up memory.
    if (s->encoder->pendingFrames > 30) {
        return;
    }
    s->lastFrameHash = hash;
    s->encoder->write(frame);
    s->segments.last().frames++;
    saveInfo(s);
    Q_EMIT frameAdded(doc.data());
    Q_EMIT stateChanged(doc.data());
}

QString GigaTimelapse::encoderForParts()
{
    for (const char *name : {"libx264", "libopenh264", "libvpx-vp9", "mpeg4"}) {
        if (hasEncoder(QLatin1String(name))) return QLatin1String(name);
    }
    return QString();
}

QStringList GigaTimelapse::encoderArgsForParts(const QString &encoder)
{
    // High quality: the parts are re-encoded once more on export.
    if (encoder == QLatin1String("libx264"))
        return {"-c:v", "libx264", "-preset", "veryfast", "-crf", "14", "-pix_fmt", "yuv420p"};
    if (encoder == QLatin1String("libopenh264"))
        return {"-c:v", "libopenh264", "-b:v", "16M", "-pix_fmt", "yuv420p"};
    if (encoder == QLatin1String("libvpx-vp9"))
        return {"-c:v", "libvpx-vp9", "-b:v", "0", "-crf", "20", "-deadline", "realtime", "-cpu-used", "8", "-pix_fmt", "yuv420p"};
    return {"-c:v", "mpeg4", "-q:v", "2", "-pix_fmt", "yuv420p"};
}

bool GigaTimelapse::startSegment(Session *s, const QSize &size)
{
    const QString ffmpeg = ffmpegPath();
    const QString encoder = encoderForParts();
    if (ffmpeg.isEmpty() || encoder.isEmpty()) {
        if (s->encoderError.isEmpty()) {
            s->encoderError = i18n("ffmpeg was not found or has no usable video encoder.");
            s->recording = false;
            Q_EMIT stateChanged(s->doc);
            QMessageBox::warning(qApp->activeWindow(), i18n("Timelapse"), s->encoderError);
        }
        return false;
    }
    QDir().mkpath(s->dir);

    // Next free part number. Check both our list and the folder: ffmpeg only
    // creates its file once the encoder outputs something (x264 holds a few
    // frames back), so a part that was just started may not be on disk yet.
    // Parts left by a crash are on disk but maybe not in the list.
    int next = 1;
    static const QRegularExpression partName(QStringLiteral("^part-(\\d+)\\.mkv$"));
    auto consider = [&](const QString &name) {
        const QRegularExpressionMatch m = partName.match(name);
        if (m.hasMatch()) next = qMax(next, m.captured(1).toInt() + 1);
    };
    for (const Segment &seg : std::as_const(s->segments)) consider(seg.file);
    QDirIterator it(s->dir, {QStringLiteral("part-*.mkv")}, QDir::Files);
    while (it.hasNext()) {
        it.next();
        consider(it.fileName());
    }
    const QString fileName = QStringLiteral("part-%1.mkv").arg(next, 4, 10, QLatin1Char('0'));

    QStringList args = {"-hide_banner", "-loglevel", "error", "-n", // never overwrite a part
                        "-f", "rawvideo", "-pix_fmt", "bgra",
                        "-s", QStringLiteral("%1x%2").arg(size.width()).arg(size.height()),
                        "-framerate", QString::number(frameRate()),
                        "-i", "-", "-an"};
    args << encoderArgsForParts(encoder);
    args << (s->dir + QLatin1Char('/') + fileName);

    s->encoder = std::make_shared<GigaTimelapseEncoder>();
    s->encoder->start(ffmpeg, args);
    s->frameSize = size;
    Segment seg;
    seg.file = fileName;
    seg.size = size;
    s->segments << seg;
    saveInfo(s);
    return true;
}

void GigaTimelapse::finishSegment(Session *s)
{
    if (!s || !s->encoder) return;
    std::shared_ptr<GigaTimelapseEncoder> encoder = std::move(s->encoder);
    s->encoder.reset();
    // End of input: ffmpeg writes the rest and closes the file on its own,
    // in the writer thread. Keep the part alive until it has.
    encoder->finish();
    closingParts().erase(std::remove_if(closingParts().begin(), closingParts().end(),
                                        [](const std::shared_ptr<GigaTimelapseEncoder> &p) { return bool(p->closed); }),
                         closingParts().end());
    closingParts() << encoder;
    if (!s->segments.isEmpty() && s->segments.last().frames == 0) {
        s->segments.removeLast();
    }
    saveInfo(s);
}

// ---------------------------------------------------------------- export

bool GigaTimelapse::isExporting() const
{
    return m_exporter != nullptr;
}

QString GigaTimelapse::lastExportPath() const
{
    return m_lastExportPath;
}

bool GigaTimelapse::exportVideo(KisDocument *doc, ExportLength length, QWidget *messageParent)
{
    if (m_exporter) return false;
    const QString ffmpeg = ffmpegPath();
    if (ffmpeg.isEmpty()) {
        QMessageBox::warning(messageParent, i18n("Timelapse"), i18n("Exporting a timelapse needs ffmpeg, which was not found."));
        return false;
    }
    Session *s = sessionFor(doc, false);
    if (!s) {
        QMessageBox::information(messageParent, i18n("Timelapse"), i18n("This document has no timelapse recording yet."));
        return false;
    }

    // Close the part being written so it can be read; the next frame starts a new one.
    finishSegment(s);
    waitForClosingParts(20000);

    QList<Segment> parts;
    int total = 0;
    for (const Segment &seg : std::as_const(s->segments)) {
        if (seg.frames > 0 && QFileInfo::exists(s->dir + QLatin1Char('/') + seg.file)) {
            parts << seg;
            total += seg.frames;
        }
    }
    if (parts.isEmpty()) {
        QMessageBox::information(messageParent, i18n("Timelapse"), i18n("Nothing has been recorded yet. Paint a little and try again."));
        return false;
    }

    // Output size = the newest part's (the artwork's current shape).
    const QSize out = evenSize(parts.last().size);
    const int fps = frameRate();
    const int holdSeconds = 3;

    QStringList args = {"-hide_banner", "-loglevel", "error", "-y", "-nostats", "-progress", "pipe:1"};
    QString filter;
    QString concatInputs;
    for (int i = 0; i < parts.size(); ++i) {
        args << "-i" << (s->dir + QLatin1Char('/') + parts[i].file);
        filter += QStringLiteral("[%1:v]scale=%2:%3:force_original_aspect_ratio=decrease,"
                                 "pad=%2:%3:(ow-iw)/2:(oh-ih)/2:color=0x2b2b2b,setsar=1,fps=%4,format=yuv420p[v%1];")
                      .arg(i).arg(out.width()).arg(out.height()).arg(fps);
        concatInputs += QStringLiteral("[v%1]").arg(i);
    }
    filter += concatInputs + QStringLiteral("concat=n=%1:v=1:a=0[cat];").arg(parts.size());

    // Each recorded frame (= one stroke) lasts 1/speed s; the video itself
    // stays at 30 frames per second (frames are repeated), so it plays
    // smoothly everywhere. "30 seconds" squeezes or stretches the whole
    // recording into 30 s, but never slower than Slow (short recordings
    // simply end sooner).
    double strokesPerSecond = playbackSpeed();
    if (length == ThirtySeconds) {
        strokesPerSecond = qMax(double(total) / 30.0, double(SlowSpeed));
    }
    const double factor = double(fps) / strokesPerSecond;
    filter += QStringLiteral("[cat]setpts=PTS*%1,fps=%2[timed];").arg(factor, 0, 'f', 6).arg(fps);
    const QString last = QStringLiteral("timed");
    int expected = qCeil(total * factor);
    filter += QStringLiteral("[%1]tpad=stop_mode=clone:stop_duration=%2[out]").arg(last).arg(holdSeconds);
    expected += holdSeconds * fps;
    args << "-filter_complex" << filter << "-map" << "[out]" << "-an";

    // Always an .mp4 (plays everywhere); the encoder depends on the ffmpeg build.
    const QString extension = QStringLiteral("mp4");
    if (hasEncoder(QStringLiteral("libx264"))) {
        args << "-c:v" << "libx264" << "-preset" << "medium" << "-crf" << "20" << "-pix_fmt" << "yuv420p" << "-movflags" << "+faststart";
    } else if (hasEncoder(QStringLiteral("libopenh264"))) {
        args << "-c:v" << "libopenh264" << "-b:v" << "8M" << "-pix_fmt" << "yuv420p" << "-movflags" << "+faststart";
    } else if (hasEncoder(QStringLiteral("libvpx-vp9"))) {
        args << "-c:v" << "libvpx-vp9" << "-b:v" << "0" << "-crf" << "32" << "-row-mt" << "1" << "-pix_fmt" << "yuv420p" << "-movflags" << "+faststart";
    } else {
        args << "-c:v" << "mpeg4" << "-q:v" << "3" << "-pix_fmt" << "yuv420p" << "-movflags" << "+faststart";
    }

    // Next to the document, or in Videos for a document that was never saved.
    QString folder;
    QString base;
    if (!doc->localFilePath().isEmpty()) {
        const QFileInfo fi(doc->localFilePath());
        folder = fi.absolutePath();
        base = fi.completeBaseName().trimmed(); // " Sketches.kra" -> "Sketches-timelapse..."
    } else {
        folder = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (folder.isEmpty()) folder = QDir::homePath();
        QDir().mkpath(folder);
        base = i18nc("file name of a never-saved document's timelapse", "Untitled");
    }
    QString name = QStringLiteral("%1-timelapse-%2%3")
                       .arg(base, QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd-HHmm")),
                            length == ThirtySeconds ? QStringLiteral("-30s") : QString());
    QString path = folder + QLatin1Char('/') + name + QLatin1Char('.') + extension;
    for (int n = 2; QFileInfo::exists(path); ++n) {
        path = folder + QLatin1Char('/') + name + QStringLiteral("-%1.").arg(n) + extension;
    }
    args << path;

    m_exportPath = path;
    m_exportExpectedFrames = qMax(1, expected);
    m_exportLog.clear();
    m_exporter = new QProcess(this);
    connect(m_exporter, &QProcess::readyReadStandardOutput, this, [this]() {
        static const QRegularExpression frameLine(QStringLiteral("frame=(\\d+)"));
        const QString text = QString::fromUtf8(m_exporter->readAllStandardOutput());
        QRegularExpressionMatchIterator it = frameLine.globalMatch(text);
        int frame = -1;
        while (it.hasNext()) frame = it.next().captured(1).toInt();
        if (frame >= 0) {
            Q_EMIT exportProgress(qBound(0, frame * 100 / m_exportExpectedFrames, 99));
        }
    });
    connect(m_exporter, &QProcess::readyReadStandardError, this, [this]() {
        m_exportLog += QString::fromUtf8(m_exporter->readAllStandardError());
    });
    connect(m_exporter, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && code == 0 && QFileInfo(m_exportPath).size() > 0;
        const QString result = ok ? m_exportPath : m_exportLog.trimmed().right(800);
        if (ok) m_lastExportPath = m_exportPath;
        else QFile::remove(m_exportPath);
        m_exporter->deleteLater();
        m_exporter = nullptr;
        Q_EMIT exportProgress(100);
        Q_EMIT exportFinished(ok, result.isEmpty() ? i18n("ffmpeg failed.") : result);
    });
    connect(m_exporter, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && m_exporter) {
            const QString err = m_exporter->errorString();
            m_exporter->deleteLater();
            m_exporter = nullptr;
            Q_EMIT exportFinished(false, err);
        }
    });
    m_exporter->start(ffmpeg, args);
    Q_EMIT exportProgress(0);
    return true;
}
