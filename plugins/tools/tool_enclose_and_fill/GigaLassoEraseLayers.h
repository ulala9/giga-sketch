/*
 * SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef GIGA_LASSO_ERASE_LAYERS_H
#define GIGA_LASSO_ERASE_LAYERS_H

#include <QString>

#include <kis_types.h>

/**
 * Giga Sketch: Lasso Fill's "Erase on all visible layers" (Shift+E toggle).
 * Clears the inside of the lasso on every visible paint layer except
 * Background layers (GigaBackgroundLayer flag; a flagged group keeps all of
 * its contents), hidden, locked and alpha-locked layers. One stroke = one
 * undo step; the erase jobs run concurrently on the image's worker threads.
 */
namespace GigaLassoEraseLayers
{
    struct Targets {
        KisNodeList layers;
        int locked {0};       // locked (or inside a locked group)
        int alphaLocked {0};  // can't lose pixels
    };

    /// GUI thread: the layers that would be erased.
    Targets collect(KisImageSP image);

    /// GUI thread: starts and ends the erase stroke. @mask is in image
    /// coordinates; @activeSelection (may be null) limits it further.
    void run(KisImageSP image, const Targets &targets, KisPixelSelectionSP mask,
             KisSelectionSP activeSelection);

    /// "2 locked layers skipped" etc., empty if nothing was skipped.
    QString skippedMessage(const Targets &targets);
}

#endif
