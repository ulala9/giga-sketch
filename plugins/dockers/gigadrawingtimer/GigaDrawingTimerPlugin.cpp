/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaDrawingTimerPlugin.h"
#include "GigaDrawingTimerDock.h"

#include <kpluginfactory.h>

#include <KoDockFactoryBase.h>
#include <KoDockRegistry.h>

K_PLUGIN_FACTORY_WITH_JSON(GigaDrawingTimerPluginFactory, "krita_gigadrawingtimer.json",
                           registerPlugin<GigaDrawingTimerPlugin>();)

namespace
{
class GigaDrawingTimerDockFactory : public KoDockFactoryBase
{
public:
    QString id() const override
    {
        return QStringLiteral("GigaDrawingTimer");
    }

    virtual Qt::DockWidgetArea defaultDockWidgetArea() const
    {
        return Qt::RightDockWidgetArea;
    }

    QDockWidget *createDockWidget() override
    {
        GigaDrawingTimerDock *dock = new GigaDrawingTimerDock();
        dock->setObjectName(id());
        return dock;
    }

    DockPosition defaultDockPosition() const override
    {
        // Hidden until opened (Window > Dockers > Drawing Timer).
        return DockMinimized;
    }
};
} // namespace

GigaDrawingTimerPlugin::GigaDrawingTimerPlugin(QObject *parent, const QVariantList &)
    : QObject(parent)
{
    KoDockRegistry::instance()->add(new GigaDrawingTimerDockFactory());
}

GigaDrawingTimerPlugin::~GigaDrawingTimerPlugin()
{
}

#include "GigaDrawingTimerPlugin.moc"
