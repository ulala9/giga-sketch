/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_CLIPPING_H
#define GIGA_CLIPPING_H

#include "kis_types.h"
#include "kritaui_export.h"

/**
 * Giga Sketch: Photoshop-style clipping masks (Alt+click between two layers).
 *
 * Krita's equivalent is "Inherit Alpha" on the upper layer, but that clips to
 * everything below it *in the same group*, so over a background layer nothing
 * seems to happen. To clip to just the layer below (as Photoshop does):
 *  - If the base layer (the first unclipped layer at or below `lower`) is the
 *    bottom of its group, only Inherit Alpha is turned on.
 *  - Otherwise the base, the layers already clipped to it and `upper` are put
 *    in a new group first ("<base> clip"), then Inherit Alpha is turned on.
 *  - If `lower` is such a clip group (bottom child unclipped, all others
 *    clipped), `upper` moves into it at the top instead of making a new group.
 * Clicking again on a clipped layer turns Inherit Alpha off (stays where it is).
 * Everything is one undo step. Interface thread only.
 */
namespace GigaClipping
{
/// What toggle() would do (for the hover cursor/tooltip).
enum Action {
    NotPossible,
    Clip,
    Release,
};

/// `upper` directly above `lower` in the same parent?
KRITAUI_EXPORT Action actionFor(KisNodeSP upper, KisNodeSP lower);

/// Clip `upper` to `lower` or release it. Returns false when not possible.
KRITAUI_EXPORT bool toggle(KisNodeSP upper, KisNodeSP lower);

/// True for a group made of an unclipped bottom child and only clipped children above.
KRITAUI_EXPORT bool isClipGroup(KisNodeSP node);

/// Alt+click on a layer row in the Layers panel: true = show only this layer (same as
/// Alt/Shift+click on its eye, background layers stay), false = Krita's Isolate Layer mode.
/// Preference (config key gigaAltClickSolo), default true.
KRITAUI_EXPORT bool altClickSolo();
KRITAUI_EXPORT void setAltClickSolo(bool on);
}

#endif // GIGA_CLIPPING_H
