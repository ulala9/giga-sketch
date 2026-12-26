/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaPanelTitleBar.h"

#include "GigaFloatingPanel.h"
#include "GigaFloatingPanelManager.h"
#include "GigaSlateCards.h"
#include "KisMainWindow.h"

#include <QContextMenuEvent>
#include <QDockWidget>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>

#include <klocalizedstring.h>
#include <kis_icon_utils.h>

namespace {
constexpr int HEADER_HEIGHT = 22;
}

GigaPanelTitleBar::GigaPanelTitleBar(QDockWidget *dock, QMainWindow *mainWindow)
    : QWidget(dock)
    , m_dock(dock)
    , m_mainWindow(mainWindow)
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(2, 0, 2, 0);
    layout->setSpacing(0);

    m_title = new QLabel(dock->windowTitle(), this);
    QFont f = m_title->font();
    f.setPointSizeF(f.pointSizeF() * 0.92);
    f.setBold(true);
    m_title->setFont(f);
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents); // drags reach the dock
    layout->addWidget(m_title);
    layout->addStretch(1);
    QObject::connect(dock, &QDockWidget::windowTitleChanged, m_title, &QLabel::setText);

    auto makeButton = [this](const QString &text, const QString &tip) {
        QToolButton *b = new QToolButton(this);
        b->setText(text);
        b->setToolTip(tip);
        b->setAutoRaise(true);
        b->setFixedSize(20, 18);
        return b;
    };

    // The collapse arrow sits left of the name: down = open, right = collapsed.
    m_collapse = makeButton(QString(), i18nc("@info:tooltip", "Collapse or expand this panel (or double-click the header)"));
    m_collapse->setArrowType(Qt::DownArrow);
    QObject::connect(m_collapse, &QToolButton::clicked, this, [this]() { setCollapsed(!m_collapsed); });
    layout->insertWidget(0, m_collapse);

    // Float/Dock and Close are buttons right on the header (one click),
    // not hidden in a menu. The same actions are on a right-click menu,
    // with Close Tab Group.
    auto toggleFloat = [this]() {
        if (!m_dock) return;
        // Float inside the window when that's on; otherwise Qt's own floating.
        KisMainWindow *window = qobject_cast<KisMainWindow *>(m_mainWindow);
        GigaFloatingPanelManager *manager = window ? window->gigaFloatingPanels() : nullptr;
        if (manager && manager->toggleFloat(m_dock)) return;
        m_dock->setFloating(!m_dock->isFloating());
    };
    auto closeGroup = [this]() {
        if (!m_dock || !m_mainWindow) return;
        const QList<QDockWidget *> group = m_mainWindow->tabifiedDockWidgets(m_dock);
        for (QDockWidget *other : group) other->hide();
        m_dock->hide();
    };

    m_float = makeButton(QString(), QString());
    m_float->setIcon(KisIconUtils::loadIcon("docker_float"));
    m_float->setIconSize(QSize(12, 12));
    QObject::connect(m_float, &QToolButton::clicked, this, toggleFloat);
    layout->addWidget(m_float);

    m_close = makeButton(QString(), i18nc("@info:tooltip", "Close this panel (Shift+click: close its whole tab group)"));
    m_close->setIcon(KisIconUtils::loadIcon("docker_close"));
    m_close->setIconSize(QSize(12, 12));
    QObject::connect(m_close, &QToolButton::clicked, this, [this, closeGroup]() {
        if (QGuiApplication::keyboardModifiers().testFlag(Qt::ShiftModifier)) {
            closeGroup();
        } else if (m_dock) {
            m_dock->hide();
        }
    });
    layout->addWidget(m_close);

    // Right-click on the header: the same actions as a menu.
    m_contextMenu = new QMenu(this);
    QObject::connect(m_contextMenu->addAction(i18nc("@action:inmenu panel menu", "Collapse / Expand")),
                     &QAction::triggered, this, [this]() { setCollapsed(!m_collapsed); });
    QAction *floatAction = m_contextMenu->addAction(i18nc("@action:inmenu panel menu", "Float"));
    QObject::connect(floatAction, &QAction::triggered, this, toggleFloat);
    QObject::connect(m_contextMenu, &QMenu::aboutToShow, this, [this, floatAction]() {
        floatAction->setText(isFloatingHere() ? i18nc("@action:inmenu panel menu", "Dock")
                                              : i18nc("@action:inmenu panel menu", "Float"));
    });
    m_contextMenu->addSeparator();
    QObject::connect(m_contextMenu->addAction(i18nc("@action:inmenu panel menu", "Close")),
                     &QAction::triggered, this, [this]() { if (m_dock) m_dock->hide(); });
    QObject::connect(m_contextMenu->addAction(i18nc("@action:inmenu panel menu", "Close Tab Group")),
                     &QAction::triggered, this, closeGroup);
    setContextMenuPolicy(Qt::DefaultContextMenu);
    updateFloatButton();
    updateTextColors();
}

void GigaPanelTitleBar::updateTextColors()
{
    // Slate's header follows the theme, so its text does too. Photoshop
    // mode's header is always dark, with light text.
    const bool slate = m_mainWindow && m_mainWindow->property("gigaSlate").toBool();
    const QColor title = slate ? QApplication::palette().color(QPalette::WindowText) : QColor(0xd6, 0xd6, 0xd6);
    if (title == m_titleColor) return;
    m_titleColor = title;

    // One style sheet for the header's buttons (cheaper than one each).
    setStyleSheet(QStringLiteral(
        "QToolButton{color:%1;border:0;border-radius:3px;font-size:11px;}"
        "QToolButton:hover{background:rgba(%2,%2,%2,30);}"
        "QToolButton::menu-indicator{image:none;}")
        .arg(slate ? title.name() : QStringLiteral("#bdbdbd"))
        .arg(title.lightness() > 127 ? 255 : 0));
    QPalette titlePalette = m_title->palette();
    titlePalette.setColor(QPalette::WindowText, title);
    m_title->setPalette(titlePalette); // (a palette is cheaper than a style sheet)
}

void GigaPanelTitleBar::showEvent(QShowEvent *event)
{
    // The same header is reused by Photoshop and Slate mode.
    updateTextColors();
    QWidget::showEvent(event);
}

bool GigaPanelTitleBar::isFloatingHere() const
{
    KisMainWindow *window = qobject_cast<KisMainWindow *>(m_mainWindow);
    GigaFloatingPanelManager *manager = window ? window->gigaFloatingPanels() : nullptr;
    return m_dock && ((manager && manager->isFloating(m_dock)) || m_dock->isFloating());
}

void GigaPanelTitleBar::updateFloatButton()
{
    if (!m_float) return;
    const QString tip = isFloatingHere() ? i18nc("@info:tooltip", "Dock this panel back")
                                         : i18nc("@info:tooltip", "Float this panel over the canvas");
    if (m_float->toolTip() != tip) m_float->setToolTip(tip);
}

void GigaPanelTitleBar::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_contextMenu) m_contextMenu->popup(event->globalPos());
    event->accept();
}

QSize GigaPanelTitleBar::sizeHint() const
{
    return QSize(QWidget::sizeHint().width(), HEADER_HEIGHT);
}

QSize GigaPanelTitleBar::minimumSizeHint() const
{
    return QSize(60, HEADER_HEIGHT);
}

void GigaPanelTitleBar::paintEvent(QPaintEvent *)
{
    // The header repaints whenever its panel floats or docks (it moves to a
    // new parent): keep the Float/Dock tooltip in step. Only a string compare.
    updateFloatButton();
    QPainter p(this);
    const bool slate = m_mainWindow && m_mainWindow->property("gigaSlate").toBool();
    p.fillRect(rect(), slate ? GigaSlateCards::headerColor() : QColor(35, 35, 37));
    p.setPen(slate ? GigaSlateCards::headerLineColor() : QColor(24, 24, 26));
    p.drawLine(rect().bottomLeft(), rect().bottomRight());
}

void GigaPanelTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    // Photoshop: double-click a panel header to collapse it. (Qt's default
    // would float the panel instead; use the panel menu for that.)
    setCollapsed(!m_collapsed);
    event->accept();
}

void GigaPanelTitleBar::setCollapsed(bool collapsed)
{
    if (!m_dock || collapsed == m_collapsed) return;
    m_collapsed = collapsed;
    // Panels tabbed together fold as one: a hidden tab left open would keep
    // the whole group tall, leaving a gap under the collapsed header.
    if (m_mainWindow) {
        Q_FOREACH (QDockWidget *other, m_mainWindow->tabifiedDockWidgets(m_dock)) {
            if (auto *header = dynamic_cast<GigaPanelTitleBar *>(other->titleBarWidget())) {
                header->setCollapsed(collapsed);
            }
        }
    }
    // Floating inside the window: the floating frame does the collapsing.
    if (GigaFloatingPanel *floating = qobject_cast<GigaFloatingPanel *>(m_dock->parentWidget())) {
        floating->setCollapsed(collapsed);
        m_collapse->setArrowType(collapsed ? Qt::RightArrow : Qt::DownArrow);
        return;
    }
    // Squash the content to no height rather than hiding it: a hidden content
    // no longer counts for the column's width, so Qt would resize the whole
    // side column when a panel collapses or expands.
    if (QWidget *content = m_dock->widget()) {
        if (collapsed) {
            m_contentMinHeight = content->minimumHeight();
            m_contentMaxHeight = content->maximumHeight();
            content->setFixedHeight(0);
        } else {
            content->setMinimumHeight(m_contentMinHeight);
            content->setMaximumHeight(m_contentMaxHeight);
        }
    }
    if (collapsed) {
        m_expandedMaxHeight = m_dock->maximumHeight();
        m_dock->setMaximumHeight(HEADER_HEIGHT + 2);
    } else {
        m_dock->setMaximumHeight(m_expandedMaxHeight);
    }
    m_collapse->setArrowType(collapsed ? Qt::RightArrow : Qt::DownArrow);
}
