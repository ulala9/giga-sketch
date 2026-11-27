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
 *  - Hovering the marching ants shows a feather cursor. Press and pull away
 *    from the edge: the distance is the feather radius in image pixels (pull
 *    back to soften less). Releasing applies Krita's own Gaussian feather once,
 *    in the background, as one undo step ("Feather Selection").
 *  - Dragging the edge again starts from the original hard edge (kept here),
 *    as long as the selection did not change in some other way since.
 *  - A small move handle fades in near the bottom-right corner of the
 *    selection when the pointer comes close; dragging it moves the selection
 *    (Krita's normal move, done by the tool).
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
        HitHandle, ///< the move handle
        HitEdge,   ///< the marching ants (feather)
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

    bool beginFeather(const QPointF &imagePos);
    void continueFeather(const QPointF &imagePos);
    void endFeather();
    void cancelFeather();
    bool isFeathering() const;

    static QCursor featherCursor();

    /// Preference (Preferences > General > Tools): feather only with Ctrl held
    /// on the edge. Off = a plain drag on the edge feathers. Config key
    /// gigaSelectionFeatherCtrl.
    static bool featherNeedsCtrl();
    static void setFeatherNeedsCtrl(bool value);

    /// How far from the marching ants (screen pixels, each side) still counts as the edge.
    static qreal minimumEdgeTolerance();

    // For the self-test.
    int featherRadius() const;
    qreal handleOpacity() const;
    QPointF handleCenterInWidget() const;

protected:
    void drawDecoration(QPainter &gc, const QRectF &updateArea, const KisCoordinatesConverter *converter,
                        KisCanvas2 *canvas) override;

private:
    GigaSelectionEdge(KisCanvas2 *canvas);
    struct Private;
    QScopedPointer<Private> d;
};

#endif // GIGA_SELECTION_EDGE_H
