/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaPresetStrokeThumbnails.h"

#include <QApplication>
#include <QDir>
#include <QPalette>
#include <QStandardPaths>

#include <KoColor.h>
#include <KoColorSpaceRegistry.h>
#include <KisResourceModel.h>
#include <brushengine/kis_paintop_preset.h>
#include <brushengine/kis_paintop_settings.h>
#include "KisAsynchronousStrokeUpdateHelper.h"
#include "KisPart.h"
#include "KisMainWindow.h"
#include "KisViewManager.h"
#include "kis_canvas_resource_provider.h"
#include "kis_image.h"
#include "kis_paint_device.h"
#include "kis_paint_layer.h"
#include "strokes/KisFreehandStrokeInfo.h"
#include "strokes/freehand_stroke.h"
#include "tool/kis_resources_snapshot.h"

namespace {
const qreal SCALE = 2.0;   // painted at 2x for sharp HiDPI lists
const int TIMEOUT_MS = 3000;
}

GigaPresetStrokeThumbnails *GigaPresetStrokeThumbnails::instance()
{
    static GigaPresetStrokeThumbnails *s = new GigaPresetStrokeThumbnails();
    return s;
}

GigaPresetStrokeThumbnails::GigaPresetStrokeThumbnails()
{
    m_pollTimer.setInterval(30);
    connect(&m_pollTimer, &QTimer::timeout, this, &GigaPresetStrokeThumbnails::poll);
    m_color = QApplication::palette().color(QPalette::Text);
}

QString GigaPresetStrokeThumbnails::cacheDir() const
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/brush-strokes");
}

void GigaPresetStrokeThumbnails::setPaintColor(const QColor &color)
{
    if (color == m_color) return;
    m_color = color;
    m_memory.clear(); // the disk cache keys include the color
    m_failed.clear();
}

QImage GigaPresetStrokeThumbnails::thumbnail(int resourceId, const QString &md5In)
{
    if (resourceId < 0 || md5In.isEmpty()) return QImage();
    const QString md5 = md5In + QLatin1Char('-') + m_color.name().mid(1);
    auto it = m_memory.constFind(md5);
    if (it != m_memory.constEnd()) return *it;
    if (m_failed.contains(md5)) return QImage();

    const QString file = cacheDir() + QLatin1Char('/') + md5 + QStringLiteral(".png");
    QImage disk(file);
    if (!disk.isNull()) {
        disk.setDevicePixelRatio(SCALE);
        m_memory.insert(md5, disk);
        return disk;
    }
    if (!m_queuedMd5.contains(md5)) {
        m_queuedMd5.insert(md5);
        m_queue.append(qMakePair(resourceId, md5));
        QTimer::singleShot(0, this, &GigaPresetStrokeThumbnails::processNext);
    }
    return QImage();
}

void GigaPresetStrokeThumbnails::processNext()
{
    if (m_busy || m_queue.isEmpty()) return;
    const QPair<int, QString> job = m_queue.takeFirst();
    m_currentId = job.first;
    m_currentMd5 = job.second;

    KisMainWindow *mw = KisPart::instance()->currentMainwindow();
    KoCanvasResourceProvider *rm = (mw && mw->viewManager() && mw->viewManager()->canvasResourceProvider())
        ? mw->viewManager()->canvasResourceProvider()->resourceManager() : nullptr;
    KisResourceModel model(ResourceType::PaintOpPresets);
    KisPaintOpPresetSP preset = model.resourceForId(m_currentId).dynamicCast<KisPaintOpPreset>();
    const QString engine = preset ? preset->paintOp().id() : QString();
    // engines that only change pixels already there draw nothing on an empty image
    if (!rm || !preset || !preset->valid() || engine == QLatin1String("duplicate")
            || engine == QLatin1String("filter") || engine == QLatin1String("deformbrush")) {
        m_failed.insert(m_currentMd5);
        m_queuedMd5.remove(m_currentMd5);
        QTimer::singleShot(0, this, &GigaPresetStrokeThumbnails::processNext);
        return;
    }

    const QSize size = thumbnailSize() * SCALE;
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    if (!m_image) {
        m_image = new KisImage(0, size.width(), size.height(), cs, "giga brush stroke thumbnail");
        m_layer = new KisPaintLayer(m_image, "stroke", OPACITY_OPAQUE_U8, cs);
    }
    m_layer->paintDevice()->clear();

    // a copy, sized to fit; the original preset is never touched
    KisPaintOpPresetSP proxy = preset->clone().dynamicCast<KisPaintOpPreset>();
    KisPaintOpSettingsSP settings = proxy->settings();
    const qreal maxSize = size.height() * 0.45;
    settings->setPaintOpSize(qBound(2.0, settings->paintOpSize() * SCALE, maxSize));
    proxy->setSettings(settings);

    KisResourcesSnapshotSP resources = new KisResourcesSnapshot(m_image, m_layer, rm, 0, {}, proxy);
    resources->setOpacity(settings->paintOpOpacity());
    resources->setMirroring(false, false);
    resources->setFGColorOverride(KoColor(m_color, cs));

    KisFreehandStrokeInfo *strokeInfo = new KisFreehandStrokeInfo();
    KisStrokeStrategy *stroke = new FreehandStrokeStrategy(resources, strokeInfo, kundo2_noi18n("giga_stroke_thumbnail"));
    KisStrokeId id = m_image->startStroke(stroke);

    // a gentle S: light - firm - light
    const qreal w = size.width(), h = size.height();
    KisPaintInformation a, b, c;
    a.setPos(QPointF(w * 0.06, h * 0.62)); a.setPressure(0.15); a.setCurrentTime(0);
    b.setPos(QPointF(w * 0.50, h * 0.50)); b.setPressure(1.0);  b.setCurrentTime(300);
    c.setPos(QPointF(w * 0.94, h * 0.38)); c.setPressure(0.15); c.setCurrentTime(600);
    m_image->addJob(id, new FreehandStrokeStrategy::Data(0, a, QPointF(w * 0.22, h * 0.95), QPointF(w * 0.36, h * 0.55), b));
    m_image->addJob(id, new FreehandStrokeStrategy::Data(0, b, QPointF(w * 0.64, h * 0.45), QPointF(w * 0.78, h * 0.05), c));
    m_image->addJob(id, new KisAsynchronousStrokeUpdateHelper::UpdateData(true));
    m_image->endStroke(id);

    m_busy = true;
    m_started.start();
    m_pollTimer.start();
}

void GigaPresetStrokeThumbnails::poll()
{
    if (!m_busy) { m_pollTimer.stop(); return; }
    if (!m_image->isIdle()) {
        if (m_started.elapsed() < TIMEOUT_MS) return;
        m_failed.insert(m_currentMd5); // too slow; keep the icon
        finish(QImage());
        return;
    }
    const QSize size = thumbnailSize() * SCALE;
    QImage img = m_layer->paintDevice()->convertToQImage(nullptr, 0, 0, size.width(), size.height());
    if (m_layer->paintDevice()->exactBounds().isEmpty()) {
        m_failed.insert(m_currentMd5);
        img = QImage();
    }
    finish(img);
}

void GigaPresetStrokeThumbnails::finish(const QImage &imgIn)
{
    m_pollTimer.stop();
    m_busy = false;
    m_queuedMd5.remove(m_currentMd5);
    if (!imgIn.isNull()) {
        QImage img = imgIn;
        QDir().mkpath(cacheDir());
        img.save(cacheDir() + QLatin1Char('/') + m_currentMd5 + QStringLiteral(".png"));
        img.setDevicePixelRatio(SCALE);
        m_memory.insert(m_currentMd5, img);
        Q_EMIT sigThumbnailReady(m_currentId);
    }
    QTimer::singleShot(0, this, &GigaPresetStrokeThumbnails::processNext);
}
