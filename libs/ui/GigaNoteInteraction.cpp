/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaNoteInteraction.h"

#include <QApplication>
#include <QLineF>
#include <QMouseEvent>
#include <QTabletEvent>
#include <QVariantAnimation>
#include <algorithm>

#include <klocalizedstring.h>
#include <KoShapeMoveCommand.h>
#include <KoToolManager.h>

#include "GigaMotion.h"
#include "GigaNoteEditor.h"
#include "GigaNotesDecoration.h"
#include "KisDocument.h"
#include "KisReferenceImagesLayer.h"
#include "KisView.h"
#include "input/kis_input_manager.h"
#include "kis_canvas2.h"
#include "kis_config.h"
#include "kis_coordinates_converter.h"
#include "tool/kis_tool_paint.h"

namespace
{
const char *CONFIG_ANY_TOOL = "gigaNotesAnyTool";
const char *CONFIG_FADE = "gigaNotesFadeWhilePainting";
constexpr qreal FADED = 0.3;    ///< note opacity while painting
constexpr qreal DRAG_START = 4; ///< screen pixels before a press becomes a drag

int s_anyTool = -1; // -1 = not read yet
int s_fade = -1;

bool readFlag(int &cache, const char *key, bool defaultValue = true)
{
    if (cache < 0) {
        KisConfig cfg(true);
        cache = cfg.readEntry<bool>(key, defaultValue) ? 1 : 0;
    }
    return cache == 1;
}

void writeFlag(int &cache, const char *key, bool value)
{
    cache = value ? 1 : 0;
    KisConfig cfg(false);
    cfg.writeEntry<bool>(key, value);
}
} // namespace

/// Watches presses/releases application-wide for the fade; never eats one.
class GigaNoteFadeObserver : public QObject
{
public:
    explicit GigaNoteFadeObserver(GigaNoteInteraction *q)
        : QObject(q)
        , m_q(q)
    {
    }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::TabletPress:
        case QEvent::MouseButtonRelease:
        case QEvent::TabletRelease:
            if (qobject_cast<QWidget *>(watched)) m_q->observeForFade(watched, event);
            break;
        default:
            break;
        }
        return false;
    }

private:
    GigaNoteInteraction *m_q;
};

GigaNoteInteraction::GigaNoteInteraction(KisView *view)
    : QObject(view)
    , m_view(view)
{
    setObjectName(QStringLiteral("GigaNoteInteraction"));
}

GigaNoteInteraction::~GigaNoteInteraction()
{
    if (m_observer) qApp->removeEventFilter(m_observer);
}

bool GigaNoteInteraction::anyToolEnabled()
{
    return readFlag(s_anyTool, CONFIG_ANY_TOOL);
}

void GigaNoteInteraction::setAnyToolEnabled(bool enabled)
{
    writeFlag(s_anyTool, CONFIG_ANY_TOOL, enabled);
}

bool GigaNoteInteraction::fadeWhilePaintingEnabled()
{
    // Off by default (user, 2026-12-01: notes should stay solid)
    return readFlag(s_fade, CONFIG_FADE, false);
}

void GigaNoteInteraction::setFadeWhilePaintingEnabled(bool enabled)
{
    writeFlag(s_fade, CONFIG_FADE, enabled);
}

void GigaNoteInteraction::setActive(bool active)
{
    if (m_active == active || !m_view) return;
    m_active = active;
    KisInputManager *inputManager = m_view->globalInputManager();
    if (active) {
        // After the canvas controller (0), before the guides (100): notes
        // are drawn above the guides.
        if (inputManager) inputManager->attachPriorityEventFilter(this, 50);
        if (!m_observer) m_observer = new GigaNoteFadeObserver(this);
        qApp->installEventFilter(m_observer);
    } else {
        if (inputManager) inputManager->detachPriorityEventFilter(this);
        if (m_observer) qApp->removeEventFilter(m_observer);
        clearHover();
        if (m_resize.isActive()) m_resize.cancel();
        m_pressNote = nullptr;
        m_eatUntilRelease = false;
        if (m_painting) {
            m_painting = false;
            fadeTo(1.0);
        }
    }
}

KisCanvas2 *GigaNoteInteraction::canvas() const
{
    return m_view ? m_view->canvasBase() : nullptr;
}

bool GigaNoteInteraction::alive(GigaNote *note) const
{
    if (!note || !m_view || !m_view->document()) return false;
    KisSharedPtr<KisReferenceImagesLayer> layer = m_view->document()->referenceImagesLayer();
    return layer && layer->shapes().contains(note);
}

qreal GigaNoteInteraction::notesOpacity() const
{
    KisCanvas2 *c = canvas();
    if (!c) return 1.0;
    auto *decoration = dynamic_cast<GigaNotesDecoration *>(c->decoration(QStringLiteral("gigaNotesDecoration")).data());
    return decoration ? decoration->notesOpacity() : 1.0;
}

bool GigaNoteInteraction::worksNow() const
{
    return m_active && canvas() && anyToolEnabled() && GigaNote::notesShown()
        && KoToolManager::instance()->activeToolId() != QLatin1String("ToolReferenceImages")
        && !QApplication::activePopupWidget();
}

GigaNoteInteraction::Hit GigaNoteInteraction::hitAt(const QPointF &widgetPos) const
{
    Hit hit;
    KisCanvas2 *c = canvas();
    if (!c || !m_view->document()) return hit;
    KisSharedPtr<KisReferenceImagesLayer> layer = m_view->document()->referenceImagesLayer();
    if (!layer) return hit;
    QVector<GigaNote *> notes = GigaNote::notesOf(layer.data());
    if (notes.isEmpty()) return hit;
    // Topmost first.
    std::stable_sort(notes.begin(), notes.end(), [](GigaNote *a, GigaNote *b) { return a->zIndex() > b->zIndex(); });
    const QPointF doc = c->coordinatesConverter()->widgetToDocument(widgetPos);
    const qreal ppsp = GigaNoteActions::pointsPerScreenPixel(c);
    for (GigaNote *note : notes) {
        if (!note->isVisible()) continue;
        const QPointF local = note->absoluteTransformation().inverted().map(doc);
        const int part = note->partAt(local, ppsp, true);
        if (part != GigaNote::NoPart) {
            hit.note = note;
            hit.part = part;
            return hit;
        }
    }
    return hit;
}

void GigaNoteInteraction::setCanvasCursor(const QCursor &cursor)
{
    KisCanvas2 *c = canvas();
    if (!c || !c->canvasWidget()) return;
    QWidget *widget = c->canvasWidget();
    if (!m_cursorSwitched) {
        m_oldCursor = widget->cursor();
        m_cursorSwitched = true;
    }
    m_ourCursor = cursor;
    widget->setCursor(cursor);
}

void GigaNoteInteraction::restoreCanvasCursor()
{
    if (!m_cursorSwitched) return;
    m_cursorSwitched = false;
    KisCanvas2 *c = canvas();
    if (!c || !c->canvasWidget()) return;
    // Only if nobody (e.g. a tool switch) changed it meanwhile.
    if (c->canvasWidget()->cursor().shape() == m_ourCursor.shape()) c->canvasWidget()->setCursor(m_oldCursor);
}

void GigaNoteInteraction::suppressToolOutline(bool suppress)
{
    if (!suppress) {
        if (auto *tool = qobject_cast<KisToolPaint *>(m_suppressedTool.data())) tool->gigaSetOutlineSuppressed(false);
        m_suppressedTool.clear();
        return;
    }
    KisCanvas2 *c = canvas();
    if (!c) return;
    auto *tool = dynamic_cast<KisToolPaint *>(KoToolManager::instance()->toolById(c, KoToolManager::instance()->activeToolId()));
    if (tool == m_suppressedTool.data()) return;
    suppressToolOutline(false);
    if (tool) {
        tool->gigaSetOutlineSuppressed(true);
        m_suppressedTool = tool;
    }
}

void GigaNoteInteraction::setHovered(const Hit &hit)
{
    if (m_hovered != hit.note) {
        if (alive(m_hovered)) m_hovered->setHovered(false);
        m_hovered = hit.note;
        if (m_hovered) m_hovered->setHovered(true);
    }
    Qt::CursorShape shape = GigaNoteActions::cursorFor(hit.part);
    if (hit.part == GigaNote::BodyPart) shape = Qt::IBeamCursor; // a click types in it
    setCanvasCursor(QCursor(shape));
    suppressToolOutline(true);
}

void GigaNoteInteraction::clearHover()
{
    if (alive(m_hovered)) m_hovered->setHovered(false);
    m_hovered = nullptr;
    restoreCanvasCursor();
    suppressToolOutline(false);
}

bool GigaNoteInteraction::eventFilter(QObject *watched, QEvent *event)
{
    // Called by the input manager (priority filter) for the canvas widget.
    KisCanvas2 *c = canvas();
    if (!c || watched != c->canvasWidget()) return false;
    switch (event->type()) {
    case QEvent::Leave:
        if (!m_pressNote && !m_resize.isActive()) clearHover();
        return false;
    case QEvent::MouseMove:
    case QEvent::TabletMove:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    case QEvent::TabletPress:
    case QEvent::MouseButtonRelease:
    case QEvent::TabletRelease:
        return handlePointer(event);
    default:
        return false;
    }
}

bool GigaNoteInteraction::handlePointer(QEvent *event)
{
    KisCanvas2 *c = canvas();
    const QEvent::Type type = event->type();
    const bool press = type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick || type == QEvent::TabletPress;
    const bool move = type == QEvent::MouseMove || type == QEvent::TabletMove;
    const bool release = type == QEvent::MouseButtonRelease || type == QEvent::TabletRelease;
    auto *pointer = static_cast<QSinglePointEvent *>(event);
    const QPointF pos = pointer->position();
    auto eat = [event]() {
        event->accept(); // an accepted tablet event makes no mouse event
        return true;
    };

    // A press of ours runs until its release, whatever happens meanwhile.
    const bool ours = m_pressNote || m_resize.isActive() || m_eatUntilRelease;
    if (ours) {
        if (m_pressNote && !alive(m_pressNote)) m_pressNote = nullptr;
        if (move) {
            if (m_resize.isActive()) {
                m_resize.update(c->coordinatesConverter()->widgetToDocument(pos));
            } else if (m_pressNote) {
                if (!m_dragging && QLineF(pos, m_pressWidget).length() > DRAG_START) {
                    m_dragging = true;
                    setCanvasCursor(QCursor(Qt::ClosedHandCursor));
                }
                if (m_dragging) {
                    const QPointF doc = c->coordinatesConverter()->widgetToDocument(pos);
                    m_pressNote->update();
                    m_pressNote->setAbsolutePosition(m_startPosition + (doc - m_pressDoc), KoFlake::Center);
                    m_pressNote->update();
                }
            }
            return eat();
        }
        if (release) {
            if (pointer->button() != Qt::LeftButton) return eat();
            if (m_resize.isActive()) {
                m_resize.end(c);
            } else if (m_pressNote) {
                GigaNote *note = m_pressNote;
                if (m_dragging) {
                    QList<QPointF> before{m_startPosition};
                    QList<QPointF> after{note->absolutePosition(KoFlake::Center)};
                    auto *cmd = new KoShapeMoveCommand({note}, before, after, KoFlake::Center);
                    cmd->setText(kundo2_i18n("Move Note"));
                    c->addCommand(cmd);
                } else if (m_pressPart == GigaNote::StripPart) {
                    if (m_clickCount >= 2) {
                        const bool collapse = !note->isCollapsed();
                        GigaNoteActions::changeNotes(c, {note}, collapse ? kundo2_i18n("Collapse Note") : kundo2_i18n("Expand Note"),
                                                     [collapse](GigaNote::State &s) { s.collapsed = collapse; });
                    }
                } else {
                    // A click on the text: type in it, caret where you clicked.
                    clearHover();
                    const QPointF at = m_pressDoc;
                    m_pressNote = nullptr;
                    m_eatUntilRelease = false;
                    GigaNoteEditor::edit(c, note, false, &at);
                    return eat();
                }
            }
            m_pressNote = nullptr;
            m_dragging = false;
            m_eatUntilRelease = false;
            const Hit hit = hitAt(pos);
            if (hit.note) setHovered(hit);
            else clearHover();
            return eat();
        }
        return eat(); // other presses meanwhile
    }

    if (!worksNow()) {
        if (m_hovered || m_cursorSwitched) clearHover();
        return false;
    }

    if (move) {
        if (pointer->buttons() != Qt::NoButton) return false; // someone else's drag
        const Hit hit = hitAt(pos);
        if (!hit.note) {
            if (m_hovered || m_cursorSwitched) clearHover();
            return false;
        }
        // The note being typed in handles its own text area and grips.
        if (GigaNoteEditor::current() && GigaNoteEditor::current()->note() == hit.note && hit.part != GigaNote::StripPart) {
            return false;
        }
        setHovered(hit);
        return eat();
    }

    if (!press) return false;
    if (pointer->button() != Qt::LeftButton) return false;
    const Qt::KeyboardModifiers mods = pointer->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    if (mods != Qt::NoModifier) return false; // Shift+drag resize, Ctrl+click sample... stay the tool's
    const Hit hit = hitAt(pos);
    if (!hit.note) return false;
    if (GigaNoteEditor::current() && GigaNoteEditor::current()->note() == hit.note && hit.part != GigaNote::StripPart) {
        return false; // the editor has it
    }

    const bool quick = m_lastPress.isValid() && m_lastPress.elapsed() < QApplication::doubleClickInterval()
        && QLineF(pos, m_lastPressPos).length() < 6.0;
    m_clickCount = quick ? qMin(3, m_clickCount + 1) : 1;
    m_lastPress.start();
    m_lastPressPos = pos;

    const QPointF doc = c->coordinatesConverter()->widgetToDocument(pos);
    if (hit.part == GigaNote::RightEdge || hit.part == GigaNote::BottomEdge || hit.part == GigaNote::CornerGrip) {
        if (m_clickCount >= 2 && hit.part != GigaNote::RightEdge) {
            GigaNoteActions::fitHeightToText(c, hit.note);
            m_eatUntilRelease = true;
        } else {
            m_resize.begin(hit.note, hit.part, doc);
        }
        return eat();
    }
    m_pressNote = hit.note;
    m_pressPart = hit.part;
    m_pressWidget = pos;
    m_pressDoc = doc;
    m_startPosition = hit.note->absolutePosition(KoFlake::Center);
    m_dragging = false;
    return eat();
}

void GigaNoteInteraction::observeForFade(QObject *watched, QEvent *event)
{
    KisCanvas2 *c = canvas();
    if (!m_active || !c) return;
    auto *pointer = static_cast<QSinglePointEvent *>(event);
    const QEvent::Type type = event->type();
    if (type == QEvent::MouseButtonRelease || type == QEvent::TabletRelease) {
        // A release anywhere ends it (the pointer may leave the canvas).
        if (m_painting && pointer->button() == Qt::LeftButton) {
            m_painting = false;
            fadeTo(1.0);
        }
        return;
    }
    // A press on the canvas.
    if (m_painting || pointer->button() != Qt::LeftButton) return;
    if (watched != c->canvasWidget()) return;
    if (!fadeWhilePaintingEnabled() || !GigaNote::notesShown()) return;
    if (!m_view->document() || !m_view->document()->referenceImagesLayer()) return;
    if (GigaNote::notesOf(m_view->document()->referenceImagesLayer().data()).isEmpty()) return;
    if (!dynamic_cast<KisToolPaint *>(KoToolManager::instance()->toolById(c, KoToolManager::instance()->activeToolId()))) return;
    if (hitAt(pointer->position()).note) return; // a click on a note, not a stroke
    m_painting = true;
    fadeTo(FADED);
}

void GigaNoteInteraction::updateNotesArea()
{
    KisCanvas2 *c = canvas();
    if (!c || !m_view->document() || !m_view->document()->referenceImagesLayer()) return;
    QRectF area;
    for (GigaNote *note : GigaNote::notesOf(m_view->document()->referenceImagesLayer().data())) {
        if (note->isVisible()) area |= note->boundingRect();
    }
    if (!area.isEmpty()) c->updateCanvasDecorations(area.adjusted(-4, -4, 4, 4));
}

void GigaNoteInteraction::fadeTo(qreal opacity)
{
    KisCanvas2 *c = canvas();
    if (!c) return;
    auto *decoration = dynamic_cast<GigaNotesDecoration *>(c->decoration(QStringLiteral("gigaNotesDecoration")).data());
    if (!decoration) return;
    if (m_fade) m_fade->stop();
    if (!GigaMotion::enabled() || qFuzzyCompare(decoration->notesOpacity(), opacity)) {
        decoration->setNotesOpacity(opacity);
        updateNotesArea();
        return;
    }
    if (!m_fade) {
        m_fade = new QVariantAnimation(this);
        m_fade->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            KisCanvas2 *c = canvas();
            if (!c) return;
            if (auto *d = dynamic_cast<GigaNotesDecoration *>(c->decoration(QStringLiteral("gigaNotesDecoration")).data())) {
                d->setNotesOpacity(v.toReal());
                updateNotesArea();
            }
        });
    }
    m_fade->setStartValue(decoration->notesOpacity());
    m_fade->setEndValue(opacity);
    m_fade->setDuration(opacity < decoration->notesOpacity() ? 120 : 220);
    m_fade->start();
}
