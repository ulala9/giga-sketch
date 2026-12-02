/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_BLOB_RENDERER_H
#define GIGA_BLOB_RENDERER_H

#include "kritaimage_export.h"

/**
 * Giga Sketch: the maths behind the Blob Brush (used by GigaBlobStroke).
 *
 * Takes soft painted strokes with their colors (the "influence") and computes a
 * merged shape from them:
 *
 *  1. Shape: where the strokes' alpha passes a level (set by Blob amount), the
 *     shape is solid. The edge is anti-aliased over "Edge softness" pixels,
 *     measured with the local slope of the alpha, so hard and soft brushes give
 *     equally crisp edges.
 *  2. Joins (Merge distance > 0): a morphological "closing" of that shape, done
 *     with two distance transforms: grow it by half the Merge distance, then
 *     shrink it back by the same amount. Gaps up to the Merge distance fill with
 *     a rounded neck; everything else keeps its exact shape, whatever the brush
 *     size. (A blur + threshold was tried first: it thins small strokes so much
 *     that they stop joining at large distances.)
 *  3. Color: blurs of premultiplied color (color x alpha); dividing by the blurred
 *     alpha gives the average of the nearby strokes' colors, weighted by how much
 *     each one covers. A narrow blur (Color blend) is used where there is paint,
 *     a wider one fills the necks, so colors blend smoothly at a joint.
 *  4. Even tone: the result is fully opaque inside the shape; only the brush
 *     opacity (applied when the stroke merges) fades it, so overlaps never get darker.
 *
 * Pure maths on float buffers: no Krita devices, no threads, no Qt objects, so it
 * is safe to call from any stroke job and easy to unit-test.
 */
class KRITAIMAGE_EXPORT GigaBlobRenderer
{
public:
    struct Settings {
        /// Strokes this many pixels apart (or closer) still join. 0 = only touching strokes join.
        float mergeDistance = 0.0f;
        /// Width of the anti-aliased edge in pixels (1 = crisp, larger = softer).
        float edgeSoftness = 1.0f;
        /// 0..1: higher = lower threshold = fatter, rounder shapes that fill in thin parts.
        float blobAmount = 0.5f;
        /// 0..1, a fraction of the Merge distance: how wide the color transition at a joint is.
        float colorBlend = 0.35f;
    };

    /// Largest Merge distance the brush accepts (pixels at 100% resolution).
    static constexpr float MaxMergeDistance = 100.0f;

    /// Settings for a level of detail (Instant Preview paints at 1/2^lod size).
    static Settings scaledForLevelOfDetail(const Settings &s, int lod);

    /// How many extra pixels around a rect are read to compute that rect
    /// (and how far a change spreads). Always >= 1 (the edge needs neighbors).
    static int margin(const Settings &s);

    /// The threshold level for the given settings (0..1 of the influence alpha).
    static float threshold(const Settings &s);

    /**
     * Compute the merged shape.
     *
     * @param src     w x h pixels, 4 floats each (R, G, B, A; A at index 3),
     *                straight (not premultiplied) alpha, values 0..1. It must cover
     *                the output rect plus margin(s) on every side.
     * @param dst     outW x outH pixels, same layout, straight alpha. dst pixel (0,0)
     *                is src pixel (outX, outY).
     */
    static void render(const float *src, int w, int h,
                       float *dst, int outX, int outY, int outW, int outH,
                       const Settings &s);

    /// Three passes of a box blur of half-width @p r (≈ a Gaussian with sigma ≈ r)
    /// on a 4-channel buffer, in place. Pixels outside the buffer count as transparent.
    static void blur3(float *buf, int w, int h, int r);

    /// Grow/shrink distance of the closing (half the Merge distance).
    static float closingRadius(const Settings &s);
    /// Box-blur half-width that rounds off the tips of forming necks.
    static int roundingRadius(const Settings &s);
    /// Box-blur half-width of the color spread that reaches into the necks.
    static int neckColorRadius(const Settings &s);
    /// Box-blur half-width of the color blend where there is paint (0 = none).
    static int colorBlendRadius(const Settings &s);
};

#endif // GIGA_BLOB_RENDERER_H
