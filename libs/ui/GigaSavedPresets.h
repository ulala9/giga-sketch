/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SAVED_PRESETS_H
#define GIGA_SAVED_PRESETS_H

#include <QMap>
#include <QString>
#include <QVariant>

#include <kis_types.h>
#include <brushengine/kis_paintop_preset.h>
#include "kritaui_export.h"

/**
 * Giga Sketch: remembers what each brush preset looked like when it was
 * last clean (= as saved), for the brush editor's "Compare" button and the
 * "Reset this section" menu entry.
 *
 * Krita keeps unsaved tweaks only in memory ("dirty presets"), and every
 * preset is clean when it is first picked in a session, so the first clean
 * look of a preset is its saved state. After saving, the preset is clean
 * again and its new state is remembered. In-memory only, GUI thread only.
 */
class KRITAUI_EXPORT GigaSavedPresets
{
public:
    using Snapshot = QMap<QString, QVariant>;

    /// Call whenever the editor shows @p preset: remembers it if clean.
    static void noteShown(KisPaintOpPresetSP preset);
    /// The saved state of @p preset (empty if unknown).
    static Snapshot saved(KisPaintOpPresetSP preset);
    static KisPropertiesConfigurationSP savedConfiguration(KisPaintOpPresetSP preset);

    /// The preset the brush editor shows now.
    static void setCurrent(KisPaintOpPresetSP preset);
    static KisPaintOpPresetSP current();

    /// A brush that came with the app (in a bundle), not one the user made.
    static bool isBundled(KisPaintOpPresetSP preset);

    /// Self-tests: answer the overwrite question without a dialog
    /// (0 = cancel, 1 = save as new, 2 = overwrite, -1 = ask).
    static int &testAnswer();

private:
    static QString key(KisPaintOpPresetSP preset);
};

#endif // GIGA_SAVED_PRESETS_H
