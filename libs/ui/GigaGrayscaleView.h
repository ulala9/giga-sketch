/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_GRAYSCALE_VIEW_H
#define GIGA_GRAYSCALE_VIEW_H

#include <kritaui_export.h>

class QAction;
class QImage;
class KisCanvas2;
class KisViewManager;

/**
 * Giga Sketch: View > Grayscale View (value check).
 *
 * Shows the canvas in grayscale without touching the image: the OpenGL
 * canvas's display shader gets one extra step at its very end (see
 * GIGA_GRAYSCALE in highq_downscale.frag). Color panels, the brush cursor and
 * the Color Sampler keep working with real colors. Each view (canvas) has its
 * own state, which lives in the canvas renderer; a small "Grayscale" tag in
 * the canvas corner shows while it is on.
 *
 * Needs the OpenGL canvas (Krita's default). Without it, the action shows a
 * message and stays off.
 */
namespace GigaGrayscaleView
{
KRITAUI_EXPORT bool isSupported(KisCanvas2 *canvas);
KRITAUI_EXPORT bool isOn(KisCanvas2 *canvas);
KRITAUI_EXPORT void setOn(KisCanvas2 *canvas, bool on);

/// The action's handler: flips the current view.
KRITAUI_EXPORT void toggle(KisViewManager *viewManager);
/// Check mark = the current view's state.
KRITAUI_EXPORT void syncAction(QAction *action, KisViewManager *viewManager);

/// Same brightness formula as the shader, for small display-space images
/// (used by the Check View panel). Keeps alpha.
KRITAUI_EXPORT QImage toGray(const QImage &image);
}

#endif
