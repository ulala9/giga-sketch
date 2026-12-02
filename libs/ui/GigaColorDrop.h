/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_COLOR_DROP_H
#define GIGA_COLOR_DROP_H

#include <QHash>
#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QTimer>

#include <functional>
#include <optional>

#include <KoColor.h>

#include "kritaui_export.h"

class KisView;
class QWidget;

/**
 * Giga Sketch: "color drop". Drag a color from a swatch (quick bar, Color
 * panel, the foreground/background button) onto the canvas and let go: the
 * area under the pointer on the current layer is flood-filled with it, like
 * the Fill tool (its threshold, grow, feather, anti-alias, reference layers
 * and selection settings), and the color becomes the foreground color.
 *
 * Keep the pointer still on the canvas for a moment before letting go: the
 * fill happens right away and moving left/right then lowers/raises the
 * threshold, refilling live (a pill shows the value). Let go to keep it;
 * Esc or the right button cancels (the fill is undone).
 *
 * The drag is not a Qt drag-and-drop: the source widget keeps the implicit
 * mouse grab from its press, and our event filter on it follows the moves.
 * Clicks on the swatches work as before (the drag starts only after the
 * pointer moved 8 px with the button down).
 *
 * Fills are ordinary undoable strokes ("Color Drop"). In threshold mode each
 * change undoes the previous fill (only when the image is idle and the top
 * undo step is still our fill) and fills again, so one undo step remains.
 * Preference: General > Tools "Color drop" (config key gigaColorDrop), default on.
 */
class KRITAUI_EXPORT GigaColorDrop : public QObject
{
    Q_OBJECT
public:
    static GigaColorDrop *instance();

    static bool enabled();
    static void setEnabled(bool on);

    /// Makes `source` a drag source. `colorAt(localPos)` gives the color under
    /// a press (invalid = nothing to drag there).
    using ColorAt = std::function<std::optional<KoColor>(const QPoint &)>;
    static void watch(QWidget *source, ColorAt colorAt);

    /// Fills like a drop at an image point (used by the drag; public for tests).
    /// Returns false when the current layer can't be filled.
    bool fillAt(KisView *view, const KoColor &color, const QPoint &imagePoint, int threshold);

    /// For the self-test: drives a drag without real mouse events.
    void testBegin(const KoColor &color);
    void testMove(const QPoint &globalPos);
    void testHoldNow();
    void testRelease(const QPoint &globalPos);
    void testCancel() { cancel(); }
    bool isDragging() const { return m_dragging; }
    /// A live threshold session is still settling (also after release).
    bool sessionActive() const { return m_session; }
    bool inThresholdMode() const { return m_thresholdMode; }
    int threshold() const { return m_threshold; }
    /// The tick that keeps the live refill going (also driven by the test).
    void tick();

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    GigaColorDrop();

    void beginDrag(const KoColor &color, QWidget *source);
    void moveTo(const QPoint &globalPos);
    void release(const QPoint &globalPos);
    void cancel();
    void endDrag();
    void enterThresholdMode();
    KisView *viewAt(const QPoint &globalPos, QPoint *imagePoint, bool *fillable) const;
    void endSession();
    void updateOverlay(const QPoint &globalPos);
    bool ourFillOnTop() const;

    QHash<QObject *, ColorAt> m_sources;

    // Current press / drag
    QPointer<QWidget> m_pressSource;
    QPoint m_pressGlobal;
    std::optional<KoColor> m_pressColor;
    bool m_dragging {false};
    KoColor m_color;
    QPointer<QWidget> m_overlay;
    QPoint m_lastGlobal;

    // Hold -> threshold mode
    QTimer m_holdTimer;
    QPoint m_holdAnchor;
    bool m_thresholdMode {false};
    bool m_session {false};       ///< threshold session (lives on after release until settled)
    bool m_cancelRequested {false};
    bool m_undone {false};        ///< our last fill was undone, refill when idle
    int m_waitTicks {0};
    QPointer<KisView> m_view;
    QPoint m_imagePoint;
    int m_baseThreshold {8};
    int m_threshold {8};       ///< wanted
    int m_filledThreshold {-1}; ///< what the fill on the canvas used (-1 = none)
    int m_indexBeforeFill {-1};
    QTimer m_tickTimer;
};

#endif // GIGA_COLOR_DROP_H
