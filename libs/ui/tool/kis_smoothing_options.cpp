/*
 *  SPDX-FileCopyrightText: 2012 Boudewijn Rempt <boud@valdyas.org>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "kis_smoothing_options.h"

#include "kis_config.h"
#include "kis_signal_compressor.h"
#include <brushengine/kis_paintop_settings.h>
#include <kis_properties_configuration.h>

struct KisSmoothingOptions::Private {
    Private(bool useSavedSmoothing)
        : writeCompressor(500, KisSignalCompressor::FIRST_ACTIVE)
    {
        KisConfig cfg(true);
        smoothingType = (SmoothingType)cfg.lineSmoothingType(!useSavedSmoothing);
        smoothnessDistanceMin = cfg.lineSmoothingDistanceMin(!useSavedSmoothing);
        smoothnessDistanceMax = cfg.lineSmoothingDistanceMax(!useSavedSmoothing);
        smoothnessDistanceKeepAspectRatio = cfg.lineSmoothingDistanceKeepAspectRatio(!useSavedSmoothing);
        tailAggressiveness = cfg.lineSmoothingTailAggressiveness(!useSavedSmoothing);
        smoothPressure = cfg.lineSmoothingSmoothPressure(!useSavedSmoothing);
        useScalableDistance = cfg.lineSmoothingScalableDistance(!useSavedSmoothing);
        delayDistance = cfg.lineSmoothingDelayDistance(!useSavedSmoothing);
        useDelayDistance = cfg.lineSmoothingUseDelayDistance(!useSavedSmoothing);
        finishStabilizedCurve = cfg.lineSmoothingFinishStabilizedCurve(!useSavedSmoothing);
        stabilizeSensors = cfg.lineSmoothingStabilizeSensors(!useSavedSmoothing);

        // Giga Sketch "Smooth Curve" settings. Stored under their own keys,
        // read with KisConfig's generic accessor so kis_config.h stays untouched.
        curveAmount = defaultCurveAmount();
        curveSpeedInfluence = defaultCurveSpeedInfluence();
        curvePressureInfluence = defaultCurvePressureInfluence();
        curveCatchUp = defaultCurveCatchUp();
        curveCatchUpTime = defaultCurveCatchUpTime();
        curveShowLagLine = defaultCurveShowLagLine();
        if (useSavedSmoothing) {
            curveCatchUpTime = qBound(0, cfg.readEntry<int>("GigaCurveSmoothingCatchUpTime", curveCatchUpTime), 1000);
            curveShowLagLine = cfg.readEntry<bool>("GigaCurveSmoothingShowLagLine", curveShowLagLine);
            curveAmount = cfg.readEntry<qreal>("GigaCurveSmoothingAmount", curveAmount);
            curveSpeedInfluence = cfg.readEntry<qreal>("GigaCurveSmoothingSpeedInfluence", curveSpeedInfluence);
            curvePressureInfluence = cfg.readEntry<qreal>("GigaCurveSmoothingPressureInfluence", curvePressureInfluence);
            curveCatchUp = cfg.readEntry<bool>("GigaCurveSmoothingCatchUp", curveCatchUp);
        }

        // A config written by a newer build could hold an unknown type.
        if (smoothingType < NO_SMOOTHING || smoothingType > CURVE_SMOOTHING) {
            smoothingType = SIMPLE_SMOOTHING;
        }
    }

    KisSignalCompressor writeCompressor;

    SmoothingType smoothingType;
    qreal smoothnessDistanceMin;
    qreal smoothnessDistanceMax;
    bool smoothnessDistanceKeepAspectRatio;
    qreal tailAggressiveness;
    bool smoothPressure;
    bool useScalableDistance;
    qreal delayDistance;
    bool useDelayDistance;
    bool finishStabilizedCurve;
    bool stabilizeSensors;

    qreal curveAmount;
    qreal curveSpeedInfluence;
    qreal curvePressureInfluence;
    bool curveCatchUp;
    int curveCatchUpTime;
    bool curveShowLagLine;

    // Giga Sketch: stabilizer saved with the brush preset
    KisPaintOpSettingsSP gigaPreset;       // the current brush's settings
    bool gigaBound {false};                // values come from (and go to) gigaPreset
    KisPropertiesConfigurationSP gigaOwn;  // the tool's own values while bound
};

KisSmoothingOptions::KisSmoothingOptions(bool useSavedSmoothing)
    : m_d(new Private(useSavedSmoothing))
{

    connect(&m_d->writeCompressor, SIGNAL(timeout()), this, SLOT(slotWriteConfig()));
}

KisSmoothingOptions::~KisSmoothingOptions()
{
}

KisSmoothingOptions::SmoothingType KisSmoothingOptions::smoothingType() const
{
    return m_d->smoothingType;
}

void KisSmoothingOptions::setSmoothingType(KisSmoothingOptions::SmoothingType value)
{
    m_d->smoothingType = value;
    Q_EMIT sigSmoothingTypeChanged();
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::smoothnessDistanceMin() const
{
    return m_d->smoothnessDistanceMin;
}


void KisSmoothingOptions::setSmoothnessDistanceMin(qreal value)
{
    m_d->smoothnessDistanceMin = value;
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::smoothnessDistanceMax() const
{
    return m_d->smoothnessDistanceMax;
}

void KisSmoothingOptions::setSmoothnessDistanceMax(qreal value)
{
    m_d->smoothnessDistanceMax = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::smoothnessDistanceKeepAspectRatio() const
{
    return m_d->smoothnessDistanceKeepAspectRatio;
}

void KisSmoothingOptions::setSmoothnessDistanceKeepAspectRatio(bool value)
{
    m_d->smoothnessDistanceKeepAspectRatio = value;
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::tailAggressiveness() const
{
    return m_d->tailAggressiveness;
}

void KisSmoothingOptions::setTailAggressiveness(qreal value)
{
    m_d->tailAggressiveness = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::smoothPressure() const
{
    return m_d->smoothPressure;
}

void KisSmoothingOptions::setSmoothPressure(bool value)
{
    m_d->smoothPressure = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::useScalableDistance() const
{
    return m_d->smoothingType != STABILIZER ? m_d->useScalableDistance : true;
}

void KisSmoothingOptions::setUseScalableDistance(bool value)
{
    // stabilizer mush always have scalable distance on
    // see bug 421314
    KIS_SAFE_ASSERT_RECOVER_RETURN(m_d->smoothingType != STABILIZER);

    m_d->useScalableDistance = value;
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::delayDistance() const
{
    return m_d->delayDistance;
}

void KisSmoothingOptions::setDelayDistance(qreal value)
{
    m_d->delayDistance = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::useDelayDistance() const
{
    return m_d->useDelayDistance;
}

void KisSmoothingOptions::setUseDelayDistance(bool value)
{
    m_d->useDelayDistance = value;
    m_d->writeCompressor.start();
}

void KisSmoothingOptions::setFinishStabilizedCurve(bool value)
{
    m_d->finishStabilizedCurve = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::finishStabilizedCurve() const
{
    return m_d->finishStabilizedCurve;
}

void KisSmoothingOptions::setStabilizeSensors(bool value)
{
    m_d->stabilizeSensors = value;
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::stabilizeSensors() const
{
    return m_d->stabilizeSensors;
}

qreal KisSmoothingOptions::curveAmount() const
{
    return m_d->curveAmount;
}

void KisSmoothingOptions::setCurveAmount(qreal value)
{
    m_d->curveAmount = qBound(0.0, value, 1.0);
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::curveSpeedInfluence() const
{
    return m_d->curveSpeedInfluence;
}

void KisSmoothingOptions::setCurveSpeedInfluence(qreal value)
{
    m_d->curveSpeedInfluence = qBound(0.0, value, 1.0);
    m_d->writeCompressor.start();
}

qreal KisSmoothingOptions::curvePressureInfluence() const
{
    return m_d->curvePressureInfluence;
}

void KisSmoothingOptions::setCurvePressureInfluence(qreal value)
{
    m_d->curvePressureInfluence = qBound(0.0, value, 1.0);
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::curveCatchUp() const
{
    return m_d->curveCatchUp;
}

void KisSmoothingOptions::setCurveCatchUp(bool value)
{
    m_d->curveCatchUp = value;
    m_d->writeCompressor.start();
}

int KisSmoothingOptions::curveCatchUpTime() const
{
    return m_d->curveCatchUpTime;
}

void KisSmoothingOptions::setCurveCatchUpTime(int ms)
{
    m_d->curveCatchUpTime = qBound(0, ms, 1000);
    m_d->writeCompressor.start();
}

bool KisSmoothingOptions::curveShowLagLine() const
{
    return m_d->curveShowLagLine;
}

void KisSmoothingOptions::setCurveShowLagLine(bool value)
{
    m_d->curveShowLagLine = value;
    m_d->writeCompressor.start();
}

void KisSmoothingOptions::slotWriteConfig()
{
    // Giga Sketch: while the brush keeps its own stabilizer, edits go there.
    if (m_d->gigaBound && m_d->gigaPreset) {
        gigaWriteValues(m_d->gigaPreset.data());
        return;
    }

    KisConfig cfg(false);
    cfg.setLineSmoothingType(m_d->smoothingType);
    cfg.setLineSmoothingDistanceMin(m_d->smoothnessDistanceMin);
    cfg.setLineSmoothingDistanceMax(m_d->smoothnessDistanceMax);
    cfg.setLineSmoothingDistanceKeepAspectRatio(m_d->smoothnessDistanceKeepAspectRatio);
    cfg.setLineSmoothingTailAggressiveness(m_d->tailAggressiveness);
    cfg.setLineSmoothingSmoothPressure(m_d->smoothPressure);
    cfg.setLineSmoothingScalableDistance(m_d->useScalableDistance);
    cfg.setLineSmoothingDelayDistance(m_d->delayDistance);
    cfg.setLineSmoothingUseDelayDistance(m_d->useDelayDistance);
    cfg.setLineSmoothingFinishStabilizedCurve(m_d->finishStabilizedCurve);
    cfg.setLineSmoothingStabilizeSensors(m_d->stabilizeSensors);
    cfg.writeEntry<qreal>("GigaCurveSmoothingAmount", m_d->curveAmount);
    cfg.writeEntry<qreal>("GigaCurveSmoothingSpeedInfluence", m_d->curveSpeedInfluence);
    cfg.writeEntry<qreal>("GigaCurveSmoothingPressureInfluence", m_d->curvePressureInfluence);
    cfg.writeEntry<bool>("GigaCurveSmoothingCatchUp", m_d->curveCatchUp);
    cfg.writeEntry<int>("GigaCurveSmoothingCatchUpTime", m_d->curveCatchUpTime);
    cfg.writeEntry<bool>("GigaCurveSmoothingShowLagLine", m_d->curveShowLagLine);
}

// ---------------------------------------------------------------------------
// Giga Sketch: stabilizer saved with the brush preset
// ---------------------------------------------------------------------------

namespace {
const char *GIGA_SAVED = "GigaStabilizer/Saved";
}

bool KisSmoothingOptions::gigaPresetHasStabilizer(const KisPropertiesConfiguration *settings)
{
    return settings && settings->getBool(GIGA_SAVED, false);
}

void KisSmoothingOptions::gigaWriteValues(KisPropertiesConfiguration *c) const
{
    c->setProperty(GIGA_SAVED, true);
    c->setProperty("GigaStabilizer/Type", int(m_d->smoothingType));
    c->setProperty("GigaStabilizer/DistanceMin", m_d->smoothnessDistanceMin);
    c->setProperty("GigaStabilizer/DistanceMax", m_d->smoothnessDistanceMax);
    c->setProperty("GigaStabilizer/DistanceKeepAspect", m_d->smoothnessDistanceKeepAspectRatio);
    c->setProperty("GigaStabilizer/TailAggressiveness", m_d->tailAggressiveness);
    c->setProperty("GigaStabilizer/SmoothPressure", m_d->smoothPressure);
    c->setProperty("GigaStabilizer/ScalableDistance", m_d->useScalableDistance);
    c->setProperty("GigaStabilizer/DelayDistance", m_d->delayDistance);
    c->setProperty("GigaStabilizer/UseDelayDistance", m_d->useDelayDistance);
    c->setProperty("GigaStabilizer/FinishStabilizedCurve", m_d->finishStabilizedCurve);
    c->setProperty("GigaStabilizer/StabilizeSensors", m_d->stabilizeSensors);
    c->setProperty("GigaStabilizer/CurveAmount", m_d->curveAmount);
    c->setProperty("GigaStabilizer/CurveSpeedInfluence", m_d->curveSpeedInfluence);
    c->setProperty("GigaStabilizer/CurvePressureInfluence", m_d->curvePressureInfluence);
    c->setProperty("GigaStabilizer/CurveCatchUp", m_d->curveCatchUp);
    c->setProperty("GigaStabilizer/CurveCatchUpTime", m_d->curveCatchUpTime);
    c->setProperty("GigaStabilizer/CurveShowLagLine", m_d->curveShowLagLine);
}

void KisSmoothingOptions::gigaReadValues(const KisPropertiesConfiguration *c)
{
    // Missing keys keep the current value.
    int type = c->getInt("GigaStabilizer/Type", int(m_d->smoothingType));
    if (type < NO_SMOOTHING || type > CURVE_SMOOTHING) type = SIMPLE_SMOOTHING;
    m_d->smoothingType = SmoothingType(type);
    m_d->smoothnessDistanceMin = c->getDouble("GigaStabilizer/DistanceMin", m_d->smoothnessDistanceMin);
    m_d->smoothnessDistanceMax = c->getDouble("GigaStabilizer/DistanceMax", m_d->smoothnessDistanceMax);
    m_d->smoothnessDistanceKeepAspectRatio = c->getBool("GigaStabilizer/DistanceKeepAspect", m_d->smoothnessDistanceKeepAspectRatio);
    m_d->tailAggressiveness = c->getDouble("GigaStabilizer/TailAggressiveness", m_d->tailAggressiveness);
    m_d->smoothPressure = c->getBool("GigaStabilizer/SmoothPressure", m_d->smoothPressure);
    m_d->useScalableDistance = c->getBool("GigaStabilizer/ScalableDistance", m_d->useScalableDistance);
    m_d->delayDistance = c->getDouble("GigaStabilizer/DelayDistance", m_d->delayDistance);
    m_d->useDelayDistance = c->getBool("GigaStabilizer/UseDelayDistance", m_d->useDelayDistance);
    m_d->finishStabilizedCurve = c->getBool("GigaStabilizer/FinishStabilizedCurve", m_d->finishStabilizedCurve);
    m_d->stabilizeSensors = c->getBool("GigaStabilizer/StabilizeSensors", m_d->stabilizeSensors);
    m_d->curveAmount = c->getDouble("GigaStabilizer/CurveAmount", m_d->curveAmount);
    m_d->curveSpeedInfluence = c->getDouble("GigaStabilizer/CurveSpeedInfluence", m_d->curveSpeedInfluence);
    m_d->curvePressureInfluence = c->getDouble("GigaStabilizer/CurvePressureInfluence", m_d->curvePressureInfluence);
    m_d->curveCatchUp = c->getBool("GigaStabilizer/CurveCatchUp", m_d->curveCatchUp);
    m_d->curveCatchUpTime = qBound(0, c->getInt("GigaStabilizer/CurveCatchUpTime", m_d->curveCatchUpTime), 1000);
    m_d->curveShowLagLine = c->getBool("GigaStabilizer/CurveShowLagLine", m_d->curveShowLagLine);
}

void KisSmoothingOptions::gigaFlushPendingWrite()
{
    // A pending write belongs to the old target (config or the old preset).
    if (m_d->writeCompressor.isActive()) {
        m_d->writeCompressor.stop();
        slotWriteConfig();
    }
}

void KisSmoothingOptions::gigaSetCurrentPreset(KisPaintOpSettingsSP settings)
{
    if (settings == m_d->gigaPreset && m_d->gigaBound == gigaPresetHasStabilizer(settings.data())) {
        return;
    }
    gigaFlushPendingWrite();
    m_d->gigaPreset = settings;

    const bool saved = gigaPresetHasStabilizer(settings.data());
    if (saved) {
        if (!m_d->gigaBound) {
            m_d->gigaOwn = new KisPropertiesConfiguration();
            gigaWriteValues(m_d->gigaOwn.data());
            m_d->gigaBound = true;
        }
        gigaReadValues(settings.data());
    } else if (m_d->gigaBound) {
        if (m_d->gigaOwn) gigaReadValues(m_d->gigaOwn.data());
        m_d->gigaOwn.clear();
        m_d->gigaBound = false;
    } else {
        return; // nothing changed
    }
    Q_EMIT sigSmoothingTypeChanged();
    Q_EMIT sigGigaValuesReplaced();
}

void KisSmoothingOptions::gigaSetSavedWithPreset(bool saved)
{
    if (!m_d->gigaPreset || saved == m_d->gigaBound) return;
    gigaFlushPendingWrite();

    if (saved) {
        // The brush takes the current settings; the tool's own stay as they are.
        m_d->gigaOwn = new KisPropertiesConfiguration();
        gigaWriteValues(m_d->gigaOwn.data());
        m_d->gigaBound = true;
        gigaWriteValues(m_d->gigaPreset.data());
    } else {
        // The brush forgets its stabilizer; the tool's own settings come back.
        const QStringList keys = m_d->gigaPreset->getProperties().keys();
        for (const QString &key : keys) {
            if (key.startsWith(QLatin1String("GigaStabilizer/"))) {
                m_d->gigaPreset->removeProperty(key);
            }
        }
        // removeProperty() doesn't mark the preset modified; this does.
        m_d->gigaPreset->setProperty(GIGA_SAVED, false);
        if (m_d->gigaOwn) gigaReadValues(m_d->gigaOwn.data());
        m_d->gigaOwn.clear();
        m_d->gigaBound = false;
        Q_EMIT sigSmoothingTypeChanged();
        Q_EMIT sigGigaValuesReplaced();
    }
}

bool KisSmoothingOptions::gigaIsSavedWithPreset() const
{
    return m_d->gigaBound;
}
