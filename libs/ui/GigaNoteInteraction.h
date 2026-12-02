/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_NOTE_INTERACTION_H
#define GIGA_NOTE_INTERACTION_H

#include <QCursor>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QPointF>

#include "GigaNote.h"
#include "GigaNoteActions.h"
#include "kritaui_export.h"

class QVariantAnimation;
class KisView;
class KisCanvas2;

/**
 * Giga Sketch: sticky notes work from every tool, not only from the
 * Reference Images tool.
 *
 * One per view. While the view is current it sits in the input manager's
 * priority filters (like the guides), so it sees a click before the tool:
 *  - hover a note: the note shows its grip and an outline, the cursor
 *    changes (the brush outline hides: the click is the note's, not the
 *    brush's);
 *  - click the note = type in it (caret where you clicked);
 *  - drag it (strip or body) = move it (one undo step);
 *  - drag the right edge / bottom edge / corner grip = resize;
 *    double-click the bottom edge or grip = height fits the text;
 *  - double-click the strip = collapse/expand.
 * Clicks with a modifier (Shift, Ctrl, Alt), other buttons, and anything
 * while the input manager runs a shortcut (Space+drag pan, a stroke...)
 * go to the tool as usual. The Reference Images tool keeps its own way of
 * handling notes (selection, handles, multi-select).
 *
 * It also fades the notes while you paint (a press with a paint tool that
 * is not on a note), so they don't hide the stroke you are making.
 *
 * Preferences > General > Tools: "Sticky notes" (every tool / only the
 * Reference Images tool) and "Fade notes while painting" (KisConfig keys
 * gigaNotesAnyTool (on by default), gigaNotesFadeWhilePainting (off by default)).
 *
 * Interface thread only; it never touches image data.
 */
class KRITAUI_EXPORT GigaNoteInteraction : public QObject
{
    Q_OBJECT
public:
    explicit GigaNoteInteraction(KisView *view);
    ~GigaNoteInteraction() override;

    /// The view became current / stopped being current.
    void setActive(bool active);

    static bool anyToolEnabled();
    static void setAnyToolEnabled(bool enabled);
    static bool fadeWhilePaintingEnabled();
    static void setFadeWhilePaintingEnabled(bool enabled);

    /// For self-tests.
    qreal notesOpacity() const;
    GigaNote *hoveredNote() const { return m_hovered; }

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Hit {
        GigaNote *note = nullptr;
        int part = GigaNote::NoPart;
    };
    KisCanvas2 *canvas() const;
    bool worksNow() const;
    Hit hitAt(const QPointF &widgetPos) const;
    void setHovered(const Hit &hit);
    void clearHover();
    void setCanvasCursor(const QCursor &cursor);
    void restoreCanvasCursor();
    void suppressToolOutline(bool suppress);
    bool handlePointer(QEvent *event);
    void observeForFade(QObject *watched, QEvent *event);
    void fadeTo(qreal opacity);
    void updateNotesArea();
    bool alive(GigaNote *note) const;

    friend class GigaNoteFadeObserver;

    QPointer<KisView> m_view;
    bool m_active = false;

    GigaNote *m_hovered = nullptr;
    bool m_cursorSwitched = false;
    QCursor m_oldCursor;
    QCursor m_ourCursor;
    QPointer<QObject> m_suppressedTool; ///< paint tool whose outline we hid

    // A press that is ours, until its release.
    GigaNote *m_pressNote = nullptr;
    int m_pressPart = GigaNote::NoPart;
    QPointF m_pressWidget;
    QPointF m_pressDoc;
    QPointF m_startPosition;
    bool m_dragging = false;
    bool m_eatUntilRelease = false;
    GigaNoteActions::NoteResize m_resize;
    int m_clickCount = 0;
    QElapsedTimer m_lastPress;
    QPointF m_lastPressPos;

    // Fade while painting (m_observer: application-wide filter, only watches).
    QObject *m_observer = nullptr;
    bool m_painting = false;
    QVariantAnimation *m_fade = nullptr;
};

#endif // GIGA_NOTE_INTERACTION_H
