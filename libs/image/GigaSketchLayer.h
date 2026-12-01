/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_SKETCH_LAYER_H
#define GIGA_SKETCH_LAYER_H

#include <QColor>
#include <QRect>
#include <KoID.h>

#include "kritaimage_export.h"
#include "kis_types.h"
#include "kis_base_node.h"

/**
 * Giga Sketch "sketch layers" (like draft layers in other painting apps).
 *
 * A sketch layer is a normal paint layer with one extra stored flag
 * (node property "giga-sketch"). The flag changes three things:
 *
 *  - Look: when the layer is blended into the image it is tinted (screen
 *    blend with the tint color, so dark lines turn light blue) and drawn at a
 *    lower opacity. Only the blending step changes (KisLayerProjectionPlane);
 *    the layer's own pixels and projection stay untouched, so Merge Down,
 *    copy and the layer thumbnail see the real colors.
 *  - Fill tools: "All layers" / "Color-labeled layers" references skip it
 *    (KisMergeLabeledLayersCommand).
 *  - Export: KisDocument hides sketch layers in the background copy it saves
 *    when the target is not a .kra file.
 *
 * The look settings are global (kritarc) and cached in atomics, because the
 * blending step runs on the image's worker threads.
 */
namespace GigaSketchLayer
{
    /// Id of the Layers panel toggle and the node property key
    KRITAIMAGE_EXPORT const KoID &propertyId();

    /// True if @p node is a layer flagged as a sketch layer
    KRITAIMAGE_EXPORT bool isSketch(const KisBaseNode *node);

    /// Only paint layers can be sketch layers for now
    KRITAIMAGE_EXPORT bool canBeSketch(KisNodeSP node);

    /// The toggle shown in the Layers panel row (icon shown when on)
    KRITAIMAGE_EXPORT KisBaseNode::Property property(bool state);

    /// Any sketch layer below @p root that would show (itself and all its
    /// parents visible)
    KRITAIMAGE_EXPORT bool hasVisibleSketchLayers(KisNodeSP root);

    /// True if @p node is a sketch layer or a group containing one
    KRITAIMAGE_EXPORT bool containsSketch(KisNodeSP node);

    /// Tint @p rect of @p dev in place (keeps its transparency)
    KRITAIMAGE_EXPORT void applyTint(KisPaintDeviceSP dev, const QRect &rect);

    /// While one of these lives on a thread, sketch layers blended on that
    /// thread keep their real colors and opacity. Used by Merge Down /
    /// Merge Layers / Flatten, so merging never bakes the tint in.
    class KRITAIMAGE_EXPORT RealColorsScope
    {
    public:
        RealColorsScope();
        ~RealColorsScope();
    private:
        bool m_previous;
    };

    /// True when the sketch look must be applied on this thread
    KRITAIMAGE_EXPORT bool lookEnabledOnThisThread();

    /// The opacity a sketch layer is blended with
    KRITAIMAGE_EXPORT quint8 sketchOpacity(quint8 layerOpacity);

    struct Settings {
        QColor tint = QColor(110, 170, 255);
        int opacityPercent = 50;     ///< 10..100
        bool leaveOutOfExports = true;
    };

    KRITAIMAGE_EXPORT Settings settings();
    KRITAIMAGE_EXPORT Settings defaultSettings();
    /// Saves to the config and updates the cached values. Callers refresh the
    /// open images themselves (refreshAllSketchLayers in libs/ui).
    KRITAIMAGE_EXPORT void setSettings(const Settings &s);

    /// Hides every sketch layer under @p root (used on a document copy before
    /// export). Returns true if something was hidden.
    KRITAIMAGE_EXPORT bool hideSketchLayers(KisNodeSP root);

    /// Marks every sketch layer under @p root dirty (after a settings change)
    KRITAIMAGE_EXPORT void setSketchLayersDirty(KisNodeSP root);
}

#endif
