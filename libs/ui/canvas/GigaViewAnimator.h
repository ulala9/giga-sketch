/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_VIEW_ANIMATOR_H
#define GIGA_VIEW_ANIMATOR_H

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QTransform>

#include <functional>

#include <KoZoomMode.h>

#include "kritaui_export.h"

class KisCanvasController;
class QVariantAnimation;

/**
 * Giga Sketch: zoom and rotation *steps* glide instead of jumping (about
 * 0.15-0.2 s): Fit to Page/Width/Height, 100%, Zoom In/Out from the menu,
 * keys or the zoom shortcuts, Rotate 15° and Reset Rotation, Reset Display.
 * Wheel, pinch and drag zooming/rotating stay immediate.
 *
 * How: animate(controller, change) runs `change` (Krita's own step) once to
 * learn where the view ends up, puts the view back, and then moves from the
 * old view to the new one frame by frame. Zoom changes in equal ratios and
 * rotation by the short way, both around the one picture point that stays put
 * between the two views (the cursor for "zoom to cursor", the center for the
 * menu actions...), so the motion looks like the step itself, only slowed
 * down. The last frame puts the exact end view back (including fit modes).
 *
 * Runs on the interface thread only, from timer ticks; each frame is a normal
 * view change (the OpenGL canvas just redraws). A new step while one glides
 * finishes the old one at once first.
 *
 * Preference: General > Window "Smooth zoom and rotation steps" (config key
 * gigaSmoothView), default on; also off when "Interface animations" is off.
 */
class KRITAUI_EXPORT GigaViewAnimator : public QObject
{
    Q_OBJECT
public:
    static bool enabled();
    static void setEnabled(bool on);

    /// Runs `change` (a zoom/rotation step on `controller`) with a glide.
    static void animate(KisCanvasController *controller, const std::function<void()> &change);

    /// For the self-test: the controller's animator is gliding right now.
    static bool isRunning(KisCanvasController *controller);
    /// Ends a running glide at its end view now.
    static void finish(KisCanvasController *controller);

private:
    explicit GigaViewAnimator(KisCanvasController *controller);
    static GigaViewAnimator *of(KisCanvasController *controller, bool create);

    void start(const std::function<void()> &change);
    void applyFrame(qreal t);
    void finishNow();

    QPointer<KisCanvasController> m_controller;
    QVariantAnimation *m_animation {nullptr};

    // Start and end views
    qreal m_zoom0 {1.0}, m_zoom1 {1.0};
    qreal m_rotation0 {0.0}, m_rotationDelta {0.0};
    KoZoomMode::Mode m_mode1 {KoZoomMode::ZOOM_CONSTANT};
    bool m_translationOnly {false};
    QPointF m_fixedDoc, m_fixedWidget;     ///< the picture point that stays put (similarity case)
    QPointF m_centerDoc0, m_centerDoc1;    ///< picture point under the widget center (translation case)
    QPointF m_widgetCenter;
};

#endif // GIGA_VIEW_ANIMATOR_H
