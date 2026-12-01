/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_SKETCH_LAYER_ACTIONS_H
#define GIGA_SKETCH_LAYER_ACTIONS_H

#include "kritaui_export.h"

class QAction;
class KisViewManager;

/**
 * GUI side of Giga Sketch sketch layers (the layer logic is in
 * libs/image/GigaSketchLayer): the Layer > Sketch Layer action and the
 * refresh after the look settings change.
 */
namespace GigaSketchLayerActions
{
    /// Turn sketch on/off for the selected paint layers (one undo step per
    /// layer, same as the Layers panel toggles). The new state follows the
    /// active layer: if it is a sketch layer, all are turned off.
    KRITAUI_EXPORT void toggle(KisViewManager *view);

    /// Check/uncheck and enable @p action for the active layer
    KRITAUI_EXPORT void syncAction(QAction *action, KisViewManager *view);

    /// Redraw the sketch layers of every open document (after a settings change)
    KRITAUI_EXPORT void refreshAllDocuments();
}

#endif
