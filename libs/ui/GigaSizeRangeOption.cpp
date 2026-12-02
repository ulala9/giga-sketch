/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSizeRangeOption.h"

#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

#include <klocalizedstring.h>

#include <kis_properties_configuration.h>
#include "kis_image_config.h"
#include "kis_slider_spin_box.h"

namespace {
const char *MIN_KEY = "GigaSizeRange/Min";
const char *MAX_KEY = "GigaSizeRange/Max";
}

GigaSizeRangeOption::GigaSizeRangeOption()
    : KisPaintOpOption(i18nc("brush option", "Size Range"), KisPaintOpOption::GENERAL, true)
{
    setObjectName("GigaSizeRangeOption");
    QWidget *page = new QWidget();
    QVBoxLayout *outer = new QVBoxLayout(page);
    QFormLayout *form = new QFormLayout();
    outer->addLayout(form);

    const qreal maxSize = KisImageConfig(true).maxBrushSize();
    auto make = [&](const QString &tip) {
        KisDoubleSliderSpinBox *s = new KisDoubleSliderSpinBox(page);
        s->setRange(0.0, maxSize, 1);
        s->setExponentRatio(3.0);
        s->setSuffix(i18n(" px"));
        s->setSpecialValueText(i18nc("no size limit", "No limit"));
        s->setToolTip(tip);
        return s;
    };
    m_min = make(i18n("The smallest size the size slider goes to for this brush."));
    m_max = make(i18n("The largest size the size slider goes to for this brush."));
    form->addRow(i18n("Smallest:"), m_min);
    form->addRow(i18n("Largest:"), m_max);

    QLabel *hint = new QLabel(i18n("The size sliders (options bar, right-click popup) cover only this range "
                                   "while this brush is picked."), page);
    hint->setWordWrap(true);
    hint->setEnabled(false);
    outer->addWidget(hint);
    outer->addStretch(1);
    setConfigurationPage(page);

    auto changed = [this]() { if (!m_reading) emitSettingChanged(); };
    connect(m_min, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
    connect(m_max, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
}

GigaSizeRangeOption::~GigaSizeRangeOption()
{
}

bool GigaSizeRangeOption::range(const KisPropertiesConfiguration *settings, qreal *min, qreal *max)
{
    if (!settings) return false;
    const qreal lo = settings->getDouble(MIN_KEY, 0.0);
    const qreal hi = settings->getDouble(MAX_KEY, 0.0);
    if (lo <= 0.0 && hi <= 0.0) return false;
    const qreal maxSize = KisImageConfig(true).maxBrushSize();
    *min = lo > 0.0 ? lo : 0.01;
    *max = hi > 0.0 ? hi : maxSize;
    if (*max <= *min) *max = qMin(maxSize, *min + 1.0);
    return true;
}

void GigaSizeRangeOption::writeOptionSetting(KisPropertiesConfigurationSP setting) const
{
    // presets that never used it stay as they were
    if (m_min->value() <= 0.0 && m_max->value() <= 0.0 &&
            !setting->hasProperty(MIN_KEY) && !setting->hasProperty(MAX_KEY)) {
        return;
    }
    setting->setProperty(MIN_KEY, m_min->value());
    setting->setProperty(MAX_KEY, m_max->value());
}

void GigaSizeRangeOption::readOptionSetting(const KisPropertiesConfigurationSP setting)
{
    m_reading = true;
    m_min->setValue(setting->getDouble(MIN_KEY, 0.0));
    m_max->setValue(setting->getDouble(MAX_KEY, 0.0));
    m_reading = false;
}
