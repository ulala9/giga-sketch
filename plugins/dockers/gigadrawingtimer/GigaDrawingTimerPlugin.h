/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_DRAWING_TIMER_PLUGIN_H
#define GIGA_DRAWING_TIMER_PLUGIN_H

#include <QObject>
#include <QVariantList>

class GigaDrawingTimerPlugin : public QObject
{
    Q_OBJECT
public:
    GigaDrawingTimerPlugin(QObject *parent, const QVariantList &);
    ~GigaDrawingTimerPlugin() override;
};

#endif
