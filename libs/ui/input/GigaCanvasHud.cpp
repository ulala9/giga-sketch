/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaCanvasHud.h"

#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QWidget>

#include <functional>

#include <klocalizedstring.h>

#include <KoCanvasResourceProvider.h>

#include "GigaBrushPopup.h"
#include "kis_canvas2.h"
#include "kis_coordinates_converter.h"
#include "kis_display_color_converter.h"
#include "kis_input_manager.h"
#include "kis_paintop_preset.h"
#include "kis_paintop_settings.h"
#include "kis_tool_proxy.h"

/// A see-through layer over the canvas widget that draws a HUD (never takes input).
class GigaHudOverlay : public QWidget
{
public:
    GigaHudOverlay(QWidget *canvasWidget, std::function<void(QPainter &)> paint)
        : QWidget(canvasWidget)
        , m_paint(std::move(paint))
    {
        setObjectName(QStringLiteral("GigaCanvasHudOverlay"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(canvasWidget->rect());
        show();
        raise();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        m_paint(p);
    }

private:
    std::function<void(QPainter &)> m_paint;
};

namespace
{
constexpr qreal kDecideDistance = 6.0;   ///< px before the drag picks size or hardness
constexpr qreal kHardnessTravel = 250.0; ///< px of vertical drag for 0..100% hardness

/// A rounded label with a dark backing, centered at `center`.
void drawLabel(QPainter &p, const QPointF &center, const QString &text)
{
    QFont f = p.font();
    f.setPointSizeF(qMax<qreal>(9.0, f.pointSizeF()));
    p.setFont(f);
    const QFontMetricsF fm(f);
    QRectF r(0, 0, fm.horizontalAdvance(text) + 16, fm.height() + 6);
    r.moveCenter(center);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(20, 20, 20, 210));
    p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p.setPen(QColor(235, 235, 235));
    p.drawText(r, Qt::AlignCenter, text);
}

KisPaintOpPresetSP currentPreset(KisCanvas2 *canvas)
{
    return canvas ? canvas->resourceManager()->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>()
                  : KisPaintOpPresetSP();
}
} // namespace

// ---------------------------------------------------------------------------
// Brush size and hardness

GigaBrushHudAction::GigaBrushHudAction()
    : KisAbstractInputAction(QStringLiteral("Giga Brush Size and Hardness"))
{
    setName(i18n("Brush Size and Hardness"));
    setDescription(i18n("Drag sideways to change the brush size, up or down to change its hardness."));
    QHash<QString, int> shortcuts;
    shortcuts.insert(i18n("Size and Hardness"), 0);
    setShortcutIndexes(shortcuts);
}

GigaBrushHudAction::~GigaBrushHudAction()
{
    delete m_overlay.data();
}

int GigaBrushHudAction::priority() const
{
    // Below Alternate Invocation (Alt = color sampler cursor while only Alt is held).
    return 2;
}

void GigaBrushHudAction::forwardToTool(int stage, const QPointF &widgetPos, QEvent *original)
{
    KisToolProxy *proxy = inputManager()->toolProxy();
    if (!proxy) return;
    const QEvent::Type type = stage == KisToolProxy::BEGIN ? QEvent::MouseButtonPress
                            : stage == KisToolProxy::END   ? QEvent::MouseButtonRelease
                                                           : QEvent::MouseMove;
    const Qt::MouseButton button = stage == KisToolProxy::CONTINUE ? Qt::NoButton : Qt::LeftButton;
    QMouseEvent target(type, widgetPos, button, Qt::LeftButton, Qt::ShiftModifier);
    proxy->forwardEvent(KisToolProxy::ActionState(stage), KisTool::AlternateChangeSize, &target, original);
}

void GigaBrushHudAction::begin(int shortcut, QEvent *event)
{
    KisAbstractInputAction::begin(shortcut, event);
    m_start = eventPosF(event);
    m_axis = 0;
    m_toolStarted = false;
    KisCanvas2 *canvas = inputManager()->canvas();
    if (!canvas) return;
    m_startFade = canvas->resourceManager()->resource(KoCanvasResource::Fade).toReal();
    m_hasHardness = GigaBrushPopup::presetHasHardness(currentPreset(canvas));
    // The brush outline at the start point, like Shift+drag.
    if (KisToolProxy *proxy = inputManager()->toolProxy()) proxy->activateToolAction(KisTool::AlternateChangeSize);
}

void GigaBrushHudAction::inputEvent(QEvent *event)
{
    if (!event || (event->type() != QEvent::MouseMove && event->type() != QEvent::TabletMove)) return;
    KisCanvas2 *canvas = inputManager()->canvas();
    if (!canvas) return;
    const QPointF pos = eventPosF(event);
    const QPointF delta = pos - m_start;

    if (m_axis == 0) {
        if (qMax(qAbs(delta.x()), qAbs(delta.y())) < kDecideDistance) return;
        m_axis = qAbs(delta.x()) >= qAbs(delta.y()) ? 1 : 2;
        if (m_axis == 1) {
            forwardToTool(KisToolProxy::BEGIN, m_start, event);
            m_toolStarted = true;
        } else if (!m_overlay) {
            m_overlay = new GigaHudOverlay(canvas->canvasWidget(), [this](QPainter &p) { paintHud(p); });
        }
    }

    if (m_axis == 1) {
        // Sideways only: keep the height of the start so up/down wobble does nothing.
        forwardToTool(KisToolProxy::CONTINUE, QPointF(pos.x(), m_start.y()), event);
    } else if (m_axis == 2 && m_hasHardness) {
        const qreal fade = qBound<qreal>(0.0, m_startFade - delta.y() / kHardnessTravel, 1.0);
        canvas->resourceManager()->setResource(KoCanvasResource::Fade, fade);
        if (m_overlay) m_overlay->update();
    }
}

void GigaBrushHudAction::end(QEvent *event)
{
    if (m_toolStarted) {
        forwardToTool(KisToolProxy::END, event ? QPointF(eventPosF(event).x(), m_start.y()) : m_start, event);
        m_toolStarted = false;
    }
    if (KisToolProxy *proxy = inputManager()->toolProxy()) proxy->deactivateToolAction(KisTool::AlternateChangeSize);
    delete m_overlay.data();
    m_axis = 0;
    KisAbstractInputAction::end(event);
}

void GigaBrushHudAction::paintHud(QPainter &p)
{
    KisCanvas2 *canvas = inputManager()->canvas();
    if (!canvas) return;
    KisPaintOpPresetSP preset = currentPreset(canvas);
    const qreal size = preset && preset->settings() ? preset->settings()->paintOpSize() : 10.0;
    const qreal radius = qBound<qreal>(4.0, canvas->coordinatesConverter()->imageToWidget(QRectF(0, 0, size, size)).width() / 2.0,
                                       2000.0);
    const QPointF c = m_start;

    if (!m_hasHardness) {
        drawLabel(p, c + QPointF(0, -radius - 18), i18n("This brush has no hardness"));
        return;
    }
    const qreal hardness = qBound<qreal>(0.0, canvas->resourceManager()->resource(KoCanvasResource::Fade).toReal(), 1.0);

    // Soft disc: solid inside the hard part, fading to nothing at the edge.
    QRadialGradient g(c, radius);
    const QColor tint(220, 40, 40, 150);
    QColor clear = tint;
    clear.setAlpha(0);
    g.setColorAt(0.0, tint);
    g.setColorAt(qMin(0.999, hardness), tint);
    g.setColorAt(1.0, clear);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c, radius, radius);

    drawLabel(p, c + QPointF(0, -radius - 18),
              i18nc("brush hardness readout", "Hardness %1%", qRound(hardness * 100)));
}

// ---------------------------------------------------------------------------
// Color picker

GigaColorHudAction::GigaColorHudAction()
    : KisAbstractInputAction(QStringLiteral("Giga Color Picker HUD"))
{
    setName(i18n("Color Picker at Pointer"));
    setDescription(i18n("Opens a small color picker under the pointer; move to pick, release to keep."));
    QHash<QString, int> shortcuts;
    shortcuts.insert(i18n("Pick Color"), 0);
    setShortcutIndexes(shortcuts);
}

GigaColorHudAction::~GigaColorHudAction()
{
    delete m_overlay.data();
}

int GigaColorHudAction::priority() const
{
    return 2;
}

void GigaColorHudAction::begin(int shortcut, QEvent *event)
{
    KisAbstractInputAction::begin(shortcut, event);
    KisCanvas2 *canvas = inputManager()->canvas();
    if (!canvas) return;
    m_oldKoColor = canvas->resourceManager()->foregroundColor();
    m_oldColor = canvas->displayColorConverter()->toQColor(m_oldKoColor);
    m_oldColor.getHsvF(&m_h, &m_s, &m_v);
    if (m_h < 0) m_h = 0; // gray: no hue, keep the strip at red
    m_grab = GrabNone;

    // Layout: 168 px square, hue strip on its right, swatch row on top.
    const qreal sq = 168, gap = 10, strip = 22, pad = 8, swatch = 16;
    const QPointF pos = eventPosF(event);
    // Pointer on the current color in the square.
    QPointF squareTopLeft(pos.x() - m_s * sq, pos.y() - (1.0 - m_v) * sq);
    QRectF panel(squareTopLeft - QPointF(pad, pad + swatch + 6), QSizeF(pad + sq + gap + strip + pad, pad + swatch + 6 + sq + pad));
    // Keep it inside the canvas.
    const QRectF area = QRectF(canvas->canvasWidget()->rect()).adjusted(4, 4, -4, -4);
    QPointF shift(0, 0);
    if (panel.left() < area.left()) shift.rx() = area.left() - panel.left();
    if (panel.right() > area.right()) shift.rx() = area.right() - panel.right();
    if (panel.top() < area.top()) shift.ry() = area.top() - panel.top();
    if (panel.bottom() > area.bottom()) shift.ry() = area.bottom() - panel.bottom();
    panel.translate(shift);
    m_panel = panel;
    m_square = QRectF(panel.topLeft() + QPointF(pad, pad + swatch + 6), QSizeF(sq, sq));
    m_hue = QRectF(m_square.topRight() + QPointF(gap, 0), QSizeF(strip, sq));

    if (!m_overlay) {
        m_overlay = new GigaHudOverlay(canvas->canvasWidget(), [this](QPainter &p) { paintHud(p); });
    }
    m_overlay->update();
}

void GigaColorHudAction::pick(const QPointF &pos)
{
    KisCanvas2 *canvas = inputManager()->canvas();
    if (!canvas) return;
    // Start a grab where the pointer is; once grabbing, follow it even past the edge.
    if (m_grab == GrabNone || (m_grab == GrabSquare && m_hue.contains(pos)) || (m_grab == GrabHue && m_square.contains(pos))) {
        m_grab = m_square.contains(pos) ? GrabSquare : m_hue.contains(pos) ? GrabHue : GrabNone;
    }
    if (!m_panel.adjusted(-12, -12, 12, 12).contains(pos)) {
        m_grab = GrabNone; // outside the panel: back to the old color
        canvas->resourceManager()->setForegroundColor(m_oldKoColor);
        m_oldColor.getHsvF(&m_h, &m_s, &m_v);
        if (m_h < 0) m_h = 0;
        if (m_overlay) m_overlay->update();
        return;
    }
    if (m_grab == GrabSquare) {
        m_s = qBound<qreal>(0.0, (pos.x() - m_square.left()) / m_square.width(), 1.0);
        m_v = qBound<qreal>(0.0, 1.0 - (pos.y() - m_square.top()) / m_square.height(), 1.0);
    } else if (m_grab == GrabHue) {
        m_h = qBound<qreal>(0.0, (pos.y() - m_hue.top()) / m_hue.height(), 0.9999);
    } else {
        return;
    }
    const QColor c = QColor::fromHsvF(m_h, m_s, m_v);
    canvas->resourceManager()->setForegroundColor(canvas->displayColorConverter()->approximateFromRenderedQColor(c));
    if (m_overlay) m_overlay->update();
}

void GigaColorHudAction::inputEvent(QEvent *event)
{
    if (!event || (event->type() != QEvent::MouseMove && event->type() != QEvent::TabletMove)) return;
    pick(eventPosF(event));
}

void GigaColorHudAction::end(QEvent *event)
{
    if (event) pick(eventPosF(event));
    delete m_overlay.data();
    KisAbstractInputAction::end(event);
}

void GigaColorHudAction::paintHud(QPainter &p)
{
    // Panel
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.setBrush(QColor(32, 32, 34, 235));
    p.drawRoundedRect(m_panel, 8, 8);

    // Old | new swatches above the square
    const QRectF swatchRow(m_square.left(), m_panel.top() + 8, m_hue.right() - m_square.left(), 16);
    const QColor now = QColor::fromHsvF(m_h, m_s, m_v);
    p.setPen(Qt::NoPen);
    p.setBrush(m_oldColor);
    p.drawRoundedRect(QRectF(swatchRow.left(), swatchRow.top(), swatchRow.width() / 2, swatchRow.height()), 3, 3);
    p.setBrush(now);
    p.drawRoundedRect(QRectF(swatchRow.center().x(), swatchRow.top(), swatchRow.width() / 2, swatchRow.height()), 3, 3);

    // Saturation (left→right) / brightness (bottom→top) square of the current hue
    QLinearGradient sat(m_square.topLeft(), m_square.topRight());
    sat.setColorAt(0, Qt::white);
    sat.setColorAt(1, QColor::fromHsvF(m_h, 1.0, 1.0));
    p.fillRect(m_square, sat);
    QLinearGradient val(m_square.topLeft(), m_square.bottomLeft());
    val.setColorAt(0, QColor(0, 0, 0, 0));
    val.setColorAt(1, Qt::black);
    p.fillRect(m_square, val);

    // Hue strip
    QLinearGradient hue(m_hue.topLeft(), m_hue.bottomLeft());
    for (int i = 0; i <= 6; ++i) hue.setColorAt(i / 6.0, QColor::fromHsvF(qMin(0.9999, i / 6.0), 1.0, 1.0));
    p.fillRect(m_hue, hue);

    // Markers
    const QPointF sv(m_square.left() + m_s * m_square.width(), m_square.top() + (1.0 - m_v) * m_square.height());
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::black, 3));
    p.drawEllipse(sv, 6, 6);
    p.setPen(QPen(Qt::white, 1.5));
    p.drawEllipse(sv, 6, 6);
    const qreal hy = m_hue.top() + m_h * m_hue.height();
    const QRectF hm(m_hue.left() - 2, hy - 3, m_hue.width() + 4, 6);
    p.setPen(QPen(Qt::black, 3));
    p.drawRoundedRect(hm, 2, 2);
    p.setPen(QPen(Qt::white, 1.5));
    p.drawRoundedRect(hm, 2, 2);
}
