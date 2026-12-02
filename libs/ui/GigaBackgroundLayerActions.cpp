/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaBackgroundLayerActions.h"

#include <QAction>

#include <GigaBackgroundLayer.h>
#include <kis_image.h>
#include <kis_layer_properties_icons.h>
#include <kis_node.h>

#include "KisViewManager.h"
#include "kis_node_manager.h"

namespace GigaBackgroundLayerActions
{

void toggle(KisViewManager *view)
{
    if (!view || !view->nodeManager() || !view->image()) return;

    KisNodeSP active = view->nodeManager()->activeNode();
    KisNodeList nodes = view->nodeManager()->selectedNodes();
    if (nodes.isEmpty() && active) nodes << active;

    KisNodeSP reference = GigaBackgroundLayer::canBeBackground(active) ? active : KisNodeSP();
    if (!reference) {
        Q_FOREACH (KisNodeSP node, nodes) {
            if (GigaBackgroundLayer::canBeBackground(node)) { reference = node; break; }
        }
    }
    if (!reference) return;

    const bool newState = !GigaBackgroundLayer::isBackground(reference);
    Q_FOREACH (KisNodeSP node, nodes) {
        if (!GigaBackgroundLayer::canBeBackground(node)) continue;
        // Same undoable property command as the Layers panel icons
        KisLayerPropertiesIcons::setNodePropertyAutoUndo(node, GigaBackgroundLayer::propertyId(),
                                                         newState, view->image());
    }
}

void syncAction(QAction *action, KisViewManager *view)
{
    if (!action) return;
    KisNodeSP active = (view && view->nodeManager()) ? view->nodeManager()->activeNode() : KisNodeSP();
    const bool can = GigaBackgroundLayer::canBeBackground(active);
    const bool blocked = action->blockSignals(true);
    action->setEnabled(can);
    action->setChecked(can && GigaBackgroundLayer::isBackground(active));
    action->blockSignals(blocked);
}

}
