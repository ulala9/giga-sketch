/*
 * SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "GigaLassoEraseLayers.h"

#include <functional>

#include <klocalizedstring.h>

#include <GigaBackgroundLayer.h>
#include <kis_command_utils.h>
#include <kis_group_layer.h>
#include <kis_image.h>
#include <kis_paint_device.h>
#include <kis_paint_layer.h>
#include <kis_pixel_selection.h>
#include <kis_selection.h>
#include <kis_stroke_strategy_undo_command_based.h>
#include <kis_transaction.h>

namespace GigaLassoEraseLayers
{

Targets collect(KisImageSP image)
{
    Targets targets;
    if (!image) return targets;

    std::function<void(KisNodeSP, bool)> walk = [&](KisNodeSP parent, bool parentLocked) {
        for (KisNodeSP node = parent->firstChild(); node; node = node->nextSibling()) {
            // Hidden layers and groups are left alone with everything in them,
            // and so are Background layers (a Background group keeps its contents).
            if (!node->visible() || GigaBackgroundLayer::isBackground(node.data())) {
                continue;
            }
            const bool locked = parentLocked || node->userLocked();
            if (qobject_cast<KisGroupLayer *>(node.data())) {
                walk(node, locked);
                continue;
            }
            KisPaintLayer *paintLayer = qobject_cast<KisPaintLayer *>(node.data());
            if (!paintLayer || !paintLayer->paintDevice()) {
                continue; // vector, file, fill, clone layers, masks
            }
            if (locked) {
                targets.locked++;
            } else if (paintLayer->alphaLocked()) {
                targets.alphaLocked++;
            } else {
                targets.layers << node;
            }
        }
    };
    walk(image->root(), false);
    return targets;
}

void run(KisImageSP image, const Targets &targets, KisPixelSelectionSP mask,
         KisSelectionSP activeSelection)
{
    if (!image || !mask || targets.layers.isEmpty()) return;

    // One selection for every layer: the lasso, limited by the active selection.
    KisSelectionSP selection = new KisSelection();
    selection->pixelSelection()->applySelection(mask, SELECTION_REPLACE);
    if (activeSelection) {
        selection->pixelSelection()->applySelection(activeSelection->projection(), SELECTION_INTERSECT);
    }
    selection->updateProjection();
    const QRect rect = selection->selectedExactRect();
    if (rect.isEmpty()) return;

    KisStrokeStrategyUndoCommandBased *strategy =
        new KisStrokeStrategyUndoCommandBased(kundo2_i18n("Lasso Erase (All Layers)"), false, image.data());
    KisStrokeId id = image->startStroke(strategy);

    Q_FOREACH (KisNodeSP node, targets.layers) {
        KisPaintDeviceSP device = node->paintDevice();
        if (!device) continue;
        // Runs on a worker thread; the transaction is the undo step for this
        // layer (its undo/redo mark the area dirty themselves).
        KUndo2Command *cmd = new KisCommandUtils::LambdaCommand(
            [node, device, selection, rect]() mutable -> KUndo2Command * {
                KisTransaction transaction(device);
                device->clearSelection(selection);
                node->setDirty(rect);
                return transaction.endAndTake();
            });
        image->addJob(id, new KisStrokeStrategyUndoCommandBased::Data(
                              KUndo2CommandSP(cmd), false,
                              KisStrokeJobData::CONCURRENT, KisStrokeJobData::NORMAL));
    }
    image->endStroke(id);
}

QString skippedMessage(const Targets &targets)
{
    QStringList parts;
    if (targets.locked > 0) {
        parts << i18np("1 locked layer", "%1 locked layers", targets.locked);
    }
    if (targets.alphaLocked > 0) {
        parts << i18np("1 alpha-locked layer", "%1 alpha-locked layers", targets.alphaLocked);
    }
    if (parts.isEmpty()) return QString();
    return i18nc("%1 = e.g. '2 locked layers'", "Skipped %1", parts.join(i18nc("list separator", ", ")));
}

}
