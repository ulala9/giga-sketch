/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_TAPER_OPTION_H
#define GIGA_TAPER_OPTION_H

#include "kis_paintop_option.h"

class KisDoubleSliderSpinBox;
class QCheckBox;
class QLabel;

/**
 * Giga Sketch: the "Taper" page of the brush editor (start and end taper,
 * see brushengine/GigaTaper.h). KisPaintOpSettingsWidget adds it to every
 * brush engine that uses Krita's shared Size/Opacity options, so no engine
 * needs to know about it. It reads and writes the "GigaTaper/..." preset
 * properties.
 */
class KRITAUI_EXPORT GigaTaperOption : public KisPaintOpOption
{
    Q_OBJECT
public:
    GigaTaperOption();
    ~GigaTaperOption() override;

    /// Whether brushes of the engine @p paintOpId can be tapered.
    static bool supportsPaintOp(const QString &paintOpId);

protected:
    void writeOptionSetting(KisPropertiesConfigurationSP setting) const override;
    void readOptionSetting(const KisPropertiesConfigurationSP setting) override;

private:
    void updateHints();

    KisDoubleSliderSpinBox *m_start {nullptr};
    KisDoubleSliderSpinBox *m_end {nullptr};
    KisDoubleSliderSpinBox *m_size {nullptr};
    KisDoubleSliderSpinBox *m_opacity {nullptr};
    QCheckBox *m_pressure {nullptr};
    QLabel *m_hint {nullptr};
    bool m_reading {false};
};

#endif // GIGA_TAPER_OPTION_H
