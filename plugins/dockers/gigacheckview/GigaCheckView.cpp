/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaCheckView.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

#include <KConfigGroup>
#include <KSharedConfig>
#include <klocalizedstring.h>

#include <KoCanvasController.h>
#include <KisViewManager.h>
#include <kis_image.h>
#include <kis_coordinates_converter.h>
#include <kis_display_color_converter.h>
#include <KisDisplayConfig.h>
#include <KisIdleTasksManager.h>
#include <KisImageThumbnailStrokeStrategy.h>

#include <GigaGrayscaleView.h>

namespace
{
KConfigGroup settings()
{
    return KSharedConfig::openConfig()->group(QStringLiteral("GigaCheckView"));
}
} // namespace

// ---------------------------------------------------------------------------
// GigaCheckViewWidget

GigaCheckViewWidget::GigaCheckViewWidget(QWidget *parent)
    : KisWidgetWithIdleTask<QWidget>(parent)
{
    setObjectName(QStringLiteral("gigaCheckViewWidget"));
    setMinimumSize(80, 80);
    setContextMenuPolicy(Qt::PreventContextMenu);
    setCursor(Qt::PointingHandCursor);
    setToolTip(i18n("Click or drag to move the main view there"));

    const KConfigGroup cfg = settings();
    m_flipH = cfg.readEntry("flipH", true);
    m_flipV = cfg.readEntry("flipV", false);
    m_gray = cfg.readEntry("gray", false);
}

void GigaCheckViewWidget::setCanvas(KisCanvas2 *canvas)
{
    if (m_canvas) {
        m_canvas->displayColorConverter()->disconnect(this);
    }
    KisWidgetWithIdleTask<QWidget>::setCanvas(canvas);
    if (m_canvas) {
        // Display profile changes alter the thumbnail's colors
        connect(m_canvas->displayColorConverter(), SIGNAL(displayConfigurationChanged()), SLOT(startUpdate()));
    }
    recalculate();
}

void GigaCheckViewWidget::setFlipH(bool on)
{
    if (m_flipH == on) return;
    m_flipH = on;
    saveSettings();
    update();
}

void GigaCheckViewWidget::setFlipV(bool on)
{
    if (m_flipV == on) return;
    m_flipV = on;
    saveSettings();
    update();
}

void GigaCheckViewWidget::setGray(bool on)
{
    if (m_gray == on) return;
    m_gray = on;
    saveSettings();
    rebuildPixmap();
    update();
}

void GigaCheckViewWidget::saveSettings() const
{
    KConfigGroup cfg = settings();
    cfg.writeEntry("flipH", m_flipH);
    cfg.writeEntry("flipV", m_flipV);
    cfg.writeEntry("gray", m_gray);
}

void GigaCheckViewWidget::recalculate()
{
    if (!m_canvas || !m_canvas->image()) {
        m_previewSize = QSize();
        return;
    }
    const QSize imageSize = m_canvas->image()->bounds().size();
    if (imageSize.isEmpty()) return;
    const int margin = 4;
    const qreal hScale = qreal(width() - 2 * margin) / imageSize.width();
    const qreal vScale = qreal(height() - 2 * margin) / imageSize.height();
    m_scale = qMax(qreal(0.0001), qMin(hScale, vScale));
    m_previewSize = (QSizeF(imageSize) * m_scale).toSize();
}

QTransform GigaCheckViewWidget::imageToPreviewTransform() const
{
    if (!m_canvas || !m_canvas->image()) return QTransform();
    const QSizeF imageSize = m_canvas->image()->bounds().size();
    // Image center -> origin, scale (and mirror), origin -> panel center.
    return QTransform::fromTranslate(-imageSize.width() / 2.0, -imageSize.height() / 2.0)
        * QTransform::fromScale(m_scale * (m_flipH ? -1 : 1), m_scale * (m_flipV ? -1 : 1))
        * QTransform::fromTranslate(width() / 2.0, height() / 2.0);
}

QPointF GigaCheckViewWidget::previewToImage(const QPointF &pos) const
{
    return imageToPreviewTransform().inverted().map(pos);
}

QPointF GigaCheckViewWidget::imageToPreview(const QPointF &pos) const
{
    return imageToPreviewTransform().map(pos);
}

KisIdleTasksManager::TaskGuard GigaCheckViewWidget::registerIdleTask(KisCanvas2 *canvas)
{
    // Same as the Overview panel: runs when the image has been idle for a
    // moment, as a background stroke (no paint-thread blocking).
    return canvas->viewManager()->idleTasksManager()->addIdleTaskWithGuard([this](KisImageSP image) {
        const KisDisplayConfig config = m_canvas->displayColorConverter()->displayConfig();

        QSize thumbnailSize = (QSizeF(m_previewSize) * devicePixelRatioF()).toSize();
        if (thumbnailSize.isEmpty()) thumbnailSize = QSize(64, 64);
        if (thumbnailSize.width() > image->width() || thumbnailSize.height() > image->height()) {
            thumbnailSize.scale(image->size(), Qt::KeepAspectRatio);
        }

        KisImageThumbnailStrokeStrategy *strategy = new KisImageThumbnailStrokeStrategy(
            image->projection(), image->bounds(), thumbnailSize, m_scale > 1.0,
            config.profile, config.intent, config.conversionFlags);
        connect(strategy, SIGNAL(thumbnailUpdated(QImage)), this, SLOT(slotThumbnailUpdated(QImage)));
        return strategy;
    });
}

void GigaCheckViewWidget::clearCachedState()
{
    m_thumbnail = QImage();
    m_pixmap = QPixmap();
}

void GigaCheckViewWidget::startUpdate()
{
    triggerCacheUpdate();
}

void GigaCheckViewWidget::slotThumbnailUpdated(QImage image)
{
    m_thumbnail = image;
    rebuildPixmap();
    update();
}

void GigaCheckViewWidget::rebuildPixmap()
{
    // Small image (panel size), so graying it here on the GUI thread is cheap.
    m_pixmap = QPixmap::fromImage(m_gray ? GigaGrayscaleView::toGray(m_thumbnail) : m_thumbnail);
}

void GigaCheckViewWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    recalculate();
    triggerCacheUpdate();
}

void GigaCheckViewWidget::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);
    if (!m_canvas || !m_canvas->image()) return;
    recalculate();

    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.setTransform(imageToPreviewTransform());
    const QRectF imageRect(QPointF(0, 0), QSizeF(m_canvas->image()->bounds().size()));

    // Checkerboard under transparent areas (in panel pixels, not image pixels)
    {
        static QPixmap checker = []() {
            QPixmap pm(16, 16);
            pm.fill(QColor(160, 160, 160));
            QPainter cp(&pm);
            cp.fillRect(0, 0, 8, 8, QColor(200, 200, 200));
            cp.fillRect(8, 8, 8, 8, QColor(200, 200, 200));
            return pm;
        }();
        p.save();
        p.resetTransform();
        p.fillRect(imageToPreviewTransform().mapRect(imageRect), QBrush(checker));
        p.restore();
    }

    if (!m_pixmap.isNull()) {
        p.drawPixmap(imageRect, m_pixmap, QRectF(m_pixmap.rect()));
    }
}

void GigaCheckViewWidget::centerCanvasOn(const QPointF &panelPos)
{
    if (!m_canvas || !m_canvas->image()) return;
    const QPointF imagePos = previewToImage(panelPos);
    const QPointF widgetPos = m_canvas->coordinatesConverter()->imageToWidget(imagePos);
    const QRectF canvasRect = m_canvas->canvasWidget()->rect();
    m_canvas->canvasController()->pan((widgetPos - canvasRect.center()).toPoint());
}

void GigaCheckViewWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_canvas) {
        m_dragging = true;
        centerCanvasOn(event->position());
    }
    event->accept();
}

void GigaCheckViewWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) centerCanvasOn(event->position());
    event->accept();
}

void GigaCheckViewWidget::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragging = false;
    event->accept();
}

// ---------------------------------------------------------------------------
// GigaCheckViewDock

GigaCheckViewDock::GigaCheckViewDock()
    : QDockWidget(i18nc("@title:window panel name", "Check View"))
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);

    m_view = new GigaCheckViewWidget(page);

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->setSpacing(2);
    auto makeButton = [&](const QString &name, const QString &text, const QString &tip, bool checked,
                          void (GigaCheckViewWidget::*setter)(bool)) {
        QToolButton *b = new QToolButton(page);
        b->setObjectName(name);
        b->setText(text);
        b->setToolTip(tip);
        b->setCheckable(true);
        b->setChecked(checked);
        b->setAutoRaise(true);
        connect(b, &QToolButton::toggled, m_view, setter);
        buttons->addWidget(b);
        return b;
    };
    makeButton(QStringLiteral("gigaCheckFlipH"), i18nc("@action:button mirror left-right", "Flip ↔"),
               i18n("Mirror left to right"), m_view->flipH(), &GigaCheckViewWidget::setFlipH);
    makeButton(QStringLiteral("gigaCheckFlipV"), i18nc("@action:button mirror top-bottom", "Flip ↕"),
               i18n("Mirror top to bottom"), m_view->flipV(), &GigaCheckViewWidget::setFlipV);
    makeButton(QStringLiteral("gigaCheckGray"), i18nc("@action:button show values only", "Gray"),
               i18n("Show in grayscale to check values"), m_view->gray(), &GigaCheckViewWidget::setGray);
    buttons->addStretch(1);

    layout->addLayout(buttons);
    layout->addWidget(m_view, 1);
    setWidget(page);
    setEnabled(false);
}

void GigaCheckViewDock::setCanvas(KoCanvasBase *canvas)
{
    if (m_canvas == canvas) return;
    setEnabled(canvas != nullptr);
    m_canvas = dynamic_cast<KisCanvas2 *>(canvas);
    m_view->setCanvas(m_canvas);
}

void GigaCheckViewDock::unsetCanvas()
{
    setEnabled(false);
    m_canvas = nullptr;
    m_view->setCanvas(nullptr);
}
