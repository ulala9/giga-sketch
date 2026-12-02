/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaBrushEditorDock.h"

#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>

#include <klocalizedstring.h>

#include "KisMainWindow.h"
#include "KisViewManager.h"
#include "kis_paintop_box.h"

GigaBrushEditorDock::GigaBrushEditorDock()
    : QDockWidget(i18n("Brush Editor"))
{
    setObjectName(QStringLiteral("GigaBrushEditor"));
    m_container = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(m_container);
    layout->setContentsMargins(0, 0, 0, 0);
    setWidget(m_container);

    // Closing the panel (not just tabbing away) gives the editor back to the popup.
    connect(this, &QDockWidget::visibilityChanged, this, [this]() {
        QTimer::singleShot(0, this, &GigaBrushEditorDock::updateHosting);
    });
}

GigaBrushEditorDock::~GigaBrushEditorDock()
{
    if (m_box && hostsEditor()) m_box->gigaSetEditorHost(nullptr);
}

KisPaintopBox *GigaBrushEditorDock::paintopBox() const
{
    KisMainWindow *mw = qobject_cast<KisMainWindow *>(window());
    if (!mw) mw = qobject_cast<KisMainWindow *>(parentWidget());
    return (mw && mw->viewManager()) ? mw->viewManager()->paintOpBox() : nullptr;
}

bool GigaBrushEditorDock::hostsEditor() const
{
    return m_box && m_box->gigaEditorHost() == m_container;
}

void GigaBrushEditorDock::showEvent(QShowEvent *event)
{
    QDockWidget::showEvent(event);
    QTimer::singleShot(0, this, &GigaBrushEditorDock::updateHosting);
}

void GigaBrushEditorDock::updateHosting()
{
    if (!m_box) m_box = paintopBox();
    if (!m_box) return;
    const bool open = !isHidden(); // hidden = closed; behind another tab still counts as open
    if (open && !hostsEditor()) {
        m_box->gigaSetEditorHost(m_container);
    } else if (!open && hostsEditor()) {
        m_box->gigaSetEditorHost(nullptr);
    }
}

QDockWidget *GigaBrushEditorDockFactory::createDockWidget()
{
    return new GigaBrushEditorDock();
}
