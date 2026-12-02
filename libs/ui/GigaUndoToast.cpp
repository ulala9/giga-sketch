/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaUndoToast.h"

#include <QGraphicsOpacityEffect>
#include <QVariantAnimation>

#include <klocalizedstring.h>
#include <kundo2stack.h>

#include "GigaMotion.h"
#include "KisDocument.h"
#include "KisView.h"
#include "kis_canvas2.h"
#include "kis_config.h"

namespace
{
const char kConfigKey[] = "gigaUndoToast";
const char kObjectName[] = "GigaUndoToast";
constexpr int kTop = 14;        ///< px below the canvas's top edge
constexpr int kHoldMs = 900;    ///< fully visible
constexpr int kFadeMs = 280;    ///< fade out
constexpr int kExpireMs = 4000; ///< an undo waiting for a busy stroke
} // namespace

bool GigaUndoToast::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaUndoToast::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaUndoToast *GigaUndoToast::of(KisView *view)
{
    return view ? view->findChild<GigaUndoToast *>(QLatin1String(kObjectName), Qt::FindDirectChildrenOnly) : nullptr;
}

GigaUndoToast::GigaUndoToast(KisView *view)
    : QLabel(view)
    , m_view(view)
{
    setObjectName(QLatin1String(kObjectName));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAlignment(Qt::AlignCenter);
    setStyleSheet(QStringLiteral(
        "#GigaUndoToast { color: #f0f0f0; background: rgba(28, 28, 30, 225); border: 1px solid rgba(255, 255, 255, 35);"
        " border-radius: 13px; padding: 4px 14px; font-size: 12px; }"));
    m_opacity = new QGraphicsOpacityEffect(this);
    m_opacity->setOpacity(1.0);
    setGraphicsEffect(m_opacity);
    hide();

    m_fade = new QVariantAnimation(this);
    m_fade->setStartValue(1.0);
    m_fade->setEndValue(0.0);
    m_fade->setDuration(kFadeMs);
    m_fade->setEasingCurve(QEasingCurve::InQuad);
    connect(m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { m_opacity->setOpacity(v.toReal()); });
    connect(m_fade, &QVariantAnimation::finished, this, &QWidget::hide);

    m_holdTimer.setSingleShot(true);
    connect(&m_holdTimer, &QTimer::timeout, this, [this]() {
        if (GigaMotion::enabled()) {
            m_fade->start();
        } else {
            hide();
        }
    });
    m_expireTimer.setSingleShot(true);
    m_expireTimer.setInterval(kExpireMs);
    connect(&m_expireTimer, &QTimer::timeout, this, [this]() { m_expecting = false; });

    if (view->document() && view->document()->undoStack()) {
        connect(view->document()->undoStack(), &KUndo2QStack::indexChanged, this, &GigaUndoToast::slotIndexChanged);
    }
}

void GigaUndoToast::request(KisView *view, bool redo)
{
    if (!view || !enabled()) return;
    GigaUndoToast *toast = of(view);
    KisDocument *doc = view->document();
    if (!toast || !doc || !doc->undoStack()) return;
    KUndo2Stack *stack = doc->undoStack();
    if (redo ? !stack->canRedo() : !stack->canUndo()) {
        toast->flash(redo ? i18nc("canvas message", "Nothing to redo") : i18nc("canvas message", "Nothing to undo"));
        return;
    }
    toast->expect(redo, redo ? stack->redoText() : stack->undoText(), stack->index());
}

void GigaUndoToast::expect(bool redo, const QString &commandText, int indexBefore)
{
    // A second Ctrl+Z before the first one landed (busy stroke) keeps the
    // first expectation: its index is the one the stack will move away from.
    if (m_expecting && m_expectRedo == redo && m_expireTimer.isActive()) return;
    m_expecting = true;
    m_expectRedo = redo;
    m_indexBefore = indexBefore;
    m_expectedText = commandText;
    m_expireTimer.start();
}

void GigaUndoToast::slotIndexChanged(int index)
{
    if (!m_expecting) return;
    // Undo lowers the index, redo raises it. A new command (a stroke) also
    // raises it, so check the direction against the expectation.
    const bool moved = m_expectRedo ? index > m_indexBefore : index < m_indexBefore;
    if (!moved) return;
    m_expecting = false;
    m_expireTimer.stop();
    const QString name = m_expectedText.trimmed();
    if (m_expectRedo) {
        flash(name.isEmpty() ? i18nc("canvas message", "Redo") : i18nc("canvas message, %1 = action name", "Redo: %1", name));
    } else {
        flash(name.isEmpty() ? i18nc("canvas message", "Undo") : i18nc("canvas message, %1 = action name", "Undo: %1", name));
    }
}

void GigaUndoToast::flash(const QString &text)
{
    if (!m_view) return;
    m_fade->stop();
    m_opacity->setOpacity(1.0);
    setText(text);
    reposition();
    m_holdTimer.start(kHoldMs);
}

void GigaUndoToast::reposition()
{
    QWidget *cw = m_view && m_view->canvasBase() ? m_view->canvasBase()->canvasWidget() : nullptr;
    if (!cw || !cw->isVisible()) {
        hide();
        return;
    }
    const QSize size = sizeHint();
    const QPoint canvasTopLeft = cw->mapTo(m_view.data(), QPoint(0, 0));
    move(canvasTopLeft.x() + (cw->width() - size.width()) / 2, canvasTopLeft.y() + kTop);
    resize(size);
    show();
    raise();
}
