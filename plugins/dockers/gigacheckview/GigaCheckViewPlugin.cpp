/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaCheckViewPlugin.h"
#include "GigaCheckView.h"

#include <kpluginfactory.h>

#include <KoDockFactoryBase.h>
#include <KoDockRegistry.h>

K_PLUGIN_FACTORY_WITH_JSON(GigaCheckViewPluginFactory, "krita_gigacheckview.json",
                           registerPlugin<GigaCheckViewPlugin>();)

namespace
{
class GigaCheckViewDockFactory : public KoDockFactoryBase
{
public:
    QString id() const override
    {
        return QStringLiteral("GigaCheckView");
    }

    virtual Qt::DockWidgetArea defaultDockWidgetArea() const
    {
        return Qt::RightDockWidgetArea;
    }

    QDockWidget *createDockWidget() override
    {
        GigaCheckViewDock *dock = new GigaCheckViewDock();
        dock->setObjectName(id());
        return dock;
    }

    DockPosition defaultDockPosition() const override
    {
        // Hidden until opened (Window > Dockers > Check View).
        return DockMinimized;
    }
};
} // namespace

GigaCheckViewPlugin::GigaCheckViewPlugin(QObject *parent, const QVariantList &)
    : QObject(parent)
{
    KoDockRegistry::instance()->add(new GigaCheckViewDockFactory());
}

GigaCheckViewPlugin::~GigaCheckViewPlugin()
{
}

#include "GigaCheckViewPlugin.moc"
