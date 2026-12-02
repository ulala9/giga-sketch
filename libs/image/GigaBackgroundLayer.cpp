/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaBackgroundLayer.h"

#include <QCoreApplication>
#include <QIcon>
#include <QThread>

#include <klocalizedstring.h>
#include <KoProperties.h>
#include <kis_icon_utils.h>

#include "kis_layer.h"

namespace GigaBackgroundLayer
{

const KoID &propertyId()
{
    static const KoID id("giga-background", ki18n("Background Layer"));
    return id;
}

bool isBackground(const KisBaseNode *node)
{
    return node && node->nodeProperties().boolProperty(propertyId().id(), false);
}

bool canBeBackground(KisNodeSP node)
{
    return node && qobject_cast<KisLayer*>(node.data());
}

KisBaseNode::Property property(bool state)
{
    // Icons only on the GUI thread (KisIconUtils' cache isn't thread-safe), like sketch layers.
    QIcon on, off;
    if (qApp && QThread::currentThread() == qApp->thread()) {
        const QString prefix = KisIconUtils::useDarkIcons() ? QStringLiteral("dark_") : QStringLiteral("light_");
        on = QIcon(QStringLiteral(":/giga-icons/") + prefix + QStringLiteral("gigaBackgroundOn.svg"));
        off = QIcon(QStringLiteral(":/giga-icons/") + prefix + QStringLiteral("gigaBackgroundOff.svg"));
    }
    return KisBaseNode::Property(propertyId(), on, off, state);
}

bool isBackground(const KisBaseNode::PropertyList &props)
{
    for (const KisBaseNode::Property &p : props) {
        if (p.id == propertyId().id()) return p.state.toBool();
    }
    return false;
}

}
