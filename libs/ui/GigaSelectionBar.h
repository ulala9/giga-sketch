/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SELECTION_BAR_H
#define GIGA_SELECTION_BAR_H

#include <QFrame>
#include <QPointer>
#include <QRect>
#include <QTimer>

#include "kritaui_export.h"

class KisView;
class QToolButton;

/**
 * Giga Sketch: a small floating bar under the selection (Photoshop habit), with
 * Fill, Erase, Copy to Layer, Feather, Invert, Transform and Deselect. The
 * buttons trigger Krita's own actions, so undo and settings are the usual ones.
 *
 * One bar per view (child of the KisView, placed over its canvas). Shown when
 * the image has a non-empty global selection; hidden while the pen or mouse is
 * down on the canvas, while the Transform tool is active, after its × button
 * (until the next new selection) and when Preferences > General > Tools
 * "Selection bar" is off. Follows pans, zooms and rotations.
 *
 * The selection's bounds are read on the interface thread only when the image
 * is idle (otherwise it tries again shortly), so it never waits on a stroke.
 */
class KRITAUI_EXPORT GigaSelectionBar : public QFrame
{
    Q_OBJECT
public:
    explicit GigaSelectionBar(KisView *view);
    ~GigaSelectionBar() override;

    /// Preference (config key gigaSelectionBar), default on.
    static bool enabled();
    static void setEnabled(bool on);

    /// For the self-test.
    QRect selectionBoundsInImage() const { return m_imageBounds; }
    QToolButton *button(const QString &actionName) const;
    void refreshNow();

    /// Watches the canvas widget's presses (public for the self-test).
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void slotSelectionChanged();
    void slotRecomputeBounds();
    void slotReposition();
    void slotToolChanged();

private:
    void trigger(const QString &actionName);
    void watchCanvasWidget();
    bool shouldShow() const;

    QPointer<KisView> m_view;
    QPointer<QWidget> m_watched;     ///< canvas widget with our event filter
    QTimer m_boundsTimer;            ///< debounces selection changes
    QTimer m_showTimer;              ///< shows the bar again after a stroke
    QRect m_imageBounds;             ///< selection bounds, image pixels (empty = none)
    bool m_pointerDown {false};
    bool m_dismissed {false};        ///< × pressed; reset by the next selection change
    bool m_transformTool {false};
};

#endif // GIGA_SELECTION_BAR_H
