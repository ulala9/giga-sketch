/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSlateStyle.h"

#include <QApplication>
#include <QPainter>
#include <QStyleFactory>
#include <QStyleOption>
#include <QWidget>

#include "kis_config.h"

namespace {
const char *RADIUS_KEY = "gigaCornerRadius"; // config key and application property
QString s_baseStyle; // the style to give back

/// A rounded box with a thin edge, inside @p rect.
void roundedBox(QPainter *painter, const QRect &rect, const QColor &fill, const QColor &edge)
{
    const qreal r = qMin<qreal>(GigaSlateStyle::cornerRadius(), rect.height() / 2.0);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(edge.alpha() ? QPen(edge, 1) : QPen(Qt::NoPen));
    painter->setBrush(fill);
    painter->drawRoundedRect(QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
    painter->restore();
}

QColor edgeColor(const QStyleOption *o)
{
    if (o->state & QStyle::State_HasFocus) return o->palette.color(QPalette::Highlight);
    return o->palette.color(QPalette::Window).lighter((o->state & QStyle::State_MouseOver) ? 165 : 135);
}

QColor buttonColor(const QStyleOption *o)
{
    if (o->state & QStyle::State_On) return o->palette.color(QPalette::Highlight);
    const QColor c = o->palette.color(QPalette::Button);
    if (o->state & QStyle::State_Sunken) return c.darker(115);
    return (o->state & QStyle::State_MouseOver) && (o->state & QStyle::State_Enabled) ? c.lighter(118) : c;
}
}

int GigaSlateStyle::cornerRadius()
{
    const QVariant v = qApp->property(RADIUS_KEY);
    return v.isValid() ? v.toInt() : qBound(0, KisConfig(true).readEntry<int>(RADIUS_KEY, 6), MAX_RADIUS);
}

void GigaSlateStyle::setCornerRadius(int radius)
{
    radius = qBound(0, radius, MAX_RADIUS);
    KisConfig(false).writeEntry<int>(RADIUS_KEY, radius);
    if (!qApp->property(RADIUS_KEY).isValid()) return; // Slate isn't showing
    qApp->setProperty(RADIUS_KEY, radius);
    Q_FOREACH (QWidget *w, QApplication::allWidgets()) w->update();
}

void GigaSlateStyle::apply(bool on)
{
    const bool isOn = qobject_cast<GigaSlateStyle *>(qApp->style());
    if (on && !isOn) {
        s_baseStyle = qApp->style()->name();
        // Sliders read the property too (kis_slider_spin_box_p.h).
        qApp->setProperty(RADIUS_KEY, cornerRadius());
        qApp->setStyle(new GigaSlateStyle(QStyleFactory::create(s_baseStyle)));
    } else if (!on) {
        qApp->setProperty(RADIUS_KEY, QVariant());
        if (isOn) qApp->setStyle(s_baseStyle);
    }
}

void GigaSlateStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                                   const QWidget *widget) const
{
    switch (element) {
    case PE_PanelButtonCommand:
        roundedBox(painter, option->rect, buttonColor(option), edgeColor(option));
        return;
    case PE_PanelButtonTool:
    case PE_IndicatorButtonDropDown: {
        // Flat until hovered, pressed or checked, like the toolbox.
        const bool lit = option->state & (State_On | State_Sunken | State_MouseOver | State_Raised);
        if (lit) roundedBox(painter, option->rect, buttonColor(option), Qt::transparent);
        return;
    }
    case PE_PanelLineEdit:
        if (const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option)) {
            // (No frame: a field drawn inside a combo or spin box.)
            if (frame->lineWidth > 0) {
                roundedBox(painter, option->rect, option->palette.color(QPalette::Base), edgeColor(option));
                return;
            }
        }
        break;
    case PE_FrameLineEdit:
        return; // the panel above draws the edge
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void GigaSlateStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                                        const QWidget *widget) const
{
    if (control == CC_ComboBox) {
        if (const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            if (combo->frame) {
                roundedBox(painter, option->rect,
                           option->palette.color(combo->editable ? QPalette::Base : QPalette::Button), edgeColor(option));
            }
            QStyleOption arrow = *option;
            arrow.rect = subControlRect(control, option, SC_ComboBoxArrow, widget);
            drawPrimitive(PE_IndicatorArrowDown, &arrow, painter, widget);
            return;
        }
    } else if (control == CC_SpinBox) {
        if (const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            if (spin->frame) {
                roundedBox(painter, option->rect, option->palette.color(QPalette::Base), edgeColor(option));
            }
            if (spin->buttonSymbols != QAbstractSpinBox::NoButtons) {
                QStyleOption arrow = *option;
                arrow.rect = subControlRect(control, option, SC_SpinBoxUp, widget).adjusted(3, 2, -3, -1);
                drawPrimitive(PE_IndicatorArrowUp, &arrow, painter, widget);
                arrow.rect = subControlRect(control, option, SC_SpinBoxDown, widget).adjusted(3, 1, -3, -2);
                drawPrimitive(PE_IndicatorArrowDown, &arrow, painter, widget);
            }
            return;
        }
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QSize GigaSlateStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                                       const QWidget *widget) const
{
    QSize s = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_PushButton || type == CT_ComboBox || type == CT_LineEdit || type == CT_SpinBox) {
        s += QSize(4, 2); // a little more room around the text
    }
    return s;
}
