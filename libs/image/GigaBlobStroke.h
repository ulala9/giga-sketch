/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_BLOB_STROKE_H
#define GIGA_BLOB_STROKE_H

#include <QRect>
#include <QVector>

#include "kritaimage_export.h"
#include "kis_types.h"
#include "GigaBlobRenderer.h"

class KisPropertiesConfiguration;

/**
 * Giga Sketch: the Blob Brush.
 *
 * A brush preset with "Blob" turned on paints normally while the pen is down. When
 * the pen lifts, the stroke is reshaped before Krita merges it into the layer:
 *
 *  - Even tone: the stroke becomes one solid shape with a clean anti-aliased edge
 *    (soft edges and pressure fades are cut at a level set by Blob amount).
 *  - Joins: gaps up to the Merge distance, inside the stroke and between the stroke
 *    and paint already on the layer, fill with a rounded neck (like two drops of
 *    ink touching). Neck colors are a blend of the paint around them.
 *
 * Only the stroke changes, never the paint that was there before: the result is
 * written into a new "stroke" device that replaces the stroke's temporary device,
 * and Krita's normal merge then applies opacity, blending mode, selection and alpha
 * lock, all in the stroke's own undo step (see KisPainterBasedStrokeStrategy).
 *
 * The settings live in the brush preset as "GigaBlob/..." properties, so they are
 * saved with the preset (.kpp) and stock Krita simply ignores them.
 *
 * Thread safety: processTile() only reads @p layer and @p stroke and writes one
 * tile of @p result, so tiles run in parallel stroke jobs.
 */
class KRITAIMAGE_EXPORT GigaBlobStroke
{
public:
    struct Options {
        bool enabled = false;
        GigaBlobRenderer::Settings settings;
    };

    /// Blob options of a brush preset's settings (defaults if not set).
    static Options read(const KisPropertiesConfiguration *config);
    static void write(KisPropertiesConfiguration *config, const Options &options);
    /// What a brush gets when Blob is first switched on.
    static Options defaults();

    /// The output tiles that must be computed for a stroke painted into @p stroke
    /// (64 px aligned, so parallel jobs never write the same tile of a device).
    static QVector<QRect> tilesFor(KisPaintDeviceSP stroke, const GigaBlobRenderer::Settings &s);

    /// Everything the reshaped stroke can cover (stroke extent + margin).
    static QRect affectedRect(KisPaintDeviceSP stroke, const GigaBlobRenderer::Settings &s);

    /**
     * Compute the reshaped stroke for one tile and write it into @p result.
     * @param layer  the layer's paint before this stroke (read only)
     * @param stroke the stroke as painted (the temporary target, read only)
     */
    static void processTile(KisPaintDeviceSP layer, KisPaintDeviceSP stroke,
                            KisPaintDeviceSP result, const QRect &tile,
                            const GigaBlobRenderer::Settings &s);

    /// All tiles, one after another (for tests).
    static void processAll(KisPaintDeviceSP layer, KisPaintDeviceSP stroke,
                           KisPaintDeviceSP result, const GigaBlobRenderer::Settings &s);

    /// How far from the stroke a neck may reach (pixels).
    static int nearRadius(const GigaBlobRenderer::Settings &s);
};

#endif // GIGA_BLOB_STROKE_H
