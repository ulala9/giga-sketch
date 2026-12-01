/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_CHECK_VIEW_PLUGIN_H
#define GIGA_CHECK_VIEW_PLUGIN_H

#include <QObject>
#include <QVariantList>

class GigaCheckViewPlugin : public QObject
{
    Q_OBJECT
public:
    GigaCheckViewPlugin(QObject *parent, const QVariantList &);
    ~GigaCheckViewPlugin() override;
};

#endif
