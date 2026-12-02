/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_CANVAS_HUD_H
#define GIGA_CANVAS_HUD_H

#include <QColor>
#include <QPointF>
#include <QPointer>
#include <QRectF>

#include "kis_abstract_input_action.h"
#include "kis_tool.h"
#include "kritaui_export.h"

#include <KoColor.h>

class GigaHudOverlay;

/**
 * Giga Sketch: on-canvas brush controls (Photoshop habit), canvas input action
 * "Giga Brush Size and Hardness", default Alt + right-drag (Giga Sketch input profile).
 *
 * The first few pixels of the drag decide what it changes, for the rest of the drag:
 *  - sideways: brush size. Handed to the tool's own Shift+drag resize
 *    (KisTool::AlternateChangeSize), so the outline stays where the drag started and the
 *    "Brush resize speed" preference and size rounding apply.
 *  - up/down: hardness (the round tip's Fade, like the brush popup's Hardness);
 *    up = harder. A soft disc at the start point previews the edge.
 * Only the canvas resource changes; nothing touches the image, so it never
 * waits on the paint thread.
 */
class KRITAUI_EXPORT GigaBrushHudAction : public KisAbstractInputAction
{
public:
    GigaBrushHudAction();
    ~GigaBrushHudAction() override;

    int priority() const override;
    void begin(int shortcut, QEvent *event) override;
    void end(QEvent *event) override;
    void inputEvent(QEvent *event) override;

    /// For the self-test: 0 = undecided, 1 = size, 2 = hardness.
    int axis() const { return m_axis; }

private:
    void paintHud(class QPainter &p);
    void forwardToTool(int stage, const QPointF &widgetPos, QEvent *original);

    QPointF m_start;
    qreal m_startFade {1.0};
    int m_axis {0};
    bool m_hasHardness {false};
    bool m_toolStarted {false};
    QPointer<GigaHudOverlay> m_overlay;
};

/**
 * Giga Sketch: color picker at the pointer, canvas input action
 * "Giga Color Picker HUD", default Alt + Shift + right-drag.
 *
 * A saturation/brightness square with a hue strip to its right opens with the
 * pointer on the current foreground color. Moving over the square or the strip
 * changes the foreground color live; releasing keeps it. Releasing outside the
 * panel puts the old color back.
 */
class KRITAUI_EXPORT GigaColorHudAction : public KisAbstractInputAction
{
public:
    GigaColorHudAction();
    ~GigaColorHudAction() override;

    int priority() const override;
    void begin(int shortcut, QEvent *event) override;
    void end(QEvent *event) override;
    void inputEvent(QEvent *event) override;

    /// Layout in canvas-widget coordinates (for the self-test).
    QRectF squareRect() const { return m_square; }
    QRectF hueRect() const { return m_hue; }

private:
    void pick(const QPointF &widgetPos);
    void paintHud(class QPainter &p);

    QRectF m_panel;
    QRectF m_square;
    QRectF m_hue;
    float m_h {0.0f};
    float m_s {0.0f};
    float m_v {0.0f};
    QColor m_oldColor;
    KoColor m_oldKoColor;
    enum Grab { GrabNone, GrabSquare, GrabHue } m_grab {GrabNone};
    QPointer<GigaHudOverlay> m_overlay;
};

#endif // GIGA_CANVAS_HUD_H
