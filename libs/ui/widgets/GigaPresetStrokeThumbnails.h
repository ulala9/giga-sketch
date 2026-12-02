/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_PRESET_STROKE_THUMBNAILS_H
#define GIGA_PRESET_STROKE_THUMBNAILS_H

#include <QHash>
#include <QImage>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <QElapsedTimer>

#include <kis_types.h>
#include "kritaui_export.h"

/**
 * Giga Sketch: a sample stroke for every brush in the brush list (detail
 * view), so you see what a brush paints, not only its icon.
 *
 * thumbnail() returns a cached stroke or a null image and queues the brush.
 * Brushes are painted one at a time in the background, with the real brush
 * engine on a small private image (like the brush editor's live preview), so
 * the GUI never waits; when one is ready, sigThumbnailReady() asks the lists
 * to repaint. Strokes are cached in memory and on disk
 * (<cache>/brush-strokes/<md5>.png), keyed by the preset file's md5, so a
 * saved change draws a new stroke. Clone/filter-like engines that need
 * pixels under them draw nothing; the list then keeps the icon.
 */
class KRITAUI_EXPORT GigaPresetStrokeThumbnails : public QObject
{
    Q_OBJECT
public:
    static GigaPresetStrokeThumbnails *instance();

    /// The stroke of preset @p resourceId with file checksum @p md5, or a null image (queued).
    QImage thumbnail(int resourceId, const QString &md5);

    /// Size of a stroke image, in logical pixels.
    static QSize thumbnailSize() { return QSize(160, 36); }

    bool isBusy() const { return m_busy; }
    int queued() const { return m_queue.size(); }
    QString cacheDir() const;

    /// The color the strokes are painted in (follows the theme's text color).
    void setPaintColor(const QColor &color);

Q_SIGNALS:
    void sigThumbnailReady(int resourceId);

private Q_SLOTS:
    void processNext();
    void poll();

private:
    GigaPresetStrokeThumbnails();
    void finish(const QImage &img);

    QHash<QString, QImage> m_memory;   // md5 -> stroke
    QSet<QString> m_failed;            // md5 of presets that drew nothing
    QList<QPair<int, QString>> m_queue;
    QSet<QString> m_queuedMd5;
    bool m_busy {false};
    int m_currentId {-1};
    QString m_currentMd5;
    KisImageSP m_image;
    KisPaintLayerSP m_layer;
    QTimer m_pollTimer;
    QElapsedTimer m_started;
    QColor m_color;
};

#endif // GIGA_PRESET_STROKE_THUMBNAILS_H
