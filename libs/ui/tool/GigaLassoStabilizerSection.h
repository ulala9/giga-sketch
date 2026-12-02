/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_LASSO_STABILIZER_SECTION_H
#define GIGA_LASSO_STABILIZER_SECTION_H

#include <KisOptionCollectionWidget.h>
#include <kritaui_export.h>

class QComboBox;
class QCheckBox;
class KisSliderSpinBox;
class KisDoubleSliderSpinBox;

/**
 * Giga Sketch: "Stabilizer" section for the Tool Options of the lasso tools
 * (Freehand Selection, Lasso Fill). A mode dropdown in the header and only
 * the current mode's settings below. It edits GigaLassoSmoothingSettings,
 * so every open copy of the section (one per tool) shows the same values.
 */
class KRITAUI_EXPORT GigaLassoStabilizerSection : public KisOptionCollectionWidgetWithHeader
{
    Q_OBJECT
public:
    explicit GigaLassoStabilizerSection(QWidget *parent = nullptr);

private:
    void syncFromSettings();
    void writeToSettings();

    QComboBox *m_mode {nullptr};
    KisDoubleSliderSpinBox *m_weightedDistance {nullptr};
    KisSliderSpinBox *m_samples {nullptr};
    KisDoubleSliderSpinBox *m_delay {nullptr};
    KisSliderSpinBox *m_amount {nullptr};
    KisSliderSpinBox *m_speed {nullptr};
    QCheckBox *m_finish {nullptr};
    QCheckBox *m_lagLine {nullptr};
    bool m_syncing {false};
};

#endif // GIGA_LASSO_STABILIZER_SECTION_H
