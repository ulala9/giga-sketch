/*
 *  SPDX-FileCopyrightText: 2022 Dmitry Kazakov <dimula73@gmail.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef KISSTANDARDOPTIONS_H
#define KISSTANDARDOPTIONS_H

#include <KisCurveOption.h>
#include "kis_properties_configuration.h"
#include <brushengine/kis_paint_information.h>

#include <KisStandardOptionData.h>
#include <KisSizeOptionData.h>

#include <KisPaintOpOptionUtils.h>
namespace kpou = KisPaintOpOptionUtils;

template <typename Data>
class KisStandardOption : public KisCurveOption
{
public:
    KisStandardOption(const KisPropertiesConfiguration *setting)
        : KisCurveOption(kpou::loadOptionData<Data>(setting))
    {
    }

    qreal apply(const KisPaintInformation & info) const
    {
        if (!isChecked()) return 1.0;
        return computeSizeLikeValue(info);
    }
};

template <typename Data>
class KisStandardOptionNoApply : public KisCurveOption
{
public:
    KisStandardOptionNoApply(const KisPropertiesConfiguration *setting)
        : KisCurveOption(kpou::loadOptionData<Data>(setting))
    {
    }
};

using KisFlowOption = KisStandardOption<KisFlowOptionData>;
/**
 * Giga Sketch: the Size option also applies the stroke's start/end taper
 * (KisPaintInformation::gigaTaperSize(), 1.0 = no taper, see GigaTaper.h).
 * The taper is applied even when the Size option itself is unchecked.
 * Was: using KisSizeOption = KisStandardOption<KisSizeOptionData>;
 */
class KisSizeOption : public KisStandardOption<KisSizeOptionData>
{
public:
    using KisStandardOption<KisSizeOptionData>::KisStandardOption;

    qreal apply(const KisPaintInformation & info) const
    {
        return KisStandardOption<KisSizeOptionData>::apply(info) * info.gigaTaperSize();
    }
};
using KisRatioOption = KisStandardOption<KisRatioOptionData>;
using KisRateOption = KisStandardOption<KisRateOptionData>;
using KisSoftnessOption = KisStandardOption<KisSoftnessOptionData>;
using KisLightnessStrengthOption = KisStandardOption<KisLightnessStrengthOptionData>;
using KisStrengthOption = KisStandardOption<KisStrengthOptionData>;
using KisMixOption = KisStandardOption<KisMixOptionData>;


#endif // KISSTANDARDOPTIONS_H
