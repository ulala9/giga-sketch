/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_SLATE_STYLE_H
#define GIGA_SLATE_STYLE_H

#include <QProxyStyle>

/**
 * Giga Sketch: the widget look of the Slate interface mode. Buttons, fields,
 * drop-downs and spin boxes get rounded corners and a little more room;
 * everything else is drawn by the style underneath. The corner radius is a
 * preference (General > "Slate corner rounding"). GUI thread only.
 */
class GigaSlateStyle : public QProxyStyle
{
    Q_OBJECT
public:
    using QProxyStyle::QProxyStyle;

    /// Put the style on the application, or give it back the one it had.
    static void apply(bool on);
    static int cornerRadius();
    static void setCornerRadius(int radius);
    static constexpr int MAX_RADIUS = 12;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                            const QWidget *widget) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                           const QWidget *widget) const override;
};

#endif
