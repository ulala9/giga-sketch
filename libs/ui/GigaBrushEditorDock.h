/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_BRUSH_EDITOR_DOCK_H
#define GIGA_BRUSH_EDITOR_DOCK_H

#include <QDockWidget>
#include <QPointer>

#include <KoDockFactoryBase.h>
#include "kritaui_export.h"

class KisPaintopBox;

/**
 * Giga Sketch: the brush editor as a panel (Window > Dockers > Brush Editor).
 *
 * While this panel is open, Krita's brush editor lives inside it instead of
 * the popup under the toolbar button; it docks, floats and tabs like any
 * other panel (and the in-window floating panels remember it per interface
 * mode). The toolbar's brush-editor button then brings the panel to the
 * front. Closing the panel puts the editor back into the popup.
 */
class KRITAUI_EXPORT GigaBrushEditorDock : public QDockWidget
{
    Q_OBJECT
public:
    GigaBrushEditorDock();
    ~GigaBrushEditorDock() override;

    /// The editor is in this panel now.
    bool hostsEditor() const;

protected:
    void showEvent(QShowEvent *event) override;

private Q_SLOTS:
    void updateHosting();

private:
    KisPaintopBox *paintopBox() const;
    QWidget *m_container {nullptr};
    QPointer<KisPaintopBox> m_box;
};

class GigaBrushEditorDockFactory : public KoDockFactoryBase
{
public:
    QString id() const override { return QStringLiteral("GigaBrushEditor"); }
    QDockWidget *createDockWidget() override;
    // hidden until opened from Window > Dockers (then it docks on the right)
    DockPosition defaultDockPosition() const override { return DockMinimized; }
};

#endif // GIGA_BRUSH_EDITOR_DOCK_H
