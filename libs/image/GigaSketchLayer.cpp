/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaSketchLayer.h"

#include <atomic>

#include <QCoreApplication>
#include <QIcon>
#include <QThread>

#include <KConfigGroup>
#include <KSharedConfig>
#include <klocalizedstring.h>

#include <KoColor.h>
#include <KoColorSpace.h>
#include <KoCompositeOpRegistry.h>
#include <KoProperties.h>
#include <kis_icon_utils.h>

#include "kis_layer.h"
#include "kis_paint_layer.h"
#include "kis_group_layer.h"
#include "kis_paint_device.h"
#include "kis_painter.h"
#include "kis_layer_utils.h"

namespace {
// Cached settings. The tint is read on worker threads while compositing,
// so keep it in atomics instead of reading the config there.
std::atomic<quint32> s_tintRgb {0};
std::atomic<int> s_opacityPercent {50};
std::atomic<bool> s_leaveOut {true};
std::atomic<bool> s_loaded {false};

const char *const KEY_TINT = "gigaSketchLayerTint";
const char *const KEY_OPACITY = "gigaSketchLayerOpacity";
const char *const KEY_EXPORT = "gigaSketchLayerLeaveOutOfExports";

void ensureLoaded()
{
    if (s_loaded.load(std::memory_order_acquire)) return;

    // Magic static: thread-safe one-time load from kritarc
    static const bool once = [] {
        const GigaSketchLayer::Settings d = GigaSketchLayer::defaultSettings();
        KConfigGroup cfg = KSharedConfig::openConfig()->group(QString());
        const QColor tint = cfg.readEntry(KEY_TINT, d.tint);
        s_tintRgb.store(tint.isValid() ? tint.rgb() : d.tint.rgb());
        s_opacityPercent.store(qBound(10, cfg.readEntry(KEY_OPACITY, d.opacityPercent), 100));
        s_leaveOut.store(cfg.readEntry(KEY_EXPORT, d.leaveOutOfExports));
        s_loaded.store(true, std::memory_order_release);
        return true;
    }();
    Q_UNUSED(once);
}

const char *const NODE_PROPERTY = "giga-sketch";
}

namespace GigaSketchLayer
{

const KoID &propertyId()
{
    static const KoID id("giga-sketch", ki18n("Sketch Layer"));
    return id;
}

bool isSketch(const KisBaseNode *node)
{
    return node && node->nodeProperties().boolProperty(NODE_PROPERTY, false);
}

bool canBeSketch(KisNodeSP node)
{
    return node && qobject_cast<KisPaintLayer*>(node.data());
}

KisBaseNode::Property property(bool state)
{
    // KisIconUtils' cache isn't thread-safe; the Layers panel asks from the
    // GUI thread. Elsewhere (e.g. undo commands comparing states) icons
    // aren't needed.
    QIcon on, off;
    if (qApp && QThread::currentThread() == qApp->thread()) {
        const QString prefix = KisIconUtils::useDarkIcons() ? QStringLiteral("dark_") : QStringLiteral("light_");
        on = QIcon(QStringLiteral(":/giga-icons/") + prefix + QStringLiteral("gigaSketchOn.svg"));
        off = QIcon(QStringLiteral(":/giga-icons/") + prefix + QStringLiteral("gigaSketchOff.svg"));
    }
    return KisBaseNode::Property(propertyId(), on, off, state);
}

bool hasVisibleSketchLayers(KisNodeSP root)
{
    if (!root) return false;

    bool found = false;
    KisLayerUtils::recursiveApplyNodes(root, [&found] (KisNodeSP node) {
        if (!found && isSketch(node) && node->visible(true)) {
            found = true;
        }
    });
    return found;
}

bool containsSketch(KisNodeSP node)
{
    if (!node) return false;

    bool found = false;
    KisLayerUtils::recursiveApplyNodes(node, [&found] (KisNodeSP n) {
        if (isSketch(n)) found = true;
    });
    return found;
}

void applyTint(KisPaintDeviceSP dev, const QRect &rect)
{
    if (!dev || rect.isEmpty()) return;

    ensureLoaded();

    const KoColorSpace *cs = dev->colorSpace();

    // A device that is filled with the tint everywhere without allocating
    // any tiles: reads just return the default pixel.
    KisPaintDeviceSP tintDev = new KisPaintDevice(cs);
    tintDev->setDefaultPixel(KoColor(QColor::fromRgb(s_tintRgb.load()), cs));

    // Screen: black -> tint, white stays white, colors get lighter/bluer.
    // Color channels only, so the layer keeps its own transparency.
    KisPainter gc(dev);
    gc.setCompositeOpId(COMPOSITE_SCREEN);
    gc.setChannelFlags(cs->channelFlags(true, false));
    gc.bitBlt(rect.topLeft(), tintDev, rect);
}

namespace {
thread_local bool t_realColors = false;
}

RealColorsScope::RealColorsScope()
    : m_previous(t_realColors)
{
    t_realColors = true;
}

RealColorsScope::~RealColorsScope()
{
    t_realColors = m_previous;
}

bool lookEnabledOnThisThread()
{
    return !t_realColors;
}

quint8 sketchOpacity(quint8 layerOpacity)
{
    ensureLoaded();
    return quint8(qRound(layerOpacity * s_opacityPercent.load() / 100.0));
}

Settings defaultSettings()
{
    return Settings();
}

Settings settings()
{
    ensureLoaded();
    Settings s;
    s.tint = QColor::fromRgb(s_tintRgb.load());
    s.opacityPercent = s_opacityPercent.load();
    s.leaveOutOfExports = s_leaveOut.load();
    return s;
}

void setSettings(const Settings &s)
{
    ensureLoaded();

    KConfigGroup cfg = KSharedConfig::openConfig()->group(QString());
    cfg.writeEntry(KEY_TINT, s.tint);
    cfg.writeEntry(KEY_OPACITY, s.opacityPercent);
    cfg.writeEntry(KEY_EXPORT, s.leaveOutOfExports);

    s_tintRgb.store(s.tint.rgb());
    s_opacityPercent.store(qBound(10, s.opacityPercent, 100));
    s_leaveOut.store(s.leaveOutOfExports);
}

bool hideSketchLayers(KisNodeSP root)
{
    if (!root) return false;

    bool hidden = false;
    KisLayerUtils::recursiveApplyNodes(root, [&hidden] (KisNodeSP node) {
        if (isSketch(node) && node->visible()) {
            node->setVisible(false);
            hidden = true;
        }
    });
    return hidden;
}

void setSketchLayersDirty(KisNodeSP root)
{
    if (!root) return;

    KisLayerUtils::recursiveApplyNodes(root, [] (KisNodeSP node) {
        if (isSketch(node)) {
            node->setDirty();
        }
    });
}

}
