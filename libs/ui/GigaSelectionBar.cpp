/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSelectionBar.h"

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QToolButton>

#include <klocalizedstring.h>
#include <kactioncollection.h>

#include <KoToolManager.h>

#include "KisMainWindow.h"
#include "KisView.h"
#include "KisViewManager.h"
#include "kis_action.h"
#include "kis_action_manager.h"
#include "kis_canvas2.h"
#include "kis_config.h"
#include "kis_coordinates_converter.h"
#include "kis_image.h"
#include "kis_selection.h"
#include "kis_undo_adapter.h"

namespace
{
const char kConfigKey[] = "gigaSelectionBar";
const char kTransformToolId[] = "KisToolTransform";
constexpr int kGap = 18;      ///< px between the selection and the bar (room for the feather/move handles)
constexpr int kMargin = 6;    ///< px kept free at the canvas edges
} // namespace

bool GigaSelectionBar::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaSelectionBar::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaSelectionBar::GigaSelectionBar(KisView *view)
    : QFrame(view)
    , m_view(view)
{
    setObjectName(QStringLiteral("GigaSelectionBar"));
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(QStringLiteral(
        "#GigaSelectionBar { background: rgba(32, 32, 34, 238); border: 1px solid rgba(255, 255, 255, 40);"
        " border-radius: 8px; }"
        "#GigaSelectionBar QToolButton { color: #e6e6e6; background: transparent; border: none;"
        " border-radius: 5px; padding: 4px 8px; }"
        "#GigaSelectionBar QToolButton:hover { background: rgba(255, 255, 255, 30); }"
        "#GigaSelectionBar QToolButton:pressed { background: rgba(255, 255, 255, 55); }"));

    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(4, 3, 4, 3);
    row->setSpacing(1);

    struct Item { QString action; QString text; QString tip; };
    const QList<Item> items = {
        {QStringLiteral("fill_selection_foreground_color"), i18nc("selection bar", "Fill"),
         i18n("Fill the selection with the foreground color")},
        {QStringLiteral("clear"), i18nc("selection bar", "Erase"), i18n("Erase what is inside the selection")},
        {QStringLiteral("copy_selection_to_new_layer"), i18nc("selection bar", "Copy to Layer"),
         i18n("Copy the selected part to a new layer")},
        {QStringLiteral("featherselection"), i18nc("selection bar", "Feather..."), i18n("Soften the selection's edge")},
        {QStringLiteral("invert_selection"), i18nc("selection bar", "Invert"), i18n("Select everything else")},
        {QLatin1String(kTransformToolId), i18nc("selection bar", "Transform"),
         i18n("Transform the selected part (Transform tool)")},
        {QStringLiteral("deselect"), i18nc("selection bar", "Deselect"), i18n("Remove the selection")},
    };
    for (const Item &item : items) {
        QToolButton *b = new QToolButton(this);
        b->setObjectName(QStringLiteral("GigaSelectionBar_") + item.action);
        b->setText(item.text);
        b->setToolTip(item.tip);
        b->setFocusPolicy(Qt::NoFocus);
        b->setCursor(Qt::ArrowCursor);
        const QString action = item.action;
        connect(b, &QToolButton::clicked, this, [this, action]() { trigger(action); });
        row->addWidget(b);
    }
    QToolButton *close = new QToolButton(this);
    close->setObjectName(QStringLiteral("GigaSelectionBar_close"));
    close->setText(QStringLiteral("×"));
    close->setToolTip(i18n("Hide this bar until the next selection (Preferences > General > Tools turns it off)"));
    close->setFocusPolicy(Qt::NoFocus);
    close->setCursor(Qt::ArrowCursor);
    connect(close, &QToolButton::clicked, this, [this]() {
        m_dismissed = true;
        hide();
    });
    row->addWidget(close);
    adjustSize();
    hide();

    m_boundsTimer.setSingleShot(true);
    m_boundsTimer.setInterval(120);
    connect(&m_boundsTimer, &QTimer::timeout, this, &GigaSelectionBar::slotRecomputeBounds);
    m_showTimer.setSingleShot(true);
    m_showTimer.setInterval(200);
    connect(&m_showTimer, &QTimer::timeout, this, &GigaSelectionBar::slotReposition);

    if (view->image()) {
        connect(view->image()->undoAdapter(), SIGNAL(selectionChanged()), this, SLOT(slotSelectionChanged()));
    }
    if (KisCanvas2 *canvas = view->canvasBase()) {
        connect(canvas, &KisCanvas2::sigCanvasStateChanged, this, &GigaSelectionBar::slotReposition);
        connect(canvas, &KisCanvas2::sigCanvasEngineChanged, this, &GigaSelectionBar::slotReposition);
    }
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this, &GigaSelectionBar::slotToolChanged);
    slotToolChanged();
    m_boundsTimer.start();
}

GigaSelectionBar::~GigaSelectionBar()
{
    if (m_watched) m_watched->removeEventFilter(this);
}

QToolButton *GigaSelectionBar::button(const QString &actionName) const
{
    return findChild<QToolButton *>(QStringLiteral("GigaSelectionBar_") + actionName);
}

void GigaSelectionBar::refreshNow()
{
    m_boundsTimer.stop();
    slotRecomputeBounds();
}

void GigaSelectionBar::trigger(const QString &actionName)
{
    if (!m_view) return;
    if (actionName == QLatin1String(kTransformToolId)) {
        KoToolManager::instance()->switchToolRequested(actionName);
        return;
    }
    KisViewManager *vm = m_view->viewManager();
    QAction *action = vm && vm->actionManager() ? vm->actionManager()->actionByName(actionName) : nullptr;
    if (!action && vm && vm->mainWindow()) action = vm->mainWindow()->actionCollection()->action(actionName);
    if (action && action->isEnabled()) action->trigger();
}

void GigaSelectionBar::slotSelectionChanged()
{
    m_dismissed = false;
    m_boundsTimer.start();
}

void GigaSelectionBar::slotRecomputeBounds()
{
    if (!m_view) return;
    KisImageSP image = m_view->image();
    if (!image) return;
    // Read the selection only while no stroke runs, and never wait for one. A plain idle
    // check, not a lock: locking the image (even briefly) counts as image activity for
    // other watchers, e.g. the timelapse's "settled" detection.
    if (!image->isIdle(true)) {
        m_boundsTimer.start();
        return;
    }
    KisSelectionSP selection = image->globalSelection();
    m_imageBounds = selection ? selection->selectedExactRect() : QRect();
    slotReposition();
}

void GigaSelectionBar::slotToolChanged()
{
    m_transformTool = KoToolManager::instance()->activeToolId() == QLatin1String(kTransformToolId);
    slotReposition();
}

bool GigaSelectionBar::shouldShow() const
{
    return m_view && !m_imageBounds.isEmpty() && !m_pointerDown && !m_dismissed && !m_transformTool && enabled()
        && m_view->canvasBase() && m_view->canvasBase()->canvasWidget()
        && m_view->canvasBase()->canvasWidget()->isVisible();
}

void GigaSelectionBar::watchCanvasWidget()
{
    QWidget *cw = m_view && m_view->canvasBase() ? m_view->canvasBase()->canvasWidget() : nullptr;
    if (cw == m_watched) return;
    if (m_watched) m_watched->removeEventFilter(this);
    m_watched = cw;
    if (cw) cw->installEventFilter(this);
}

void GigaSelectionBar::slotReposition()
{
    watchCanvasWidget();
    if (!shouldShow()) {
        hide();
        return;
    }
    KisCanvas2 *canvas = m_view->canvasBase();
    QWidget *cw = canvas->canvasWidget();
    const QRectF sel = canvas->coordinatesConverter()->imageToWidget(QRectF(m_imageBounds));
    const QRect area(cw->mapTo(m_view.data(), QPoint(0, 0)), cw->size());
    const QSize size = sizeHint();
    const QPointF topLeftInCanvas = cw->mapTo(m_view.data(), QPoint(0, 0));
    const QRectF s = sel.translated(topLeftInCanvas);

    int x = qRound(s.center().x() - size.width() / 2.0);
    int y = qRound(s.bottom()) + kGap;
    if (y + size.height() > area.bottom() - kMargin) {
        y = qRound(s.top()) - kGap - size.height();                 // above it
        if (y < area.top() + kMargin) y = area.bottom() - kMargin - size.height(); // or at the canvas bottom
    }
    x = qBound(area.left() + kMargin, x, qMax(area.left() + kMargin, area.right() - kMargin - size.width()));
    setGeometry(QRect(QPoint(x, y), size));
    if (!isVisible()) show();
    raise();
}

bool GigaSelectionBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_watched) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::TabletPress:
        case QEvent::TouchBegin:
            m_pointerDown = true;
            m_showTimer.stop();
            hide();
            break;
        case QEvent::MouseButtonRelease:
        case QEvent::TabletRelease:
        case QEvent::TouchEnd:
            m_pointerDown = false;
            m_showTimer.start();
            break;
        case QEvent::Resize:
        case QEvent::Show:
        case QEvent::Hide:
            m_showTimer.start();
            break;
        default:
            break;
        }
    }
    return QFrame::eventFilter(watched, event);
}
