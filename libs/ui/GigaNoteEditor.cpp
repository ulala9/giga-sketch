/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaNoteEditor.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QLineF>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QMouseEvent>
#include <QTabletEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTimer>
#include <cstdio>

#include <klocalizedstring.h>
#include <kundo2stack.h>

#include "GigaNoteActions.h"
#include "KisDocument.h"
#include "KisReferenceImagesLayer.h"
#include "KisView.h"
#include "kis_canvas2.h"
#include "kis_coordinates_converter.h"

namespace
{
QPointer<GigaNoteEditor> s_current;

/// toHtml() of a copy of doc with the explicit sizes/colors removed.
QString cleanHtml(const QTextDocument *doc)
{
    QScopedPointer<QTextDocument> copy(doc->clone());
    GigaNote::normalizeFonts(copy.data());
    return copy->isEmpty() ? QString() : copy->toHtml();
}
} // namespace

GigaNoteEditor *GigaNoteEditor::edit(KisCanvas2 *canvas, GigaNote *note, bool isNewNote, const QPointF *caretAt)
{
    if (!canvas || !note || !canvas->canvasWidget()) return nullptr;
    if (s_current && s_current->m_note == note) return s_current;
    finishCurrent();
    GigaNoteEditor *editor = new GigaNoteEditor(canvas, note, isNewNote);
    s_current = editor;
    if (caretAt) {
        const QPointF widgetPos = canvas->coordinatesConverter()->documentToWidget(*caretAt);
        QTextCursor cursor = editor->textCursor();
        cursor.setPosition(editor->textPositionAt(widgetPos));
        editor->setTextCursor(cursor);
    }
    editor->show();
    editor->setFocus(Qt::OtherFocusReason);
    editor->placeAtCaret();
    return editor;
}

GigaNoteEditor *GigaNoteEditor::current()
{
    return s_current;
}

void GigaNoteEditor::finishCurrent()
{
    if (s_current) s_current->finish();
}

GigaNoteEditor::GigaNoteEditor(KisCanvas2 *canvas, GigaNote *note, bool isNewNote)
    : QTextEdit(canvas->canvasWidget())
    , m_canvas(canvas)
    , m_document(canvas->imageView() ? canvas->imageView()->document() : nullptr)
    , m_note(note)
    , m_before(note->state())
    , m_isNewNote(isNewNote)
{
    setObjectName(QStringLiteral("GigaNoteEditor"));
    // Never drawn and never clicked: the note draws the text, and the event
    // filter handles the pointer.
    setFrameStyle(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    viewport()->setAutoFillBackground(false);
    viewport()->setAttribute(Qt::WA_NoSystemBackground);
    setAcceptRichText(true);
    setTabChangesFocus(false);
    setLineWrapMode(QTextEdit::FixedPixelWidth);
    resize(1, 1);

    noteLayoutChanged(); // same font, wrap width, indents as the note
    if (!m_before.html.isEmpty()) {
        setHtml(m_before.html);
        GigaNote::normalizeFonts(document()); // the note's text size wins
    }
    document()->clearUndoRedoStacks();
    moveCursor(QTextCursor::End);

    note->setEditing(true);
    note->setEditView(this); // the note now draws our document

    connect(this, &QTextEdit::textChanged, this, &GigaNoteEditor::textChangedLive);
    connect(this, &QTextEdit::cursorPositionChanged, this, &GigaNoteEditor::caretMoved);
    connect(this, &QTextEdit::selectionChanged, this, &GigaNoteEditor::caretMoved);

    const int flash = QApplication::cursorFlashTime();
    if (flash > 0) {
        m_blink.setInterval(flash / 2);
        connect(&m_blink, &QTimer::timeout, this, [this]() {
            m_caretOn = !m_caretOn;
            if (noteStillExists()) m_note->update();
        });
        m_blink.start();
    }

    // Watch for clicks outside only once the click that opened us (e.g. the
    // Add Note placement click, which still travels up to the canvas's
    // parents) is fully handled. m_opened adds a short grace period for the
    // mouse press a pen tap produces after its tablet press.
    m_opened.start();
    QTimer::singleShot(0, this, [this]() {
        if (!m_finishing) qApp->installEventFilter(this);
    });
    // Pan, zoom, rotate: keep the (invisible) widget at the caret.
    connect(canvas, &KisCanvas2::sigCanvasStateChanged, this, &GigaNoteEditor::placeAtCaret);
}

GigaNoteEditor::~GigaNoteEditor()
{
    // Closed without finish() (e.g. the view went away): leave the note
    // drawable. Its text is already up to date.
    if (!m_finishing && noteStillExists()) {
        m_note->setEditView(nullptr);
        m_note->setEditing(false);
    }
}

bool GigaNoteEditor::noteStillExists() const
{
    if (!m_document || !m_note) return false;
    KisSharedPtr<KisReferenceImagesLayer> layer = m_document->referenceImagesLayer();
    return layer && layer->shapes().contains(m_note);
}

QTextDocument *GigaNoteEditor::editDocument() const
{
    return document();
}

QTextCursor GigaNoteEditor::editCursor() const
{
    return textCursor();
}

bool GigaNoteEditor::caretVisible() const
{
    return m_caretOn && hasFocus() && !m_finishing;
}

void GigaNoteEditor::noteLayoutChanged()
{
    if (m_syncing || !m_note) return;
    const int textSize = m_note->textSize();
    const qreal width = m_note->textWidthUnits();
    if (textSize == m_appliedTextSize && qFuzzyCompare(width, m_appliedWidth)) return;
    m_syncing = true;
    m_appliedTextSize = textSize;
    m_appliedWidth = width;
    // Note units, like the note: font in note-unit pixels, whole-unit wrap
    // width (QTextEdit wraps at whole pixels). The widget font must match,
    // or QTextEdit puts its own font back on a font change.
    GigaNote::setupDocument(document(), textSize, width);
    setFont(document()->defaultFont());
    GigaNote::setupDocument(document(), textSize, width);
    setLineWrapColumnOrWidth(qRound(width));
    m_syncing = false;
}

void GigaNoteEditor::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event); // the note draws the text
}

void GigaNoteEditor::focusInEvent(QFocusEvent *event)
{
    QTextEdit::focusInEvent(event);
    m_caretOn = true;
    if (m_blink.interval() > 0) m_blink.start();
    if (noteStillExists()) m_note->update();
}

void GigaNoteEditor::focusOutEvent(QFocusEvent *event)
{
    QTextEdit::focusOutEvent(event);
    if (noteStillExists()) m_note->update(); // hide the caret
    if (m_finishing) return;
    // The canvas grabs the keyboard on every click and wheel step (Krita's
    // input manager), e.g. on the release of the double-click that opened
    // us. A click outside finishes us anyway, so take it back.
    QTimer::singleShot(0, this, [this]() {
        if (!m_finishing && isVisible() && QApplication::focusWidget() == parentWidget()) {
            setFocus(Qt::OtherFocusReason);
        }
    });
}

QRect GigaNoteEditor::caretWidgetRect() const
{
    if (!m_canvas || !noteStillExists()) return QRect();
    const QRectF caret = GigaNote::caretRect(document(), textCursor());
    const qreal s = m_note->contentScale();
    const QPointF origin = m_note->textRect().topLeft();
    const QTransform toWidget = m_note->absoluteTransformation() * m_canvas->coordinatesConverter()->documentToWidgetTransform();
    const QRectF inShape(origin + caret.topLeft() * s, QSizeF(qMax<qreal>(1.0, caret.width() * s), caret.height() * s));
    return toWidget.mapRect(inShape).toAlignedRect().translated(-pos());
}

void GigaNoteEditor::placeAtCaret()
{
    if (!m_canvas || !noteStillExists()) return;
    const QRect r = caretWidgetRect().translated(pos());
    move(r.topLeft());
}

QVariant GigaNoteEditor::inputMethodQuery(Qt::InputMethodQuery query) const
{
    if (query == Qt::ImCursorRectangle || query == Qt::ImAnchorRectangle) return caretWidgetRect();
    return QTextEdit::inputMethodQuery(query);
}

void GigaNoteEditor::textChangedLive()
{
    if (!noteStillExists()) return;
    // The note follows the typing, so its box grows with the text.
    m_note->update();
    m_note->setHtml(cleanHtml(document()));
    m_note->update();
    placeAtCaret();
}

void GigaNoteEditor::caretMoved()
{
    m_caretOn = true;
    if (m_blink.interval() > 0) m_blink.start(); // restart: solid while moving
    if (noteStillExists()) m_note->update();
    placeAtCaret();
}

int GigaNoteEditor::textPositionAt(const QPointF &widgetPos) const
{
    if (!m_canvas || !noteStillExists()) return textCursor().position();
    const QPointF doc = m_canvas->coordinatesConverter()->widgetToDocument(widgetPos);
    const QPointF local = m_note->absoluteTransformation().inverted().map(doc);
    const int pos = document()->documentLayout()->hitTest(m_note->textPointAt(local), Qt::FuzzyHit);
    if (pos >= 0) return pos;
    QTextCursor end(document());
    end.movePosition(QTextCursor::End);
    return end.position();
}

int GigaNoteEditor::partAt(const QPointF &widgetPos) const
{
    if (!m_canvas || !noteStillExists()) return GigaNote::NoPart;
    const QPointF doc = m_canvas->coordinatesConverter()->widgetToDocument(widgetPos);
    const QPointF local = m_note->absoluteTransformation().inverted().map(doc);
    return m_note->partAt(local, GigaNoteActions::pointsPerScreenPixel(m_canvas));
}

void GigaNoteEditor::setCanvasCursor(const QCursor &cursor)
{
    QWidget *canvasWidget = parentWidget();
    if (!canvasWidget) return;
    if (!m_cursorSwitched) {
        m_oldCursor = canvasWidget->cursor();
        m_cursorSwitched = true;
    }
    canvasWidget->setCursor(cursor);
}

void GigaNoteEditor::restoreCanvasCursor()
{
    if (!m_cursorSwitched) return;
    m_cursorSwitched = false;
    if (QWidget *canvasWidget = parentWidget()) canvasWidget->setCursor(m_oldCursor);
}

void GigaNoteEditor::finish()
{
    if (m_finishing) return;
    if (qEnvironmentVariableIsSet("GIGA_NOTE_TRACE")) fprintf(stderr, "GIGA_SELFTEST INFO editor finish()\n");
    m_finishing = true;
    if (s_current == this) s_current = nullptr;
    m_blink.stop();
    if (m_resize.isActive()) m_resize.end(m_canvas);
    restoreCanvasCursor();

    if (noteStillExists()) {
        m_note->setHtml(cleanHtml(document()));
        m_note->setEditView(nullptr);
        m_note->setEditing(false);
        m_note->update();
        const GigaNote::State after = m_note->state();

        if (m_isNewNote && m_note->isEmpty() && !m_keepEvenIfEmpty && m_canvas) {
            // Nothing typed into a new note: remove it. A normal remove
            // command, NOT undoStack()->undo(): the document's undo waits
            // (processing events, ignoring input) until the image is idle,
            // which froze the app on a big file right after the first note
            // had created the reference layer.
            if (KisSharedPtr<KisReferenceImagesLayer> layer = m_document->referenceImagesLayer()) {
                m_canvas->addCommand(layer->removeReferenceImages(m_document, {m_note}));
            }
        } else if (!(after == m_before) && m_canvas) {
            auto *cmd = new GigaNote::StateCommand(kundo2_i18n("Edit Note"), {m_note}, {m_before}, {after});
            cmd->setSkipFirstRedo(true); // already applied while typing
            m_canvas->addCommand(cmd);
        }
    }

    qApp->removeEventFilter(this);
    QWidget *canvasWidget = parentWidget();
    hide();
    deleteLater();
    if (canvasWidget) canvasWidget->setFocus(Qt::OtherFocusReason);
}

bool GigaNoteEditor::event(QEvent *event)
{
    if (event->type() == QEvent::ShortcutOverride) {
        // Take every key while typing (B, E, Space... must not switch tools
        // or pan), but let saving through.
        QKeyEvent *key = static_cast<QKeyEvent *>(event);
        if (!key->matches(QKeySequence::Save) && !key->matches(QKeySequence::SaveAs)) {
            event->accept();
            return true;
        }
    }
    return QTextEdit::event(event);
}

void GigaNoteEditor::keyPressEvent(QKeyEvent *event)
{
    const Qt::KeyboardModifiers mods = event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier);
    const bool ctrl = mods == Qt::ControlModifier;
    const bool ctrlShift = mods == (Qt::ControlModifier | Qt::ShiftModifier);

    if (event->key() == Qt::Key_Escape
        || (ctrl && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter))) {
        event->accept();
        finish();
        return;
    }
    if (ctrl && event->key() == Qt::Key_B) { toggleBold(); return; }
    if (ctrl && event->key() == Qt::Key_I) { toggleItalic(); return; }
    if (ctrl && event->key() == Qt::Key_U) { toggleUnderline(); return; }
    if (ctrlShift && event->key() == Qt::Key_X) { toggleStrikeOut(); return; }
    if (ctrlShift && (event->key() == Qt::Key_L || event->key() == Qt::Key_8 || event->key() == Qt::Key_Asterisk)) {
        toggleBulletList();
        return;
    }
    QTextEdit::keyPressEvent(event);
}

bool GigaNoteEditor::eventFilter(QObject *watched, QEvent *event)
{
    // Application-wide: the pointer on our note edits the text or resizes
    // the note; a click anywhere else finishes typing (the click itself
    // still goes where it was aimed).
    if (m_finishing) return false;
    const QEvent::Type type = event->type();
    const bool press = type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick || type == QEvent::TabletPress;
    const bool move = type == QEvent::MouseMove || type == QEvent::TabletMove;
    const bool release = type == QEvent::MouseButtonRelease || type == QEvent::TabletRelease;
    if (!press && !move && !release) return false;
    QWidget *widget = qobject_cast<QWidget *>(watched);
    if (!widget) return false; // the same event also arrives for its QWindow
    auto *pointer = static_cast<QSinglePointEvent *>(event);
    const bool onCanvas = widget == parentWidget();
    const QPointF pos = pointer->position();
    auto eat = [event]() {
        event->accept(); // an accepted tablet event makes no mouse event
        return true;
    };

    if (move) {
        if (!onCanvas) return false;
        if (m_resize.isActive()) {
            m_resize.update(m_canvas->coordinatesConverter()->widgetToDocument(pos));
            return eat();
        }
        if (m_selecting) {
            QTextCursor cursor = textCursor();
            cursor.setPosition(textPositionAt(pos), QTextCursor::KeepAnchor);
            setTextCursor(cursor);
            return eat();
        }
        if (pointer->buttons() != Qt::NoButton) return false; // someone else's drag
        const int part = partAt(pos);
        if (part == GigaNote::BodyPart) {
            setCanvasCursor(Qt::IBeamCursor);
            return eat();
        }
        if (part == GigaNote::RightEdge || part == GigaNote::BottomEdge || part == GigaNote::CornerGrip) {
            setCanvasCursor(GigaNoteActions::cursorFor(part));
            return eat();
        }
        restoreCanvasCursor(); // the strip and outside: the tool's own cursor
        return false;
    }

    if (release) {
        if (!onCanvas) return false;
        if (m_eatRelease) {
            m_eatRelease = false;
            return eat();
        }
        if (m_resize.isActive()) {
            m_resize.end(m_canvas);
            placeAtCaret();
            return eat();
        }
        if (m_selecting) {
            m_selecting = false;
            return eat();
        }
        return false;
    }

    // A press.
    m_eatRelease = false;
    if (pointer->button() == Qt::MiddleButton) return false; // panning
    if (widget == this || isAncestorOf(widget)) return false;
    if (QApplication::activePopupWidget()) return false; // our right-click menu

    if (onCanvas && m_canvas && noteStillExists()) {
        const int part = partAt(pos);
        const Qt::KeyboardModifiers mods = pointer->modifiers();
        if (pointer->button() == Qt::LeftButton) {
            // Click counting for double/triple clicks (a pen sends no
            // double-click events of its own).
            const bool quick = m_lastPress.isValid() && m_lastPress.elapsed() < QApplication::doubleClickInterval()
                && QLineF(pos, m_lastPressPos).length() < 6.0;
            m_clickCount = quick ? qMin(3, m_clickCount + 1) : 1;
            m_lastPress.start();
            m_lastPressPos = pos;

            if (part == GigaNote::RightEdge || part == GigaNote::BottomEdge || part == GigaNote::CornerGrip) {
                if (m_clickCount >= 2 && part != GigaNote::RightEdge) {
                    GigaNoteActions::fitHeightToText(m_canvas, m_note);
                    m_eatRelease = true;
                } else {
                    m_resize.begin(m_note, part, m_canvas->coordinatesConverter()->widgetToDocument(pos));
                }
                return eat();
            }
            if (part == GigaNote::BodyPart) {
                QTextCursor cursor = textCursor();
                const int at = textPositionAt(pos);
                if (m_clickCount == 2) {
                    cursor.setPosition(at);
                    cursor.select(QTextCursor::WordUnderCursor);
                } else if (m_clickCount >= 3) {
                    cursor.setPosition(at);
                    cursor.movePosition(QTextCursor::StartOfBlock);
                    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                } else {
                    cursor.setPosition(at, (mods & Qt::ShiftModifier) ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
                }
                setTextCursor(cursor);
                m_selecting = m_clickCount == 1;
                if (!m_selecting) m_eatRelease = true;
                if (!hasFocus()) setFocus(Qt::MouseFocusReason);
                return eat();
            }
        } else if (pointer->button() == Qt::RightButton
                   && (part == GigaNote::BodyPart || part == GigaNote::StripPart)) {
            if (part == GigaNote::BodyPart && !textCursor().hasSelection()) {
                QTextCursor cursor = textCursor();
                cursor.setPosition(textPositionAt(pos));
                setTextCursor(cursor);
            }
            const QPoint global = widget->mapToGlobal(pos.toPoint());
            m_eatRelease = true;
            QTimer::singleShot(0, this, [this, global]() {
                if (!m_finishing) showMenu(global);
            });
            return eat();
        }
    }

    if (m_opened.elapsed() < 250) return false; // the press that opened us

    // A click on the note's strip (or its edges just outside it) means
    // "move or resize it": finish typing but keep the note, even if it is
    // still empty. The click goes on to the tool as usual.
    if (onCanvas && m_canvas && noteStillExists()) {
        const QPointF doc = m_canvas->coordinatesConverter()->widgetToDocument(pos);
        const QPointF local = m_note->absoluteTransformation().inverted().map(doc);
        const qreal margin = 14.0 * GigaNoteActions::pointsPerScreenPixel(m_canvas);
        if (QRectF(QPointF(), m_note->size()).adjusted(-margin, -margin, margin, margin).contains(local)) {
            m_keepEvenIfEmpty = true;
        }
    }
    if (qEnvironmentVariableIsSet("GIGA_NOTE_TRACE")) {
        fprintf(stderr, "GIGA_SELFTEST INFO editor closed by press on %s (%s) type %d\n",
                watched->metaObject()->className(), qPrintable(watched->objectName()), int(type));
    }
    QTimer::singleShot(0, this, &GigaNoteEditor::finish);
    return false;
}

void GigaNoteEditor::contextMenuEvent(QContextMenuEvent *event)
{
    showMenu(event->globalPos());
}

void GigaNoteEditor::showMenu(const QPoint &globalPos)
{
    QPointer<GigaNoteEditor> self(this);
    QScopedPointer<QMenu> menu(createStandardContextMenu());
    menu->addSeparator();
    const QTextCharFormat format = currentCharFormat();
    auto addToggle = [&](const QString &text, const QKeySequence &keys, bool checked, void (GigaNoteEditor::*slot)()) {
        QAction *action = menu->addAction(text);
        action->setShortcut(keys);
        action->setCheckable(true);
        action->setChecked(checked);
        connect(action, &QAction::triggered, this, slot);
    };
    addToggle(i18n("Bold"), QKeySequence(Qt::CTRL | Qt::Key_B), format.fontWeight() > QFont::Normal, &GigaNoteEditor::toggleBold);
    addToggle(i18n("Italic"), QKeySequence(Qt::CTRL | Qt::Key_I), format.fontItalic(), &GigaNoteEditor::toggleItalic);
    addToggle(i18n("Underline"), QKeySequence(Qt::CTRL | Qt::Key_U), format.fontUnderline(), &GigaNoteEditor::toggleUnderline);
    addToggle(i18n("Strikethrough"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_X), format.fontStrikeOut(),
              &GigaNoteEditor::toggleStrikeOut);
    addToggle(i18n("Bullet List"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L), textCursor().currentList() != nullptr,
              &GigaNoteEditor::toggleBulletList);
    if (m_note && m_note->minHeightUnits() > 0.0) {
        QAction *fit = menu->addAction(i18n("Fit Height to Text"));
        connect(fit, &QAction::triggered, this, [this]() {
            if (noteStillExists()) GigaNoteActions::fitHeightToText(m_canvas, m_note);
        });
    }
    menu->addSeparator();
    QAction *done = menu->addAction(i18n("Done"));
    done->setShortcut(QKeySequence(Qt::Key_Escape));
    connect(done, &QAction::triggered, this, &GigaNoteEditor::finish, Qt::QueuedConnection);
    menu->exec(globalPos);
    if (self && !m_finishing) setFocus(Qt::PopupFocusReason);
}

void GigaNoteEditor::toggleBold()
{
    QTextCharFormat format;
    format.setFontWeight(currentCharFormat().fontWeight() > QFont::Normal ? QFont::Normal : QFont::Bold);
    mergeCurrentCharFormat(format);
}

void GigaNoteEditor::toggleItalic()
{
    QTextCharFormat format;
    format.setFontItalic(!currentCharFormat().fontItalic());
    mergeCurrentCharFormat(format);
}

void GigaNoteEditor::toggleUnderline()
{
    QTextCharFormat format;
    format.setFontUnderline(!currentCharFormat().fontUnderline());
    mergeCurrentCharFormat(format);
}

void GigaNoteEditor::toggleStrikeOut()
{
    QTextCharFormat format;
    format.setFontStrikeOut(!currentCharFormat().fontStrikeOut());
    mergeCurrentCharFormat(format);
}

void GigaNoteEditor::toggleBulletList()
{
    QTextCursor cursor = textCursor();
    cursor.beginEditBlock();
    if (QTextList *list = cursor.currentList()) {
        // Take the selected lines out of the list.
        const int start = qMin(cursor.anchor(), cursor.position());
        const int end = qMax(cursor.anchor(), cursor.position());
        for (QTextBlock block = document()->findBlock(start); block.isValid() && block.position() <= end;
             block = block.next()) {
            if (block.textList() == list) list->remove(block);
            QTextCursor blockCursor(block);
            QTextBlockFormat format = block.blockFormat();
            format.setIndent(0);
            blockCursor.setBlockFormat(format);
        }
    } else {
        cursor.createList(QTextListFormat::ListDisc);
    }
    cursor.endEditBlock();
}
