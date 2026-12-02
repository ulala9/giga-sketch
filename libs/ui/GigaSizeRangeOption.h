/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SIZE_RANGE_OPTION_H
#define GIGA_SIZE_RANGE_OPTION_H

#include "kis_paintop_option.h"

class KisDoubleSliderSpinBox;
class KisPropertiesConfiguration;

/**
 * Giga Sketch: "Size Range" page of the brush editor. A brush can say which
 * sizes make sense for it (e.g. 1–20 px for a fine liner); the size slider
 * in the options bar and in the brush popup then cover only that range, so
 * small changes are easy. 0 = no limit (Krita's 0.01 px .. maximum brush
 * size). Stored in the preset as "GigaSizeRange/Min" and ".../Max".
 */
class KRITAUI_EXPORT GigaSizeRangeOption : public KisPaintOpOption
{
    Q_OBJECT
public:
    GigaSizeRangeOption();
    ~GigaSizeRangeOption() override;

    /// The slider range for a preset: false if it has none (use Krita's).
    static bool range(const KisPropertiesConfiguration *settings, qreal *min, qreal *max);

protected:
    void writeOptionSetting(KisPropertiesConfigurationSP setting) const override;
    void readOptionSetting(const KisPropertiesConfigurationSP setting) override;

private:
    KisDoubleSliderSpinBox *m_min {nullptr};
    KisDoubleSliderSpinBox *m_max {nullptr};
    bool m_reading {false};
};

#endif // GIGA_SIZE_RANGE_OPTION_H
