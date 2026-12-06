/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaScratchReplay.h"

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QTabletEvent>
#include <QToolButton>

#include <klocalizedstring.h>

#include <KoPointerEvent.h>
#include <brushengine/KisPaintOpPresetUpdateProxy.h>
#include <brushengine/kis_paintop_preset.h>
#include "kis_canvas_resource_provider.h"
#include "kis_config.h"
#include "kis_icon_utils.h"
#include "kis_paint_device.h"
#include "kis_paint_layer.h"
#include "kis_painter.h"
#include "kis_scratch_pad.h"
#include "kis_tool_freehand_helper.h"
#include "kis_update_scheduler.h"

namespace {
const char *CONFIG_KEY = "gigaScratchpadReplay";

const QPointingDevice *replayPen()
{
    // A pen for the replayed tablet events (pressure, tilt, rotation).
    static const QPointingDevice *pen = new QPointingDevice(
        QStringLiteral("Giga Sketch scratchpad replay"), 0x6a5e,
        QInputDevice::DeviceType::Stylus, QPointingDevice::PointerType::Pen,
        QInputDevice::Capability::Position | QInputDevice::Capability::Pressure |
            QInputDevice::Capability::XTilt | QInputDevice::Capability::YTilt |
            QInputDevice::Capability::Rotation | QInputDevice::Capability::TangentialPressure,
        1, 3, QString(), QPointingDeviceUniqueId(), qApp);
    return pen;
}
}

GigaScratchReplay::GigaScratchReplay(KisScratchPad *pad)
    : QObject(pad)
    , m_pad(pad)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(150);
    connect(&m_debounce, &QTimer::timeout, this, &GigaScratchReplay::replayNow);
    m_ticker.setInterval(4);
    connect(&m_ticker, &QTimer::timeout, this, &GigaScratchReplay::tick);

    m_toggle = new QToolButton(pad);
    m_toggle->setObjectName(QStringLiteral("GigaScratchpadReplay"));
    m_toggle->setCheckable(true);
    m_toggle->setAutoRaise(true);
    m_toggle->setIcon(KisIconUtils::loadIcon("view-refresh"));
    m_toggle->setToolTip(i18n("Repeat my last stroke: after each brush change, the scratchpad paints "
                              "your last test stroke again with the new settings"));
    m_toggle->setChecked(KisConfig(true).readEntry<bool>(CONFIG_KEY, true));
    connect(m_toggle, &QToolButton::toggled, this, [this](bool on) {
        KisConfig(false).writeEntry<bool>(CONFIG_KEY, on);
        if (!on) { m_debounce.stop(); stopReplay(); }
    });
    pad->installEventFilter(this);
    placeToggle();

    if (pad->m_resourceProvider) {
        connect(pad->m_resourceProvider, &KisCanvasResourceProvider::sigPaintOpPresetChanged,
                this, &GigaScratchReplay::slotPresetChanged);
        slotPresetChanged();
    }
}

GigaScratchReplay::~GigaScratchReplay()
{
}

bool GigaScratchReplay::isEnabled() const
{
    return m_toggle->isChecked();
}

void GigaScratchReplay::setEnabled(bool on)
{
    m_toggle->setChecked(on);
}

bool GigaScratchReplay::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_pad && event->type() == QEvent::Resize) placeToggle();
    if (watched == m_pad && event->type() == QEvent::Show && m_replayOnShow) {
        m_replayOnShow = false;
        scheduleReplay(); // the brush changed while the editor was closed
    }
    if (watched == m_pad && event->type() == QEvent::Hide && (m_replaying || m_debounce.isActive())) {
        // don't paint on a hidden pad (it would compete with canvas strokes
        // for the paint threads); finish it when the editor opens again
        m_debounce.stop();
        stopReplay();
        m_replayOnShow = true;
    }
    return false;
}

void GigaScratchReplay::placeToggle()
{
    m_toggle->adjustSize();
    m_toggle->move(m_pad->width() - m_toggle->width() - 2, 2);
    m_toggle->raise();
}

void GigaScratchReplay::slotPresetChanged()
{
    if (m_presetConnection) disconnect(m_presetConnection);
    KisPaintOpPresetSP preset = m_pad->m_resourceProvider ? m_pad->m_resourceProvider->currentPreset() : KisPaintOpPresetSP();
    if (preset && preset->updateProxy()) {
        m_presetConnection = connect(preset->updateProxy(), &KisPaintOpPresetUpdateProxy::sigSettingsChanged,
                                     this, &GigaScratchReplay::scheduleReplay);
    }
    scheduleReplay(); // another brush: show it on the same stroke
}

void GigaScratchReplay::record(Phase phase, KoPointerEvent *event)
{
    if (m_sending) return; // our own replayed events
    if (m_replaying) {
        // The user draws on the pad while a replay plays: end the replay's
        // stroke first, so the pad's single stroke helper is free for theirs.
        // (Feeding both into one helper left a stroke open forever, and the
        // pad's next waiting lock showed "Waiting for the action to complete".)
        stopReplay();
    }
    if (phase == Press) {
        m_debounce.stop();
        m_events.clear();
        // the pad as it was before this stroke (copy-on-write, cheap)
        m_before = new KisPaintDevice(*m_pad->m_paintLayer->paintDevice());
        m_recordClock.start();
        m_recording = true;
    }
    if (!m_recording) return;
    Sample s;
    s.phase = phase;
    s.point = event->point;
    s.pressure = event->pressure();
    s.xTilt = event->xTilt();
    s.yTilt = event->yTilt();
    s.rotation = event->rotation();
    s.tangentialPressure = event->tangentialPressure();
    s.ms = int(m_recordClock.elapsed());
    s.tablet = event->isTabletEvent();
    m_events.append(s);
    if (phase == Release) m_recording = false;
}

void GigaScratchReplay::scheduleReplay()
{
    if (!isEnabled() || m_events.size() < 2 || m_recording) return;
    if (!m_pad->isVisible()) {
        // Brush editor closed (e.g. switching brushes with a key while
        // painting): replay once it is shown, not now.
        m_replayOnShow = true;
        return;
    }
    m_debounce.start(150);
}

void GigaScratchReplay::replayNow()
{
    m_debounce.stop();
    if (!isEnabled() || m_events.size() < 2 || m_recording || !m_before) return;
    if (!m_pad->isVisible()) { m_replayOnShow = true; return; }
    if (m_replaying) stopReplay();
    if (m_pad->m_helper->isRunning()) return; // the user is drawing

    // back to the pad before the stroke; if the stopped replay is still
    // finishing on the pad's threads, try again shortly (never block the GUI)
    if (!m_pad->gigaTryRestoreDevice(m_before)) {
        m_debounce.start(40);
        return;
    }

    m_replaying = true;
    m_next = 0;
    m_replayClock.start();
    tick(); // the press goes out right away
    m_ticker.start();
}

void GigaScratchReplay::tick()
{
    if (!m_replaying) { m_ticker.stop(); return; }
    const int now = int(m_replayClock.elapsed());
    while (m_replaying && m_next < m_events.size() && m_events[m_next].ms <= now) {
        send(m_events[m_next++]);
    }
    if (m_next >= m_events.size()) {
        m_replaying = false;
        m_ticker.stop();
    }
}

void GigaScratchReplay::send(const Sample &s)
{
    const QPointF widgetPos = m_pad->documentToWidget().map(s.point);
    const QPointF globalPos = m_pad->mapToGlobal(widgetPos);
    const bool press = s.phase == Press, release = s.phase == Release;
    m_sending = true;
    struct Done { bool &f; ~Done() { f = false; } } done{m_sending};
    const Qt::MouseButtons buttons = release ? Qt::NoButton : Qt::LeftButton;

    if (s.tablet) {
        QTabletEvent ev(press ? QEvent::TabletPress : release ? QEvent::TabletRelease : QEvent::TabletMove,
                        replayPen(), widgetPos, globalPos, s.pressure, s.xTilt, s.yTilt, s.tangentialPressure,
                        s.rotation, 0, Qt::NoModifier, Qt::LeftButton, buttons);
        KoPointerEvent kev(&ev, s.point);
        if (press) m_pad->beginStroke(&kev); else if (release) m_pad->endStroke(&kev); else m_pad->doStroke(&kev);
    } else {
        QMouseEvent ev(press ? QEvent::MouseButtonPress : release ? QEvent::MouseButtonRelease : QEvent::MouseMove,
                       widgetPos, globalPos, Qt::LeftButton, buttons, Qt::NoModifier);
        KoPointerEvent kev(&ev, s.point);
        if (press) m_pad->beginStroke(&kev); else if (release) m_pad->endStroke(&kev); else m_pad->doStroke(&kev);
    }
}

void GigaScratchReplay::padChanging()
{
    m_debounce.stop();
    stopReplay();
    // once the fill is done, its result is the background the next replay paints on
    QTimer::singleShot(0, this, [this]() {
        if (m_replaying || m_recording || m_events.isEmpty()) return;
        m_before = new KisPaintDevice(*m_pad->m_paintLayer->paintDevice());
    });
}

void GigaScratchReplay::stopReplay()
{
    if (!m_replaying) return;
    m_ticker.stop();
    m_replaying = false;
    // finish the half-replayed stroke so the pad's helper is free again
    if (m_pad->m_helper->isRunning()) m_pad->m_helper->endPaint();
}
