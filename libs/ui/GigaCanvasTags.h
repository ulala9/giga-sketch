/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_CANVAS_TAGS_H
#define GIGA_CANVAS_TAGS_H

#include <QPointer>
#include <QTimer>
#include <QWidget>

#include "kritaui_export.h"

class KisView;
class QToolButton;

/**
 * Giga Sketch: small tags in the canvas's top-left corner that say how the view
 * differs from the plain picture, so a flipped or rotated canvas is never
 * forgotten:
 *   - "Grayscale"  (View > Grayscale View)
 *   - "Mirrored"   (View > Mirror View, also a vertical flip)
 *   - a compass with the angle when the canvas is rotated
 *   - "Soft Proof" (View > Soft Proofing)
 * Clicking a tag turns that state off (the compass resets the rotation).
 *
 * One row per view, a child of the KisView placed over its canvas. Only the
 * tags themselves take the mouse; the rest of the row doesn't exist (the
 * widget is exactly as big as its tags), so painting next to them works.
 * Preference: Preferences > Display "Canvas state tags" (config key
 * gigaCanvasTags), default on. The Grayscale tag shows even when it is off,
 * as it did before.
 */
class KRITAUI_EXPORT GigaCanvasTags : public QWidget
{
    Q_OBJECT
public:
    explicit GigaCanvasTags(KisView *view);

    static bool enabled();
    static void setEnabled(bool on);

    /// The row of the given view (nullptr if none).
    static GigaCanvasTags *of(KisView *view);
    /// Re-reads the view's state now (also called by GigaGrayscaleView).
    void refresh();

    /// For the self-test: the tag's button, or nullptr when it isn't shown.
    QToolButton *tag(const QString &id) const;
    /// Text of the shown tags, in order ("Grayscale", "Mirrored", "15°", ...).
    QStringList shownTags() const;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void scheduleRefresh();
    void connectActions();
    void watchCanvasWidget();
    void reposition();
    void clicked(const QString &id);
    QToolButton *makeTag(const QString &id, const QString &toolTip);

    QPointer<KisView> m_view;
    QPointer<QWidget> m_watched;
    QTimer m_refreshTimer;
    bool m_actionsConnected {false};
    qreal m_rotation {0.0};
};

#endif // GIGA_CANVAS_TAGS_H
