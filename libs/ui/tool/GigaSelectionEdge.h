/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SELECTION_EDGE_H
#define GIGA_SELECTION_EDGE_H

#include <QCursor>
#include <QPointF>
#include <QScopedPointer>

#include "canvas/kis_canvas_decoration.h"
#include "kis_types.h"
#include "kritaui_export.h"

class KisCanvas2;

/**
 * Giga Sketch: feather a selection by dragging its edge, move it with a handle.
 *
 * Used by every selection tool (KisToolSelectBase):
 *  - Three small handles fade in near the bottom-right corner of the selection
 *    when the pointer comes close, left to right: menu (⋯), feather, move.
 *  - Clicking the menu handle opens the selection menu (the same one as a
 *    right-click with a selection tool, KisSelectionToolHelper).
 *  - Dragging the move handle moves the selection (Krita's normal move, done
 *    by the tool).
 *  - Dragging the feather handle to the right softens the edge, to the left
 *    sharpens it: the distance (image pixels) is the feather radius. Releasing
 *    applies Krita's own Gaussian feather once, in the background, as one undo
 *    step ("Feather Selection").
 *  - Optionally (preference, edgeMode()) dragging the marching ants themselves
 *    feathers too, pulling away from the edge to soften.
 *  - A second feather drag starts from the original hard edge (kept here),
 *    as long as the selection did not change in some other way since.
 *
 * The live preview never touches the image: a small copy of the hard edge
 * (about the size of the view) is blurred on the interface thread and drawn as
 * a dark tint outside the selection. Only the release changes the selection.
 *
 * One object per canvas, made on first use; it is also the canvas decoration
 * that draws the preview, the handle and the radius readout.
 * Interface thread only.
 */
class KRITAUI_EXPORT GigaSelectionEdge : public KisCanvasDecoration
{
    Q_OBJECT
public:
    enum Hit {
        HitNone,
        HitHandle,        ///< the move handle
        HitEdge,          ///< the marching ants (feather)
        HitFeatherHandle, ///< the feather handle
        HitMenuHandle,    ///< Giga Sketch: the "⋯" handle (click = selection menu)
    };

    /// Whether dragging the marching ants feathers (Preferences > General > Tools).
    enum EdgeMode {
        EdgeOff = 0,      ///< only the feather handle feathers (default)
        EdgeDrag = 1,     ///< a plain drag on the edge feathers too
        EdgeCtrlDrag = 2, ///< Ctrl + drag on the edge feathers too
    };

    /// The helper of `canvas`, created (and added as a decoration) on first use.
    static GigaSelectionEdge *forCanvas(KisCanvas2 *canvas);

    ~GigaSelectionEdge() override;

    /// What is under `imagePos` (image pixels). `edgeTolerance` is in screen
    /// pixels (at least minimumEdgeTolerance() is used).
    Hit hitTest(const QPointF &imagePos, Qt::KeyboardModifiers modifiers, qreal edgeTolerance) const;

    /// Pointer moved without a button: fades the handle in/out. Returns hitTest().
    Hit hover(const QPointF &imagePos, Qt::KeyboardModifiers modifiers, qreal edgeTolerance);

    /// The tool was switched off / the pointer left: hide the handle, drop a preview.
    void leave();

    /// Node to move when the handle is dragged (the selection's mask), or null.
    KisNodeSP selectionNodeForMove() const;
    /// While the tool moves the selection the handle stays fully visible.
    void setMoving(bool moving);

    /// `fromHandle`: dragged from the feather handle (right = softer) instead of the edge.
    bool beginFeather(const QPointF &imagePos, bool fromHandle = false);
    void continueFeather(const QPointF &imagePos);
    void endFeather();
    void cancelFeather();
    bool isFeathering() const;

    static QCursor featherCursor();

    /// Opens the selection menu under the menu handle (non-blocking).
    void openMenu();

    /// Preference (Preferences > General > Tools), config key gigaSelectionFeatherEdge.
    static EdgeMode edgeMode();
    static void setEdgeMode(EdgeMode mode);

    /// How far from the marching ants (screen pixels, each side) still counts as the edge.
    static qreal minimumEdgeTolerance();

    // For the self-test.
    int featherRadius() const;
    qreal handleOpacity() const;
    QPointF handleCenterInWidget() const;
    QPointF featherHandleCenterInWidget() const;
    QPointF menuHandleCenterInWidget() const;

protected:
    void drawDecoration(QPainter &gc, const QRectF &updateArea, const KisCoordinatesConverter *converter,
                        KisCanvas2 *canvas) override;

private:
    GigaSelectionEdge(KisCanvas2 *canvas);
    struct Private;
    QScopedPointer<Private> d;
};

#endif // GIGA_SELECTION_EDGE_H
