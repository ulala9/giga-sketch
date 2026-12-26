/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SLATE_CARDS_H
#define GIGA_SLATE_CARDS_H

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QWidget>

class QMainWindow;

/**
 * Giga Sketch: Slate mode draws each docked panel as a rounded card with a
 * gap around it. The gaps are the main window's dock separators (see
 * GigaStackHandleStyle); this widget rounds the card's corners by painting
 * over them in the gap color. It only ever covers the corners of a panel or
 * of a panel group's tab bar, never the canvas, and lets the mouse through.
 */
class GigaSlateCards : public QWidget
{
    Q_OBJECT
public:
    // Slate's surfaces are shades of the theme's window color, so they follow
    // whichever theme is picked.
    static QColor headerColor() { return shade(125); }
    static QColor headerLineColor() { return shade(175); }
    static QColor gapColor() { return shade(190); }
    static constexpr int GAP = 6;

    /// Round @p target (a dock or a dock tab bar). Safe to call again.
    static void attach(QWidget *target, QMainWindow *mainWindow);
    static void detachAll(QMainWindow *mainWindow);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    /// The window color darkened, as a plain 8-bit color (what ends up on screen).
    static QColor shade(int factor)
    {
        return QColor(QApplication::palette().color(QPalette::Window).darker(factor).rgb());
    }
    GigaSlateCards(QWidget *target, QMainWindow *mainWindow);
    void fit();

    QMainWindow *m_mainWindow {nullptr};
};

#endif
