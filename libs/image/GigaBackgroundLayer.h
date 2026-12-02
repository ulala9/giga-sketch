/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_BACKGROUND_LAYER_H
#define GIGA_BACKGROUND_LAYER_H

#include <KoID.h>

#include "kritaimage_export.h"
#include "kis_types.h"
#include "kis_base_node.h"

/**
 * Giga Sketch "background layers": a stored per-layer flag (node property
 * "giga-background", saved in .kra as the layer attribute giga-background="1")
 * that only changes one thing: "show only this layer" (Alt/Shift+click on an eye
 * in the Layers panel) leaves the layer, and everything inside it if it is a
 * group, exactly as it was. Any layer type can carry it. New documents mark
 * their background layer (KisDocument::newImage, not for "canvas color").
 */
namespace GigaBackgroundLayer
{
    /// Id of the Layers panel toggle and the node property key
    KRITAIMAGE_EXPORT const KoID &propertyId();

    /// True if @p node carries the flag
    KRITAIMAGE_EXPORT bool isBackground(const KisBaseNode *node);

    /// Layers only (not masks)
    KRITAIMAGE_EXPORT bool canBeBackground(KisNodeSP node);

    /// The toggle shown in the Layers panel row (icon shown when on)
    KRITAIMAGE_EXPORT KisBaseNode::Property property(bool state);

    /// True if @p props (a node's section model properties) has the flag on
    KRITAIMAGE_EXPORT bool isBackground(const KisBaseNode::PropertyList &props);
}

#endif
