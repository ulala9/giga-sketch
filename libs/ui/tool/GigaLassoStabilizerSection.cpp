/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaLassoStabilizerSection.h"

#include <QCheckBox>
#include <QComboBox>

#include <klocalizedstring.h>
#include <kis_slider_spin_box.h>

#include "GigaLassoSmoother.h"

namespace {
// Combo box rows, in order. The data is the GigaLassoSmoothingSettings::Mode.
const GigaLassoSmoothingSettings::Mode kModes[] = {
    GigaLassoSmoothingSettings::None,
    GigaLassoSmoothingSettings::Basic,
    GigaLassoSmoothingSettings::Weighted,
    GigaLassoSmoothingSettings::Stabilizer,
    GigaLassoSmoothingSettings::SmoothCurve,
};
}

GigaLassoStabilizerSection::GigaLassoStabilizerSection(QWidget *parent)
    : KisOptionCollectionWidgetWithHeader(i18nc("Lasso tool options section", "Stabilizer"), parent)
{
    setObjectName(QStringLiteral("GigaLassoStabilizer"));

    m_mode = new QComboBox;
    m_mode->setObjectName(QStringLiteral("GigaLassoStabilizerMode"));
    m_mode->addItem(i18nc("@item:inlistbox Lasso Smoothing", "None"), int(GigaLassoSmoothingSettings::None));
    m_mode->addItem(i18nc("@item:inlistbox Lasso Smoothing", "Basic"), int(GigaLassoSmoothingSettings::Basic));
    m_mode->addItem(i18nc("@item:inlistbox Lasso Smoothing", "Weighted"), int(GigaLassoSmoothingSettings::Weighted));
    m_mode->addItem(i18nc("@item:inlistbox Lasso Smoothing", "Stabilizer"), int(GigaLassoSmoothingSettings::Stabilizer));
    m_mode->addItem(i18nc("@item:inlistbox Lasso Smoothing", "Smooth Curve"), int(GigaLassoSmoothingSettings::SmoothCurve));
    m_mode->setToolTip(i18n("How the lasso line is smoothed while you draw it. "
                            "These settings are shared by the lasso tools and separate from the brush's."));
    setPrimaryWidget(m_mode);

    m_weightedDistance = new KisDoubleSliderSpinBox;
    m_weightedDistance->setRange(3.0, 300.0, 0);
    m_weightedDistance->setExponentRatio(3.0);
    m_weightedDistance->setPrefix(i18n("Distance: "));
    m_weightedDistance->setSuffix(i18n(" px"));
    m_weightedDistance->setToolTip(i18n("How far back along the line (in screen pixels) points are averaged. More = smoother, more lag."));
    appendWidget(QStringLiteral("weightedDistance"), m_weightedDistance);

    m_samples = new KisSliderSpinBox;
    m_samples->setObjectName(QStringLiteral("GigaLassoStabilizerSamples"));
    m_samples->setRange(3, 200);
    m_samples->setExponentRatio(2.0);
    m_samples->setPrefix(i18n("Samples: "));
    m_samples->setToolTip(i18n("How many pen positions are averaged. More = steadier, more lag."));
    appendWidget(QStringLiteral("samples"), m_samples);

    m_delay = new KisDoubleSliderSpinBox;
    m_delay->setRange(0.0, 200.0, 0);
    m_delay->setExponentRatio(3.0);
    m_delay->setPrefix(i18n("Delay: "));
    m_delay->setSuffix(i18n(" px"));
    m_delay->setToolTip(i18n("Radius around the line where the pen can move without pulling it. 0 = off."));
    appendWidget(QStringLiteral("delay"), m_delay);

    m_amount = new KisSliderSpinBox;
    m_amount->setObjectName(QStringLiteral("GigaLassoStabilizerAmount"));
    m_amount->setRange(0, 100);
    m_amount->setPrefix(i18n("Amount: "));
    m_amount->setSuffix(i18n("%"));
    m_amount->setToolTip(i18n("How strongly the line is smoothed. Higher values give smoother lines that trail further behind the pen."));
    appendWidget(QStringLiteral("amount"), m_amount);

    m_speed = new KisSliderSpinBox;
    m_speed->setRange(0, 100);
    m_speed->setPrefix(i18n("Speed Influence: "));
    m_speed->setSuffix(i18n("%"));
    m_speed->setToolTip(i18n("How much moving faster reduces smoothing, so quick moves follow the pen closely."));
    appendWidget(QStringLiteral("speed"), m_speed);

    m_finish = new QCheckBox(i18n("Finish at the pen"));
    m_finish->setToolTip(i18n("When you lift the pen, the line first reaches the pen, then the lasso closes."));
    appendWidget(QStringLiteral("finish"), m_finish);

    m_lagLine = new QCheckBox(i18n("Show lag line"));
    m_lagLine->setToolTip(i18n("While drawing, show a thin line from the smoothed lasso to the pen."));
    appendWidget(QStringLiteral("lagLine"), m_lagLine);

    syncFromSettings();

    connect(GigaLassoSmoothingSettings::instance(), &GigaLassoSmoothingSettings::changed,
            this, &GigaLassoStabilizerSection::syncFromSettings);

    connect(m_mode, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() { writeToSettings(); });
    connect(m_weightedDistance, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, [this]() { writeToSettings(); });
    connect(m_samples, qOverload<int>(&KisSliderSpinBox::valueChanged), this, [this]() { writeToSettings(); });
    connect(m_delay, qOverload<double>(&KisDoubleSliderSpinBox::valueChanged), this, [this]() { writeToSettings(); });
    connect(m_amount, qOverload<int>(&KisSliderSpinBox::valueChanged), this, [this]() { writeToSettings(); });
    connect(m_speed, qOverload<int>(&KisSliderSpinBox::valueChanged), this, [this]() { writeToSettings(); });
    connect(m_finish, &QCheckBox::toggled, this, [this]() { writeToSettings(); });
    connect(m_lagLine, &QCheckBox::toggled, this, [this]() { writeToSettings(); });
}

void GigaLassoStabilizerSection::syncFromSettings()
{
    const GigaLassoSmoothingSettings::Values &v = GigaLassoSmoothingSettings::instance()->values();

    m_syncing = true;
    m_mode->setCurrentIndex(qMax(0, m_mode->findData(int(v.mode))));
    m_weightedDistance->setValue(v.weightedDistance);
    m_samples->setValue(v.stabilizerSamples);
    m_delay->setValue(v.stabilizerDelay);
    m_amount->setValue(qRound(v.curveAmount * 100));
    m_speed->setValue(qRound(v.curveSpeedInfluence * 100));
    m_finish->setChecked(v.finishAtPen);
    m_lagLine->setChecked(v.showLagLine);
    m_syncing = false;

    // Only the current mode's settings.
    const GigaLassoSmoothingSettings::Mode mode = v.mode;
    setWidgetVisible(QStringLiteral("weightedDistance"), mode == GigaLassoSmoothingSettings::Weighted);
    setWidgetVisible(QStringLiteral("samples"), mode == GigaLassoSmoothingSettings::Stabilizer);
    setWidgetVisible(QStringLiteral("delay"), mode == GigaLassoSmoothingSettings::Stabilizer);
    setWidgetVisible(QStringLiteral("amount"), mode == GigaLassoSmoothingSettings::SmoothCurve);
    setWidgetVisible(QStringLiteral("speed"), mode == GigaLassoSmoothingSettings::SmoothCurve);
    setWidgetVisible(QStringLiteral("finish"), mode != GigaLassoSmoothingSettings::None);
    // Only modes where the line trails the pen visibly.
    setWidgetVisible(QStringLiteral("lagLine"), mode == GigaLassoSmoothingSettings::Weighted
                                                    || mode == GigaLassoSmoothingSettings::Stabilizer
                                                    || mode == GigaLassoSmoothingSettings::SmoothCurve);
}

void GigaLassoStabilizerSection::writeToSettings()
{
    if (m_syncing) return;

    GigaLassoSmoothingSettings::Values v = GigaLassoSmoothingSettings::instance()->values();
    const int index = m_mode->currentIndex();
    if (index >= 0 && index < int(sizeof(kModes) / sizeof(kModes[0]))) {
        v.mode = kModes[index];
    }
    v.weightedDistance = m_weightedDistance->value();
    v.stabilizerSamples = m_samples->value();
    v.stabilizerDelay = m_delay->value();
    v.curveAmount = m_amount->value() / 100.0;
    v.curveSpeedInfluence = m_speed->value() / 100.0;
    v.finishAtPen = m_finish->isChecked();
    v.showLagLine = m_lagLine->isChecked();

    // Emits changed(): every copy of this section (and this one) re-syncs.
    GigaLassoSmoothingSettings::instance()->setValues(v);
}
