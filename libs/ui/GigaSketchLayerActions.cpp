/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaSketchLayerActions.h"

#include <QAction>

#include <klocalizedstring.h>

#include <GigaSketchLayer.h>
#include <kis_image.h>
#include <kis_layer_properties_icons.h>
#include <kis_node.h>

#include "KisDocument.h"
#include "KisPart.h"
#include "KisViewManager.h"
#include "kis_node_manager.h"

namespace GigaSketchLayerActions
{

void toggle(KisViewManager *view)
{
    if (!view || !view->nodeManager() || !view->image()) return;

    KisNodeSP active = view->nodeManager()->activeNode();
    KisNodeList nodes = view->nodeManager()->selectedNodes();
    if (nodes.isEmpty() && active) nodes << active;

    // The new state follows the active layer (like Krita's lock toggles)
    KisNodeSP reference = GigaSketchLayer::canBeSketch(active) ? active : KisNodeSP();
    if (!reference) {
        Q_FOREACH (KisNodeSP node, nodes) {
            if (GigaSketchLayer::canBeSketch(node)) { reference = node; break; }
        }
    }
    if (!reference) return;

    const bool newState = !GigaSketchLayer::isSketch(reference);

    Q_FOREACH (KisNodeSP node, nodes) {
        if (!GigaSketchLayer::canBeSketch(node)) continue;
        // Goes through the same property command as the Layers panel icons:
        // undoable, redraws the layer.
        KisLayerPropertiesIcons::setNodePropertyAutoUndo(node, GigaSketchLayer::propertyId(),
                                                         newState, view->image());
    }
}

void syncAction(QAction *action, KisViewManager *view)
{
    if (!action) return;

    KisNodeSP active = (view && view->nodeManager()) ? view->nodeManager()->activeNode() : KisNodeSP();
    const bool can = GigaSketchLayer::canBeSketch(active);

    const bool blocked = action->blockSignals(true);
    action->setEnabled(can);
    action->setChecked(can && GigaSketchLayer::isSketch(active));
    action->blockSignals(blocked);
}

void refreshAllDocuments()
{
    Q_FOREACH (QPointer<KisDocument> doc, KisPart::instance()->documents()) {
        if (doc && doc->image()) {
            GigaSketchLayer::setSketchLayersDirty(doc->image()->root());
        }
    }
}

}
