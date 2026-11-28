/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaTaperOption.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

#include <klocalizedstring.h>

#include <brushengine/GigaTaper.h>
#include <kis_properties_configuration.h>
#include "kis_slider_spin_box.h"

GigaTaperOption::GigaTaperOption()
    : KisPaintOpOption(i18nc("brush option", "Taper"), KisPaintOpOption::GENERAL, true)
{
    setObjectName("GigaTaperOption");

    QWidget *page = new QWidget();
    QVBoxLayout *outer = new QVBoxLayout(page);
    QFormLayout *form = new QFormLayout();
    outer->addLayout(form);

    auto makeLength = [page](const QString &tip) {
        KisDoubleSliderSpinBox *s = new KisDoubleSliderSpinBox(page);
        s->setRange(0.0, 20.0, 1);
        s->setSingleStep(0.5);
        s->setSuffix(i18nc("taper length unit: times the brush size", " × size"));
        s->setSpecialValueText(i18nc("taper length 0", "Off"));
        s->setToolTip(tip);
        return s;
    };
    auto makePercent = [page](const QString &tip) {
        KisDoubleSliderSpinBox *s = new KisDoubleSliderSpinBox(page);
        s->setRange(0.0, 100.0, 0);
        s->setSuffix(i18n("%"));
        s->setToolTip(tip);
        return s;
    };

    m_start = makeLength(i18n("How long the start of a stroke takes to reach full size, "
                              "in brush sizes. 0 = no start taper."));
    m_end = makeLength(i18n("How long the end of a stroke thins out, in brush sizes. "
                            "Needs the Smooth Curve stabilizer: the last bit of the line waits "
                            "(shown as a thin line) until the pen lifts, then lands tapered."));
    m_size = makePercent(i18n("How thin the tips get. 100% comes to a point."));
    m_opacity = makePercent(i18n("How transparent the tips get."));
    m_pressure = new QCheckBox(i18n("Firm pressure keeps the tips full"), page);
    m_pressure->setToolTip(i18n("The taper shows only as much as the pen is light: press firmly "
                                "at the start or end for a blunt tip."));

    form->addRow(i18n("Start:"), m_start);
    form->addRow(i18n("End:"), m_end);
    form->addRow(i18n("Tip size:"), m_size);
    form->addRow(i18n("Tip opacity:"), m_opacity);
    form->addRow(QString(), m_pressure);

    m_hint = new QLabel(page);
    m_hint->setWordWrap(true);
    m_hint->setText(i18n("The end taper works with Tool Options > Stabilizer > Smooth Curve. "
                         "In the other modes only the start is tapered."));
    QFont f = m_hint->font();
    f.setPointSizeF(f.pointSizeF() * 0.9);
    m_hint->setFont(f);
    m_hint->setEnabled(false); // dimmed text
    outer->addWidget(m_hint);
    outer->addStretch(1);

    setConfigurationPage(page);

    auto changed = [this]() {
        if (m_reading) return;
        updateHints();
        emitSettingChanged();
    };
    connect(m_start, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
    connect(m_end, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
    connect(m_size, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
    connect(m_opacity, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, changed);
    connect(m_pressure, &QCheckBox::toggled, this, changed);

    GigaTaperSettings defaults;
    m_reading = true;
    m_start->setValue(defaults.startLength);
    m_end->setValue(defaults.endLength);
    m_size->setValue(defaults.sizeAmount * 100.0);
    m_opacity->setValue(defaults.opacityAmount * 100.0);
    m_pressure->setChecked(defaults.usePressure);
    m_reading = false;
    updateHints();
}

GigaTaperOption::~GigaTaperOption()
{
}

bool GigaTaperOption::supportsPaintOp(const QString &paintOpId)
{
    // Engines whose dabs go through KisSizeOption / KisOpacityOption.
    // MyPaint brushes have their own dynamics; particle/grid/etc. don't use
    // the size option per dab.
    static const QStringList ids = {
        "paintbrush", "colorsmudge", "duplicate", "deformbrush", "filter",
        "hatchingbrush", "hairybrush", "sketchbrush", "roundmarker",
        "spraybrush", "tangentnormal", "curvebrush"
    };
    return ids.contains(paintOpId);
}

void GigaTaperOption::writeOptionSetting(KisPropertiesConfigurationSP setting) const
{
    GigaTaperSettings s;
    s.startLength = m_start->value();
    s.endLength = m_end->value();
    s.sizeAmount = m_size->value() / 100.0;
    s.opacityAmount = m_opacity->value() / 100.0;
    s.usePressure = m_pressure->isChecked();
    s.write(setting.data());
}

void GigaTaperOption::readOptionSetting(const KisPropertiesConfigurationSP setting)
{
    const GigaTaperSettings s = GigaTaperSettings::read(setting.data());
    m_reading = true;
    m_start->setValue(s.startLength);
    m_end->setValue(s.endLength);
    m_size->setValue(s.sizeAmount * 100.0);
    m_opacity->setValue(s.opacityAmount * 100.0);
    m_pressure->setChecked(s.usePressure);
    m_reading = false;
    updateHints();
}

void GigaTaperOption::updateHints()
{
    const bool any = m_start->value() > 0.0 || m_end->value() > 0.0;
    m_size->setEnabled(any);
    m_opacity->setEnabled(any);
    m_pressure->setEnabled(any);
}
