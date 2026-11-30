/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_NOTE_EDITOR_H
#define GIGA_NOTE_EDITOR_H

#include <QCursor>
#include <QElapsedTimer>
#include <QPointer>
#include <QTextEdit>
#include <QTimer>

#include "GigaNote.h"
#include "GigaNoteActions.h"
#include "kritaui_export.h"

class KisCanvas2;
class KisDocument;

/**
 * Giga Sketch: typing into a sticky note.
 *
 * The editor is a QTextEdit (so typing, the keyboard shortcuts, undo while
 * typing and input methods all work as usual), but it never draws itself:
 * its document is laid out in note units exactly like the note's, and the
 * note draws it, with the caret and the selection (GigaNote::EditView). So
 * the text keeps its size and line breaks when editing starts and ends, at
 * any zoom or rotation. The widget itself is a 1x1 transparent child of the
 * canvas, kept at the caret (input method popups appear there).
 *
 * Mouse and pen on the note while editing (application-wide event filter,
 * before the tools see the event):
 *  - in the text area: place the caret, drag to select, double-click =
 *    word, triple-click = paragraph, Shift+click extends; right-click =
 *    Cut/Copy/Paste + formatting menu.
 *  - right edge / bottom edge / corner grip: resize (one undo step);
 *    double-click the bottom edge or grip = the height fits the text again.
 *  - the top strip: finishes typing and goes on to the tool (move it).
 *  - anywhere else: finishes typing (the click still goes where it was
 *    aimed). A middle-button press (panning) does not finish.
 * Esc and Ctrl+Enter finish too, and the whole edit is one undo step.
 * Losing the keyboard alone does not finish it (menus and window switches
 * move it); when the canvas grabs the keyboard back (it does so on every
 * click or wheel), the editor takes it back.
 *
 * While it has the keyboard, it takes every key (so B or E type letters
 * instead of switching tools), except Ctrl+S / Ctrl+Shift+S.
 *
 * Interface thread only.
 */
class KRITAUI_EXPORT GigaNoteEditor : public QTextEdit, public GigaNote::EditView
{
    Q_OBJECT
public:
    /// Opens the editor on note (finishing any other open one first).
    /// isNewNote: the note was just added; if it is still empty when the
    /// editor closes, it is removed (a normal remove step, never an undo).
    /// caretAt: document point to put the caret at (else: end of the text).
    static GigaNoteEditor *edit(KisCanvas2 *canvas, GigaNote *note, bool isNewNote = false,
                                const QPointF *caretAt = nullptr);
    /// The open editor, if any.
    static GigaNoteEditor *current();
    /// Closes the open editor (keeping the text).
    static void finishCurrent();

    GigaNote *note() const { return m_note; }

    /// Bold / italic / underline / strikethrough / bullet list toggles.
    void toggleBold();
    void toggleItalic();
    void toggleUnderline();
    void toggleStrikeOut();
    void toggleBulletList();

    // GigaNote::EditView
    QTextDocument *editDocument() const override;
    QTextCursor editCursor() const override;
    bool caretVisible() const override;
    void noteLayoutChanged() override;

    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

public Q_SLOTS:
    void finish();

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    GigaNoteEditor(KisCanvas2 *canvas, GigaNote *note, bool isNewNote);
    ~GigaNoteEditor() override;

    void textChangedLive();
    void caretMoved();
    void placeAtCaret();
    bool noteStillExists() const;
    /// Caret rectangle in this widget's coordinates.
    QRect caretWidgetRect() const;
    /// Text position under a canvas widget point.
    int textPositionAt(const QPointF &widgetPos) const;
    /// What part of the note is under a canvas widget point.
    int partAt(const QPointF &widgetPos) const;
    void setCanvasCursor(const QCursor &cursor);
    void restoreCanvasCursor();
    void showMenu(const QPoint &globalPos);

    QPointer<KisCanvas2> m_canvas;
    QPointer<KisDocument> m_document;
    GigaNote *m_note = nullptr;
    GigaNote::State m_before;
    bool m_isNewNote = false;
    bool m_finishing = false;
    bool m_keepEvenIfEmpty = false; ///< closed by a click on the note itself (to move/resize it)
    QElapsedTimer m_opened;

    // Caret blinking (the note draws the caret).
    QTimer m_blink;
    bool m_caretOn = true;

    // Pointer on the note.
    bool m_selecting = false;
    bool m_eatRelease = false;
    int m_clickCount = 0;
    QElapsedTimer m_lastPress;
    QPointF m_lastPressPos;
    GigaNoteActions::NoteResize m_resize;
    bool m_cursorSwitched = false;
    QCursor m_oldCursor;

    // Layout already applied to the document (see noteLayoutChanged()).
    bool m_syncing = false;
    int m_appliedTextSize = -1;
    qreal m_appliedWidth = -1.0;
};

#endif // GIGA_NOTE_EDITOR_H
