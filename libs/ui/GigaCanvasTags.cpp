/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaCanvasTags.h"

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QPainter>
#include <QToolButton>
#include <QtMath>

#include <klocalizedstring.h>
#include <kactioncollection.h>

#include "GigaGrayscaleView.h"
#include "KisMainWindow.h"
#include "KisView.h"
#include "KisViewManager.h"
#include "kis_action.h"
#include "kis_action_manager.h"
#include "kis_canvas2.h"
#include "kis_canvas_controller.h"
#include "kis_config.h"
#include "kis_config_notifier.h"
#include "kis_coordinates_converter.h"

namespace
{
const char kConfigKey[] = "gigaCanvasTags";
const char kObjectName[] = "GigaCanvasTags";
constexpr int kInset = 8; ///< px from the canvas's top-left corner

// The rotation tag: a small compass whose needle points at the picture's "up",
// drawn next to the angle text.
QIcon compassIcon(qreal degrees)
{
    const int s = 14;
    QPixmap pm(s * 2, s * 2); // 2x for sharp edges on HiDPI
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(s / 2.0, s / 2.0);
    p.setPen(QPen(QColor(232, 232, 232, 200), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(0, 0), s / 2.0 - 1, s / 2.0 - 1);
    p.rotate(degrees);
    QPolygonF north({QPointF(0, -(s / 2.0 - 2.5)), QPointF(2.3, 0), QPointF(-2.3, 0)});
    QPolygonF south({QPointF(0, s / 2.0 - 2.5), QPointF(2.3, 0), QPointF(-2.3, 0)});
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 110, 90));
    p.drawPolygon(north);
    p.setBrush(QColor(232, 232, 232, 160));
    p.drawPolygon(south);
    return QIcon(pm);
}

QAction *findAction(KisView *view, const QString &name)
{
    KisViewManager *vm = view ? view->viewManager() : nullptr;
    if (!vm) return nullptr;
    QAction *action = vm->actionManager() ? vm->actionManager()->actionByName(name) : nullptr;
    if (!action && vm->mainWindow()) action = vm->mainWindow()->actionCollection()->action(name);
    return action;
}
} // namespace

bool GigaCanvasTags::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaCanvasTags::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaCanvasTags *GigaCanvasTags::of(KisView *view)
{
    return view ? view->findChild<GigaCanvasTags *>(QLatin1String(kObjectName), Qt::FindDirectChildrenOnly) : nullptr;
}

GigaCanvasTags::GigaCanvasTags(KisView *view)
    : QWidget(view)
    , m_view(view)
{
    setObjectName(QLatin1String(kObjectName));
    setStyleSheet(QStringLiteral(
        "QToolButton { color: #e8e8e8; background: rgba(20, 20, 20, 170); border: none; border-radius: 4px;"
        " padding: 2px 7px; font-size: 11px; }"
        "QToolButton:hover { background: rgba(60, 60, 64, 220); }"));
    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(4);

    makeTag(QStringLiteral("grayscale"), i18n("The canvas shows in grayscale. Click to show colors again."))
        ->setText(i18nc("@info:canvas tag, the canvas shows in grayscale", "Grayscale"));
    makeTag(QStringLiteral("mirror"), i18n("The canvas is shown mirrored. Click to show it the right way around."))
        ->setText(i18nc("@info:canvas tag, the view is flipped", "Mirrored"));
    QToolButton *rotation = makeTag(QStringLiteral("rotation"), i18n("The canvas is rotated. Click to reset the rotation."));
    rotation->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    rotation->setIconSize(QSize(14, 14));
    makeTag(QStringLiteral("softproof"), i18n("Soft proofing is on. Click to turn it off."))
        ->setText(i18nc("@info:canvas tag", "Soft Proof"));
    hide();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(0);
    connect(&m_refreshTimer, &QTimer::timeout, this, &GigaCanvasTags::refresh);

    if (KisCanvas2 *canvas = view->canvasBase()) {
        connect(canvas, &KisCanvas2::sigCanvasStateChanged, this, &GigaCanvasTags::scheduleRefresh);
        connect(canvas, &KisCanvas2::sigCanvasEngineChanged, this, &GigaCanvasTags::scheduleRefresh);
    }
    connect(KisConfigNotifier::instance(), &KisConfigNotifier::configChanged, this, &GigaCanvasTags::scheduleRefresh);
    scheduleRefresh();
}

QToolButton *GigaCanvasTags::makeTag(const QString &id, const QString &toolTip)
{
    QToolButton *b = new QToolButton(this);
    b->setObjectName(QStringLiteral("GigaCanvasTag_") + id);
    b->setToolTip(toolTip);
    b->setFocusPolicy(Qt::NoFocus);
    b->setCursor(Qt::PointingHandCursor);
    b->setAutoRaise(true);
    b->hide();
    connect(b, &QToolButton::clicked, this, [this, id]() { clicked(id); });
    layout()->addWidget(b);
    return b;
}

QToolButton *GigaCanvasTags::tag(const QString &id) const
{
    QToolButton *b = findChild<QToolButton *>(QStringLiteral("GigaCanvasTag_") + id);
    return b && !b->isHidden() && isVisible() ? b : nullptr;
}

QStringList GigaCanvasTags::shownTags() const
{
    QStringList out;
    if (!isVisible()) return out;
    for (int i = 0; i < layout()->count(); ++i) {
        QToolButton *b = qobject_cast<QToolButton *>(layout()->itemAt(i)->widget());
        if (b && !b->isHidden()) out << b->text();
    }
    return out;
}

void GigaCanvasTags::scheduleRefresh()
{
    m_refreshTimer.start();
}

void GigaCanvasTags::connectActions()
{
    // The view manager is attached after the view is built, so this runs on the
    // first refresh that finds it. The actions are shared by all views; each row
    // re-reads its own view's state, so it doesn't matter which view flipped.
    if (m_actionsConnected) return;
    QAction *softProof = findAction(m_view, QStringLiteral("softProof"));
    QAction *grayscale = findAction(m_view, QStringLiteral("giga_grayscale_view"));
    if (!softProof && !grayscale) return;
    m_actionsConnected = true;
    if (softProof) connect(softProof, &QAction::toggled, this, &GigaCanvasTags::scheduleRefresh);
    if (grayscale) connect(grayscale, &QAction::toggled, this, &GigaCanvasTags::scheduleRefresh);
}

void GigaCanvasTags::watchCanvasWidget()
{
    QWidget *cw = m_view && m_view->canvasBase() ? m_view->canvasBase()->canvasWidget() : nullptr;
    if (cw == m_watched) return;
    if (m_watched) m_watched->removeEventFilter(this);
    m_watched = cw;
    if (cw) cw->installEventFilter(this);
}

void GigaCanvasTags::refresh()
{
    if (!m_view) return;
    connectActions();
    watchCanvasWidget();
    KisCanvas2 *canvas = m_view->canvasBase();
    if (!canvas) return;

    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    const bool all = enabled();
    const bool gray = GigaGrayscaleView::isOn(canvas);
    const bool mirrored = all && conv && (conv->xAxisMirrored() || conv->yAxisMirrored());
    qreal angle = conv ? conv->rotationAngle() : 0.0;
    angle = std::fmod(angle, 360.0);
    if (angle > 180.0) angle -= 360.0;
    if (angle <= -180.0) angle += 360.0;
    const bool rotated = all && qAbs(angle) >= 0.05;
    const bool proof = all && m_view->softProofing();

    findChild<QToolButton *>(QStringLiteral("GigaCanvasTag_grayscale"))->setVisible(gray);
    findChild<QToolButton *>(QStringLiteral("GigaCanvasTag_mirror"))->setVisible(mirrored);
    findChild<QToolButton *>(QStringLiteral("GigaCanvasTag_softproof"))->setVisible(proof);
    QToolButton *rot = findChild<QToolButton *>(QStringLiteral("GigaCanvasTag_rotation"));
    if (rotated && (rot->isHidden() || !qFuzzyCompare(angle + 1000.0, m_rotation + 1000.0))) {
        m_rotation = angle;
        rot->setIcon(compassIcon(angle));
        // Whole degrees unless it's a small turn, e.g. "15°", "0.5°".
        rot->setText(qAbs(angle) < 1.0 ? QString::number(angle, 'f', 1) + QChar(0x00b0)
                                       : QString::number(qRound(angle)) + QChar(0x00b0));
    }
    rot->setVisible(rotated);

    if (!gray && !mirrored && !rotated && !proof) {
        hide();
        return;
    }
    reposition();
}

void GigaCanvasTags::reposition()
{
    QWidget *cw = m_view && m_view->canvasBase() ? m_view->canvasBase()->canvasWidget() : nullptr;
    if (!cw || !cw->isVisible()) {
        hide();
        return;
    }
    layout()->activate();
    resize(sizeHint());
    move(cw->mapTo(m_view.data(), QPoint(0, 0)) + QPoint(kInset, kInset));
    show();
    raise();
}

void GigaCanvasTags::clicked(const QString &id)
{
    if (!m_view) return;
    KisCanvas2 *canvas = m_view->canvasBase();
    if (!canvas) return;
    if (id == QLatin1String("grayscale")) {
        GigaGrayscaleView::setOn(canvas, false);
        if (QAction *a = findAction(m_view, QStringLiteral("giga_grayscale_view"))) {
            GigaGrayscaleView::syncAction(a, m_view->viewManager());
        }
    } else if (id == QLatin1String("mirror")) {
        // Through the action when it's checked, so its check mark follows.
        QAction *a = findAction(m_view, QStringLiteral("mirror_canvas"));
        if (a && a->isChecked()) {
            a->trigger();
        } else {
            m_view->canvasController()->mirrorCanvas(false);
        }
        // A vertical flip comes from mirror + 180° rotation; undo that too.
        const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
        if (conv->xAxisMirrored() || conv->yAxisMirrored()) m_view->canvasController()->mirrorCanvas(false);
    } else if (id == QLatin1String("rotation")) {
        m_view->canvasController()->resetCanvasRotation();
    } else if (id == QLatin1String("softproof")) {
        QAction *a = findAction(m_view, QStringLiteral("softProof"));
        if (a && a->isChecked()) a->trigger();
        else m_view->slotSoftProofing(false);
    }
    scheduleRefresh();
}

bool GigaCanvasTags::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_watched) {
        switch (event->type()) {
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::Show:
        case QEvent::Hide:
            scheduleRefresh();
            break;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}
