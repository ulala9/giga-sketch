/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_CHECK_VIEW_H
#define GIGA_CHECK_VIEW_H

#include <QDockWidget>
#include <QImage>
#include <QPixmap>
#include <QPointer>
#include <QTransform>

#include <KoCanvasObserverBase.h>
#include <KisWidgetWithIdleTask.h>
#include <kis_canvas2.h>

class QToolButton;

/**
 * Giga Sketch: the picture inside the Check View panel.
 *
 * Shows the whole image small, mirrored and/or in grayscale, so you can check
 * the drawing with "fresh eyes" while painting on the normal canvas. Works
 * like Krita's Overview panel: when the image has been quiet for ~200 ms, an
 * idle task makes a small thumbnail of the image in the background (never on
 * the paint thread); this widget only mirrors/grays that small picture.
 * A click centers the main canvas on that spot.
 */
class GigaCheckViewWidget : public KisWidgetWithIdleTask<QWidget>
{
    Q_OBJECT
    Q_PROPERTY(bool flipH READ flipH WRITE setFlipH)
    Q_PROPERTY(bool flipV READ flipV WRITE setFlipV)
    Q_PROPERTY(bool gray READ gray WRITE setGray)
public:
    explicit GigaCheckViewWidget(QWidget *parent = nullptr);

    void setCanvas(KisCanvas2 *canvas) override;

    bool flipH() const { return m_flipH; }
    bool flipV() const { return m_flipV; }
    bool gray() const { return m_gray; }
    void setFlipH(bool on);
    void setFlipV(bool on);
    void setGray(bool on);

    /// Panel point -> image pixel (for clicks and the self-test).
    Q_INVOKABLE QPointF previewToImage(const QPointF &pos) const;
    Q_INVOKABLE QPointF imageToPreview(const QPointF &pos) const;
    Q_INVOKABLE bool hasPicture() const { return !m_thumbnail.isNull(); }

public Q_SLOTS:
    void startUpdate();

private Q_SLOTS:
    void slotThumbnailUpdated(QImage image);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    KisIdleTasksManager::TaskGuard registerIdleTask(KisCanvas2 *canvas) override;
    void clearCachedState() override;

    void recalculate();
    QTransform imageToPreviewTransform() const;
    void rebuildPixmap();
    void centerCanvasOn(const QPointF &panelPos);
    void saveSettings() const;

    bool m_flipH {true};
    bool m_flipV {false};
    bool m_gray {false};

    QImage m_thumbnail;   ///< as computed (display colors, not mirrored)
    QPixmap m_pixmap;     ///< m_thumbnail, grayed if needed
    qreal m_scale {1.0};  ///< image pixels -> panel pixels
    QSize m_previewSize;
    bool m_dragging {false};
};

class GigaCheckViewDock : public QDockWidget, public KoCanvasObserverBase
{
    Q_OBJECT
public:
    GigaCheckViewDock();

    QString observerName() override { return QStringLiteral("GigaCheckViewDock"); }
    void setCanvas(KoCanvasBase *canvas) override;
    void unsetCanvas() override;

private:
    GigaCheckViewWidget *m_view {nullptr};
    QPointer<KisCanvas2> m_canvas;
};

#endif
