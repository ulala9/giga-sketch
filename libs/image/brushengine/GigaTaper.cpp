/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaTaper.h"

#include <QtGlobal>

#include "kis_properties_configuration.h"

namespace {
const char *START_KEY = "GigaTaper/StartLength";
const char *END_KEY = "GigaTaper/EndLength";
const char *SIZE_KEY = "GigaTaper/Size";
const char *OPACITY_KEY = "GigaTaper/Opacity";
const char *PRESSURE_KEY = "GigaTaper/UsePressure";
}

GigaTaperSettings GigaTaperSettings::read(const KisPropertiesConfiguration *config)
{
    GigaTaperSettings s;
    if (!config) return s;
    s.startLength = qBound(0.0, config->getDouble(START_KEY, 0.0), 50.0);
    s.endLength = qBound(0.0, config->getDouble(END_KEY, 0.0), 50.0);
    s.sizeAmount = qBound(0.0, config->getDouble(SIZE_KEY, 1.0), 1.0);
    s.opacityAmount = qBound(0.0, config->getDouble(OPACITY_KEY, 0.0), 1.0);
    s.usePressure = config->getBool(PRESSURE_KEY, false);
    return s;
}

void GigaTaperSettings::write(KisPropertiesConfiguration *config) const
{
    if (!config) return;
    // Don't clutter presets that never used the taper: with both lengths at
    // 0, remove the keys (old presets stay byte-identical when re-saved).
    if (!hasStart() && !hasEnd() && !config->hasProperty(START_KEY) && !config->hasProperty(END_KEY)) {
        return;
    }
    config->setProperty(START_KEY, startLength);
    config->setProperty(END_KEY, endLength);
    config->setProperty(SIZE_KEY, sizeAmount);
    config->setProperty(OPACITY_KEY, opacityAmount);
    config->setProperty(PRESSURE_KEY, usePressure);
}

qreal GigaTaperSettings::ramp(qreal distance, qreal taperLength)
{
    if (taperLength <= 0.0) return 1.0;
    const qreal x = qBound(0.0, distance / taperLength, 1.0);
    // ease-out (quadratic): 1 - (1 - x)^2
    return 1.0 - (1.0 - x) * (1.0 - x);
}

qreal GigaTaperSettings::effectiveRamp(qreal r, qreal pressure) const
{
    if (!usePressure) return r;
    // A firm press keeps the brush full: the taper shows only as much as
    // the pen is light.
    const qreal p = qBound(0.0, pressure, 1.0);
    return 1.0 - (1.0 - r) * (1.0 - p);
}

qreal GigaTaperSettings::sizeFactor(qreal r, qreal pressure) const
{
    const qreal e = effectiveRamp(r, pressure);
    return qMax(0.0, 1.0 - sizeAmount * (1.0 - e));
}

qreal GigaTaperSettings::opacityFactor(qreal r, qreal pressure) const
{
    const qreal e = effectiveRamp(r, pressure);
    return qMax(0.0, 1.0 - opacityAmount * (1.0 - e));
}
