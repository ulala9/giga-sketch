/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSlateCards.h"

#include <QDockWidget>
#include <QEvent>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QTabBar>

#include "GigaSlateStyle.h"

GigaSlateCards::GigaSlateCards(QWidget *target, QMainWindow *mainWindow)
    : QWidget(target)
    , m_mainWindow(mainWindow)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFocusPolicy(Qt::NoFocus);
    target->installEventFilter(this);
    fit();
    show();
}

void GigaSlateCards::attach(QWidget *target, QMainWindow *mainWindow)
{
    if (!target || target->findChild<GigaSlateCards *>(QString(), Qt::FindDirectChildrenOnly)) return;
    new GigaSlateCards(target, mainWindow);
}

void GigaSlateCards::detachAll(QMainWindow *mainWindow)
{
    qDeleteAll(mainWindow->findChildren<GigaSlateCards *>());
}

void GigaSlateCards::fit()
{
    const QRect r = parentWidget()->rect();
    setGeometry(r);
    const QSize corner(GigaSlateStyle::MAX_RADIUS, GigaSlateStyle::MAX_RADIUS);
    QRegion corners(QRect(r.topLeft(), corner));
    corners += QRect(QPoint(r.right() - corner.width() + 1, 0), corner);
    corners += QRect(QPoint(0, r.bottom() - corner.height() + 1), corner);
    corners += QRect(r.bottomRight() - QPoint(corner.width() - 1, corner.height() - 1), corner);
    setMask(corners & r);
    raise();
}

bool GigaSlateCards::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget()) {
        // ChildPolished: a new title bar or content would cover the corners.
        const QEvent::Type t = event->type();
        if (t == QEvent::Resize || t == QEvent::Show) {
            fit();
        } else if (t == QEvent::ChildPolished && static_cast<QChildEvent *>(event)->child() != this) {
            raise();
        }
    }
    return false;
}

void GigaSlateCards::paintEvent(QPaintEvent *)
{
    QWidget *target = parentWidget();
    // Panels floating over the canvas keep their own frame.
    if (target->parentWidget() != m_mainWindow) return;

    // A tab group is one card: the tab bar is its top, the panel its bottom.
    bool squareTop = false;
    bool squareBottom = qobject_cast<QTabBar *>(target);
    if (QDockWidget *dock = qobject_cast<QDockWidget *>(target)) {
        squareTop = !m_mainWindow->tabifiedDockWidgets(dock).isEmpty();
    }

    const qreal radius = qMin<qreal>(GigaSlateStyle::cornerRadius(), height() / 2.0);
    if (radius <= 0) return;
    QPainterPath all;
    all.addRect(rect());
    QPainterPath card;
    card.addRoundedRect(QRectF(rect()).adjusted(0, squareTop ? -radius : 0, 0, squareBottom ? radius : 0),
                        radius, radius);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillPath(all.subtracted(card), gapColor());
}
