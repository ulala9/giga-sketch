/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaColorDrop.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWidget>
#include <QtMath>

#include <KConfigGroup>
#include <KSharedConfig>
#include <klocalizedstring.h>
#include <kundo2stack.h>

#include <KoCanvasResourceProvider.h>
#include <KoCompositeOpRegistry.h>

#include "KisDocument.h"
#include "KisMainWindow.h"
#include "KisPart.h"
#include "KisView.h"
#include "KisViewManager.h"
#include "commands_new/KisMergeLabeledLayersCommand.h"
#include "kis_canvas2.h"
#include "kis_canvas_resource_provider.h"
#include "kis_config.h"
#include "kis_coordinates_converter.h"
#include "kis_image.h"
#include "kis_paint_layer.h"
#include "kis_processing_applicator.h"
#include "kis_resources_snapshot.h"
#include "kis_selection.h"
#include "kis_stroke_strategy_undo_command_based.h"
#include "processing/fill_processing_visitor.h"
#include "commands_new/kis_processing_command.h"

namespace
{
const char kConfigKey[] = "gigaColorDrop";
constexpr int kStartDistance = 8;   ///< px outside the source before a drag starts
constexpr int kHoldMs = 450;        ///< keep still this long = threshold mode
constexpr int kHoldSlop = 4;        ///< px of jitter allowed while holding
constexpr int kPxPerStep = 4;       ///< sideways px per threshold step
constexpr int kTickMs = 30;

KUndo2MagicString undoName() { return kundo2_i18n("Color Drop"); }

/// Small badge following the pointer: the color as a dot, plus a pill with
/// the threshold in threshold mode. A child of the main window (no extra
/// top-level window, which Wayland can't place reliably).
class DropBadge : public QWidget
{
public:
    explicit DropBadge(QWidget *parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setObjectName(QStringLiteral("GigaColorDropBadge"));
    }
    void set(const QColor &color, const QString &text, bool active)
    {
        m_color = color;
        m_text = text;
        m_active = active;
        const int textWidth = m_text.isEmpty() ? 0 : fontMetrics().horizontalAdvance(m_text) + 22;
        resize(kDot + 4 + textWidth, kDot + 4);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setOpacity(m_active ? 1.0 : 0.55);
        const QRectF dot(2, 2, kDot, kDot);
        p.setPen(QPen(QColor(20, 20, 22), 3));
        p.setBrush(m_color);
        p.drawEllipse(dot);
        p.setPen(QPen(Qt::white, 1.4));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(dot);
        if (!m_text.isEmpty()) {
            const QRectF pill(kDot + 8, 4, width() - kDot - 10, kDot - 4);
            p.setPen(QPen(QColor(255, 255, 255, 40), 1));
            p.setBrush(QColor(28, 28, 30, 230));
            p.drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
            p.setPen(QColor(240, 240, 240));
            p.drawText(pill, Qt::AlignCenter, m_text);
        }
    }

private:
    static constexpr int kDot = 24;
    QColor m_color;
    QString m_text;
    bool m_active {false};
};
} // namespace

GigaColorDrop *GigaColorDrop::instance()
{
    static GigaColorDrop *s = new GigaColorDrop();
    return s;
}

bool GigaColorDrop::enabled()
{
    return KisConfig(true).readEntry<bool>(kConfigKey, true);
}

void GigaColorDrop::setEnabled(bool on)
{
    KisConfig(false).writeEntry<bool>(kConfigKey, on);
}

GigaColorDrop::GigaColorDrop()
    : QObject(qApp)
{
    m_holdTimer.setSingleShot(true);
    m_holdTimer.setInterval(kHoldMs);
    connect(&m_holdTimer, &QTimer::timeout, this, &GigaColorDrop::enterThresholdMode);
    m_tickTimer.setInterval(kTickMs);
    connect(&m_tickTimer, &QTimer::timeout, this, &GigaColorDrop::tick);
}

void GigaColorDrop::watch(QWidget *source, ColorAt colorAt)
{
    if (!source) return;
    GigaColorDrop *self = instance();
    self->m_sources.insert(source, colorAt);
    source->installEventFilter(self);
    connect(source, &QObject::destroyed, self, [self](QObject *o) { self->m_sources.remove(o); });
}

bool GigaColorDrop::eventFilter(QObject *watched, QEvent *event)
{
    // Esc while dragging (keys go to the focus widget: filter on the app).
    if (watched == qApp) {
        if (m_dragging && event->type() == QEvent::KeyPress
            && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
            cancel();
            return true;
        }
        return false;
    }
    if (!m_sources.contains(watched)) return false;
    QWidget *source = static_cast<QWidget *>(watched);

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        QMouseEvent *e = static_cast<QMouseEvent *>(event);
        if (m_dragging && e->button() == Qt::RightButton) {
            cancel();
            return true;
        }
        if (e->button() == Qt::LeftButton && enabled() && !m_session) {
            m_pressSource = source;
            m_pressGlobal = source->mapToGlobal(e->position().toPoint());
            m_pressColor = m_sources.value(watched)(e->position().toPoint());
        }
        break;
    }
    case QEvent::MouseMove: {
        QMouseEvent *e = static_cast<QMouseEvent *>(event);
        if (!(e->buttons() & Qt::LeftButton) || m_pressSource != source) break;
        const QPoint global = source->mapToGlobal(e->position().toPoint());
        if (!m_dragging && m_pressColor) {
            // Start only once the pointer has left the source (the Color
            // panel's patches use dragging inside them to scrub colors).
            const QRect outside = source->rect().adjusted(-kStartDistance, -kStartDistance, kStartDistance, kStartDistance);
            if (!outside.contains(e->position().toPoint())) beginDrag(*m_pressColor, source);
        }
        if (m_dragging) moveTo(global);
        break;
    }
    case QEvent::MouseButtonRelease: {
        QMouseEvent *e = static_cast<QMouseEvent *>(event);
        if (e->button() == Qt::LeftButton && m_pressSource == source) {
            if (m_dragging) release(source->mapToGlobal(e->position().toPoint()));
            m_pressSource.clear();
            m_pressColor.reset();
        }
        break;
    }
    default:
        break;
    }
    return false; // the source still sees everything (clicks keep working)
}

void GigaColorDrop::beginDrag(const KoColor &color, QWidget *source)
{
    if (m_session) return;
    m_dragging = true;
    m_thresholdMode = false;
    m_color = color;
    m_pressSource = source;
    qApp->installEventFilter(this);
    QApplication::setOverrideCursor(Qt::ForbiddenCursor);
}

KisView *GigaColorDrop::viewAt(const QPoint &globalPos, QPoint *imagePoint, bool *fillable) const
{
    if (fillable) *fillable = false;
    for (const QPointer<KisView> &view : KisPart::instance()->views()) {
        if (!view || !view->canvasBase() || !view->isVisible()) continue;
        QWidget *cw = view->canvasBase()->canvasWidget();
        if (!cw || !cw->isVisible()) continue;
        const QPoint local = cw->mapFromGlobal(globalPos);
        if (!cw->rect().contains(local)) continue;
        const QPointF image = view->canvasBase()->coordinatesConverter()->widgetToImage(QPointF(local));
        if (imagePoint) *imagePoint = QPoint(qFloor(image.x()), qFloor(image.y()));
        if (fillable) {
            KisNodeSP node = view->currentNode();
            *fillable = view->image() && view->image()->bounds().contains(QPoint(qFloor(image.x()), qFloor(image.y())))
                && node && dynamic_cast<KisPaintLayer *>(node.data()) && node->isEditable(true);
        }
        return view;
    }
    return nullptr;
}

void GigaColorDrop::updateOverlay(const QPoint &globalPos)
{
    KisMainWindow *mw = KisPart::instance()->currentMainwindow();
    if (!mw) return;
    if (!m_overlay || m_overlay->parentWidget() != mw) {
        delete m_overlay;
        m_overlay = new DropBadge(mw);
    }
    bool fillable = false;
    viewAt(globalPos, nullptr, &fillable);
    const QString text = m_thresholdMode ? i18nc("color drop badge", "Threshold %1", m_threshold) : QString();
    static_cast<DropBadge *>(m_overlay.data())->set(m_color.toQColor(), text, fillable || m_thresholdMode);
    m_overlay->move(mw->mapFromGlobal(globalPos) + QPoint(14, 12));
    m_overlay->show();
    m_overlay->raise();
}

void GigaColorDrop::moveTo(const QPoint &globalPos)
{
    m_lastGlobal = globalPos;
    if (m_thresholdMode) {
        const int dx = globalPos.x() - m_holdAnchor.x();
        m_threshold = qBound(1, m_baseThreshold + dx / kPxPerStep, 100);
    } else {
        bool fillable = false;
        viewAt(globalPos, nullptr, &fillable);
        QApplication::changeOverrideCursor(fillable ? Qt::DragCopyCursor : Qt::ForbiddenCursor);
        if (!fillable) {
            m_holdTimer.stop();
        } else if (!m_holdTimer.isActive() || (globalPos - m_holdAnchor).manhattanLength() > kHoldSlop) {
            m_holdAnchor = globalPos;
            m_holdTimer.start();
        }
    }
    updateOverlay(globalPos);
}

void GigaColorDrop::enterThresholdMode()
{
    if (!m_dragging || m_thresholdMode || m_session) return;
    QPoint imagePoint;
    bool fillable = false;
    KisView *view = viewAt(m_holdAnchor, &imagePoint, &fillable);
    if (!view || !fillable) return;
    m_view = view;
    m_imagePoint = imagePoint;
    m_baseThreshold = qBound(1, KSharedConfig::openConfig()->group("KritaFill/KisToolFill").readEntry<int>("thresholdAmount", 8), 100);
    m_threshold = m_baseThreshold;
    m_filledThreshold = -1;
    m_undone = false;
    m_cancelRequested = false;
    m_waitTicks = 0;
    m_thresholdMode = true;
    m_session = true;
    QApplication::changeOverrideCursor(Qt::SizeHorCursor);
    m_tickTimer.start();
    tick();
    updateOverlay(m_lastGlobal.isNull() ? m_holdAnchor : m_lastGlobal);
}

void GigaColorDrop::release(const QPoint &globalPos)
{
    const bool threshold = m_thresholdMode;
    const KoColor color = m_color;
    endDrag();
    if (threshold) return; // the session settles on its own (tick)
    QPoint imagePoint;
    bool fillable = false;
    KisView *view = viewAt(globalPos, &imagePoint, &fillable);
    if (view && fillable) {
        const int threshold = qBound(1, KSharedConfig::openConfig()->group("KritaFill/KisToolFill").readEntry<int>("thresholdAmount", 8), 100);
        fillAt(view, color, imagePoint, threshold);
    }
}

void GigaColorDrop::cancel()
{
    if (m_session) m_cancelRequested = true;
    endDrag();
    if (m_session) tick();
}

void GigaColorDrop::endDrag()
{
    m_holdTimer.stop();
    if (m_dragging) {
        qApp->removeEventFilter(this);
        QApplication::restoreOverrideCursor();
    }
    m_dragging = false;
    m_thresholdMode = false;
    if (m_overlay) m_overlay->hide();
}

void GigaColorDrop::endSession()
{
    m_session = false;
    m_cancelRequested = false;
    m_tickTimer.stop();
    m_view.clear();
}

bool GigaColorDrop::ourFillOnTop() const
{
    KisDocument *doc = m_view ? m_view->document() : nullptr;
    KUndo2Stack *stack = doc ? doc->undoStack() : nullptr;
    return stack && stack->index() == m_indexBeforeFill + 1 && stack->canUndo()
        && stack->undoText() == undoName().toString();
}

/**
 * Drives the live threshold refill: only acts when the image is idle, so we
 * never undo a fill that is still being painted and never read a half-updated
 * layer. Each change = undo our last fill (wait until idle) + fill again.
 */
void GigaColorDrop::tick()
{
    if (!m_session) return;
    KisDocument *doc = m_view ? m_view->document() : nullptr;
    KisImageSP image = m_view ? m_view->image() : nullptr;
    if (!doc || !image || !doc->undoStack()) {
        endDrag();
        endSession();
        return;
    }
    if (!image->isIdle()) return;
    KUndo2Stack *stack = doc->undoStack();

    const bool haveFill = m_filledThreshold >= 0 && !m_undone;
    if (haveFill && !ourFillOnTop()) {
        // The finished stroke can reach the undo stack a moment after the
        // image went idle; if something else is on top for long, stop.
        if (++m_waitTicks > 30) {
            endDrag();
            endSession();
        }
        return;
    }
    m_waitTicks = 0;

    if (m_cancelRequested) {
        if (haveFill) stack->undo();
        endSession();
        return;
    }
    if (haveFill && m_filledThreshold == m_threshold) {
        if (!m_dragging) endSession(); // released and settled: keep it
        return;
    }
    if (haveFill) {
        stack->undo();
        m_undone = true;
        return; // refill on a later tick, once the undo has been applied
    }
    m_indexBeforeFill = stack->index();
    const int wanted = m_threshold;
    if (fillAt(m_view, m_color, m_imagePoint, wanted)) {
        m_filledThreshold = wanted;
        m_undone = false;
    } else {
        endDrag();
        endSession();
    }
}

bool GigaColorDrop::fillAt(KisView *view, const KoColor &color, const QPoint &imagePoint, int threshold)
{
    if (!view || !view->canvasBase() || !view->viewManager()) return false;
    KisImageSP image = view->image();
    KisNodeSP node = view->currentNode();
    if (!image || !node || !dynamic_cast<KisPaintLayer *>(node.data()) || !node->isEditable(true)
        || !image->bounds().contains(imagePoint)) {
        return false;
    }

    // The dropped color becomes the foreground color; the fill uses it.
    KoCanvasResourceProvider *resources = view->canvasBase()->resourceManager();
    resources->setForegroundColor(color);

    // The Fill tool's own settings (Tool Options of the Fill tool).
    const KConfigGroup cfg = KSharedConfig::openConfig()->group("KritaFill/KisToolFill");
    const int opacitySpread = cfg.readEntry<int>("opacitySpread", 100);
    const int closeGap = cfg.readEntry<int>("closeGapAmount", 0);
    const bool useSelectionAsBoundary = cfg.readEntry<bool>("useSelectionAsBoundary", true);
    const bool antiAlias = cfg.readEntry<bool>("antiAlias", false);
    const int sizemod = cfg.readEntry<int>("growSelection", 0);
    const bool stopAtDarkest = cfg.readEntry<bool>("stopGrowingAtDarkestPixel", false);
    const int feather = cfg.readEntry<int>("featherAmount", 0);
    QString reference = cfg.readEntry<QString>("sampleLayersMode", "");
    if (reference.isEmpty()) reference = cfg.readEntry<bool>("sampleMerged", false) ? "allLayers" : "currentLayer";
    QList<int> labels;
    for (const QString &l : cfg.readEntry<QString>("colorLabels", "").split(',', Qt::SkipEmptyParts)) {
        bool ok = false;
        const int v = l.toInt(&ok);
        if (ok) labels << v;
    }

    KisStrokeStrategyUndoCommandBased *strategy = new KisStrokeStrategyUndoCommandBased(undoName(), false, image.data());
    strategy->setSupportsWrapAroundMode(true);
    KisStrokeId strokeId = image->startStroke(strategy);
    if (!strokeId) return false;

    KisResourcesSnapshotSP snapshot = new KisResourcesSnapshot(image, node, resources);

    KisPaintDeviceSP referenceDevice;
    const bool allButSketch = reference == "allLayers" && KisMergeLabeledLayersCommand::gigaAllLayersNeedsMerge(image);
    if (reference == "currentLayer") {
        referenceDevice = node->paintDevice();
    } else if (reference == "allLayers" && !allButSketch) {
        referenceDevice = image->projection();
    } else {
        // Merged copy built inside the stroke (color-labeled layers, or all
        // layers without sketch layers).
        referenceDevice = KisMergeLabeledLayersCommand::createRefPaintDevice(image, "Color Drop Reference");
        image->addJob(strokeId,
                      new KisStrokeStrategyUndoCommandBased::Data(
                          KUndo2CommandSP(new KisMergeLabeledLayersCommand(
                              image, referenceDevice,
                              allButSketch ? KisMergeLabeledLayersCommand::gigaAllLayersLabels() : labels,
                              KisMergeLabeledLayersCommand::GroupSelectionPolicy_SelectIfColorLabeled)),
                          false, KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::EXCLUSIVE));
    }

    FillProcessingVisitor *visitor = new FillProcessingVisitor(referenceDevice, snapshot->activeSelection(), snapshot);
    const bool blendingNoOp = qFuzzyCompare(snapshot->opacity(), OPACITY_OPAQUE_F) && snapshot->compositeOpId() == COMPOSITE_OVER;
    const bool fastMode = !snapshot->activeSelection() && blendingNoOp && opacitySpread == 100 && !useSelectionAsBoundary
        && !antiAlias && sizemod == 0 && feather == 0 && closeGap == 0 && reference == "currentLayer";
    visitor->setSeedPoints({imagePoint});
    visitor->setUseFastMode(fastMode);
    visitor->setSelectionOnly(false);
    visitor->setUseBgColor(false);
    visitor->setUsePattern(false);
    visitor->setRegionFillingMode(KisFillPainter::RegionFillingMode_FloodFill);
    visitor->setFillThreshold(threshold);
    visitor->setOpacitySpread(opacitySpread);
    visitor->setCloseGap(closeGap);
    visitor->setUseSelectionAsBoundary(useSelectionAsBoundary);
    visitor->setAntiAlias(antiAlias);
    visitor->setSizeMod(sizemod);
    visitor->setStopGrowingAtDarkestPixel(stopAtDarkest);
    visitor->setFeather(feather);

    image->addJob(strokeId,
                  new KisStrokeStrategyUndoCommandBased::Data(
                      KUndo2CommandSP(new KisProcessingCommand(visitor, node)),
                      false, KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::EXCLUSIVE));
    image->endStroke(strokeId);
    return true;
}

// --- self-test hooks ---------------------------------------------------------

void GigaColorDrop::testBegin(const KoColor &color)
{
    beginDrag(color, nullptr);
}

void GigaColorDrop::testMove(const QPoint &globalPos)
{
    if (m_dragging) moveTo(globalPos);
}

void GigaColorDrop::testHoldNow()
{
    if (!m_dragging) return;
    m_holdTimer.stop();
    m_holdAnchor = m_lastGlobal;
    enterThresholdMode();
}

void GigaColorDrop::testRelease(const QPoint &globalPos)
{
    if (m_dragging) release(globalPos);
}
