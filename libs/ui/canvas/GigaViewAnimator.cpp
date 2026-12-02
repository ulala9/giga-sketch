/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaViewAnimator.h"

#include <QEasingCurve>
#include <QVariantAnimation>
#include <QtMath>

#include <KoViewTransformStillPoint.h>

#include "GigaMotion.h"
#include "kis_canvas2.h"
#include "kis_canvas_controller.h"
#include "kis_config.h"
#include "kis_coordinates_converter.h"

namespace
{
const char kConfigKey[] = "gigaSmoothView";
const char kObjectName[] = "GigaViewAnimator";
constexpr int kZoomMs = 170;
constexpr int kRotateMs = 220;

const KisCoordinatesConverter *converterOf(KisCanvasController *controller)
{
    KisCanvas2 *canvas = controller ? dynamic_cast<KisCanvas2 *>(controller->canvas()) : nullptr;
    return canvas ? canvas->coordinatesConverter() : nullptr;
}

qreal normalizedDelta(qreal degrees)
{
    degrees = std::fmod(degrees, 360.0);
    if (degrees > 180.0) degrees -= 360.0;
    if (degrees <= -180.0) degrees += 360.0;
    return degrees;
}
} // namespace

bool GigaViewAnimator::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true) && GigaMotion::enabled();
}

void GigaViewAnimator::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaViewAnimator::GigaViewAnimator(KisCanvasController *controller)
    : QObject(controller)
    , m_controller(controller)
{
    setObjectName(QLatin1String(kObjectName));
    m_animation = new QVariantAnimation(this);
    m_animation->setStartValue(0.0);
    m_animation->setEndValue(1.0);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        if (m_animation->state() == QAbstractAnimation::Running) applyFrame(v.toReal());
    });
    connect(m_animation, &QVariantAnimation::finished, this, [this]() { applyFrame(1.0); });
}

GigaViewAnimator *GigaViewAnimator::of(KisCanvasController *controller, bool create)
{
    if (!controller) return nullptr;
    GigaViewAnimator *a = controller->findChild<GigaViewAnimator *>(QLatin1String(kObjectName), Qt::FindDirectChildrenOnly);
    if (!a && create) a = new GigaViewAnimator(controller);
    return a;
}

bool GigaViewAnimator::isRunning(KisCanvasController *controller)
{
    GigaViewAnimator *a = of(controller, false);
    return a && a->m_animation->state() == QAbstractAnimation::Running;
}

void GigaViewAnimator::finish(KisCanvasController *controller)
{
    if (GigaViewAnimator *a = of(controller, false)) a->finishNow();
}

void GigaViewAnimator::animate(KisCanvasController *controller, const std::function<void()> &change)
{
    if (!controller || !converterOf(controller) || !enabled()) {
        GigaViewAnimator::finish(controller);
        change();
        return;
    }
    of(controller, true)->start(change);
}

void GigaViewAnimator::finishNow()
{
    if (m_animation->state() != QAbstractAnimation::Running) return;
    m_animation->stop();
    applyFrame(1.0);
}

void GigaViewAnimator::start(const std::function<void()> &change)
{
    finishNow();
    const KisCoordinatesConverter *conv = converterOf(m_controller);

    // 1. The view now, then Krita's step, then the view it leads to.
    const QTransform t0 = conv->documentToWidgetTransform();
    const bool mirrorX0 = conv->xAxisMirrored(), mirrorY0 = conv->yAxisMirrored();
    m_zoom0 = conv->zoom();
    m_rotation0 = conv->rotationAngle();
    m_widgetCenter = conv->widgetCenterPoint();
    m_centerDoc0 = conv->widgetToDocument(m_widgetCenter);

    change();

    const QTransform t1 = conv->documentToWidgetTransform();
    m_zoom1 = conv->zoom();
    m_mode1 = conv->zoomMode();
    m_rotationDelta = normalizedDelta(conv->rotationAngle() - m_rotation0);
    m_centerDoc1 = conv->widgetToDocument(m_widgetCenter);

    // Nothing moved, a mirror flip (not a glide), or a degenerate zoom: done.
    if (t0 == t1 || mirrorX0 != conv->xAxisMirrored() || mirrorY0 != conv->yAxisMirrored()
        || m_zoom0 <= 0.0 || m_zoom1 <= 0.0) {
        return;
    }

    // 2. The picture point both views put at the same screen spot:
    //    t0(x) = t1(x)  <=>  (A0 - A1) x = b1 - b0.
    const qreal a = t0.m11() - t1.m11(), b = t0.m21() - t1.m21();
    const qreal c = t0.m12() - t1.m12(), d = t0.m22() - t1.m22();
    const qreal det = a * d - b * c;
    const qreal scale = qMax(qAbs(t0.m11()) + qAbs(t0.m12()), 1e-6);
    m_translationOnly = qAbs(det) < 1e-9 * scale * scale;
    if (!m_translationOnly) {
        const qreal ex = t1.dx() - t0.dx(), ey = t1.dy() - t0.dy();
        m_fixedDoc = QPointF((d * ex - b * ey) / det, (a * ey - c * ex) / det);
        m_fixedWidget = t0.map(m_fixedDoc);
    }

    // 3. Back to where we were, then glide.
    applyFrame(0.0);
    m_animation->setDuration(qAbs(m_rotationDelta) > 0.01 ? kRotateMs : kZoomMs);
    m_animation->start();
}

void GigaViewAnimator::applyFrame(qreal t)
{
    if (!m_controller) return;
    if (t >= 1.0) {
        // Exact end view: the picture point that the end view puts at the
        // widget center, at the end zoom/rotation and zoom mode (fit modes stay fit).
        m_controller->gigaSetViewState(m_mode1, m_zoom1, m_rotation0 + m_rotationDelta,
                                       KoViewTransformStillPoint(m_centerDoc1, m_widgetCenter));
        return;
    }
    const qreal zoom = m_zoom0 * std::pow(m_zoom1 / m_zoom0, t);
    const qreal rotation = m_rotation0 + m_rotationDelta * t;
    if (m_translationOnly) {
        const QPointF doc = m_centerDoc0 + (m_centerDoc1 - m_centerDoc0) * t;
        m_controller->gigaSetViewState(KoZoomMode::ZOOM_CONSTANT, zoom, rotation,
                                       KoViewTransformStillPoint(doc, m_widgetCenter));
    } else {
        m_controller->gigaSetViewState(KoZoomMode::ZOOM_CONSTANT, zoom, rotation,
                                       KoViewTransformStillPoint(m_fixedDoc, m_fixedWidget));
    }
}
