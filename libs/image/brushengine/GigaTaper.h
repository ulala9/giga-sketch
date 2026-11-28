/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_TAPER_H
#define GIGA_TAPER_H

#include <QtGlobal>

#include "kritaimage_export.h"

class KisPropertiesConfiguration;

/**
 * Giga Sketch: start and end tapers of a brush stroke.
 *
 * The settings live in the brush preset (properties "GigaTaper/..."), so
 * every brush keeps its own taper. Stock Krita ignores these properties.
 *
 * How it works, in short:
 * - The freehand helper (GUI thread) knows how far along the stroke each
 *   point is. For every point it sends to the brush engine it works out a
 *   "taper ramp" between 0 (the very tip) and 1 (no taper) and turns it into
 *   two factors, one for size and one for opacity.
 * - Those factors ride along on the KisPaintInformation (gigaTaperSize(),
 *   gigaTaperOpacity(), both 1.0 by default) and are interpolated between
 *   points like pressure is.
 * - Krita's shared Size and Opacity options multiply by them, so every
 *   brush engine that uses those options tapers without engine changes.
 *
 * The end taper needs to know where the stroke ends. Only the Smooth Curve
 * smoothing mode can do that: it holds back the last bit of the line until
 * the pen lifts (see KisToolFreehandHelper).
 */
struct KRITAIMAGE_EXPORT GigaTaperSettings
{
    /// Length of the start taper, in brush sizes (diameters). 0 = off.
    qreal startLength {0.0};
    /// Length of the end taper, in brush sizes (diameters). 0 = off.
    qreal endLength {0.0};
    /// 0..1, how thin the tip gets (1 = comes to a point).
    qreal sizeAmount {1.0};
    /// 0..1, how transparent the tip gets.
    qreal opacityAmount {0.0};
    /// A firm press at the start/end makes the taper weaker.
    bool usePressure {false};

    bool hasStart() const { return startLength > 0.0; }
    bool hasEnd() const { return endLength > 0.0; }
    bool isActive() const { return (hasStart() || hasEnd()) && (sizeAmount > 0.0 || opacityAmount > 0.0); }

    static GigaTaperSettings read(const KisPropertiesConfiguration *config);
    void write(KisPropertiesConfiguration *config) const;

    /**
     * The ramp for a point @p distance image pixels away from the tip
     * of a taper @p taperLength image pixels long: 0 at the tip, 1 at the
     * end of the taper and beyond. Eases out, so the tip stays pointed and
     * the shoulder is round.
     */
    static qreal ramp(qreal distance, qreal taperLength);

    /// Size factor for a ramp value (and the point's pen pressure).
    qreal sizeFactor(qreal ramp, qreal pressure) const;
    /// Opacity factor for a ramp value (and the point's pen pressure).
    qreal opacityFactor(qreal ramp, qreal pressure) const;

private:
    qreal effectiveRamp(qreal ramp, qreal pressure) const;
};

#endif // GIGA_TAPER_H
