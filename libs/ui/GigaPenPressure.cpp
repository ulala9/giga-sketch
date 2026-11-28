/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaPenPressure.h"

#include <QMetaMethod>

GigaPenPressure *GigaPenPressure::instance()
{
    static GigaPenPressure *s = new GigaPenPressure();
    return s;
}

GigaPenPressure::GigaPenPressure()
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(33); // ~30 per second
    connect(&m_timer, &QTimer::timeout, this, &GigaPenPressure::deliver);
}

void GigaPenPressure::report(qreal raw, qreal mapped)
{
    GigaPenPressure *s = instance();
    s->m_raw = raw;
    s->m_mapped = mapped;
    if (s->m_listeners <= 0) return;
    s->m_pending = true;
    if (!s->m_timer.isActive()) s->m_timer.start();
}

void GigaPenPressure::deliver()
{
    if (!m_pending) return;
    m_pending = false;
    Q_EMIT sigPressure(m_raw, m_mapped);
}

void GigaPenPressure::connectNotify(const QMetaMethod &signal)
{
    if (signal == QMetaMethod::fromSignal(&GigaPenPressure::sigPressure)) m_listeners++;
}

void GigaPenPressure::disconnectNotify(const QMetaMethod &signal)
{
    if (signal == QMetaMethod::fromSignal(&GigaPenPressure::sigPressure)) m_listeners--;
}
