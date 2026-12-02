/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_BACKGROUND_LAYER_ACTIONS_H
#define GIGA_BACKGROUND_LAYER_ACTIONS_H

#include "kritaui_export.h"

class QAction;
class KisViewManager;

/**
 * GUI side of Giga Sketch background layers (libs/image/GigaBackgroundLayer):
 * the Layer > Background Layer action (also in the Layers panel's right-click menu).
 */
namespace GigaBackgroundLayerActions
{
    /// Turn the flag on/off for the selected layers; the new state follows the active layer.
    KRITAUI_EXPORT void toggle(KisViewManager *view);

    /// Check/uncheck and enable @p action for the active layer
    KRITAUI_EXPORT void syncAction(QAction *action, KisViewManager *view);
}

#endif
