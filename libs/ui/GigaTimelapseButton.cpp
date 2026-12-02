/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaTimelapseButton.h"

#include <QActionGroup>
#include <QContextMenuEvent>
#include <QDir>
#include <QDesktopServices>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QStyleOptionToolButton>
#include <QUrl>

#include <klocalizedstring.h>

#include "GigaTimelapse.h"
#include "KisDocument.h"
#include "KisViewManager.h"
#include "kis_icon_utils.h"

namespace {
// The window whose button/menu started the running export: only it reports the result.
QPointer<KisViewManager> s_exportOwner;
}

GigaTimelapseButton::GigaTimelapseButton(KisViewManager *viewManager, QWidget *parent)
    : QToolButton(parent)
    , m_viewManager(viewManager)
{
    setObjectName(QStringLiteral("gigaTimelapseButton"));
    setAutoRaise(true);
    setFocusPolicy(Qt::NoFocus);
    setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    // A blank icon reserves the place where paintEvent draws the dot.
    QPixmap blank(64, 64);
    blank.fill(Qt::transparent);
    setIcon(QIcon(blank));

    m_menu = new QMenu(this);
    connect(m_menu, &QMenu::aboutToShow, this, &GigaTimelapseButton::rebuildMenu);
    setMenu(m_menu);
    setPopupMode(QToolButton::MenuButtonPopup);

    m_flash.setSingleShot(true);
    m_flash.setInterval(180);
    connect(&m_flash, &QTimer::timeout, this, qOverload<>(&QWidget::update));
    m_tick.setInterval(500);
    connect(&m_tick, &QTimer::timeout, this, [this]() {
        m_blinkOn = !m_blinkOn;
        refresh();
    });

    connect(this, &QToolButton::clicked, this, [this]() { toggleRecording(m_viewManager, window()); });

    GigaTimelapse *t = GigaTimelapse::instance();
    t->attachViewManager(viewManager);
    connect(t, &GigaTimelapse::stateChanged, this, &GigaTimelapseButton::refresh);
    connect(t, &GigaTimelapse::frameAdded, this, [this](KisDocument *doc) {
        if (doc == document()) {
            m_flash.start();
            refresh();
        }
    });
    connect(t, &GigaTimelapse::exportProgress, this, [this](int percent) {
        m_exportPercent = percent >= 100 ? -1 : percent;
        refresh();
    });
    connect(t, &GigaTimelapse::exportFinished, this, [this](bool ok, const QString &result) {
        m_exportPercent = -1;
        refresh();
        if (!m_viewManager || m_viewManager != s_exportOwner) return;
        if (ok) {
            if (m_viewManager) {
                m_viewManager->showFloatingMessage(i18n("Timelapse saved: %1", QFileInfo(result).fileName()), QIcon(), 6000);
            }
        } else {
            QMessageBox::warning(window(), i18n("Timelapse"), i18n("The timelapse could not be exported.\n\n%1", result));
        }
    });
    if (viewManager) {
        connect(viewManager, &KisViewManager::viewChanged, this, &GigaTimelapseButton::refresh);
    }
    refresh();
}

KisDocument *GigaTimelapseButton::document() const
{
    return m_viewManager ? m_viewManager->document() : nullptr;
}

void GigaTimelapseButton::toggleRecording(KisViewManager *viewManager, QWidget *parent)
{
    KisDocument *doc = viewManager ? viewManager->document() : nullptr;
    if (!doc) return;
    GigaTimelapse *t = GigaTimelapse::instance();
    t->attachViewManager(viewManager);
    const bool on = !t->isRecording(doc);
    if (!t->setRecording(doc, on, parent)) return;
    // Say what happened on the canvas: a frame is only taken after a stroke,
    // so nothing else moves right away.
    const int frames = t->frameCount(doc);
    viewManager->showFloatingMessage(
        on ? i18n("Timelapse recording: one frame after each stroke")
           : i18np("Timelapse paused (%1 frame so far). Right-click the button to export.",
                   "Timelapse paused (%1 frames so far). Right-click the button to export.", frames),
        QIcon(), 3000);
}

void GigaTimelapseButton::exportVideo(KisViewManager *viewManager, bool thirtySeconds, QWidget *parent)
{
    KisDocument *doc = viewManager ? viewManager->document() : nullptr;
    if (!doc) return;
    s_exportOwner = viewManager;
    GigaTimelapse::instance()->exportVideo(doc, thirtySeconds ? GigaTimelapse::ThirtySeconds : GigaTimelapse::FullLength, parent);
}

QString GigaTimelapseButton::recordingTimeText() const
{
    const qint64 seconds = GigaTimelapse::instance()->recordingTimeMs(document()) / 1000;
    return QStringLiteral("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

QString GigaTimelapseButton::lengthText() const
{
    const int seconds = qRound(GigaTimelapse::instance()->videoSeconds(document()));
    return QStringLiteral("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

void GigaTimelapseButton::refresh()
{
    KisDocument *doc = document();
    GigaTimelapse *t = GigaTimelapse::instance();
    const bool recording = doc && t->isRecording(doc);
    const int frames = doc ? t->frameCount(doc) : 0;
    setEnabled(doc != nullptr);

    if (recording && !m_tick.isActive()) {
        m_blinkOn = true;
        m_tick.start();
    } else if (!recording && m_tick.isActive()) {
        m_tick.stop();
        m_blinkOn = true;
    }

    const int oldTextLength = text().length();
    if (m_exportPercent >= 0) {
        setText(i18nc("timelapse button while exporting, %1 = percent", "Exporting %1%", m_exportPercent));
    } else if (recording) {
        // Recording time (moves every second), not the video length (one
        // frame per stroke is 1/30 s of video, so that stays at 0:00 a long time).
        setText(recordingTimeText());
    } else {
        setText(QString());
    }

    QString tip;
    if (!doc) {
        tip = i18n("Timelapse: open a document to record it");
    } else if (recording) {
        tip = i18n("Recording a timelapse for %1 (%2 frames so far = %3 of video at the current playback speed).\n"
                   "Click to pause. Right-click to export.",
                   recordingTimeText(), frames, lengthText());
    } else if (frames > 0) {
        tip = i18n("Timelapse paused (%1 frames = %2 of video).\nClick to continue recording. Right-click to export.", frames, lengthText());
    } else {
        tip = i18n("Record a timelapse of this document.");
    }
    setToolTip(tip);
    if (text().length() != oldTextLength) {
        updateGeometry(); // only when the width may change: no toolbar relayout every tick
    }
    update();
}

QSize GigaTimelapseButton::sizeHint() const
{
    QSize s = QToolButton::sizeHint();
    // Room for "0:00" so the bar doesn't jump when recording starts.
    const int minText = fontMetrics().horizontalAdvance(QStringLiteral(" 00:00 ")) + iconSize().width() + 18;
    return QSize(qMax(s.width(), text().isEmpty() ? s.width() : minText), s.height());
}

void GigaTimelapseButton::paintEvent(QPaintEvent *event)
{
    // The standard button (hover frame, text, menu arrow) without an icon,
    // then our own dot where the icon goes.
    QToolButton::paintEvent(event);

    QStyleOptionToolButton opt;
    initStyleOption(&opt);
    const QRect content = style()->subControlRect(QStyle::CC_ToolButton, &opt, QStyle::SC_ToolButton, this);
    const int icon = qMin(iconSize().height(), content.height());
    const int d = icon * 0.6;
    const int x = content.left() + style()->pixelMetric(QStyle::PM_ButtonMargin, &opt, this) / 2 + (icon - d) / 2 + 1;
    const QRect dot(x, content.center().y() - d / 2, d, d);

    KisDocument *doc = document();
    GigaTimelapse *t = GigaTimelapse::instance();
    const bool recording = doc && t->isRecording(doc);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (recording) {
        QColor red(0xe0, 0x3b, 0x3b);
        if (m_flash.isActive()) red = red.lighter(140);
        else if (!m_blinkOn) red.setAlpha(90);   // slow blink = "recording"
        p.setPen(Qt::NoPen);
        p.setBrush(red);
        p.drawEllipse(dot);
    } else {
        QColor ring = palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText);
        p.setPen(QPen(ring, 1.6));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QRectF(dot).adjusted(0.8, 0.8, -0.8, -0.8));
        QColor inner(0xe0, 0x3b, 0x3b);
        if (!isEnabled()) inner.setAlpha(80);
        p.setPen(Qt::NoPen);
        p.setBrush(inner);
        const qreal r = d * 0.25;
        p.drawEllipse(QRectF(dot).center(), r, r);
    }
}

void GigaTimelapseButton::contextMenuEvent(QContextMenuEvent *event)
{
    rebuildMenu();
    m_menu->exec(event->globalPos());
}

void GigaTimelapseButton::rebuildMenu()
{
    m_menu->clear();
    KisDocument *doc = document();
    GigaTimelapse *t = GigaTimelapse::instance();
    const bool recording = doc && t->isRecording(doc);
    const int frames = doc ? t->frameCount(doc) : 0;
    const bool canExport = doc && frames > 0 && !t->isExporting();

    QAction *rec = m_menu->addAction(recording ? i18n("Stop Recording") : i18n("Record Timelapse"));
    rec->setEnabled(doc);
    connect(rec, &QAction::triggered, this, [this]() { toggleRecording(m_viewManager, window()); });
    m_menu->addSeparator();

    QAction *full = m_menu->addAction(i18n("Export Full Length (%1)", lengthText()));
    full->setEnabled(canExport);
    connect(full, &QAction::triggered, this, [this]() { exportVideo(m_viewManager, false, window()); });
    QAction *shortExport = m_menu->addAction(i18n("Export 30 Seconds"));
    shortExport->setEnabled(canExport);
    connect(shortExport, &QAction::triggered, this, [this]() { exportVideo(m_viewManager, true, window()); });

    const QString last = t->lastExportPath();
    if (!last.isEmpty() && QFileInfo::exists(last)) {
        m_menu->addSeparator();
        QAction *play = m_menu->addAction(i18n("Play Last Export"));
        connect(play, &QAction::triggered, this, [last]() { QDesktopServices::openUrl(QUrl::fromLocalFile(last)); });
        QAction *folder = m_menu->addAction(i18n("Show Last Export in Folder"));
        connect(folder, &QAction::triggered, this, [last]() {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(last).absolutePath()));
        });
    }

    m_menu->addSeparator();
    QMenu *sizeMenu = m_menu->addMenu(i18n("Video Size"));
    QActionGroup *group = new QActionGroup(sizeMenu);
    const int current = GigaTimelapse::videoLongSide();
    const QList<QPair<int, QString>> sizes = {
        {1280, i18n("Small (1280 px)")},
        {1920, i18n("Full HD (1920 px)")},
        {2560, i18n("Large (2560 px)")},
        {3840, i18n("4K (3840 px)")},
    };
    for (const auto &entry : sizes) {
        QAction *a = sizeMenu->addAction(entry.second);
        a->setCheckable(true);
        a->setChecked(entry.first == current);
        group->addAction(a);
        const int px = entry.first;
        connect(a, &QAction::triggered, this, [px]() { GigaTimelapse::setVideoLongSide(px); });
    }
    sizeMenu->addSeparator();
    sizeMenu->addAction(i18n("Longest side of the video. Applies to the next recording session."))->setEnabled(false);

    QMenu *speedMenu = m_menu->addMenu(i18n("Playback Speed"));
    QActionGroup *speedGroup = new QActionGroup(speedMenu);
    const int currentSpeed = GigaTimelapse::playbackSpeed();
    const QList<QPair<int, QString>> speeds = {
        {GigaTimelapse::SlowSpeed, i18n("Slow")},
        {GigaTimelapse::NormalSpeed, i18n("Normal")},
        {GigaTimelapse::FastSpeed, i18n("Fast")},
    };
    for (const auto &entry : speeds) {
        QAction *a = speedMenu->addAction(entry.second);
        a->setCheckable(true);
        a->setChecked(entry.first == currentSpeed);
        speedGroup->addAction(a);
        const int speed = entry.first;
        connect(a, &QAction::triggered, this, [this, speed]() {
            GigaTimelapse::setPlaybackSpeed(speed);
            refresh();
        });
    }
    speedMenu->addSeparator();
    speedMenu->addAction(i18n("Used when exporting. Lines being drawn: about 3x, 6x or 12x your drawing speed."))->setEnabled(false);
    speedMenu->addAction(i18n("Whole strokes: 5, 12 or 30 strokes per second. Pauses are always cut."))->setEnabled(false);

    QMenu *detailMenu = m_menu->addMenu(i18n("Detail"));
    QActionGroup *detailGroup = new QActionGroup(detailMenu);
    const QList<QPair<GigaTimelapse::Detail, QString>> details = {
        {GigaTimelapse::LinesBeingDrawn, i18n("Show Lines Being Drawn")},
        {GigaTimelapse::WholeStrokes, i18n("Whole Strokes")},
    };
    for (const auto &entry : details) {
        QAction *a = detailMenu->addAction(entry.second);
        a->setCheckable(true);
        a->setChecked(entry.first == GigaTimelapse::detail());
        detailGroup->addAction(a);
        const GigaTimelapse::Detail value = entry.first;
        connect(a, &QAction::triggered, this, [this, value]() {
            GigaTimelapse::setDetail(value);
            refresh();
        });
    }
    detailMenu->addSeparator();
    detailMenu->addAction(i18n("Lines being drawn: a frame every 0.25 s while you draw, lines grow in the video."))->setEnabled(false);
    detailMenu->addAction(i18n("Whole strokes: one frame per finished stroke (smaller files)."))->setEnabled(false);

    QAction *autoRec = m_menu->addAction(i18n("Record New Documents Automatically"));
    autoRec->setCheckable(true);
    autoRec->setChecked(GigaTimelapse::autoRecordNewDocuments());
    connect(autoRec, &QAction::toggled, this, [](bool on) { GigaTimelapse::setAutoRecordNewDocuments(on); });

    m_menu->addSeparator();
    QAction *open = m_menu->addAction(i18n("Open Recordings Folder"));
    connect(open, &QAction::triggered, this, [this]() {
        const QString dir = GigaTimelapse::instance()->recordingFolder(document());
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    QAction *del = m_menu->addAction(i18n("Delete This Recording..."));
    del->setEnabled(doc && frames > 0);
    connect(del, &QAction::triggered, this, [this]() { GigaTimelapse::instance()->deleteRecording(document(), window()); });
}
