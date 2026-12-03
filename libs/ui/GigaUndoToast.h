/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_UNDO_TOAST_H
#define GIGA_UNDO_TOAST_H

#include <QLabel>
#include <QPointer>
#include <QTimer>

#include "kritaui_export.h"

class KisView;
class KisDocument;
class QGraphicsOpacityEffect;
class QVariantAnimation;

/**
 * Giga Sketch: a short pill at the top of the canvas after Undo / Redo:
 * "Undo: Brush Stroke", "Redo: Fill", "Nothing to undo". It fades out after
 * about a second, so you can tell whether Ctrl+Z did something (e.g. on a
 * hidden layer).
 *
 * KisMainWindow::undo()/redo() call request() *before* asking the stack, with
 * the command's name. The pill shows only when the stack's index really moves
 * (Krita can drop an undo while a stroke is busy, or perform it a little
 * later), so it never claims an undo that didn't happen. Undo from the
 * History panel shows nothing.
 *
 * One pill per view (child of the KisView, over its canvas, mouse-transparent).
 * Preference: General > Window "Undo/redo message" (config key gigaUndoToast),
 * default on.
 */
class KRITAUI_EXPORT GigaUndoToast : public QLabel
{
    Q_OBJECT
public:
    explicit GigaUndoToast(KisView *view);

    static bool enabled();
    static void setEnabled(bool on);

    /// Called by KisMainWindow before the undo/redo; the pill appears once
    /// the document's undo stack moves (or right away for "Nothing to ...").
    static void request(KisView *view, bool redo);

    static GigaUndoToast *of(KisView *view);

    /// Shows a text right away (also used for "Nothing to undo").
    void flash(const QString &text);

private Q_SLOTS:
    void slotIndexChanged(int index);

private:
    void expect(bool redo, const QString &commandText, int indexBefore);
    void reposition();

    QPointer<KisView> m_view;
    QGraphicsOpacityEffect *m_opacity {nullptr};
    QVariantAnimation *m_fade {nullptr};
    QTimer m_holdTimer;     ///< how long the pill stays before fading
    QTimer m_expireTimer;   ///< forget an expected undo that never happened
    bool m_expecting {false};
    bool m_expectRedo {false};
    int m_indexBefore {-1};
    QString m_expectedText;
};

#endif // GIGA_UNDO_TOAST_H
