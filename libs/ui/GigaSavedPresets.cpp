/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSavedPresets.h"

#include <QHash>

#include <brushengine/kis_paintop_settings.h>
#include <kis_properties_configuration.h>

namespace {
QHash<QString, GigaSavedPresets::Snapshot> &store()
{
    static QHash<QString, GigaSavedPresets::Snapshot> s;
    return s;
}
KisPaintOpPresetWSP &currentPreset()
{
    static KisPaintOpPresetWSP p;
    return p;
}
}

QString GigaSavedPresets::key(KisPaintOpPresetSP preset)
{
    // resource id is stable for a session; the name is a fallback for a
    // preset not in the database yet
    return preset->resourceId() >= 0 ? QString::number(preset->resourceId())
                                     : QStringLiteral("name:") + preset->name();
}

void GigaSavedPresets::noteShown(KisPaintOpPresetSP preset)
{
    if (!preset || !preset->settings() || preset->isDirty()) return;
    store().insert(key(preset), preset->settings()->getProperties());
}

GigaSavedPresets::Snapshot GigaSavedPresets::saved(KisPaintOpPresetSP preset)
{
    if (!preset) return Snapshot();
    return store().value(key(preset));
}

KisPropertiesConfigurationSP GigaSavedPresets::savedConfiguration(KisPaintOpPresetSP preset)
{
    const Snapshot s = saved(preset);
    if (s.isEmpty()) return KisPropertiesConfigurationSP();
    KisPropertiesConfigurationSP cfg(new KisPropertiesConfiguration());
    for (auto it = s.constBegin(); it != s.constEnd(); ++it) {
        cfg->setProperty(it.key(), it.value());
    }
    return cfg;
}

void GigaSavedPresets::setCurrent(KisPaintOpPresetSP preset)
{
    currentPreset() = preset;
}

KisPaintOpPresetSP GigaSavedPresets::current()
{
    return currentPreset().toStrongRef();
}

bool GigaSavedPresets::isBundled(KisPaintOpPresetSP preset)
{
    if (!preset) return false;
    // Bundled brushes live in a resource bundle; the user's own are in the
    // resources folder (empty location or a folder storage).
    return preset->storageLocation().endsWith(QLatin1String(".bundle"), Qt::CaseInsensitive);
}

int &GigaSavedPresets::testAnswer()
{
    static int answer = -1;
    return answer;
}
