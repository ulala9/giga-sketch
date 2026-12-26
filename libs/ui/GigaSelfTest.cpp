/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaSelfTest.h"
#include "GigaPanelTitleBar.h"
#include "GigaSlateStyle.h"
#include "GigaSlateCards.h"
#include "GigaBrushEditorDock.h"
#include "dialogs/GigaGuideDialog.h"
#include "widgets/GigaPresetStrokeThumbnails.h"
#include "kis_categorized_list_model.h"
#include <QLineEdit>
#include <QDir>
#include "widgets/GigaScratchReplay.h"
#include "widgets/kis_scratch_pad.h"
#include "GigaPenPressure.h"
#include "widgets/kis_curve_widget.h"
#include "GigaSavedPresets.h"
#include "widgets/GigaPresetEditorUndo.h"
#include <brushengine/GigaTaper.h>
#include <kis_categorized_list_view.h>
#include "tool/GigaSelectionEdge.h"
#include "tool/GigaLassoSmoother.h"
#include "tool/kis_selection_tool_helper.h"
#include "tool/kis_shape_tool_helper.h"
#include <kis_pixel_selection.h>
#include <kis_selection.h>
#include <kis_selection_manager.h>
#include <QThread>
#include <kis_paint_layer.h>
#include <kis_group_layer.h>
#include "GigaColorDrop.h"
#include "kis_tool_utils.h"
#include "GigaBrushPopup.h"
#include "GigaDocumentTabs.h"
#include <QMdiArea>
#include <QMdiSubWindow>
#include "GigaQuickBar.h"
#include <KoResourceServerProvider.h>
#include <kundo2stack.h>
#include "GigaBlobStroke.h"
#include "kis_paintop_preset.h"
#include "GigaBrushSize.h"
#include "kis_popup_palette.h"
#include "kis_paintop_box.h"
#include "KisResourceServerProvider.h"
#include "kis_workspace_resource.h"
#include "kis_canvas_resource_provider.h"
#include <KisResourceModel.h>
#include "widgets/kis_paintop_presets_chooser_popup.h"
#include "widgets/kis_preset_chooser.h"
#include <KisResourceItemChooser.h>
#include <KisResourceItemListView.h>
#include "kis_slider_spin_box.h"
#include "tool/kis_smoothing_options.h"
#include <QComboBox>
#include "input/kis_input_manager.h"
#include <QKeyEvent>
#include <QToolButton>
#include <KoCanvasResourceProvider.h>

#include "GigaFloatingPanel.h"
#include "GigaFloatingPanelManager.h"
#include "GigaInterfaceModes.h"
#include "KisMainWindow.h"
#include "KisDocument.h"
#include "KisPart.h"
#include "GigaSketchLayer.h"
#include "GigaSketchLayerActions.h"
#include "GigaGrayscaleView.h"
#include <GigaHandleLook.h>
#include <KisHandlePainterHelper.h>
#include "GigaUndoToast.h"
#include "opengl/kis_opengl_canvas2.h"
#include <kxmlguifactory.h>
#include <commands_new/KisMergeLabeledLayersCommand.h>
#include "kis_config.h"
#include "GigaReferenceBoard.h"
#include "GigaNote.h"
#include "GigaNoteActions.h"
#include "GigaNoteEditor.h"
#include "GigaNoteInteraction.h"
#include "dialogs/kis_dlg_preferences.h"
#include <QClipboard>
#include <QMenu>
#include <KoSelection.h>
#include <KoShapeManager.h>
#include "GigaZoomOption.h"
#include "canvas/kis_canvas_controller.h"
#include "canvas/GigaViewAnimator.h"
#include "KisReferenceImage.h"
#include "KisReferenceImagesLayer.h"
#include "KisView.h"
#include "kis_canvas2.h"
#include "KisViewManager.h"
#include "kis_action_manager.h"
#include "kis_action.h"
#include "kis_node_manager.h"
#include "kis_coordinates_converter.h"
#include <kis_image.h>
#include <kis_simple_stroke_strategy.h>
#include <kis_paint_device.h>
#include <QCryptographicHash>
#include "GigaBackgroundMemoryTrimmer.h"
#include "tiles3/swap/GigaTileMemoryTrim.h"
#include <kis_layer.h>
#include <KoToolManager.h>
#include <KoToolRegistry.h>
#include <kis_action_registry.h>
#include <KConfigGroup>
#include <KSharedConfig>
#include <KoPointerEvent.h>
#include <kis_tool.h>
#include <kis_tool_paint.h>
#include "kis_grid_config.h"
#include "kis_grid_manager.h"
#include "canvas/kis_abstract_canvas_widget.h"
#include "kis_canvas_decoration.h"
#include "kis_zoom_manager.h"
#include "kis_config_notifier.h"
#include <GigaBranding.h>
#include <kis_icon_utils.h>
#include "GigaMotion.h"
#include "GigaAccent.h"
#include "GigaBlenderBridge.h"
#include "kis_file_layer.h"
#include "kis_transform_mask.h"
#include "kis_transform_mask_params_interface.h"
#include "kis_node_commands_adapter.h"
#include <kis_layer_properties_icons.h>
#include "kis_layer_utils.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <kundo2stack.h>
#include <klocalizedstring.h>
#include <KoCanvasResourceProvider.h>
#include <KoColor.h>
#include <KoProperties.h>
#include <KoColorSpaceRegistry.h>

#include <QApplication>
#include <QFormLayout>
#include <QDomDocument>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextLayout>
#include <QCheckBox>
#include <QDir>
#include <QDropEvent>
#include <QMimeData>
#include <QLabel>
#include <QBuffer>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QDirIterator>
#include <QProcess>
#include <QtMath>
#include <QStandardPaths>
#include <QToolBar>
#include "GigaDrawingTimer.h"
#include "GigaTimelapse.h"
#include "GigaTimelapseButton.h"
#include <QRegularExpression>
#include <QKeyEvent>
#include <QMenuBar>
#include <QMouseEvent>
#include <GigaBackgroundLayer.h>
#include "kis_node_dummies_graph.h"
#include "kis_shape_controller.h"
#include "GigaBackgroundLayerActions.h"
#include "tool/GigaSmartGuides.h"
#include <QTreeView>
#include <QTreeWidget>
#include <QSpinBox>
#include <QPushButton>
#include "GigaClipping.h"
#include "KisApplication.h"
#include "kis_node_filter_proxy_model.h"
#include "kis_node_model.h"
#include "input/GigaCanvasHud.h"
#include "kis_display_color_converter.h"
#include "GigaSelectionBar.h"
#include "GigaCanvasTags.h"
#include "input/kis_input_profile.h"
#include "input/kis_input_profile_manager.h"
#include "input/kis_shortcut_configuration.h"
#include <KoResourcePaths.h>
#include <QRegularExpression>
#include <QPainter>
#include <QPointer>
#include <QStatusBar>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <QTimer>
#include <QThread>

#include <cmath>
#include <algorithm>
#include <climits>
#include <cstdio>
#include <functional>

// Mark synthetic events as coming from the system, the way QtTest and
// QtWebEngine do (QEvent befriends this class name). Some tools cancel a
// stroke whose release is not "spontaneous" (e.g. KisToolOutlineBase).
class QSpontaneKeyEvent
{
public:
    static void setSpontaneous(QEvent *event) { event->setSpontaneous(); }
};

namespace
{
int s_failures = 0;

// Krita's message handler hides qDebug/qWarning; write straight to stderr.
void report(bool ok, const char *name, const QString &detail)
{
    if (!ok) ++s_failures;
    fprintf(stderr, "GIGA_SELFTEST %s %s: %s\n", ok ? "PASS" : "FAIL", name, qPrintable(detail));
}

void info(const QString &text)
{
    fprintf(stderr, "GIGA_SELFTEST INFO %s\n", qPrintable(text));
}

QString rectText(const QRect &r)
{
    return QStringLiteral("%1,%2 %3x%4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
}

/// Let queued work (deleteLater, singleShot(0), layouts) run.
void pump(int rounds = 5)
{
    for (int i = 0; i < rounds; ++i) {
        qApp->processEvents();
        // The tests run inside a timer callback, where processEvents() leaves
        // deleteLater() requests alone; a real return to the event loop
        // would run them. Without this, widgets Qt already retired (e.g.
        // old panel-group tab bars) linger and get poked by the test.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
}

/**
 * Press at @p localStart on @p target, move to @p globalEnd in @p steps
 * steps, run @p beforeRelease (to look at in-drag state), release.
 */
void drag(QWidget *target, const QPoint &localStart, const QPoint &globalEnd, int steps = 5,
          const std::function<void()> &beforeRelease = {})
{
    const QPoint g0 = target->mapToGlobal(localStart);
    QMouseEvent press(QEvent::MouseButtonPress, localStart, g0, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(target, &press);
    // Like Qt: while a widget grabs the mouse, it gets the events.
    QPointer<QWidget> pressed = target;
    auto receiver = [&pressed]() -> QWidget * {
        QWidget *grabber = QWidget::mouseGrabber();
        return grabber ? grabber : pressed.data();
    };
    for (int i = 1; i <= steps; ++i) {
        const QPoint g = g0 + (globalEnd - g0) * i / steps;
        QWidget *r = receiver();
        if (!r) return;
        QMouseEvent move(QEvent::MouseMove, r->mapFromGlobal(g), g, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(r, &move);
    }
    if (beforeRelease) beforeRelease();
    QWidget *r = receiver();
    if (!r) return;
    QMouseEvent release(QEvent::MouseButtonRelease, r->mapFromGlobal(globalEnd), globalEnd, Qt::LeftButton,
                        Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(r, &release);
    pump();
}

QWidget *dropHighlight(KisMainWindow *w)
{
    QWidget *h = w->findChild<QWidget *>(QStringLiteral("GigaDropHighlight"), Qt::FindDirectChildrenOnly);
    return (h && h->isVisible()) ? h : nullptr;
}

// ---------------------------------------------------------------------------
// Tests. Add new ones here and to the table in runNamed().

/// In-window floating panels: float, drag back into the docks, highlight size.
void testPanels(KisMainWindow *w)
{
    GigaFloatingPanelManager *m = w->gigaFloatingPanels();
    QWidget *canvas = w->centralWidget();
    if (!m || !canvas) { report(false, "setup", QStringLiteral("no manager or canvas")); return; }
    w->applyGigaLayout();
    pump();

    QDockWidget *hist = w->dockWidget(QStringLiteral("History"));
    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    QDockWidget *chan = w->dockWidget(QStringLiteral("ChannelDocker"));
    if (!hist || !layers || !chan) { report(false, "setup", QStringLiteral("missing panels")); return; }
    info(QStringLiteral("window %1x%2 canvas %3").arg(w->width()).arg(w->height()).arg(rectText(canvas->geometry())));

    const QRect mid(canvas->geometry().center() - QPoint(150, 150), QSize(300, 300));
    const QRect window = w->rect();
    auto highlightOk = [w, window](const char *name) {
        QWidget *h = dropHighlight(w);
        report(h && window.contains(h->geometry()) && h->width() <= 400, name,
               h ? QStringLiteral("highlight ") + rectText(h->geometry()) : QStringLiteral("no highlight"));
    };
    const QPoint grab(30, 8); // on the title bar

    // Float and dock with the API.
    m->floatPanel(hist, mid);
    pump();
    report(m->isFloating(hist), "float", QStringLiteral("History floating"));
    m->dockPanel(hist);
    pump();
    report(!m->isFloating(hist) && w->tabifiedDockWidgets(layers).contains(hist), "dock-home",
           QStringLiteral("History back in the Layers group"));

    // Drop onto a docked panel: joins its tab group.
    m->floatPanel(hist, mid);
    layers->raise(); // its tab to the front, so its position is current
    pump();
    drag(hist, grab, layers->mapToGlobal(layers->rect().center()), 5, [&] { highlightOk("onto-layers-highlight"); });
    report(!m->isFloating(hist) && w->tabifiedDockWidgets(layers).contains(hist), "onto-layers",
           QStringLiteral("tabbed with Layers"));

    // Drop at the canvas's left edge: own column beside the toolbox.
    m->floatPanel(chan, mid);
    pump();
    drag(chan, grab, canvas->mapToGlobal(QPoint(5, canvas->height() / 2)), 5, [&] { highlightOk("left-edge-highlight"); });
    report(!m->isFloating(chan) && w->dockWidgetArea(chan) == Qt::LeftDockWidgetArea, "left-edge",
           QStringLiteral("area %1").arg(int(w->dockWidgetArea(chan))));

    // Drop in the middle: stays floating, no highlight.
    m->floatPanel(chan, mid);
    pump();
    bool highlightInMiddle = true;
    drag(chan, grab, canvas->mapToGlobal(canvas->rect().center() + QPoint(40, 40)), 5,
         [&] { highlightInMiddle = dropHighlight(w) != nullptr; });
    report(m->isFloating(chan) && !highlightInMiddle, "middle", QStringLiteral("still floating"));

    // Drop at the right edge (with Layers floating, like the user's setup).
    m->floatPanel(layers, mid.translated(-200, 0));
    pump();
    drag(chan, grab, canvas->mapToGlobal(QPoint(canvas->width() - 5, canvas->height() - 20)), 5,
         [&] { highlightOk("right-edge-highlight"); });
    report(!m->isFloating(chan) && w->dockWidgetArea(chan) == Qt::RightDockWidgetArea, "right-edge",
           QStringLiteral("area %1").arg(int(w->dockWidgetArea(chan))));

    // Tear a docked panel off by its title bar.
    m->dockAll(true);
    pump();
    drag(chan, grab, canvas->mapToGlobal(canvas->rect().center()), 8);
    report(m->isFloating(chan), "tear-off", QStringLiteral("Channels floating after title drag"));
    m->dockAll(true);
}

/// The main window's tab bar that has a tab titled @p title (a docked panel group).
QTabBar *tabBarWith(KisMainWindow *w, const QString &title, int *index)
{
    for (QTabBar *bar : w->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (!bar->isVisible()) continue;
        for (int i = 0; i < bar->count(); ++i) {
            if (bar->tabText(i) == title) { *index = i; return bar; }
        }
    }
    return nullptr;
}

void clickTab(QTabBar *bar, int index)
{
    const QPoint p = bar->tabRect(index).center();
    const QPoint g = bar->mapToGlobal(p);
    QMouseEvent press(QEvent::MouseButtonPress, p, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, p, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &release);
    pump();
}

/// Leave the Welcome page (it hides every panel): open a new document.
KisDocument *openTestDocument(KisMainWindow *w)
{
    KisDocument *doc = KisPart::instance()->createDocument();
    KisPart::instance()->addDocument(doc, false);
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    doc->newImage(QStringLiteral("selftest"), 2000, 1500, cs, KoColor(Qt::white, cs), KisConfig::RASTER_LAYER, 1, QString(), 1.0);
    w->showDocument(doc);
    pump(20);
    return doc;
}

/// Autosaves of never-saved documents go to $HOME (the test's throw-away
/// home) and must be named after Giga Sketch, not "krita-...", so stock
/// Krita's startup recovery never offers (or deletes) them.

// Blender bridge (feature/blender-bridge): a fake Blender add-on talks to the
// bridge over its socket; a "send" frame adds one File Layer above the active
// layer (active layer unchanged), a second one only reloads it, a "refresh"
// frame never adds layers, and requestRefresh() asks Blender for a picture.
void testBlenderBridge(KisMainWindow *w)
{
    GigaBlenderBridge *bridge = GigaBlenderBridge::instance();
    report(bridge != nullptr, "blender-bridge-started", bridge ? bridge->socketPath() : QString());
    if (!bridge) return;
    KisDocument *doc = openTestDocument(w);
    KisImageSP image = doc->image();
    KisViewManager *vm = w->viewManager();

    const QString folder = QDir::home().filePath(QStringLiteral("blender"));
    QDir().mkpath(folder);
    const QString png = QDir(folder).filePath(QStringLiteral("test-Camera.png"));
    const QString png2 = QDir(folder).filePath(QStringLiteral("test-Other.png"));
    QImage pic(image->width(), image->height(), QImage::Format_ARGB32);
    pic.fill(QColor(255, 0, 0));
    pic.save(png);
    pic.save(png2);

    QLocalSocket client;
    client.connectToServer(bridge->socketPath());
    QElapsedTimer t; t.start();
    while ((client.state() != QLocalSocket::ConnectedState || bridge->clientCount() < 1) && t.elapsed() < 3000) pump(1);
    report(bridge->clientCount() == 1, "blender-connect", QString::number(bridge->clientCount()));

    auto sendMsg = [&](const QJsonObject &o) {
        client.write(QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n');
        client.flush();
    };
    auto readMsg = [&]() -> QJsonObject {
        QElapsedTimer rt; rt.start();
        while (!client.canReadLine() && rt.elapsed() < 3000) { pump(1); client.waitForReadyRead(10); }
        if (!client.canReadLine()) return QJsonObject();
        return QJsonDocument::fromJson(client.readLine()).object();
    };
    auto frame = [&](const QString &path, const QString &reason) {
        QJsonObject o{{"type", "frame"}, {"version", 1}, {"path", path}, {"width", image->width()},
                      {"height", image->height()}, {"name", "Blender: Camera"}, {"reason", reason}};
        sendMsg(o);
        QJsonObject m = readMsg();
        while (!m.isEmpty() && m.value("type").toString() != "ack") m = readMsg(); // skip "canvas" news
        return m;
    };
    auto countLayers = [&](const QString &path) {
        int n = 0;
        KisLayerUtils::recursiveApplyNodes(image->root(), [&](KisNodeSP node) {
            if (KisFileLayer *fl = qobject_cast<KisFileLayer*>(node.data())) {
                if (QFileInfo(fl->path()).absoluteFilePath() == QFileInfo(path).absoluteFilePath()) n++;
            }
        });
        return n;
    };

    sendMsg(QJsonObject{{"type", "hello"}, {"version", 1}, {"app", "selftest"}, {"folder", folder}});
    const QJsonObject canvas = readMsg();
    report(canvas.value("type").toString() == "canvas" && canvas.value("width").toInt() == image->width()
           && canvas.value("height").toInt() == image->height(),
           "blender-canvas-size", QString::fromUtf8(QJsonDocument(canvas).toJson(QJsonDocument::Compact)));

    if (KisView *view = w->activeView()) { // headless: hand the view to the view manager
        view->viewManager()->setCurrentView(view);
        pump(10);
    }
    vm->nodeManager()->slotNonUiActivatedNode(image->root()->firstChild());
    pump(5);
    if (!vm->activeNode() && w->activeView()) {
        // Still none (headless): set the node where Krita reads it.
        w->activeView()->setCurrentNode(image->root()->firstChild());
        w->activeView()->canvasBase()->resourceManager()->setResource(
            KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(image->root()->firstChild())));
        pump(5);
    }
    KisNodeSP activeBefore = vm->activeNode();
    report(activeBefore && activeBefore == image->root()->firstChild(), "blender-test-active-set",
           activeBefore ? activeBefore->name() : QStringLiteral("none"));
    const int topBefore = image->root()->childCount();
    QJsonObject ack = frame(png, "send");
    pump(10);
    report(ack.value("result").toString() == "created" && countLayers(png) == 1
           && image->root()->childCount() == topBefore + 1,
           "blender-send-creates-layer", QString::fromUtf8(QJsonDocument(ack).toJson(QJsonDocument::Compact)));
    report(vm->activeNode() == activeBefore, "blender-active-layer-kept",
           vm->activeNode() ? vm->activeNode()->name() : QStringLiteral("none"));
    KisNodeSP added = activeBefore ? activeBefore->nextSibling() : KisNodeSP();
    report(added && qobject_cast<KisFileLayer*>(added.data()) && added->name() == "Blender: Camera",
           "blender-layer-above-active", added ? added->name() : QStringLiteral("nothing above"));

    // The picture arrives in the background: wait until the canvas shows red.
    t.restart();
    QColor c;
    while (t.elapsed() < 5000) {
        pump(2);
        image->projection()->pixel(image->width() / 2, image->height() / 2, &c);
        if (c.red() > 200 && c.green() < 50) break;
    }
    report(c.red() > 200 && c.green() < 50, "blender-picture-shown", c.name());

    ack = frame(png, "send");
    report(ack.value("result").toString() == "updated" && countLayers(png) == 1,
           "blender-send-again-updates", QString::fromUtf8(QJsonDocument(ack).toJson(QJsonDocument::Compact)));

    // Fast path: raw pixels in a shared-memory file, decoded on a worker
    // thread; the file is deleted after reading. Blue this time.
    {
        const QString raw = QDir::home().filePath(QStringLiteral("gigasketch-blender-test-1.rgba"));
        QFile rf(raw);
        rf.open(QIODevice::WriteOnly);
        QByteArray row(image->width() * 4, 0);
        for (int x = 0; x < image->width(); ++x) { row[4 * x + 2] = char(255); row[4 * x + 3] = char(255); }
        for (int y = 0; y < image->height(); ++y) rf.write(row);
        rf.close();
        QElapsedTimer rt; rt.start();
        sendMsg(QJsonObject{{"type", "rendering"}, {"version", 1}});
        pump(5);
        QWidget *bar = bridge->progress()->widget();
        report(bar && bar->isVisible() && bridge->progress()->text().contains("rendering"),
               "blender-progress-rendering", bridge->progress()->text());
        QJsonObject o{{"type", "frame"}, {"version", 1}, {"path", png}, {"width", image->width()},
                      {"height", image->height()}, {"name", "Blender: Camera"}, {"reason", "send"}, {"raw", raw}};
        sendMsg(o);
        QJsonObject rawAck = readMsg();
        while (!rawAck.isEmpty() && rawAck.value("type").toString() != "ack") rawAck = readMsg();
        const qint64 ms = rt.elapsed();
        QColor b;
        added->original()->pixel(image->width() / 2, image->height() / 2, &b);
        report(rawAck.value("result").toString() == "updated" && b.blue() > 200 && b.red() < 50 && !QFile::exists(raw),
               "blender-raw-frame", QStringLiteral("%1 %2 in %3 ms, raw file %4").arg(rawAck.value("result").toString(), b.name())
               .arg(ms).arg(QFile::exists(raw) ? "left" : "deleted"));
        report(bridge->progress()->text().contains("updated"), "blender-progress-updated", bridge->progress()->text());
        // "Nothing changed" never shows a bar.
        QElapsedTimer ft; ft.start();
        while (ft.elapsed() < 2500) pump(1);
        sendMsg(QJsonObject{{"type", "unchanged"}, {"version", 1}});
        pump(5);
        report(!bar || !bar->isVisible(), "blender-progress-hidden", QString());
        // The PNG is the old way: put red back for the checks below.
        sendMsg(QJsonObject{{"type", "frame"}, {"version", 1}, {"path", png}, {"width", image->width()},
                            {"height", image->height()}, {"name", "Blender: Camera"}, {"reason", "send"}});
        QJsonObject back = readMsg();
        while (!back.isEmpty() && back.value("type").toString() != "ack") back = readMsg();
        t.restart();
        while (t.elapsed() < 5000) {
            pump(2);
            added->original()->pixel(image->width() / 2, image->height() / 2, &b);
            if (b.red() > 200) break;
        }
    }

    ack = frame(png2, "refresh");
    report(ack.value("result").toString() == "ignored" && countLayers(png2) == 0,
           "blender-refresh-never-adds", QString::fromUtf8(QJsonDocument(ack).toJson(QJsonDocument::Compact)));

    const int asked = bridge->requestRefresh();
    const QJsonObject refresh = readMsg();
    report(asked == 1 && refresh.value("type").toString() == "refresh" && refresh.value("width").toInt() == image->width(),
           "blender-refresh-request", QString::fromUtf8(QJsonDocument(refresh).toJson(QJsonDocument::Compact)));

    ack = frame(QDir(folder).filePath("missing.png"), "send");
    report(ack.value("result").toString() == "ignored", "blender-missing-file-ignored",
           QString::fromUtf8(QJsonDocument(ack).toJson(QJsonDocument::Compact)));

    // Step 2: the picture is saved inside the .kra. Save, delete the PNG,
    // reopen: the layer still shows red, no "file not found" error, and
    // Convert to Paint Layer (= freeze) keeps the picture.
    KisFileLayer *blenderLayer = qobject_cast<KisFileLayer*>(added.data());
    report(blenderLayer && blenderLayer->gigaIsBlenderLayer(), "blender-layer-flagged", QString());
    const QString kra = QDir::home().filePath(QStringLiteral("blender-test.kra"));
    bool saved = doc->exportDocumentSync(kra, "application/x-krita");
    QFile::remove(png);
    KisDocument *reopened = KisPart::instance()->createDocument();
    const bool opened = saved && reopened->openPath(kra, KisDocument::DontAddToRecent);
    KisFileLayer *loaded = nullptr;
    if (opened) {
        KisLayerUtils::recursiveApplyNodes(reopened->image()->root(), [&](KisNodeSP node) {
            if (KisFileLayer *fl = qobject_cast<KisFileLayer*>(node.data())) loaded = fl;
        });
    }
    QColor saved_c;
    bool noError = false;
    if (loaded) {
        loaded->original()->pixel(image->width() / 2, image->height() / 2, &saved_c);
        noError = true;
        for (const KisBaseNode::Property &p : loaded->sectionModelProperties()) {
            if (p.id == KisLayerPropertiesIcons::layerError.id()) noError = false;
        }
    }
    report(saved && opened && loaded && loaded->gigaIsBlenderLayer(), "blender-kra-reopened",
           QStringLiteral("saved %1, opened %2, layer %3").arg(saved).arg(opened).arg(loaded ? loaded->name() : QStringLiteral("none")));
    report(saved_c.red() > 200 && saved_c.green() < 50, "blender-kra-picture-without-png", saved_c.name());
    report(noError, "blender-kra-no-missing-file-error", QString());
    if (loaded) {
        // Blender sends again (green this time) while that document is shown:
        // the layer picks up the new PNG although it wasn't watching it.
        w->showDocument(reopened);
        if (KisView *view = w->activeView()) { view->viewManager()->setCurrentView(view); }
        pump(10);
        pic.fill(QColor(0, 255, 0));
        pic.save(png);
        ack = frame(png, "send");
        t.restart();
        QColor g;
        while (t.elapsed() < 5000) {
            pump(2);
            loaded->original()->pixel(image->width() / 2, image->height() / 2, &g);
            if (g.green() > 200 && g.red() < 50) break;
        }
        report(ack.value("result").toString() == "updated" && g.green() > 200 && g.red() < 50,
               "blender-reopened-layer-updates", QStringLiteral("%1 %2").arg(ack.value("result").toString(), g.name()));
        pic.fill(QColor(255, 0, 0)); // back to red for the freeze check
        pic.save(png);
        frame(png, "send");
        t.restart();
        while (t.elapsed() < 5000) {
            pump(2);
            loaded->original()->pixel(image->width() / 2, image->height() / 2, &g);
            if (g.red() > 200) break;
        }
        KisNodeSP paint = KisLayerUtils::convertToPaintLayer(reopened->image(), loaded).get();
        reopened->image()->waitForDone();
        QColor pc;
        if (paint && paint->paintDevice()) paint->paintDevice()->pixel(image->width() / 2, image->height() / 2, &pc);
        report(paint && paint->inherits("KisPaintLayer") && pc.red() > 200 && pc.green() < 50,
               "blender-freeze-to-paint-layer", paint ? QStringLiteral("%1 %2").arg(paint->name(), pc.name()) : QStringLiteral("none"));
    }
    // reopened is shown in the window now; the test run ends with the app.

    client.disconnectFromServer();
    t.restart();
    while (bridge->clientCount() > 0 && t.elapsed() < 3000) pump(1);
    report(bridge->clientCount() == 0 && bridge->requestRefresh() == 0, "blender-disconnect", QString());
}

// Giga tool icons: loadIcon() returns our line-art icon when one exists
// (feature/giga-tool-icons).
void testToolIcons(KisMainWindow *w)
{
    Q_UNUSED(w);
    const char *prefix = KisIconUtils::useDarkIcons() ? "dark_" : "light_";
    int same = 0, total = 0;
    for (const char *name : {"krita_tool_freehand", "krita_tool_color_fill", "krita_tool_gradient", "calligraphy",
                             "tool_rect_selection", "krita_tool_move", "tool_crop", "krita_tool_color_sampler"}) {
        const QImage a = KisIconUtils::loadIcon(QLatin1String(name)).pixmap(32, 32).toImage();
        const QImage b = QIcon(QStringLiteral(":/giga-icons/") + QLatin1String(prefix) + QLatin1String(name)
                               + QStringLiteral(".svg")).pixmap(32, 32).toImage();
        total++;
        if (!a.isNull() && a == b) same++;
    }
    report(same == total, "icons-giga-used", QStringLiteral("%1/%2").arg(same).arg(total));
}

void testAutosaveName(KisMainWindow *w)
{
    // Startup recovery: was a recovery dialog opened for files already in $HOME?
    // (selftest.sh starts with an empty home; put files there by hand to check
    // that stock Krita's "krita-*" autosaves are ignored and ours are offered.)
    bool recoveryDialog = false;
    for (QWidget *top : QApplication::topLevelWidgets()) {
        recoveryDialog = recoveryDialog || (top->isVisible() && top->inherits("KisAutoSaveRecoveryDialog"));
    }
    const QStringList patterns = {QStringLiteral("*-autosave.kra"), QStringLiteral(".*-autosave.kra")};
    const QStringList before = QDir::home().entryList(patterns, QDir::Files | QDir::Hidden);
    info(QStringLiteral("autosaves in home at start: %1; recovery dialog open: %2")
             .arg(before.isEmpty() ? QStringLiteral("none") : before.join(QStringLiteral(", ")))
             .arg(recoveryDialog ? QStringLiteral("yes") : QStringLiteral("no")));

    KisDocument *doc = openTestDocument(w);
    if (!doc) { report(false, "setup", QStringLiteral("no document")); return; }
    doc->setModified(true);
    QMetaObject::invokeMethod(doc, "slotAutoSave"); // what the autosave timer calls

    QStringList found;
    QElapsedTimer waited;
    waited.start();
    while (found.isEmpty() && waited.elapsed() < 15000) { // saving runs in the background
        pump(5);
        found = QDir::home().entryList(patterns, QDir::Files | QDir::Hidden);
        for (const QString &name : before) found.removeAll(name); // only the new one
    }
    const QString expected = GigaBranding::appName() + QStringLiteral("-");
    bool ok = !found.isEmpty();
    for (const QString &name : found) ok = ok && (name.startsWith(expected) || name.startsWith(QLatin1Char('.') + expected));
    report(ok, "autosave-name", found.isEmpty() ? QStringLiteral("no autosave file after 15 s") : found.join(QStringLiteral(", ")));
}

/// User report: moving a floating panel looks choppy. Times each step of a
/// drag across the canvas: the move itself (geometry, snapping, dock-drop
/// check) and the repaint that follows.
void testPanelCollapse(KisMainWindow *w)
{
    openTestDocument(w);
    w->applyGigaLayout();
    pump(20);
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!modes) { report(false, "setup", QStringLiteral("no modes")); return; }
    modes->setMode(GigaInterfaceModes::Photoshop); // our panel headers
    pump(20);
    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    if (!layers) { report(false, "setup", QStringLiteral("no Layers panel")); return; }

    // The docked panels on screen in the right column.
    QList<QDockWidget *> column;
    Q_FOREACH (QDockWidget *d, w->findChildren<QDockWidget *>()) {
        const bool right = !d->isHidden() && !d->isFloating() && w->dockWidgetArea(d) == Qt::RightDockWidgetArea;
        if (!right) continue;
        // (tabs behind another sit off screen)
        if (d->geometry().x() >= 0 && d->width() > 100 && dynamic_cast<GigaPanelTitleBar *>(d->titleBarWidget())) {
            column << d;
        }
    }
    if (column.isEmpty()) { report(false, "setup", QStringLiteral("no docked panels on the right")); return; }
    auto settle = [] { for (int i = 0; i < 6; ++i) { pump(10); QThread::msleep(30); } };
    for (int width : {300, 480}) {
        w->resizeDocks({layers}, {width}, Qt::Horizontal);
        settle();
        const int before = layers->width();
        auto check = [&](const QList<QDockWidget *> &docks, const QString &what) {
            for (bool collapse : {true, false}) {
                Q_FOREACH (QDockWidget *d, docks) {
                    static_cast<GigaPanelTitleBar *>(d->titleBarWidget())->setCollapsed(collapse);
                    settle();
                    report(collapse ? d->height() <= 30 : d->height() > 100, "height",
                           QStringLiteral("%1 is %2 high").arg(d->objectName()).arg(d->height()));
                }
                Q_FOREACH (QDockWidget *d, column) {
                    if (d->width() == before) continue;
                    report(false, "width", QStringLiteral("%1 %2: %3 is %4, was %5").arg(what,
                           collapse ? QStringLiteral("collapsed") : QStringLiteral("expanded"),
                           d->objectName()).arg(d->width()).arg(before));
                    return;
                }
                report(true, "width", QStringLiteral("%1 %2 at %3").arg(what,
                       collapse ? QStringLiteral("collapsed") : QStringLiteral("expanded")).arg(before));
            }
        };
        Q_FOREACH (QDockWidget *d, column) check({d}, d->objectName());
        check(column, QStringLiteral("whole column"));
    }
}

void testPanelStack(KisMainWindow *w)
{
    openTestDocument(w);
    pump(20);
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!modes) { report(false, "setup", QStringLiteral("no modes")); return; }
    modes->setMode(GigaInterfaceModes::Photoshop);
    pump(20);
    Q_FOREACH (QDockWidget *d, w->findChildren<QDockWidget *>()) {
        if (d->objectName() != QLatin1String("ToolBox")) d->hide();
    }
    const QStringList ids = {"SpecificColorSelector", "WideGamutColorSelector", "KisLayerBox", "PresetDocker",
                             "GigaDrawingTimer", "GigaLayerStack"};
    QList<QDockWidget *> docks;
    Q_FOREACH (const QString &id, ids) {
        QDockWidget *d = w->dockWidget(id);
        if (!d) { report(false, "setup", QStringLiteral("no ") + id); return; }
        docks << d;
    }
    auto settle = [] { for (int i = 0; i < 6; ++i) { pump(10); QThread::msleep(30); } };
    Q_FOREACH (QDockWidget *d, docks) {
        d->setFloating(false);
        w->addDockWidget(Qt::RightDockWidgetArea, d);
        d->show();
    }
    w->tabifyDockWidget(docks[0], docks[1]);
    docks[1]->raise();
    settle();
    const QList<QDockWidget *> shown = docks.mid(1);
    const QString shot = qEnvironmentVariable("GIGA_SHOT");
    for (bool collapse : {true, false}) {
        Q_FOREACH (QDockWidget *d, shown) {
            auto *bar = dynamic_cast<GigaPanelTitleBar *>(d->titleBarWidget());
            if (!bar) { report(false, "setup", QStringLiteral("no header on ") + d->objectName()); return; }
            bar->setCollapsed(collapse);
            settle();
        }
        Q_FOREACH (QDockWidget *d, shown) {
            info(QStringLiteral("%1 %2: %3").arg(collapse ? "collapsed" : "expanded", d->objectName(), rectText(d->geometry())));
        }
        if (collapse) {
            const int gap = docks[2]->geometry().top() - docks[1]->geometry().bottom();
            report(gap <= 12, "stack-gap", QString::number(gap));
        }
        if (!shot.isEmpty()) w->grab().save(shot + (collapse ? "-collapsed.png" : "-expanded.png"));
    }
}

void testSlateMode(KisMainWindow *w)
{
    openTestDocument(w);
    pump(20);
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!modes) { report(false, "setup", QStringLiteral("no modes")); return; }
    modes->setMode(GigaInterfaceModes::Photoshop);
    pump(20);
    const QString before = w->gigaCurrentThemeName();
    const QString styleBefore = qApp->style()->name();
    const QString shot = qEnvironmentVariable("GIGA_SHOT");
    for (int round = 0; round < 2; ++round) {
        modes->setMode(GigaInterfaceModes::Slate);
        for (int i = 0; i < 6; ++i) { pump(10); QThread::msleep(60); }
        report(w->gigaCurrentThemeName() == QLatin1String("Giga Slate"), "slate-theme", w->gigaCurrentThemeName());
        QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
        QDockWidget *presets = w->dockWidget(QStringLiteral("PresetDocker"));
        report(layers && dynamic_cast<GigaPanelTitleBar *>(layers->titleBarWidget()), "slate-headers",
               QStringLiteral("Layers has our header"));
        if (round == 0) {
            // Three groups stacked: Color, Layers, Brush Presets, all on screen.
            QDockWidget *color = w->dockWidget(QStringLiteral("WideGamutColorSelector"));
            const bool stacked = color && layers && presets && color->x() > 0 && layers->x() > 0 && presets->x() > 0
                && layers->y() > color->geometry().bottom() && presets->y() > layers->geometry().bottom();
            report(stacked, "slate-layout", color && layers && presets
                   ? rectText(color->geometry()) + " " + rectText(layers->geometry()) + " " + rectText(presets->geometry())
                   : QStringLiteral("missing panel"));
            if (!shot.isEmpty()) w->grab().save(shot + "-slate.png");
            // The Layers card: a gap above its tab group, rounded bottom corner.
            {
                const QImage img = w->grab().toImage();
                const qreal dpr = img.devicePixelRatio();
                auto at = [&](const QPoint &p) { return img.pixelColor(p * dpr); };
                const QRect r = layers->geometry();
                report(at(r.bottomLeft() + QPoint(40, 3)) == GigaSlateCards::gapColor(), "slate-gap",
                       at(r.bottomLeft() + QPoint(40, 3)).name());
                report(at(r.bottomLeft() + QPoint(0, 0)) == GigaSlateCards::gapColor(), "slate-card-corner",
                       at(r.bottomLeft()).name());
            }
            const int usual = GigaSlateStyle::cornerRadius();
            for (int radius : {0, GigaSlateStyle::MAX_RADIUS}) {
                GigaSlateStyle::setCornerRadius(radius);
                pump(10);
                report(GigaSlateStyle::cornerRadius() == radius, "slate-corners", QString::number(radius));
                if (!shot.isEmpty()) w->grab().save(shot + QStringLiteral("-slate-%1.png").arg(radius));
            }
            GigaSlateStyle::setCornerRadius(usual);
            {
                KisDlgPreferences prefs(w);
                QSlider *slider = prefs.findChild<QSlider *>(QStringLiteral("GigaCornerRadius"));
                report(slider && slider->value() == usual && slider->maximum() == GigaSlateStyle::MAX_RADIUS,
                       "slate-slider", slider ? QString::number(slider->value()) : QStringLiteral("missing"));
            }
        }
        modes->setMode(GigaInterfaceModes::Photoshop);
        pump(20);
        report(w->findChildren<GigaSlateCards *>().isEmpty(), "slate-cards-gone", QStringLiteral("none left"));
        report(qApp->style()->name() == styleBefore && !qApp->property("gigaCornerRadius").isValid(), "slate-style-back",
               qApp->style()->name() + QStringLiteral(" / ") + styleBefore);
        report(w->gigaCurrentThemeName() == before, "slate-theme-back",
               w->gigaCurrentThemeName() + QStringLiteral(" / ") + before);
    }

    // Another theme picked in Slate: headers, tabs and gaps follow it, and
    // Slate still has it after leaving and coming back, and after a restart.
    auto settle = []() { for (int i = 0; i < 6; ++i) { pump(10); QThread::msleep(60); } };
    const QString picked = QStringLiteral("Krita dark orange");
    modes->setMode(GigaInterfaceModes::Slate);
    settle();
    w->gigaSetTheme(picked);
    settle();
    report(w->gigaCurrentThemeName() == picked, "slate-pick-theme", w->gigaCurrentThemeName());
    const QColor window = qApp->palette().color(QPalette::Window);
    if (QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"))) {
        QWidget *header = layers->titleBarWidget();
        const QImage img = header->grab().toImage();
        const QColor seen = img.pixelColor(img.width() / 2, img.height() / 3);
        report(seen == GigaSlateCards::headerColor() && seen.rgb() == window.darker(125).rgb(), "slate-header-follows-theme",
               seen.name() + QStringLiteral(" window ") + window.name());
    }
    int tabBars = 0, tabBarsRight = 0;
    Q_FOREACH (QTabBar *bar, w->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
        ++tabBars;
        if (bar->styleSheet().contains(window.name())) ++tabBarsRight;
    }
    report(tabBars > 0 && tabBars == tabBarsRight, "slate-tabs-follow-theme",
           QStringLiteral("%1 of %2").arg(tabBarsRight).arg(tabBars));
    if (!shot.isEmpty()) w->grab().save(shot + "-slate-picked.png");
    // A light theme: dark names on the headers, dark icons on the panel strip.
    w->gigaSetTheme(QStringLiteral("Krita bright"));
    settle();
    if (QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"))) {
        QLabel *title = layers->titleBarWidget()->findChild<QLabel *>();
        const QColor text = title ? title->palette().color(QPalette::WindowText) : QColor(Qt::white);
        report(text.lightness() < 100, "slate-light-header-text", text.name());
    }
    if (QToolBar *strip = w->findChild<QToolBar *>(QStringLiteral("GigaPanelStrip"))) {
        const QImage icon = strip->actions().first()->icon().pixmap(22, 22).toImage();
        int solid = 0, light = 0;
        for (int y = 0; y < icon.height(); ++y) {
            for (int x = 0; x < icon.width(); ++x) {
                const QColor c = icon.pixelColor(x, y);
                if (c.alpha() < 200) continue;
                ++solid;
                if (c.lightness() > 127) ++light;
            }
        }
        report(solid > 0 && light == 0, "strip-icons-follow-theme", QStringLiteral("%1 light of %2").arg(light).arg(solid));
    }
    if (!shot.isEmpty()) w->grab().save(shot + "-slate-bright.png");
    w->gigaSetTheme(picked);
    settle();
    modes->setMode(GigaInterfaceModes::Photoshop);
    settle();
    report(w->gigaCurrentThemeName() == before, "slate-picked-theme-back", w->gigaCurrentThemeName());
    modes->setMode(GigaInterfaceModes::Slate);
    settle();
    report(w->gigaCurrentThemeName() == picked, "slate-remembers-theme", w->gigaCurrentThemeName());
    // What a new window does at startup.
    modes->restoreSavedMode();
    settle();
    report(w->gigaCurrentThemeName() == picked
               && KSharedConfig::openConfig()->group(QStringLiteral("theme")).readEntry("Theme", QString()) == picked,
           "slate-theme-after-start", w->gigaCurrentThemeName());
    modes->setMode(GigaInterfaceModes::Photoshop);
    settle();
    report(w->gigaCurrentThemeName() == before, "slate-theme-back-after-start", w->gigaCurrentThemeName());
}

void testPanelMove(KisMainWindow *w)
{
    GigaFloatingPanelManager *m = w->gigaFloatingPanels();
    QWidget *canvas = w->centralWidget();
    if (!m || !canvas) { report(false, "setup", QStringLiteral("no manager or canvas")); return; }
    openTestDocument(w);
    w->applyGigaLayout();
    pump(20);

    const QStringList ids = {QStringLiteral("History"), QStringLiteral("KisLayerBox"), QStringLiteral("PresetDocker"),
                             QStringLiteral("WideGamutColorSelector")};
    for (int variant = 0; variant < 2; ++variant)
    for (const QString &id : ids) {
        const bool collapsed = variant == 1; // header only: is it the content's repaint?
        QDockWidget *dock = w->dockWidget(id);
        if (!dock) { info(QStringLiteral("no panel ") + id); continue; }
        const QPoint c = canvas->geometry().center();
        m->floatPanel(dock, QRect(c - QPoint(400, 250), QSize(320, 450)));
        pump(20);
        GigaFloatingPanel *frame = qobject_cast<GigaFloatingPanel *>(dock->parentWidget());
        if (!frame) { report(false, qPrintable(id), QStringLiteral("did not float")); continue; }

        if (collapsed) { frame->setCollapsed(true); pump(10); }
        const QPoint grab(30, 8);
        const QPoint g0 = dock->mapToGlobal(grab);
        QMouseEvent press(QEvent::MouseButtonPress, grab, g0, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(dock, &press);
        const int steps = 90;
        qint64 moveNs = 0, paintNs = 0, worstFrameNs = 0;
        QElapsedTimer total;
        total.start();
        for (int i = 1; i <= steps; ++i) {
            const QPoint g = g0 + QPoint(i * 6, (i % 30) * 3);
            QElapsedTimer t;
            t.start();
            QMouseEvent move(QEvent::MouseMove, dock->mapFromGlobal(g), g, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(dock, &move);
            const qint64 a = t.nsecsElapsed();
            qApp->processEvents(); // the repaint (and the flush to the screen)
            const qint64 b = t.nsecsElapsed();
            moveNs += a;
            paintNs += b - a;
            worstFrameNs = qMax(worstFrameNs, b);
        }
        const qint64 totalNs = total.nsecsElapsed();
        QMouseEvent release(QEvent::MouseButtonRelease, dock->mapFromGlobal(g0), g0, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(dock, &release);
        pump(10);
        info(QStringLiteral("%1%7: per step move %2 ms, repaint %3 ms, worst step %4 ms, total %5 ms for %6 steps")
                 .arg(id).arg(moveNs / steps / 1e6, 0, 'f', 2).arg(paintNs / steps / 1e6, 0, 'f', 2)
                 .arg(worstFrameNs / 1e6, 0, 'f', 1).arg(totalNs / 1e6, 0, 'f', 0).arg(steps)
                 .arg(collapsed ? QStringLiteral(" (collapsed)") : QString()));
        if (collapsed) frame->setCollapsed(false);
        m->dockAll(true);
        pump(10);
    }
    report(true, "panelmove", QStringLiteral("timings above"));
}

/// User report: dragging a panel "feels like it's on a grid" with several
/// panels floating. A panel far away must not pull the dragged one; a panel
/// right beside it still must. (Ctrl = no snapping is checked by hand:
/// synthetic events don't update the keyboard modifiers.)
void testPanelSnap(KisMainWindow *w)
{
    GigaFloatingPanelManager *m = w->gigaFloatingPanels();
    QWidget *canvas = w->centralWidget();
    if (!m || !canvas) { report(false, "setup", QStringLiteral("no manager or canvas")); return; }
    openTestDocument(w);
    w->applyGigaLayout();
    pump(20);
    QDockWidget *movingDock = w->dockWidget(QStringLiteral("History"));
    QDockWidget *otherDock = w->dockWidget(QStringLiteral("PresetDocker"));
    if (!movingDock || !otherDock) { report(false, "setup", QStringLiteral("missing panels")); return; }

    const QPoint c = canvas->geometry().center();
    info(QStringLiteral("canvas %1").arg(rectText(canvas->geometry())));
    m->floatPanel(movingDock, QRect(c + QPoint(-350, -250), QSize(200, 200)));
    m->floatPanel(otherDock, QRect(c + QPoint(50, 150), QSize(200, 150)));
    pump(20);
    auto frameOf = [](QDockWidget *dock) { return qobject_cast<GigaFloatingPanel *>(dock->parentWidget()); };
    GigaFloatingPanel *moving = frameOf(movingDock);
    GigaFloatingPanel *other = frameOf(otherDock);
    if (!moving || !other) { report(false, "setup", QStringLiteral("did not float")); return; }

    // Drag the History frame so its left edge ends up `wantLeft`.
    auto dragLeftTo = [&](int wantLeft) {
        const QPoint grab(30, 8);
        const QPoint delta(wantLeft - moving->geometry().left(), 0);
        drag(movingDock, grab, movingDock->mapToGlobal(grab) + delta, 20);
        pump(10);
    };

    // 1. The other panel is far below: its left edge 5 px away must not pull.
    const QRect far = other->geometry();
    dragLeftTo(far.left() - 5);
    report(moving->geometry().left() == far.left() - 5, "far-panel-no-snap",
           QStringLiteral("moving %1, other %2").arg(rectText(moving->geometry()), rectText(far)));

    // 2. The other panel sits beside it (same height band): end 5 px short of
    //    touching it, it must snap to touch.
    other->setGeometry(QRect(QPoint(moving->geometry().right() + 300, moving->geometry().top()), QSize(200, 200)));
    pump(10);
    const QRect beside = other->geometry();
    dragLeftTo(beside.left() - 5 - moving->width());
    report(moving->geometry().right() + 1 == beside.left(), "beside-panel-snaps",
           QStringLiteral("moving %1, other %2").arg(rectText(moving->geometry()), rectText(beside)));

    // 3. Slow drag in 1 px steps in open space: the panel must follow every
    //    pixel (it used to stick to its own previous position and jump).
    other->move(other->geometry().translated(0, 400).topLeft());
    pump(10);
    {
        const QPoint grab(30, 8);
        QPoint pointer = movingDock->mapToGlobal(grab);
        const QPoint start = moving->geometry().topLeft();
        drag(movingDock, grab, pointer + QPoint(25, 0), 25);
        pump(10);
        const int moved = moving->geometry().left() - start.x();
        report(moved == 25, "slow-drag-follows",
               QStringLiteral("pointer moved 25 px in 1 px steps, panel moved %1 px").arg(moved));
    }

    m->dockAll(true);
    pump(10);
}

QTabBar *tabBarWith(KisMainWindow *w, const QString &title, int *index);

/// Crash report: Photoshop mode -> Studio, then drag a panel-group tab.
/// Steps are printed before they run, so a crash shows where it happened.
void testModeSwitchTabDrag(KisMainWindow *w)
{
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!modes) { report(false, "setup", QStringLiteral("no modes")); return; }
    openTestDocument(w);
    const QList<int> order = {int(GigaInterfaceModes::Studio), int(GigaInterfaceModes::Photoshop), int(GigaInterfaceModes::Studio),
                              int(GigaInterfaceModes::Photoshop)};
    for (int mode : order) {
        modes->setMode(mode);
        pump(20);
        const QString tag = mode == GigaInterfaceModes::Studio ? QStringLiteral("studio") : QStringLiteral("photoshop");
        auto groupBars = [w]() {
            int n = 0;
            for (QTabBar *bar : w->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
                if (bar->isVisible() && bar->count() >= 2) ++n;
            }
            return n;
        };
        if (groupBars() == 0) { // no panel groups in this layout: make some
            w->applyGigaLayout();
            pump(20);
        }
        int bars = 0;
        for (QTabBar *bar : w->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
            if (!bar->isVisible() || bar->count() < 2) continue;
            ++bars;
            info(QStringLiteral("%1: drag tab '%2' of %3 tabs (movable=%4)").arg(tag, bar->tabText(0)).arg(bar->count()).arg(bar->isMovable()));
            // Sideways along the bar: reordering, no tear-off.
            const QRect r = bar->tabRect(0);
            drag(bar, r.center(), bar->mapToGlobal(QPoint(r.center().x() + r.width() + 10, r.center().y())), 6);
        }
        report(bars > 0, qPrintable(tag + QStringLiteral("-reorder")), QStringLiteral("survived %1 tab bars").arg(bars));

        // Tear a tab off onto the canvas (the drag that first showed the crash).
        GigaFloatingPanelManager *m = w->gigaFloatingPanels();
        QDockWidget *hist = w->dockWidget(QStringLiteral("History"));
        int idx = -1;
        if (hist) hist->raise();
        pump(10);
        QTabBar *bar = hist ? tabBarWith(w, hist->windowTitle(), &idx) : nullptr;
        if (hist && !bar) { // not in a group in this layout: regroup
            w->applyGigaLayout();
            pump(20);
            hist->raise();
            pump(10);
            bar = tabBarWith(w, hist->windowTitle(), &idx);
        }
        if (m && bar) {
            drag(bar, bar->tabRect(idx).center(), w->centralWidget()->mapToGlobal(w->centralWidget()->rect().center()), 8);
            report(m->isFloating(hist), qPrintable(tag + QStringLiteral("-tearoff")), QStringLiteral("History floating"));
            m->dockAll(true);
            pump(10);
        } else {
            report(false, qPrintable(tag + QStringLiteral("-tearoff")), QStringLiteral("History tab not found"));
        }
    }
}

/// User report: float a panel, then switch tabs in a docked group on the
/// right -> the floating panel disappears.
void testTabSwitch(KisMainWindow *w)
{
    GigaFloatingPanelManager *m = w->gigaFloatingPanels();
    QWidget *canvas = w->centralWidget();
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!m || !canvas || !modes) { report(false, "setup", QStringLiteral("no manager, canvas or modes")); return; }

    openTestDocument(w);

    for (int run = 0; run < 6; ++run) {
        const int mode = qEnvironmentVariableIsSet("GIGA_MODE") ? qEnvironmentVariableIntValue("GIGA_MODE") : (run < 3 ? int(GigaInterfaceModes::Studio) : int(GigaInterfaceModes::Photoshop));
        const int how = qEnvironmentVariableIsSet("GIGA_HOW") ? qEnvironmentVariableIntValue("GIGA_HOW") : run % 3; // 0 = API, 1 = drag its tab, 2 = drag its title bar
        modes->setMode(mode);
        pump(10);
        w->applyGigaLayout();
        pump(10);
        const QString tag = (mode == GigaInterfaceModes::Studio ? QStringLiteral("studio") : QStringLiteral("photoshop"))
            + (how == 0 ? QStringLiteral("-api") : how == 1 ? QStringLiteral("-tabdrag") : QStringLiteral("-titledrag"));

        QDockWidget *hist = w->dockWidget(QStringLiteral("History"));
        QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
        if (!hist || !layers) { report(false, "setup", QStringLiteral("missing panels")); return; }
        const QRect mid(canvas->geometry().center() - QPoint(150, 150), QSize(300, 300));
        hist->raise();
        pump(10);
        const QPoint target = canvas->mapToGlobal(canvas->rect().center());
        if (how == 0) {
            m->floatPanel(hist, mid);
        } else if (how == 1) {
            int idx = -1;
            QTabBar *bar = tabBarWith(w, hist->windowTitle(), &idx);
            if (!bar) { report(false, qPrintable(tag), QStringLiteral("History has no tab")); continue; }
            drag(bar, bar->tabRect(idx).center(), target, 8);
        } else {
            drag(hist, QPoint(30, 8), target, 8);
        }
        pump(10);
        if (!m->isFloating(hist)) { report(false, qPrintable(tag), QStringLiteral("did not float")); m->dockAll(true); pump(10); continue; }
        GigaFloatingPanel *frame = qobject_cast<GigaFloatingPanel *>(hist->parentWidget());
        info(tag + QStringLiteral(": floating=%1 frameVisible=%2 frameHidden=%3 windowVisible=%4 histHidden=%5 frameGeom=%6")
                 .arg(m->isFloating(hist)).arg(frame && frame->isVisible()).arg(frame && frame->isHidden())
                 .arg(w->isVisible()).arg(hist->isHidden()).arg(frame ? rectText(frame->geometry()) : QString()));

        const QRect canvasBefore = canvas->geometry();
        // Every tab of every visible docked group: click it, check History.
        QList<QTabBar *> bars = w->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly);
        int clicks = 0;
        bool ok = true;
        QString firstBad;
        for (QTabBar *bar : bars) {
            if (!bar->isVisible()) continue;
            for (int i = 0; i < bar->count(); ++i) {
                const QString t = bar->tabText(i);
                clickTab(bar, i);
                ++clicks;
                frame = qobject_cast<GigaFloatingPanel *>(hist->parentWidget());
                bool visible = frame && frame->isVisible() && !hist->isHidden();
                QString cover;
                if (visible) {
                    // What is really on top at the panel's center?
                    QWidget *top = w->childAt(frame->geometry().center());
                    if (!top || !(top == frame || frame->isAncestorOf(top))) {
                        visible = false;
                        QWidget *topLevelChild = top;
                        while (topLevelChild && topLevelChild->parentWidget() != w) topLevelChild = topLevelChild->parentWidget();
                        cover = top ? QStringLiteral(" covered by %1 '%2' (window child %3 '%4' %5 hidden=%6)")
                                          .arg(QString::fromLatin1(top->metaObject()->className()), top->objectName(),
                                               topLevelChild ? QString::fromLatin1(topLevelChild->metaObject()->className()) : QString(),
                                               topLevelChild ? topLevelChild->objectName() : QString(),
                                               topLevelChild ? rectText(topLevelChild->geometry()) : QString())
                                          .arg(topLevelChild && topLevelChild->isHidden())
                                    : QStringLiteral(" nothing at center");
                    }
                }
                if (!visible && ok) {
                    ok = false;
                    firstBad = QStringLiteral("after clicking tab '%1': frame=%2 frameVisible=%3 dockHidden=%4 parent=%5")
                                   .arg(t).arg(frame != nullptr).arg(frame && frame->isVisible()).arg(hist->isHidden())
                                   .arg(hist->parentWidget() ? QString::fromLatin1(hist->parentWidget()->metaObject()->className()) : QStringLiteral("none")) + cover;
                }
            }
        }
        info(tag + QStringLiteral(": canvas %1 -> %2").arg(rectText(canvasBefore), rectText(canvas->geometry())));
        report(ok && clicks > 0, qPrintable(tag + QStringLiteral("-click-tabs")),
               ok ? QStringLiteral("History still shown after %1 tab clicks").arg(clicks) : firstBad);
        m->dockAll(true);
        pump(10);
    }
}

/// What's on screen after a mode switch: docked panels (with their side),
/// toolbars, menu bar, status bar. Used to check that two switches into the
/// same mode give the same layout.
QString layoutSignature(KisMainWindow *w)
{
    QStringList docks;
    for (QDockWidget *dock : w->findChildren<QDockWidget *>()) {
        if (dock->isVisible()) docks << dock->objectName() + QLatin1Char('@') + QString::number(int(w->dockWidgetArea(dock)));
    }
    docks.sort();
    QStringList bars;
    for (QToolBar *bar : w->findChildren<QToolBar *>()) {
        if (bar->isVisible()) bars << bar->objectName() + QLatin1Char('@') + QString::number(int(w->toolBarArea(bar)));
    }
    bars.sort();
    return QStringLiteral("menu=%1 status=%2 bars=[%3] docks=[%4]")
        .arg(w->menuBar()->isVisible()).arg(w->statusBar()->isVisible())
        .arg(bars.join(QLatin1Char(' ')), docks.join(QLatin1Char(' ')));
}

/// A mode switch that rebuilds the menus (into/out of Studio) used to
/// re-apply the stale saved layout before restoring the mode's own one.
/// Checks: no extra restore, same layout each time a mode is entered,
/// Procreate still hides the bars. Prints how long each switch took.
void testModeSwitchRestore(KisMainWindow *w)
{
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    if (!modes) { report(false, "setup", QStringLiteral("no modes")); return; }
    openTestDocument(w);
    const char *names[] = {"studio", "photoshop", "procreate"};
    using M = GigaInterfaceModes;
    // Every ordered pair of modes appears at least once; the second half
    // repeats it so each mode is entered more than once.
    const QList<int> order = {M::Photoshop, M::Studio, M::Photoshop, M::Procreate, M::Studio, M::Procreate, M::Photoshop,
                              M::Studio, M::Photoshop, M::Procreate, M::Studio, M::Procreate, M::Photoshop};
    QHash<int, QString> seen;
    int current = -1;
    for (int mode : order) {
        const int before = w->gigaSavedLayoutRestores();
        QElapsedTimer timer;
        timer.start();
        modes->setMode(mode);
        const qint64 ms = timer.elapsed();
        pump(20);
        const QString tag = current < 0 ? QString::fromLatin1(names[mode])
                                        : QString::fromLatin1(names[current]) + QStringLiteral("->") + QString::fromLatin1(names[mode]);
        const int extra = w->gigaSavedLayoutRestores() - before;
        info(QStringLiteral("%1: %2 ms, saved-layout re-applies %3").arg(tag).arg(ms).arg(extra));
        report(extra == 0, qPrintable(tag + QStringLiteral("-no-extra-restore")), QStringLiteral("%1 extra").arg(extra));
        const QString sig = layoutSignature(w);
        if (current >= 0 && seen.contains(mode)) {
            report(seen.value(mode) == sig, qPrintable(tag + QStringLiteral("-same-layout")),
                   seen.value(mode) == sig ? sig : QStringLiteral("was %1 now %2").arg(seen.value(mode), sig));
        } else {
            info(tag + QStringLiteral(": ") + sig);
        }
        if (current >= 0) seen.insert(mode, sig); // (the very first state may predate the test)
        if (mode == M::Procreate) {
            report(!w->menuBar()->isVisible(), qPrintable(tag + QStringLiteral("-bars-hidden")), sig);
        }
        current = mode;
    }
}

/// User report: float a panel in Studio, cycle through the other modes,
/// back in Studio the panel is gone. Each mode should get its floating
/// panels back.
void testModeFloating(KisMainWindow *w)
{
    GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>();
    GigaFloatingPanelManager *m = w->gigaFloatingPanels();
    if (!modes || !m) { report(false, "setup", QStringLiteral("no modes or manager")); return; }
    openTestDocument(w);
    const char *names[] = {"studio", "photoshop", "procreate"};
    using M = GigaInterfaceModes;
    QWidget *canvas = w->centralWidget();
    for (int start : {int(M::Studio), int(M::Photoshop)}) {
        const QString tag = QString::fromLatin1(names[start]);
        modes->setMode(start);
        pump(20);
        QDockWidget *hist = w->dockWidget(QStringLiteral("History"));
        if (!hist) { report(false, "setup", QStringLiteral("no History")); return; }
        const QRect mid(canvas->geometry().center() - QPoint(150, 150), QSize(300, 300));
        m->floatPanel(hist, mid);
        pump(10);
        info(tag + QStringLiteral(": History floating=%1 visible=%2").arg(m->isFloating(hist)).arg(hist->isVisible()));
        // Two full cycles, like pressing F9 six times.
        for (int i = 1; i <= 6; ++i) {
            const int mode = (start + i) % 3;
            modes->setMode(mode);
            pump(20);
            info(QStringLiteral("  -> %1: History floating=%2 visible=%3 key=%4")
                     .arg(QString::fromLatin1(names[mode])).arg(m->isFloating(hist)).arg(hist->isVisible())
                     .arg(KisConfig(true).readEntry<QString>(QStringLiteral("gigaModeFloatingPanels%1").arg(start), QString())));
        }
        report(m->isFloating(hist) && hist->isVisible(), qPrintable(tag + QStringLiteral("-floating-kept")),
               QStringLiteral("floating=%1 visible=%2").arg(m->isFloating(hist)).arg(hist->isVisible()));
        m->dockAll(true);
        pump(10);
    }
}

/// Reference Board: send to Board / back, arrange + undo, save/reload,
/// resample, and click-to-focus in the panel.
// Interface motion: reveal() and crossFade() put a cover on top that removes
// itself when the fade ends; nothing when animations are off (feature/ui-motion).
void testMotion(KisMainWindow *w)
{
    auto covers = [](QWidget *on) {
        int n = 0;
        for (QObject *c : on->children()) {
            if (QString::fromLatin1(c->metaObject()->className()) == QLatin1String("QWidget")
                && static_cast<QWidget *>(c)->testAttribute(Qt::WA_TransparentForMouseEvents)
                && static_cast<QWidget *>(c)->geometry() == on->rect()) n++;
        }
        return n;
    };
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
    openTestDocument(w); // a canvas on screen, so the snapshot shows one
    pump(10);
    GigaMotion::setEnabled(true);
    QWidget *target = w->centralWidget();
    if (!target) { report(false, "motion-setup", QStringLiteral("no central widget")); return; }
    const int base = covers(target);
    GigaMotion::reveal(target, 120);
    pump(2);
    report(covers(target) == base + 1, "motion-reveal-cover", QString::number(covers(target) - base));
    wait(400);
    report(covers(target) == base, "motion-reveal-cleans-up", QString::number(covers(target) - base));

    const QPixmap before = GigaMotion::snapshot(w);
    report(!before.isNull(), "motion-snapshot", QStringLiteral("%1x%2").arg(before.width()).arg(before.height()));
    if (!qEnvironmentVariableIsEmpty("GIGA_MOTION_DUMP")) before.save(qEnvironmentVariable("GIGA_MOTION_DUMP"));
    const int wbase = covers(w);
    GigaMotion::crossFade(w, before, 180);
    pump(2);
    report(covers(w) == wbase + 1, "motion-crossfade-cover", QString::number(covers(w) - wbase));
    wait(450);
    report(covers(w) == wbase, "motion-crossfade-cleans-up", QString::number(covers(w) - wbase));

    GigaMotion::setEnabled(false);
    GigaMotion::reveal(target, 120);
    pump(2);
    report(covers(target) == base, "motion-off", QString::number(covers(target) - base));
    GigaMotion::setEnabled(true);
}

void testReferenceBoard(KisMainWindow *w)
{
    using namespace GigaReferenceBoard;
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }

    // Three references: a big photo-like one and two small ones.
    QList<KoShape *> shapes;
    const QList<QPair<QSize, QColor>> specs = {{QSize(3000, 2000), Qt::red}, {QSize(300, 600), Qt::green}, {QSize(500, 200), Qt::blue}};
    int z = 0;
    for (const auto &spec : specs) {
        QImage img(spec.first, QImage::Format_ARGB32);
        img.fill(spec.second);
        KisReferenceImage *ref = KisReferenceImage::fromQImage(*canvas->coordinatesConverter(), img);
        ref->setZIndex(z++);
        shapes.append(ref);
    }
    // Shrink the big one on the canvas (as if scaled down by hand).
    shapes[0]->setTransformation(QTransform::fromScale(0.1, 0.1));
    canvas->addCommand(KisReferenceImagesLayer::addReferenceImages(doc, shapes));
    pump(10);
    KisSharedPtr<KisReferenceImagesLayer> layer = doc->referenceImagesLayer();
    if (!layer || layer->referenceImages().size() != 3) { report(false, "setup", QStringLiteral("references not added")); return; }
    const QVector<KisReferenceImage *> refs = layer->referenceImages();

    // fix/refs-over-grid: reference images draw above the grid (the grid
    // used to share their rank and, added later, drew over them).
    {
        KisGridConfig grid = doc->gridConfig();
        const bool wasShown = grid.showGrid();
        grid.setShowGrid(true);
        w->viewManager()->gridManager()->setGridConfig(grid);
        pump(3);
        int gridAt = -1, refsAt = -1, guidesAt = -1;
        if (KisAbstractCanvasWidget *cw = dynamic_cast<KisAbstractCanvasWidget *>(canvas->canvasWidget())) {
            const QList<KisCanvasDecorationSP> decos = cw->decorations();
            for (int i = 0; i < decos.size(); ++i) {
                if (decos[i]->id() == QLatin1String("grid")) gridAt = i;
                if (decos[i]->id() == QLatin1String("referenceImagesDecoration")) refsAt = i;
                if (decos[i]->id() == QLatin1String("guides-decoration")) guidesAt = i;
            }
        }
        report(gridAt >= 0 && refsAt > gridAt && (guidesAt < 0 || guidesAt > refsAt), "refs-over-grid",
               QStringLiteral("draw order: grid %1, references %2, guides %3").arg(gridAt).arg(refsAt).arg(guidesAt));
        grid.setShowGrid(wasShown);
        w->viewManager()->gridManager()->setGridConfig(grid);
        pump(3);
    }

    // feature/refboard-flip-image: the Board reads an image's flip from its
    // canvas transform, with the rotation taken out.
    {
        KisReferenceImage *r = refs[0];
        const QTransform saved = r->transformation();
        const QSizeF s = r->size();
        const QTransform mirrorH(-1, 0, 0, 1, s.width(), 0), mirrorV(1, 0, 0, -1, 0, s.height());
        QTransform r90;
        r90.rotate(90);
        QTransform r180;
        r180.rotate(180);
        const QList<QPair<QTransform, int>> cases = {
            {QTransform(), 0}, {mirrorH, 1}, {mirrorV, 2}, {mirrorH * mirrorV, 3}, {r180, 3}, {r90, 0},
            {mirrorH * r90, 1}, {mirrorV * r90, 2}, {mirrorH * mirrorV * r90, 3}, {QTransform::fromScale(0.1, 0.1) * mirrorH, 1}};
        QString got;
        bool allRight = true;
        for (const auto &c : cases) {
            r->setTransformation(c.first);
            const BoardFlips f = boardFlips(r);
            const int v = (f.horizontal ? 1 : 0) | (f.vertical ? 2 : 0);
            got += QString::number(v);
            allRight &= v == c.second;
        }
        r->setTransformation(saved);
        report(allRight, "board-flip-read", QStringLiteral("got %1, want 0123301231").arg(got));
    }

    QDockWidget *dock = w->dockWidget(QStringLiteral("GigaReferenceBoard"));
    report(dock != nullptr, "board-dock", dock ? QStringLiteral("registered") : QStringLiteral("missing"));
    if (!dock) return;
    dock->show();
    dock->raise();
    pump(10);
    QWidget *boardView = dock->findChild<QWidget *>(QStringLiteral("GigaReferenceBoardView"));
    if (!boardView) { report(false, "board-view", QStringLiteral("missing")); return; }

    // Send two to the Board: hidden on the canvas, placed on the Board.
    const QTransform canvasTransform1 = refs[1]->transformation();
    canvas->addCommand(sendToBoard({refs[1], refs[2]}, layer.data(), Settings::load()));
    pump(10);
    bool ok = refs[1]->isOnBoard() && refs[2]->isOnBoard() && !refs[1]->isVisible() && refs[0]->isVisible()
        && refs[1]->boardRect().isValid() && !refs[1]->boardRect().intersects(refs[2]->boardRect());
    report(ok, "send-to-board", QStringLiteral("board images: %1").arg(boardView->property("imageCount").toInt()));
    report(boardView->property("imageCount").toInt() == 2, "board-shows-images",
           QString::number(boardView->property("imageCount").toInt()));

    // Undo, redo.
    doc->undoStack()->undo();
    pump(5);
    ok = !refs[1]->isOnBoard() && refs[1]->isVisible() && boardView->property("imageCount").toInt() == 0;
    doc->undoStack()->redo();
    pump(5);
    ok = ok && refs[1]->isOnBoard();
    report(ok, "board-undo-redo", QString());

    // Click-to-focus on the Board.
    pump(20); // camera animation
    QPointF center;
    QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 0));
    {
        const QPoint p = center.toPoint();
        QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(boardView, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(boardView, &release);
        pump(5);
    }
    report(boardView->property("focusedIndex").toInt() == 0, "board-click-focus",
           QStringLiteral("focused %1 (clicked %2,%3)").arg(boardView->property("focusedIndex").toInt()).arg(center.x()).arg(center.y()));
    {
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(boardView, &esc);
        pump(5);
    }
    report(boardView->property("focusedIndex").toInt() == -1, "board-esc-overview", QString());

    // Ctrl+click samples the color (image 0 in z order is the green one).
    pump(20);
    QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 0));
    {
        const QPoint p = center.toPoint();
        QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier);
        QCoreApplication::sendEvent(boardView, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::ControlModifier);
        QCoreApplication::sendEvent(boardView, &release);
        pump(5);
    }
    const QColor picked = canvas->resourceManager()->foregroundColor().toQColor();
    report(picked == QColor(Qt::green), "board-ctrl-click-color", picked.name());

    // Drag an image on the Board and let go: it must stay where it was
    // dropped, with no glide from the old spot (user report: rubber-banding).
    {
        QElapsedTimer settle; // let the Esc fly-to finish (real time, not event rounds)
        settle.start();
        while (settle.elapsed() < 450) pump(1);
    }
    QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 1));
    {
        const QPoint start = center.toPoint();
        const QPoint end = start + QPoint(40, 25);
        drag(boardView, start, boardView->mapToGlobal(end), 8);
        qreal worst = 0.0;
        QElapsedTimer watch;
        watch.start();
        while (watch.elapsed() < 300) { // longer than any animation
            QPointF now;
            QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, now), Q_ARG(int, 1));
            worst = qMax(worst, QLineF(now, QPointF(end)).length());
            if (qEnvironmentVariableIsSet("GIGA_TRACE_DROP")) info(QStringLiteral("t=%1 at %2,%3 (drop %4,%5, start %6,%7)").arg(watch.elapsed()).arg(now.x()).arg(now.y()).arg(end.x()).arg(end.y()).arg(start.x()).arg(start.y()));
            pump(1);
        }
        report(worst < 1.5, "board-drop-no-rubberband", QStringLiteral("farthest from drop point: %1 px").arg(worst, 0, 'f', 1));
        doc->undoStack()->undo(); // put it back for the checks below
        pump(5);
    }

    // Canvas-style navigation on the Board (bindings from Canvas Input
    // Settings): Shift+Space drag rotates, the reset key turns it back,
    // Ctrl+Space drag zooms toward the press point.
    {
        auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
        wait(300);
        auto navDrag = [boardView](const QPointF &from, const QPointF &to, Qt::KeyboardModifiers mods) {
            QKeyEvent spaceDown(QEvent::KeyPress, Qt::Key_Space, mods);
            QCoreApplication::sendEvent(boardView, &spaceDown);
            const QPoint a = from.toPoint();
            QMouseEvent press(QEvent::MouseButtonPress, a, boardView->mapToGlobal(a), Qt::LeftButton, Qt::LeftButton, mods);
            QCoreApplication::sendEvent(boardView, &press);
            for (int i = 1; i <= 8; ++i) {
                const QPoint p = (from + (to - from) * i / 8.0).toPoint();
                QMouseEvent move(QEvent::MouseMove, p, boardView->mapToGlobal(p), Qt::NoButton, Qt::LeftButton, mods);
                QCoreApplication::sendEvent(boardView, &move);
            }
            const QPoint b = to.toPoint();
            QMouseEvent release(QEvent::MouseButtonRelease, b, boardView->mapToGlobal(b), Qt::LeftButton, Qt::NoButton, mods);
            QCoreApplication::sendEvent(boardView, &release);
            QKeyEvent spaceUp(QEvent::KeyRelease, Qt::Key_Space, mods);
            QCoreApplication::sendEvent(boardView, &spaceUp);
            pump(3);
        };
        const QPointF mid(boardView->width() / 2.0, boardView->height() / 2.0);
        const qreal r = qMin(mid.x(), mid.y()) * 0.6;

        // A quarter turn: from right of center to below it = +90°.
        navDrag(mid + QPointF(r, 0), mid + QPointF(0, r), Qt::ShiftModifier);
        const qreal turned = boardView->property("rotation").toReal();
        report(qAbs(turned - 90.0) < 1.0, "board-shift-space-rotate", QStringLiteral("%1°").arg(turned, 0, 'f', 1));

        // Clicking a turned image still hits it.
        QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 1));
        {
            const QPoint p = center.toPoint();
            QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &press);
            QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &release);
            pump(3);
        }
        report(boardView->property("focusedIndex").toInt() == 1, "board-rotated-click-focus",
               QString::number(boardView->property("focusedIndex").toInt()));
        report(qAbs(boardView->property("rotation").toReal() - 90.0) < 1.0, "board-focus-keeps-rotation", QString());
        {
            QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &esc);
        }
        wait(400);

        // The canvas "Reset Canvas Rotation" key (F1 here) resets the Board.
        KisAction *reset = w->viewManager()->actionManager()->actionByName(QStringLiteral("reset_canvas_rotation"));
        // (A fresh test config may have none: then the profile's reset key, 5.)
        const QKeySequence resetKey = reset && !reset->shortcut().isEmpty() ? reset->shortcut() : QKeySequence(Qt::Key_5);
        if (!resetKey.isEmpty()) {
            const QKeyCombination combo = resetKey[0];
            QKeyEvent key(QEvent::KeyPress, combo.key(), combo.keyboardModifiers());
            QCoreApplication::sendEvent(boardView, &key);
            QKeyEvent up(QEvent::KeyRelease, combo.key(), combo.keyboardModifiers());
            QCoreApplication::sendEvent(boardView, &up);
            wait(350);
        }
        const qreal afterReset = boardView->property("rotation").toReal();
        report(!resetKey.isEmpty() && qAbs(afterReset) < 0.01, "board-reset-rotation-key",
               QStringLiteral("%1 -> %2°").arg(resetKey.toString()).arg(afterReset, 0, 'f', 2));

        // Ctrl+Space drag up 100 px = twice the zoom, toward the press point.
        wait(100);
        QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 1));
        const qreal zoomBefore = boardView->property("zoom").toReal();
        navDrag(center, center - QPointF(0, 100), Qt::ControlModifier);
        const qreal ratio = boardView->property("zoom").toReal() / zoomBefore;
        QPointF centerAfter;
        QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, centerAfter), Q_ARG(int, 1));
        const qreal moved = QLineF(center, centerAfter).length();
        const bool toward = GigaZoomOption::isTowardPointer();
        report(qAbs(ratio - 2.0) < 0.05 && (!toward || moved < 1.5), "board-ctrl-space-zoom",
               QStringLiteral("x%1, press point moved %2 px (toward pointer: %3)").arg(ratio, 0, 'f', 2).arg(moved, 0, 'f', 1).arg(toward));
        {
            QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &esc);
        }
        wait(400);

        // Flipping the canvas flips the Board (Look > Flip With Canvas, on by default).
        KisCanvasController *controller = dynamic_cast<KisCanvasController *>(canvas->canvasController());
        if (controller) {
            controller->mirrorCanvas(true);
            pump(5);
            const bool flipped = boardView->property("mirrored").toBool();
            QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, center), Q_ARG(int, 1));
            {
                const QPoint p = center.toPoint();
                QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(boardView, &press);
                QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(boardView, &release);
                pump(3);
            }
            report(flipped && boardView->property("focusedIndex").toInt() == 1, "board-flips-with-canvas",
                   QStringLiteral("mirrored %1, clicked image %2").arg(flipped).arg(boardView->property("focusedIndex").toInt()));
            {
                QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
                QCoreApplication::sendEvent(boardView, &esc);
            }
            Settings off = Settings::load();
            off.flipWithCanvas = false;
            off.save();
            pump(3);
            const bool stillFlipped = boardView->property("mirrored").toBool();
            off.flipWithCanvas = true;
            off.save();
            controller->mirrorCanvas(false);
            pump(3);
            report(!stillFlipped && !boardView->property("mirrored").toBool(), "board-flip-option-off", QString());
            wait(400);

            // Rotating the canvas turns the Board too (Look > Rotate With Canvas).
            wait(100);
            controller->rotateCanvas(30.0);
            pump(5);
            const qreal followed = boardView->property("rotation").toReal();
            report(qAbs(followed - 30.0) < 0.5, "board-rotates-with-canvas", QStringLiteral("%1°").arg(followed, 0, 'f', 1));
            // Shift+Space on the Board adds its own turn; the reset key over
            // the Board removes only that, back to the canvas angle.
            navDrag(mid + QPointF(r, 0), mid + QPointF(0, r), Qt::ShiftModifier);
            const qreal withOwn = boardView->property("rotation").toReal();
            {
                const QKeyCombination combo = resetKey[0];
                QKeyEvent key(QEvent::KeyPress, combo.key(), combo.keyboardModifiers());
                QCoreApplication::sendEvent(boardView, &key);
                QKeyEvent up(QEvent::KeyRelease, combo.key(), combo.keyboardModifiers());
                QCoreApplication::sendEvent(boardView, &up);
                wait(350);
            }
            const qreal afterOwnReset = boardView->property("rotation").toReal();
            report(qAbs(withOwn - 120.0) < 1.0 && qAbs(afterOwnReset - 30.0) < 0.5, "board-reset-keeps-canvas-angle",
                   QStringLiteral("%1° -> %2°").arg(withOwn, 0, 'f', 1).arg(afterOwnReset, 0, 'f', 1));
            Settings noRotate = Settings::load();
            noRotate.rotateWithCanvas = false;
            noRotate.save();
            pump(3);
            const qreal unfollowed = boardView->property("rotation").toReal();
            noRotate.rotateWithCanvas = true;
            noRotate.save();
            controller->resetCanvasRotation();
            pump(5);
            report(qAbs(unfollowed) < 0.01 && qAbs(boardView->property("rotation").toReal()) < 0.01, "board-rotate-option-off",
                   QStringLiteral("off: %1°").arg(unfollowed, 0, 'f', 1));
        } else {
            report(false, "board-flips-with-canvas", QStringLiteral("no canvas controller"));
        }
    }

    // Delete key over the Board deletes the focused image (also the "clear"
    // action's shortcut, Ctrl+Q for the user); undo brings it back.
    {
        auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
        auto clickImage = [boardView](int index) {
            QPointF c;
            QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, c), Q_ARG(int, index));
            const QPoint p = c.toPoint();
            QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &press);
            QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(boardView, &release);
            pump(3);
        };
        auto pressKey = [boardView](const QKeyCombination &combo) {
            QKeyEvent over(QEvent::ShortcutOverride, combo.key(), combo.keyboardModifiers());
            QCoreApplication::sendEvent(boardView, &over);
            const bool claimed = over.isAccepted();
            QKeyEvent key(QEvent::KeyPress, combo.key(), combo.keyboardModifiers());
            QCoreApplication::sendEvent(boardView, &key);
            QKeyEvent up(QEvent::KeyRelease, combo.key(), combo.keyboardModifiers());
            QCoreApplication::sendEvent(boardView, &up);
            pump(5);
            return claimed;
        };
        wait(300);
        const int countBefore = boardView->property("imageCount").toInt();
        clickImage(1);
        const bool claimed = pressKey(QKeyCombination(Qt::NoModifier, Qt::Key_Delete));
        const int countAfter = boardView->property("imageCount").toInt();
        report(claimed && countAfter == countBefore - 1 && boardView->property("focusedIndex").toInt() == -1,
               "board-delete-key", QStringLiteral("%1 -> %2 images, claimed %3").arg(countBefore).arg(countAfter).arg(claimed));
        doc->undoStack()->undo();
        pump(5);
        report(boardView->property("imageCount").toInt() == countBefore && refs[1]->isOnBoard(), "board-delete-undo",
               QString::number(boardView->property("imageCount").toInt()));
        wait(400);

        KisAction *clear = w->viewManager()->actionManager()->actionByName(QStringLiteral("clear"));
        if (clear && !clear->shortcut().isEmpty()) {
            clickImage(1);
            pressKey(clear->shortcut()[0]);
            report(boardView->property("imageCount").toInt() == countBefore - 1, "board-clear-shortcut-deletes",
                   clear->shortcut().toString());
            doc->undoStack()->undo();
            pump(5);
            wait(400);
        } else {
            info(QStringLiteral("board-clear-shortcut-deletes skipped: \"clear\" has no shortcut here"));
        }
    }

    // Multi-select (feature/refboard-multi-select): left-drag on empty space
    // draws a selection rectangle; a selected image drags the whole
    // selection (one undo step); Delete removes them all; Esc lets go.
    {
        auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
        auto key = [boardView](Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) {
            QKeyEvent over(QEvent::ShortcutOverride, k, m);
            QCoreApplication::sendEvent(boardView, &over);
            const bool claimed = over.isAccepted();
            QKeyEvent press(QEvent::KeyPress, k, m);
            QCoreApplication::sendEvent(boardView, &press);
            QKeyEvent up(QEvent::KeyRelease, k, m);
            QCoreApplication::sendEvent(boardView, &up);
            pump(5);
            return claimed;
        };
        auto centerOf = [boardView](int index) {
            QPointF c;
            QMetaObject::invokeMethod(boardView, "imageWidgetCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, c), Q_ARG(int, index));
            return c;
        };
        QMetaObject::invokeMethod(boardView, "fitAll");
        wait(450);
        const int count = boardView->property("imageCount").toInt();
        // Overview has a 16 px margin: the corners are empty Board.
        const QPoint corner(3, 3);
        const QPoint far(boardView->width() - 3, boardView->height() - 3);
        drag(boardView, corner, boardView->mapToGlobal(far), 8);
        report(count >= 2 && boardView->property("selectedCount").toInt() == count, "board-marquee-selects",
               QStringLiteral("%1 of %2 selected").arg(boardView->property("selectedCount").toInt()).arg(count));
        report(boardView->property("focusedIndex").toInt() == -1 && boardView->property("zoom").toReal() > 0, "board-marquee-no-pan", QString());

        // Drag one selected image: all of them move by the same amount.
        QVector<QPointF> before;
        for (int i = 0; i < count; ++i) before.append(centerOf(i));
        const QPoint start = before[0].toPoint();
        drag(boardView, start, boardView->mapToGlobal(start + QPoint(30, 20)), 6);
        wait(250);
        bool allMoved = true;
        QString moved;
        for (int i = 0; i < count; ++i) {
            const QPointF d = centerOf(i) - before[i];
            moved += QStringLiteral("(%1,%2) ").arg(d.x(), 0, 'f', 1).arg(d.y(), 0, 'f', 1);
            allMoved &= QLineF(d, QPointF(30, 20)).length() < 1.5;
        }
        report(allMoved, "board-move-selection", moved);
        doc->undoStack()->undo(); // one step puts all of them back
        pump(5);
        wait(250);
        bool allBack = true;
        for (int i = 0; i < count; ++i) allBack &= QLineF(centerOf(i), before[i]).length() < 1.5;
        report(allBack, "board-move-selection-undo", QString());

        // Esc clears the selection (and keeps the overview).
        report(key(Qt::Key_Escape) && boardView->property("selectedCount").toInt() == 0, "board-esc-clears-selection",
               QString::number(boardView->property("selectedCount").toInt()));

        // Shift+click adds to the selection, Shift+click again takes it out.
        auto shiftClick = [boardView](const QPointF &c) {
            const QPoint p = c.toPoint();
            QMouseEvent press(QEvent::MouseButtonPress, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier);
            QCoreApplication::sendEvent(boardView, &press);
            QMouseEvent release(QEvent::MouseButtonRelease, p, boardView->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::ShiftModifier);
            QCoreApplication::sendEvent(boardView, &release);
            pump(3);
        };
        shiftClick(centerOf(0));
        shiftClick(centerOf(1));
        const int afterTwo = boardView->property("selectedCount").toInt();
        shiftClick(centerOf(0));
        bool only1 = false;
        QMetaObject::invokeMethod(boardView, "isImageSelected", Qt::DirectConnection, Q_RETURN_ARG(bool, only1), Q_ARG(int, 1));
        report(afterTwo == 2 && boardView->property("selectedCount").toInt() == 1 && only1 && boardView->property("focusedIndex").toInt() == -1,
               "board-shift-click-toggles", QStringLiteral("%1 then %2").arg(afterTwo).arg(boardView->property("selectedCount").toInt()));

        // F focuses the selection (feature/refboard-focus-key): one image =
        // focus it, several = frame them all (selection kept), none = overview.
        {
            const qreal overviewZoom = boardView->property("zoom").toReal();
            const bool claimedF = key(Qt::Key_F); // image 1 is the only one selected now
            wait(400);
            report(claimedF && boardView->property("focusedIndex").toInt() == 1, "board-f-focuses-one",
                   QStringLiteral("claimed %1, focused %2").arg(claimedF).arg(boardView->property("focusedIndex").toInt()));
            key(Qt::Key_Escape); // back out to the overview
            wait(400);
            key(Qt::Key_Escape); // and drop the selection
            shiftClick(centerOf(0));
            shiftClick(centerOf(1));
            // Zoom in on one corner first, so framing has to move the camera.
            for (int i = 0; i < 4; ++i) {
                const QPointF at(boardView->width() * 0.15, boardView->height() * 0.15);
                QWheelEvent wheel(at, boardView->mapToGlobal(at), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                                  Qt::NoScrollPhase, false);
                QCoreApplication::sendEvent(boardView, &wheel);
                pump(2);
            }
            const qreal zoomedIn = boardView->property("zoom").toReal();
            key(Qt::Key_F);
            wait(400);
            const QRect inside = boardView->rect().adjusted(1, 1, -1, -1);
            const QPointF c0 = centerOf(0), c1 = centerOf(1);
            report(boardView->property("focusedIndex").toInt() == -1 && boardView->property("selectedCount").toInt() == 2
                       && inside.contains(c0.toPoint()) && inside.contains(c1.toPoint())
                       && zoomedIn > overviewZoom * 1.2
                       && qAbs(boardView->property("zoom").toReal() - overviewZoom) < 1e-3 * overviewZoom,
                   "board-f-frames-selection",
                   QStringLiteral("focused %1, selected %2, zoom %3 (overview %4, zoomed in %9), centers (%5,%6) (%7,%8)")
                       .arg(boardView->property("focusedIndex").toInt()).arg(boardView->property("selectedCount").toInt())
                       .arg(boardView->property("zoom").toReal()).arg(overviewZoom)
                       .arg(c0.x()).arg(c0.y()).arg(c1.x()).arg(c1.y()).arg(zoomedIn));
            key(Qt::Key_Escape); // drop the selection; the camera stays
            key(Qt::Key_F);      // nothing selected: whole board
            wait(400);
            report(boardView->property("focusedIndex").toInt() == -1
                       && qAbs(boardView->property("zoom").toReal() - overviewZoom) < 1e-3 * overviewZoom,
                   "board-f-none-shows-all",
                   QStringLiteral("zoom %1, overview %2").arg(boardView->property("zoom").toReal()).arg(overviewZoom));
            // Shift+F is left to the window's shortcuts.
            QKeyEvent over(QEvent::ShortcutOverride, Qt::Key_F, Qt::ShiftModifier);
            over.ignore();
            QCoreApplication::sendEvent(boardView, &over);
            report(!over.isAccepted(), "board-shift-f-not-claimed", QString());
        }

        // Scale handles (feature/refboard-scale): dragging the bottom-right
        // handle of a two-image selection scales both by the same factor,
        // around the top-left corner; one undo step puts them back.
        {
            key(Qt::Key_A, Qt::ControlModifier);
            pump(5);
            QVector<QSizeF> sizes;
            QSizeF size;
            for (int i = 0; i < count; ++i) {
                QMetaObject::invokeMethod(boardView, "imageBoardSize", Qt::DirectConnection, Q_RETURN_ARG(QSizeF, size), Q_ARG(int, i));
                sizes.append(size);
            }
            QPointF tl, br;
            QMetaObject::invokeMethod(boardView, "scaleHandleCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, tl), Q_ARG(int, 0));
            QMetaObject::invokeMethod(boardView, "scaleHandleCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, br), Q_ARG(int, 2));
            // Pull the corner a quarter of the way back toward the opposite one: x0.75.
            const QPoint from = br.toPoint();
            const QPointF target = br + (tl - br) * 0.25;
            drag(boardView, from, boardView->mapToGlobal(target.toPoint()), 6);
            wait(250);
            QPointF tlAfter;
            QMetaObject::invokeMethod(boardView, "scaleHandleCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, tlAfter), Q_ARG(int, 0));
            bool sameFactor = true;
            QString ratios;
            qreal first = -1.0;
            for (int i = 0; i < count; ++i) {
                QMetaObject::invokeMethod(boardView, "imageBoardSize", Qt::DirectConnection, Q_RETURN_ARG(QSizeF, size), Q_ARG(int, i));
                const qreal rw = size.width() / sizes[i].width(), rh = size.height() / sizes[i].height();
                ratios += QStringLiteral("%1/%2 ").arg(rw, 0, 'f', 3).arg(rh, 0, 'f', 3);
                if (first < 0) first = rw;
                sameFactor &= qAbs(rw - first) < 0.01 && qAbs(rh - first) < 0.01;
            }
            report(sameFactor && qAbs(first - 0.75) < 0.03 && QLineF(tl, tlAfter).length() < 1.5, "board-scale-selection",
                   ratios + QStringLiteral("anchor moved %1 px").arg(QLineF(tl, tlAfter).length(), 0, 'f', 1));
            doc->undoStack()->undo();
            pump(5);
            wait(250);
            bool back = true;
            for (int i = 0; i < count; ++i) {
                QMetaObject::invokeMethod(boardView, "imageBoardSize", Qt::DirectConnection, Q_RETURN_ARG(QSizeF, size), Q_ARG(int, i));
                back &= qAbs(size.width() - sizes[i].width()) < 0.01;
            }
            report(back, "board-scale-undo", QString());
            QPointF none;
            key(Qt::Key_Escape);
            QMetaObject::invokeMethod(boardView, "scaleHandleCenter", Qt::DirectConnection, Q_RETURN_ARG(QPointF, none), Q_ARG(int, 0));
            report(none == QPointF(-1, -1), "board-no-handles-without-selection", QString());
        }

        // Flip (feature/refboard-flip-image): Shift+H / Shift+V flip the
        // selection in place, one undo step each; plain H stays the window's.
        {
            key(Qt::Key_Escape);
            shiftClick(centerOf(0));
            QVector<QPointF> centers;
            for (int i = 0; i < count; ++i) centers.append(centerOf(i));
            auto flipsOf = [boardView](int index) {
                int f = -1;
                QMetaObject::invokeMethod(boardView, "imageFlips", Qt::DirectConnection, Q_RETURN_ARG(int, f), Q_ARG(int, index));
                return f;
            };
            const int otherBefore = flipsOf(1);
            const bool claimedH = key(Qt::Key_H, Qt::ShiftModifier);
            wait(300);
            const int afterH = flipsOf(0);
            key(Qt::Key_V, Qt::ShiftModifier);
            wait(300);
            const int afterV = flipsOf(0);
            report(claimedH && afterH == 1 && afterV == 3 && flipsOf(1) == otherBefore, "board-flip-keys",
                   QStringLiteral("claimed %1, H -> %2, then V -> %3, other image %4 -> %5")
                       .arg(claimedH).arg(afterH).arg(afterV).arg(otherBefore).arg(flipsOf(1)));
            bool inPlace = true;
            for (int i = 0; i < count; ++i) inPlace &= QLineF(centerOf(i), centers[i]).length() < 1.0;
            report(inPlace, "board-flip-in-place", QString());
            doc->undoStack()->undo();
            pump(5);
            const int afterUndo1 = flipsOf(0);
            doc->undoStack()->undo();
            pump(5);
            wait(300);
            report(afterUndo1 == 1 && flipsOf(0) == 0, "board-flip-undo",
                   QStringLiteral("%1 then %2").arg(afterUndo1).arg(flipsOf(0)));
            QKeyEvent over(QEvent::ShortcutOverride, Qt::Key_H, Qt::NoModifier);
            over.ignore();
            QCoreApplication::sendEvent(boardView, &over);
            report(!over.isAccepted(), "board-plain-h-not-claimed", QString());
            key(Qt::Key_Escape);
        }

        // Ctrl+A selects all; Delete removes all of them in one undo step.
        const bool claimedAll = key(Qt::Key_A, Qt::ControlModifier);
        report(claimedAll && boardView->property("selectedCount").toInt() == count, "board-ctrl-a", QString());
        key(Qt::Key_Delete);
        report(boardView->property("imageCount").toInt() == 0, "board-delete-selection",
               QString::number(boardView->property("imageCount").toInt()));
        doc->undoStack()->undo();
        pump(5);
        wait(100);
        report(boardView->property("imageCount").toInt() == count && refs[1]->isOnBoard(), "board-delete-selection-undo",
               QStringLiteral("%1, layer has %2, on board %3 %4, undo text %5").arg(boardView->property("imageCount").toInt())
                   .arg(layer->shapeCount()).arg(refs[1]->isOnBoard()).arg(refs[2]->isOnBoard()).arg(doc->undoStack()->redoText()));
        key(Qt::Key_Escape);
        wait(400);
    }

    // Send back to the canvas: exact same transform as before.
    canvas->addCommand(sendToCanvas({refs[1]}));
    pump(5);
    report(!refs[1]->isOnBoard() && refs[1]->isVisible() && qFuzzyCompare(refs[1]->transformation(), canvasTransform1),
           "send-to-canvas-same-place", QString());

    // Arrange on the canvas: bounding boxes no longer overlap; undo restores.
    QVector<KisReferenceImage *> onCanvas = canvasImages(layer.data());
    QVector<QTransform> before;
    for (KisReferenceImage *r : onCanvas) before.append(r->transformation());
    auto area = [](const QRectF &r) { return r.width() * r.height(); };
    const qreal areaBefore = area(onCanvas[0]->boundingRect()) + area(onCanvas[1]->boundingRect());
    Settings settings = Settings::load();
    settings.style = GigaReferenceLayout::Style::JustifiedRows;
    GeometryCommand *arrange = arrangeOnCanvas(onCanvas, settings, canvas, layer.data());
    canvas->addCommand(arrange);
    animateOnCanvas(arrange);
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 400) pump(1); // let the 200 ms animation finish
    // No overlap, and about the same total size as before (nothing jumps).
    const qreal areaAfter = area(onCanvas[0]->boundingRect()) + area(onCanvas[1]->boundingRect());
    ok = onCanvas.size() == 2 && !onCanvas[0]->boundingRect().adjusted(1, 1, -1, -1).intersects(onCanvas[1]->boundingRect())
        && qAbs(areaAfter / areaBefore - 1.0) < 0.15;
    report(ok, "arrange-canvas", QStringLiteral("area %3 -> %4: %1 / %2").arg(rectText(onCanvas[0]->boundingRect().toRect()), rectText(onCanvas[1]->boundingRect().toRect())).arg(areaBefore).arg(areaAfter));
    doc->undoStack()->undo();
    pump(5);
    ok = true;
    for (int i = 0; i < onCanvas.size(); ++i) ok = ok && qFuzzyCompare(onCanvas[i]->transformation(), before[i]);
    report(ok, "arrange-undo", QString());

    // Resample the big one: 3000 px shown at ~300 pt -> ~450 px (x1.5 headroom).
    const QString summary = resampleSummary({refs[0]});
    canvas->addCommand(resample({refs[0]}));
    pump(5);
    const QSize after = refs[0]->imagePixelSize();
    report(after.width() < 3000 && after.width() >= 300 && refs[0]->boundingRect().isValid(), "resample",
           QStringLiteral("%1 -> %2x%3").arg(summary).arg(after.width()).arg(after.height()));
    doc->undoStack()->undo();
    pump(5);
    report(refs[0]->imagePixelSize() == QSize(3000, 2000), "resample-undo", QString());

    // Save and reopen: Board state survives.
    const QRectF boardRect2 = refs[2]->boardRect();
    const QString path = QDir::home().filePath(QStringLiteral("refboard-test.kra"));
    ok = doc->exportDocumentSync(path, "application/x-krita");
    KisDocument *reopened = KisPart::instance()->createDocument();
    ok = ok && reopened->openPath(path, KisDocument::DontAddToRecent);
    int onBoard = 0;
    bool rectKept = false;
    if (ok && reopened->referenceImagesLayer()) {
        for (KisReferenceImage *r : reopened->referenceImagesLayer()->referenceImages()) {
            if (r->isOnBoard()) {
                ++onBoard;
                rectKept = rectKept || (qAbs(r->boardRect().x() - boardRect2.x()) < 0.01 && qAbs(r->boardRect().width() - boardRect2.width()) < 0.01);
                ok = ok && !r->isVisible();
            }
        }
    }
    report(ok && onBoard == 1 && rectKept, "save-reload", QStringLiteral("on board after reload: %1").arg(onBoard));
    delete reopened;
}

/// Reference Board image search (feature/refboard-image-search): web image
/// downloads (with fallback addresses, one undo step per batch, drops of web
/// links) and, when built with Qt WebEngine, the search browser: full-size
/// rules, right-click add, Pick mode. Local files only, no internet needed.
void testReferenceBoardSearch(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view || !view->canvasBase()) { report(false, "refsearch-setup", QStringLiteral("no document")); return; }
    QDockWidget *dock = w->dockWidget(QStringLiteral("GigaReferenceBoard"));
    if (!dock) { report(false, "refsearch-setup", QStringLiteral("no Board panel")); return; }
    dock->show();
    dock->raise();
    pump(10);
    QWidget *boardView = dock->findChild<QWidget *>(QStringLiteral("GigaReferenceBoardView"));
    if (!boardView) { report(false, "refsearch-setup", QStringLiteral("no Board view")); return; }
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
    auto count = [boardView]() { return boardView->property("imageCount").toInt(); };
    auto waitForCount = [&](int wanted, int ms) {
        QElapsedTimer t;
        t.start();
        while (count() != wanted && t.elapsed() < ms) pump(1);
        return count() == wanted;
    };
    auto newestWidth = [doc]() {
        KisSharedPtr<KisReferenceImagesLayer> layer = doc->referenceImagesLayer();
        if (!layer || layer->referenceImages().isEmpty()) return 0;
        int best = 0, z = -1;
        for (KisReferenceImage *r : layer->referenceImages()) {
            if (r->zIndex() > z) { z = r->zIndex(); best = r->imagePixelSize().width(); }
        }
        return best;
    };

    // Test pictures on disk.
    const QDir home = QDir::home();
    auto savePng = [&home](const QString &name, int w, int h, const QColor &c) {
        QImage img(w, h, QImage::Format_ARGB32);
        img.fill(c);
        img.save(home.filePath(name), "PNG");
        return QUrl::fromLocalFile(home.filePath(name)).toString();
    };
    const QString small = savePng(QStringLiteral("small.png"), 100, 80, Qt::red);
    const QString big = savePng(QStringLiteral("big.png"), 800, 640, Qt::red);
    const QString other = savePng(QStringLiteral("other.png"), 120, 90, Qt::green);
    const QString big2 = savePng(QStringLiteral("big2.png"), 600, 300, Qt::blue);
    const QString missing = QUrl::fromLocalFile(home.filePath(QStringLiteral("missing.png"))).toString();

    // 1. Download with a fallback: the first address fails, the second works.
    int before = count();
    QList<QStringList> one = {{missing, big}};
    QMetaObject::invokeMethod(boardView, "addWebImages", Qt::DirectConnection, Q_ARG(QList<QStringList>, one), Q_ARG(QUrl, QUrl()));
    bool ok = waitForCount(before + 1, 5000);
    report(ok && newestWidth() == 800, "refsearch-download-fallback",
           QStringLiteral("count %1 -> %2, width %3").arg(before).arg(count()).arg(newestWidth()));

    // 2. Two at once = one undo step.
    before = count();
    QList<QStringList> two = {{small}, {other}};
    QMetaObject::invokeMethod(boardView, "addWebImages", Qt::DirectConnection, Q_ARG(QList<QStringList>, two), Q_ARG(QUrl, QUrl()));
    ok = waitForCount(before + 2, 5000);
    doc->undoStack()->undo();
    pump(5);
    report(ok && count() == before, "refsearch-batch-one-undo", QStringLiteral("after undo %1 (was %2)").arg(count()).arg(before));

    // 3. Nothing works: nothing added, a note says so.
    before = count();
    QList<QStringList> bad = {{missing}};
    QMetaObject::invokeMethod(boardView, "addWebImages", Qt::DirectConnection, Q_ARG(QList<QStringList>, bad), Q_ARG(QUrl, QUrl()));
    wait(500);
    QLabel *status = dock->findChild<QLabel *>(QStringLiteral("GigaReferenceBoardStatus"));
    report(count() == before && status && status->text().contains(QStringLiteral("couldn't")), "refsearch-failed-note",
           status ? status->text() : QStringLiteral("no status label"));

    // 4. A dropped web image (data: address, like Google thumbnails).
    {
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        QImage img(64, 32, QImage::Format_ARGB32);
        img.fill(Qt::yellow);
        img.save(&buffer, "PNG");
        QMimeData mime;
        mime.setUrls({QUrl(QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64()))});
        before = count();
        const QPointF at(boardView->width() / 2.0, boardView->height() / 2.0);
        // Qt only delivers a drop to the widget a drag entered first.
        QDragEnterEvent enter(at.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(boardView, &enter);
        QDropEvent drop(at, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(boardView, &drop);
        ok = waitForCount(before + 1, 5000);
        report(ok && newestWidth() == 64, "refsearch-drop-web-image", QStringLiteral("count %1 -> %2, width %3, status %4").arg(before).arg(count()).arg(newestWidth()).arg(status ? status->text() : QString()));
    }

    // 5. The search browser (only when built with Qt WebEngine).
    QToolButton *searchButton = dock->findChild<QToolButton *>(QStringLiteral("GigaImageSearchButton"));
    if (!searchButton) {
        info(QStringLiteral("built without Qt WebEngine: no Search button, browser checks skipped"));
        return;
    }
    QElapsedTimer startup;
    startup.start();
    searchButton->click();
    pump(5);
    QWidget *search = dock->findChild<QWidget *>(QStringLiteral("GigaImageSearchView"));
    report(search && search->isVisible(), "refsearch-opens", QStringLiteral("browser made in %1 ms").arg(startup.elapsed()));
    if (!search) return;

    // A local page: a srcset picture, a plain one, and a Bing-style tile.
    QFile page(home.filePath(QStringLiteral("results.html")));
    page.open(QIODevice::WriteOnly);
    page.write(QStringLiteral(
        "<html><body>"
        "<img id=a src='%1' srcset='%1 100w, %2 800w' width=100>"
        "<img id=b src='%3' width=100>"
        "<a class=iusc m='{\"murl\":\"%4\",\"turl\":\"%3\"}'><img id=c src='%3' width=100></a>"
        "</body></html>").arg(small, big, other, big2).toUtf8());
    page.close();
    QMetaObject::invokeMethod(search, "loadUrl", Qt::DirectConnection, Q_ARG(QUrl, QUrl::fromLocalFile(page.fileName())));
    QElapsedTimer loading;
    loading.start();
    while (!search->property("pageLoaded").toBool() && loading.elapsed() < 15000) pump(1);
    report(search->property("pageLoaded").toBool(), "refsearch-page-loads", QStringLiteral("%1 ms").arg(loading.elapsed()));
    wait(300);

    QString answer;
    QMetaObject::invokeMethod(search, "runScriptForTest", Qt::DirectConnection, Q_RETURN_ARG(QString, answer),
                              Q_ARG(QString, QStringLiteral("window.__giga.candidatesForUrl('https://i.pinimg.com/236x/aa/bb/cc/x.jpg')")));
    report(answer.startsWith(QStringLiteral("https://i.pinimg.com/originals/aa/bb/cc/x.jpg")), "refsearch-pinterest-full-size",
           answer.section(QLatin1Char('\n'), 0, 0));

    // Right-click > Add to Board on the srcset picture: the 800 px one arrives.
    before = count();
    QMetaObject::invokeMethod(search, "addImageByIndex", Qt::DirectConnection, Q_ARG(int, 0));
    ok = waitForCount(before + 1, 5000);
    report(ok && newestWidth() == 800, "refsearch-add-full-size", QStringLiteral("width %1").arg(newestWidth()));

    // Pick mode: mark two (the Bing tile gives its original), add them in one go.
    search->setProperty("pickMode", true);
    QMetaObject::invokeMethod(search, "togglePickByIndex", Qt::DirectConnection, Q_ARG(int, 1));
    QMetaObject::invokeMethod(search, "togglePickByIndex", Qt::DirectConnection, Q_ARG(int, 2));
    QElapsedTimer picking;
    picking.start();
    while (search->property("pickCount").toInt() != 2 && picking.elapsed() < 3000) pump(1);
    report(search->property("pickCount").toInt() == 2, "refsearch-pick-count", QString::number(search->property("pickCount").toInt()));
    before = count();
    QMetaObject::invokeMethod(search, "addSelected", Qt::DirectConnection);
    ok = waitForCount(before + 2, 5000);
    int widest = 0;
    if (KisSharedPtr<KisReferenceImagesLayer> layer = doc->referenceImagesLayer()) {
        for (KisReferenceImage *r : layer->referenceImages()) widest = qMax(widest, r->imagePixelSize().width() == 600 ? 600 : 0);
    }
    report(ok && widest == 600, "refsearch-pick-add", QStringLiteral("count %1 -> %2, Bing original found: %3").arg(before).arg(count()).arg(widest == 600));
    wait(300);
    report(search->property("pickCount").toInt() == 0, "refsearch-pick-cleared", QString::number(search->property("pickCount").toInt()));
    doc->undoStack()->undo();
    pump(5);
    report(count() == before, "refsearch-pick-one-undo", QString::number(count()));

    // Closing the split hides the browser, reopening shows the same one.
    searchButton->click();
    pump(5);
    const bool hidden = !search->isVisible();
    searchButton->click();
    pump(5);
    QWidget *again = dock->findChild<QWidget *>(QStringLiteral("GigaImageSearchView"));
    report(hidden && again == search && search->isVisible(), "refsearch-toggle-keeps-browser", QString());
}

QString s_dumpSuffix;

/// Canvas look: dark surround, and the grid drawn over it only when
/// "Grid over background" is on. Reads the canvas widget's own pixels.
void testCanvasLook(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view || !view->canvasBase()) {
        report(false, "canvaslook-setup", QStringLiteral("no view"));
        return;
    }
    KisConfig cfg(false);
    report(cfg.canvasBorderColor() == QColor(30, 30, 30), "canvaslook-border",
           cfg.canvasBorderColor().name());

    KisGridConfig grid = doc->gridConfig();
    grid.setShowGrid(true);
    grid.setGridType(KisGridConfig::GRID_RECTANGULAR);
    grid.setSpacing(QPoint(64, 64));
    w->viewManager()->gridManager()->setGridConfig(grid);
    info(QStringLiteral("grid main %1 sub %2 spacing %3 x/y active %4/%5")
             .arg(grid.colorMain().name(QColor::HexArgb)).arg(grid.colorSubdivision().name(QColor::HexArgb))
             .arg(grid.spacing().x()).arg(grid.xSpacingActive()).arg(grid.ySpacingActive()));
    view->zoomManager()->slotZoomToFit();
    for (int i = 0; i < 3; i++) view->zoomManager()->slotZoomOut();
    pump(20);

    QWidget *canvas = view->canvasBase()->canvasWidget();
    {
        KisCanvasDecorationSP deco = view->canvasBase()->decoration(QStringLiteral("grid"));
        info(QStringLiteral("grid decoration: %1, visible %2, doc showGrid %3")
                 .arg(deco ? QStringLiteral("yes") : QStringLiteral("no"))
                 .arg(deco && deco->visible()).arg(doc->gridConfig().showGrid()));
    }
    // Paint the grid decoration the way the canvas does (whole widget area,
    // as the OpenGL canvas passes it when the option is on), into an image
    // filled with the surround color. (Grabbing the OpenGL widget does not
    // include the decorations.)
    KisCanvasDecorationSP gridDeco = view->canvasBase()->decoration(QStringLiteral("grid"));
    const KisCoordinatesConverter *converter = view->canvasBase()->coordinatesConverter();
    QImage lastImage;
    auto bluePixelsOutsideImage = [&]() {
        QImage img(canvas->size(), QImage::Format_ARGB32);
        img.fill(KisConfig(true).canvasBorderColor());
        const QRect imageRect = converter->imageRectInWidgetPixels().toAlignedRect();
        {
            QPainter gc(&img);
            gc.fillRect(imageRect, Qt::white);
            const QRect area = KisConfig(true).gigaGridPaintsBackground() ? img.rect() : imageRect;
            gc.setClipRect(area);
            if (gridDeco) gridDeco->paint(gc, converter->widgetToDocument(QRectF(area)), converter, view->canvasBase());
        }
        if (qEnvironmentVariableIsSet("GIGA_CANVASLOOK_DUMP")) {
            img.save(qEnvironmentVariable("GIGA_CANVASLOOK_DUMP") + "-" + s_dumpSuffix + "-" + QString::number(int(KisConfig(true).gigaGridArea())) + ".png");
        }
        lastImage = img;
        // Background-only clips exactly at the image edge: count "inside" a
        // little within the edge; otherwise a little outside it.
        const bool bgOnly = KisConfig(true).gigaGridArea() == KisConfig::GigaGridBackgroundOnly;
        const QRect inner = bgOnly ? imageRect.adjusted(2, 2, -2, -2) : imageRect.adjusted(-2, -2, 2, 2);
        int blue = 0, dark = 0, inside = 0;
        for (int y = 0; y < img.height(); y++) {
            for (int x = 0; x < img.width(); x++) {
                const QColor c = img.pixelColor(x, y);
                const bool bluish = c.blue() > c.red() + 20;
                if (inner.contains(x, y)) {
                    if (bluish) ++inside;
                } else if (bluish) {
                    ++blue;
                } else if (c.red() < 45 && c.green() < 45 && c.blue() < 45) {
                    ++dark;
                }
            }
        }
        struct Counts { int first; int second; int third; };
        return Counts{blue, dark, inside};
    };
    const QList<QPair<KisGridConfig::GridType, QString>> types = {
        {KisGridConfig::GRID_RECTANGULAR, QStringLiteral("rect")},
        {KisGridConfig::GRID_ISOMETRIC, QStringLiteral("iso")},
        {KisGridConfig::GRID_ISOMETRIC_LEGACY, QStringLiteral("isolegacy")},
    };
    for (const auto &type : types) {
        grid.setGridType(type.first);
        w->viewManager()->gridManager()->setGridConfig(grid);
        s_dumpSuffix = type.second;
        for (bool over : {false, true}) {
            cfg.setGigaGridArea(over ? KisConfig::GigaGridCanvasAndBackground : KisConfig::GigaGridOnCanvas);
            const auto counts = bluePixelsOutsideImage();
            const bool ok = over ? counts.first > 50 : counts.first == 0;
            report(ok && counts.second > 100 && counts.third > 50,
                   qPrintable(QStringLiteral("canvaslook-%1-%2").arg(type.second, over ? "over" : "canvas-only")),
                   QStringLiteral("bluish outside image: %1, inside: %2, dark: %3").arg(counts.first).arg(counts.third).arg(counts.second));
        }
    }

    // Background only: nothing on the image, lines around it, and the same
    // on-screen spacing at two zoom levels.
    grid.setGridType(KisGridConfig::GRID_RECTANGULAR);
    w->viewManager()->gridManager()->setGridConfig(grid);
    cfg.setGigaGridArea(KisConfig::GigaGridBackgroundOnly);
    cfg.setGigaBackgroundGridSize(48);
    s_dumpSuffix = QStringLiteral("bg");
    // Typical gap between bluish pixels along the quietest of the top rows
    // (that row crosses only vertical lines).
    auto onScreenGap = [&]() {
        int bestRow = -1, bestCount = INT_MAX;
        for (int y = 2; y < 40; y++) {
            int n = 0;
            for (int x = 0; x < lastImage.width(); x++) {
                const QColor c = lastImage.pixelColor(x, y);
                if (c.blue() > c.red() + 20) ++n;
            }
            if (n > 0 && n < bestCount) { bestCount = n; bestRow = y; }
        }
        if (bestRow < 0) return -1;
        QList<int> gaps;
        int prev = -1;
        for (int x = 0; x < lastImage.width(); x++) {
            const QColor c = lastImage.pixelColor(x, bestRow);
            if (c.blue() > c.red() + 20) {
                if (prev >= 0 && x - prev > 1) gaps << x - prev;
                prev = x;
            }
        }
        if (gaps.isEmpty()) return -1;
        std::sort(gaps.begin(), gaps.end());
        return gaps[gaps.size() / 2];
    };
    int gaps[2] = {-1, -1};
    for (int i = 0; i < 2; i++) {
        if (i == 1) {
            view->zoomManager()->slotZoomIn();
            pump(20);
        }
        s_dumpSuffix = QStringLiteral("bg-zoom%1").arg(i);
        const auto counts = bluePixelsOutsideImage();
        gaps[i] = onScreenGap();
        report(counts.third == 0 && counts.first > 50,
               qPrintable(QStringLiteral("canvaslook-bgonly-zoom%1").arg(i)),
               QStringLiteral("bluish outside image: %1, inside: %2, gap %3 px").arg(counts.first).arg(counts.third).arg(gaps[i]));
    }
    // 48 px squares with 2 subdivisions: a line every 24 screen px.
    report(gaps[0] >= 23 && gaps[0] <= 25 && gaps[1] >= 23 && gaps[1] <= 25, "canvaslook-bgonly-fixed-size",
           QStringLiteral("gaps %1 / %2 px").arg(gaps[0]).arg(gaps[1]));

    cfg.setGigaGridArea(KisConfig::GigaGridOnCanvas);
}

/// Layers panel bottom row: New, Duplicate, Delete side by side on the left.
// Accent color: the palette's Highlight follows gigaAccentColor and goes back
// to the theme's color when it is cleared (feature/accent-color).
void testAccentColor(KisMainWindow *w)
{
    Q_UNUSED(w);
    const QColor themeHighlight = qApp->palette().color(QPalette::Active, QPalette::Highlight);
    const QColor teal(32, 150, 140);
    KisConfig(false).writeEntry<QString>(GigaAccent::configKey(), teal.name());
    KisConfigNotifier::instance()->notifyConfigChanged();
    pump(5);
    const QColor now = qApp->palette().color(QPalette::Active, QPalette::Highlight);
    report(now == teal, "accent-applied", now.name());
    report(qApp->palette().color(QPalette::Active, QPalette::HighlightedText) == QColor(255, 255, 255),
           "accent-text-readable", qApp->palette().color(QPalette::Active, QPalette::HighlightedText).name());
    KisConfig(false).writeEntry<QString>(GigaAccent::configKey(), QString());
    KisConfigNotifier::instance()->notifyConfigChanged();
    pump(5);
    const QColor back = qApp->palette().color(QPalette::Active, QPalette::Highlight);
    report(back == themeHighlight, "accent-theme-default", back.name() + QStringLiteral(" vs ") + themeHighlight.name());
}

void testLayerButtons(KisMainWindow *w)
{
    openTestDocument(w);
    QToolButton *add = w->findChild<QToolButton *>(QStringLiteral("bnAdd"));
    QToolButton *dup = w->findChild<QToolButton *>(QStringLiteral("bnDuplicate"));
    QToolButton *del = w->findChild<QToolButton *>(QStringLiteral("bnDelete"));
    if (!add || !dup || !del) {
        report(false, "layerbuttons-found", QStringLiteral("add %1 dup %2 del %3").arg(!!add).arg(!!dup).arg(!!del));
        return;
    }
    const bool visible = !add->isHidden() && !dup->isHidden() && !del->isHidden();
    const bool order = add->x() < dup->x() && dup->x() < del->x();
    const bool adjacent = dup->x() - (add->x() + add->width()) < 12;
    report(visible && order && adjacent, "layerbuttons-order",
           QStringLiteral("x: new %1, duplicate %2, delete %3").arg(add->x()).arg(dup->x()).arg(del->x()));
    // Delete is the rightmost button of the row (user choice 2026-11-17).
    int rightmost = -1;
    for (QToolButton *b : del->parentWidget()->findChildren<QToolButton *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (!b->isHidden() && qAbs(b->y() - del->y()) < 4) rightmost = qMax(rightmost, b->x());
    }
    report(rightmost == del->x(), "layerbuttons-delete-right",
           QStringLiteral("delete x %1, rightmost button x %2").arg(del->x()).arg(rightmost));

    // (Clicking is not tested: in a headless run Krita never gets an active
    // layer, so Duplicate Layer stays disabled. The button just triggers
    // Krita's own "duplicatelayer" action.)
}

/// Harmony Wheel in the Color panel (feature/harmony-wheel): swatches follow
/// the foreground color, a swatch click sets it and keeps the harmony,
/// Shift+click sets the background, Analogous spread.
void testHarmonyWheel(KisMainWindow *w)
{
    openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    QWidget *wheel = w->findChild<QWidget *>(QStringLiteral("GigaHarmonyWheel"));
    if (!canvas || !wheel) {
        report(false, "harmony-found", QStringLiteral("canvas %1, wheel %2").arg(!!canvas).arg(!!wheel));
        return;
    }
    report(true, "harmony-found", QString());
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    auto count = [&]() { int n = 0; QMetaObject::invokeMethod(wheel, "swatchCount", Q_RETURN_ARG(int, n)); return n; };
    auto swatch = [&](int i) { QColor c; QMetaObject::invokeMethod(wheel, "swatchColor", Q_RETURN_ARG(QColor, c), Q_ARG(int, i)); return c; };
    auto active = [&]() { int n = -1; QMetaObject::invokeMethod(wheel, "activeSwatch", Q_RETURN_ARG(int, n)); return n; };
    auto near = [](const QColor &a, const QColor &b) {
        return qAbs(a.red() - b.red()) < 6 && qAbs(a.green() - b.green()) < 6 && qAbs(a.blue() - b.blue()) < 6;
    };
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
    const int oldMode = wheel->property("mode").toInt();

    wheel->setProperty("mode", 0); // Complementary
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
    wait(250);
    report(count() == 2 && near(swatch(0), Qt::red) && near(swatch(1), Qt::cyan), "harmony-complementary",
           QStringLiteral("%1 swatches: %2 %3").arg(count()).arg(swatch(0).name(), swatch(1).name()));

    QMetaObject::invokeMethod(wheel, "pickSwatch", Q_ARG(int, 1), Q_ARG(bool, false));
    wait(400); // the panel sets the canvas color after 100 ms
    const QColor fg = canvas->resourceManager()->foregroundColor().toQColor();
    report(near(fg, Qt::cyan) && active() == 1 && near(swatch(0), Qt::red), "harmony-pick-keeps-harmony",
           QStringLiteral("fg %1, active %2, swatch 0 %3").arg(fg.name()).arg(active()).arg(swatch(0).name()));

    QMetaObject::invokeMethod(wheel, "pickSwatch", Q_ARG(int, 0), Q_ARG(bool, true));
    wait(200);
    const QColor bg = canvas->resourceManager()->backgroundColor().toQColor();
    report(near(bg, Qt::red), "harmony-shift-background", bg.name());

    wheel->setProperty("mode", 3); // Triadic
    wait(50);
    report(count() == 3 && near(swatch(0), Qt::red) && near(swatch(1), Qt::green), "harmony-triadic-keeps-base",
           QStringLiteral("%1 swatches: %2 %3").arg(count()).arg(swatch(0).name(), swatch(1).name()));

    // (blue first would count as "picked from the red triad" and keep red)
    wheel->setProperty("mode", 2); // Analogous
    canvas->resourceManager()->setForegroundColor(KoColor(QColor(0, 0, 255), cs));
    wait(250);
    QMetaObject::invokeMethod(wheel, "setSpread", Q_ARG(qreal, 60.0));
    report(count() == 3 && near(swatch(1), QColor(0, 0, 255)) && near(swatch(0), QColor(0, 255, 255))
               && near(swatch(2), QColor(255, 0, 255)),
           "harmony-analogous-spread",
           QStringLiteral("%1 %2 %3").arg(swatch(0).name(), swatch(1).name(), swatch(2).name()));

    wheel->setProperty("mode", 5); // Monochrome
    wait(50);
    report(count() == 5, "harmony-monochrome", QStringLiteral("%1 swatches").arg(count()));
    wheel->setProperty("mode", oldMode);
}

// Giga Sketch: drag a color onto the canvas to fill (GigaColorDrop).
void testColorDrop(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    KisImageSP image = doc ? doc->image() : nullptr;
    if (!doc || !canvas || !image) { report(false, "colordrop-setup", QStringLiteral("no document")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(20);
    KisNodeSP layer = image->root()->lastChild();
    if (!layer || !layer->paintDevice()) { report(false, "colordrop-setup", QStringLiteral("no paint layer")); return; }
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (!view->currentNode()) { // headless: set the node where the tools read it
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    const KoColorSpace *cs = layer->paintDevice()->colorSpace();
    // Left half gray, right half white.
    layer->paintDevice()->fill(QRect(0, 0, 1000, 1500), KoColor(QColor(128, 128, 128), cs));
    layer->setDirty();
    image->waitForDone();
    canvas->coordinatesConverter(); // keep the view current
    KUndo2Stack *stack = doc->undoStack();
    GigaColorDrop *drop = GigaColorDrop::instance();
    auto wait = [&](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(2); };
    auto settle = [&]() {
        QElapsedTimer t; t.start();
        while (t.elapsed() < 5000 && (drop->sessionActive() || !image->isIdle())) pump(2);
        image->waitForDone();
        pump(5);
    };
    auto pixel = [&](int x, int y) { return layer->paintDevice()->pixel(QPoint(x, y)).toQColor(); };
    auto globalOf = [&](const QPointF &imagePoint) {
        const QPointF widget = canvas->coordinatesConverter()->imageToWidget(imagePoint);
        return canvas->canvasWidget()->mapToGlobal(widget.toPoint());
    };
    const QColor red(255, 0, 0), blue(0, 0, 255), gray(128, 128, 128);

    // 1. A plain drop fills the white half only and makes red the foreground color.
    int before = stack->index();
    drop->testBegin(KoColor(red, cs));
    drop->testMove(globalOf(QPointF(1200, 750)));
    report(drop->isDragging(), "colordrop-dragging", QString());
    drop->testRelease(globalOf(QPointF(1200, 750)));
    settle();
    report(pixel(1200, 750) == red && pixel(1900, 100) == red, "colordrop-fills", pixel(1200, 750).name());
    report(pixel(800, 750) == gray, "colordrop-keeps-other-area", pixel(800, 750).name());
    report(stack->index() == before + 1 && stack->undoText() == kundo2_i18n("Color Drop").toString(), "colordrop-one-undo",
           stack->undoText());
    report(canvas->resourceManager()->foregroundColor().toQColor() == red, "colordrop-sets-foreground",
           canvas->resourceManager()->foregroundColor().toQColor().name());
    stack->undo();
    settle();
    report(pixel(1200, 750) == QColor(Qt::white), "colordrop-undo", pixel(1200, 750).name());

    // 2. Hold, then move sideways: live threshold, still one undo step.
    before = stack->index();
    drop->testBegin(KoColor(blue, cs));
    const QPoint start = globalOf(QPointF(1200, 750));
    drop->testMove(start);
    drop->testHoldNow();
    report(drop->inThresholdMode(), "colordrop-threshold-mode", QString());
    settle();
    wait(100);
    settle();
    report(pixel(1200, 750) == blue && pixel(800, 750) == gray, "colordrop-threshold-first-fill", pixel(800, 750).name());
    drop->testMove(start + QPoint(400, 0));
    report(drop->threshold() == 100, "colordrop-threshold-follows-pointer", QString::number(drop->threshold()));
    drop->testRelease(start + QPoint(400, 0));
    settle();
    report(pixel(800, 750) == blue, "colordrop-threshold-refills", pixel(800, 750).name());
    report(stack->index() == before + 1, "colordrop-threshold-one-undo", QStringLiteral("%1 -> %2").arg(before).arg(stack->index()));
    stack->undo();
    settle();

    // 3. Esc (cancel) during threshold mode takes the fill back.
    before = stack->index();
    drop->testBegin(KoColor(blue, cs));
    drop->testMove(start);
    drop->testHoldNow();
    settle();
    wait(100);
    drop->testCancel();
    settle();
    report(stack->index() == before && pixel(1200, 750) == QColor(Qt::white), "colordrop-cancel",
           QStringLiteral("%1 -> %2, %3").arg(before).arg(stack->index()).arg(pixel(1200, 750).name()));

    // 4. Off in Preferences: watched swatches don't start drags (beginDrag is
    //    only reached from a press when enabled; check the flag round-trips).
    GigaColorDrop::setEnabled(false);
    report(!GigaColorDrop::enabled(), "colordrop-pref-off", QString());
    GigaColorDrop::setEnabled(true);
}

/// Lasso Fill tool: one lasso stroke fills the whole loop; with eraser mode
/// (E) on, the next lasso erases it again.
void testLassoFill(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    report(KoToolRegistry::instance()->contains(QStringLiteral("GigaToolLassoFill")), "lassofill-registered", QString());
    QToolButton *button = w->findChild<QToolButton *>(QStringLiteral("GigaToolLassoFill"));
    report(button != nullptr, "lassofill-toolbox-button", button ? QStringLiteral("found") : QStringLiteral("missing"));

    KisImageSP image = doc->image();
    KisNodeSP layer = image->root()->lastChild();
    if (!layer || !layer->paintDevice()) { report(false, "setup", QStringLiteral("no paint layer")); return; }
    // In a test run the window never becomes active, so Krita never hands
    // the view to the view manager; do it by hand (no active layer otherwise).
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    info(QStringLiteral("layer %1 (%2 children), view manager image ok: %3, view node: %4")
             .arg(layer->name()).arg(image->root()->childCount())
             .arg(view->viewManager()->image().data() == image.data())
             .arg(view->currentNode() ? view->currentNode()->name() : QStringLiteral("none")));
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (!view->currentNode()) {
        // Still none (headless): set the node where the tools read it.
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    const KoColorSpace *cs = layer->paintDevice()->colorSpace();
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
    KoToolManager::instance()->switchToolRequested(QStringLiteral("GigaToolLassoFill"));
    pump(20);
    report(KoToolManager::instance()->activeToolId() == QLatin1String("GigaToolLassoFill"), "lassofill-active",
           KoToolManager::instance()->activeToolId());

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    info(QStringLiteral("active node: %1").arg(view->viewManager()->activeNode() ? view->viewManager()->activeNode()->name() : QStringLiteral("none")));
    // Synthetic mouse events don't get through Krita's input manager in a
    // test run, so drive the tool directly, like the input manager does.
    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("GigaToolLassoFill"));
    // The tool sets itself up when its options widget is built (normally by
    // the Tool Options panel); make sure that happened.
    if (tool) tool->optionWidgets();
    pump(5);
    // alt = Alt + drag, delivered like the input manager does it: Alt + click
    // is the "sample color" alternate action in the Giga Sketch profile.
    auto lasso = [&](bool alt = false) {
        if (!tool) return;
        KisTool *kt = static_cast<KisTool *>(tool);
        const KisTool::AlternateAction altAction = KisTool::SampleFgImage;
        if (alt) kt->activateAlternateAction(altAction);
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton,
                          alt ? Qt::AltModifier : Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
            if (alt) {
                if (phase == 0) kt->beginAlternateAction(&ev, altAction);
                else if (phase == 1) kt->continueAlternateAction(&ev, altAction);
                else kt->endAlternateAction(&ev, altAction);
            } else {
                if (phase == 0) kt->beginPrimaryAction(&ev);
                else if (phase == 1) kt->continuePrimaryAction(&ev);
                else kt->endPrimaryAction(&ev);
            }
        };
        const int r = qMin(cw->width(), cw->height()) / 5;
        send(0, c + QPoint(r, 0));
        for (int i = 1; i <= 36; ++i) {
            const qreal a = i * 2 * M_PI / 36;
            send(1, c + QPoint(qRound(r * std::cos(a)), qRound(r * std::sin(a))));
            pump(1);
        }
        send(2, c + QPoint(r, 0));
        if (alt) kt->deactivateAlternateAction(altAction);
        pump(5);
        image->waitForDone();
        pump(5);
    };
    const QPoint px = canvas->coordinatesConverter()->widgetToImage(QPointF(c)).toPoint();
    auto pixel = [&]() {
        QColor q;
        layer->paintDevice()->pixel(px.x(), px.y(), &q);
        return q;
    };
    const QColor before = pixel();
    lasso();
    const QColor filled = pixel();
    report(filled.red() > 200 && filled.green() < 50 && filled.alpha() == 255, "lassofill-fills",
           QStringLiteral("center before %1, after %2 (undo: %3)").arg(before.name(QColor::HexArgb), filled.name(QColor::HexArgb),
                                                          doc->undoStack()->undoText()));

    KisAction *erase = view->viewManager()->actionManager()->actionByName(QStringLiteral("erase_action"));
    if (!erase) { report(false, "lassofill-erases", QStringLiteral("no erase_action")); return; }
    erase->trigger();
    pump(10);
    lasso();
    const QColor erased = pixel();
    report(erased.alpha() == 0, "lassofill-erases",
           QStringLiteral("center after erase %1 (undo: %2)").arg(erased.name(QColor::HexArgb), doc->undoStack()->undoText()));
    erase->trigger();
    pump(10);

    // With custom blending options (blend mode Normal), E must still erase.
    QCheckBox *custom = nullptr;
    for (const QPointer<QWidget> &ow : tool->optionWidgets()) {
        if (!ow) continue;
        for (QCheckBox *cb : ow->findChildren<QCheckBox *>()) {
            if (cb->text().contains(QStringLiteral("custom blending"), Qt::CaseInsensitive)) custom = cb;
        }
    }
    if (!custom) { report(false, "lassofill-custom-blending", QStringLiteral("checkbox not found")); return; }
    lasso(); // fill again (eraser mode is off now)
    custom->setChecked(true);
    erase->trigger();
    pump(10);
    lasso();
    const QColor erasedCustom = pixel();
    report(erasedCustom.alpha() == 0, "lassofill-custom-blending-erases",
           QStringLiteral("center %1 (undo: %2)").arg(erasedCustom.name(QColor::HexArgb), doc->undoStack()->undoText()));
    erase->trigger();
    custom->setChecked(false);
    pump(10);

    // Reverse key (Tool Options > Reverse key, default Alt, "Flips").
    QComboBox *modeCombo = nullptr;
    QPushButton *keyButton = nullptr;
    for (const QPointer<QWidget> &ow : tool->optionWidgets()) {
        if (!ow) continue;
        if (!modeCombo) modeCombo = ow->findChild<QComboBox *>(QStringLiteral("gigaReverseModeCombo"));
        if (!keyButton) keyButton = ow->findChild<QPushButton *>(QStringLiteral("gigaReverseKeyButton"));
    }
    report(modeCombo && keyButton, "lassofill-reverse-options", QString());
    if (!modeCombo || !keyButton) return;
    report(keyButton->text() == QLatin1String("Alt"), "lassofill-reverse-default-alt", keyButton->text());
    modeCombo->setCurrentIndex(0);
    lasso(); // filled
    lasso(true);
    const QColor altErased = pixel();
    report(altErased.alpha() == 0 && doc->undoStack()->undoText().contains(QStringLiteral("Erase")),
           "lassofill-alt-erases", QStringLiteral("%1 (undo: %2)").arg(altErased.name(QColor::HexArgb), doc->undoStack()->undoText()));
    erase->trigger(); // eraser mode on: Alt fills
    pump(10);
    lasso(true);
    const QColor altFilled = pixel();
    report(altFilled.red() > 200 && altFilled.alpha() == 255 && doc->undoStack()->undoText().contains(QStringLiteral("Fill")),
           "lassofill-eraser-alt-fills", QStringLiteral("%1 (undo: %2)").arg(altFilled.name(QColor::HexArgb), doc->undoStack()->undoText()));
    modeCombo->setCurrentIndex(1); // Always erases
    pump(5);
    lasso(true);
    report(pixel().alpha() == 0, "lassofill-always-erase-in-eraser-mode", pixel().name(QColor::HexArgb));
    erase->trigger(); // eraser mode off
    pump(10);
    lasso();
    lasso(true);
    report(pixel().alpha() == 0, "lassofill-always-erase", pixel().name(QColor::HexArgb));
    modeCombo->setCurrentIndex(0);

    // Another key: click the key button, press Z. Holding Z over the canvas
    // reverses a plain lasso, and Z's shortcut (brush swap) is held back.
    keyButton->click();
    pump(2);
    {
        QKeyEvent kp(QEvent::KeyPress, Qt::Key_Z, Qt::NoModifier, QStringLiteral("z"));
        QApplication::sendEvent(keyButton, &kp);
    }
    keyButton->releaseKeyboard();
    pump(2);
    report(keyButton->text() == QLatin1String("Z"), "lassofill-key-capture", keyButton->text());
    lasso(); // filled
    {
        QKeyEvent so(QEvent::ShortcutOverride, Qt::Key_Z, Qt::NoModifier, QStringLiteral("z"));
        so.ignore();
        QApplication::sendEvent(cw, &so);
        report(so.isAccepted(), "lassofill-key-blocks-shortcut", QString());
        QKeyEvent kp(QEvent::KeyPress, Qt::Key_Z, Qt::NoModifier, QStringLiteral("z"));
        QApplication::sendEvent(cw, &kp);
    }
    lasso();
    {
        QKeyEvent kr(QEvent::KeyRelease, Qt::Key_Z, Qt::NoModifier, QStringLiteral("z"));
        QApplication::sendEvent(cw, &kr);
    }
    report(pixel().alpha() == 0, "lassofill-z-erases", pixel().name(QColor::HexArgb));
    lasso();
    report(pixel().alpha() == 255, "lassofill-z-released-fills", pixel().name(QColor::HexArgb));
    // Ctrl+Z stays Undo: the bare key only is taken.
    {
        QKeyEvent so(QEvent::ShortcutOverride, Qt::Key_Z, Qt::ControlModifier, QStringLiteral("z"));
        so.ignore();
        QApplication::sendEvent(cw, &so);
        report(!so.isAccepted(), "lassofill-ctrl-z-not-taken", QString());
        QKeyEvent kp(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier, QStringLiteral("z"));
        QApplication::sendEvent(cw, &kp);
        lasso(); // not reversed: still filled
        QKeyEvent kr(QEvent::KeyRelease, Qt::Key_Z, Qt::ControlModifier, QStringLiteral("z"));
        QApplication::sendEvent(cw, &kr);
        report(pixel().alpha() == 255, "lassofill-ctrl-z-no-hold", pixel().name(QColor::HexArgb));
    }
    // With Z as the key, Alt + click samples a color again (nothing painted).
    {
        const QString undoBefore = doc->undoStack()->undoText();
        const int indexBefore = doc->undoStack()->index();
        canvas->resourceManager()->setForegroundColor(KoColor(Qt::blue, cs));
        lasso(true);
        const QColor fg = canvas->resourceManager()->foregroundColor().toQColor();
        // The drag ends on the loop's edge, so whatever color is there; it
        // must no longer be the blue set above, and nothing was painted.
        report(doc->undoStack()->index() == indexBefore && fg != QColor(Qt::blue),
               "lassofill-alt-samples-when-not-bound",
               QStringLiteral("fg %1, undo %2 -> %3").arg(fg.name(), undoBefore, doc->undoStack()->undoText()));
        canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
    }
    // Back to the default key.
    keyButton->click();
    pump(2);
    {
        QKeyEvent kp(QEvent::KeyPress, Qt::Key_Alt, Qt::AltModifier);
        QApplication::sendEvent(keyButton, &kp);
    }
    keyButton->releaseKeyboard();
    pump(2);
    report(keyButton->text() == QLatin1String("Alt"), "lassofill-key-back-to-alt", keyButton->text());

    // "Erase on all visible layers" (Shift+E): every erase clears all visible
    // paint layers but Background, hidden, locked and alpha-locked ones; one undo.
    QAction *eraseAll = tool->action(QStringLiteral("giga_lasso_erase_all_layers"));
    QCheckBox *eraseAllBox = nullptr;
    for (const QPointer<QWidget> &ow : tool->optionWidgets()) {
        if (ow && !eraseAllBox) eraseAllBox = ow->findChild<QCheckBox *>(QStringLiteral("gigaEraseAllLayersCheckBox"));
    }
    report(eraseAll && eraseAll->shortcut() == QKeySequence(QStringLiteral("Shift+E")) && eraseAllBox,
           "lassofill-erase-all-action",
           eraseAll ? eraseAll->shortcut().toString() : QStringLiteral("no action"));
    if (!eraseAll || !eraseAllBox) return;
    if (eraseAllBox->isChecked()) eraseAll->trigger();
    eraseAll->trigger(); // on
    pump(5);
    report(eraseAllBox->isChecked(), "lassofill-erase-all-toggle-on", QString());
    layer->setNodeProperty(GigaBackgroundLayer::propertyId().id(), true);
    lasso(); // Background: red at the center
    const QRect blob(px - QPoint(20, 20), QSize(40, 40));
    auto addLayer = [&](const QString &name, KisNodeSP parent) {
        KisPaintLayerSP l = new KisPaintLayer(image, name, OPACITY_OPAQUE_U8, cs);
        l->paintDevice()->fill(blob, KoColor(Qt::blue, cs));
        image->addNode(l, parent);
        return l;
    };
    KisPaintLayerSP visibleLayer = addLayer(QStringLiteral("Visible"), image->root());
    KisPaintLayerSP hiddenLayer = addLayer(QStringLiteral("Hidden"), image->root());
    hiddenLayer->setVisible(false);
    KisPaintLayerSP lockedLayer = addLayer(QStringLiteral("Locked"), image->root());
    lockedLayer->setUserLocked(true);
    KisPaintLayerSP alphaLayer = addLayer(QStringLiteral("Alpha locked"), image->root());
    alphaLayer->setAlphaLocked(true);
    KisGroupLayerSP group = new KisGroupLayer(image, QStringLiteral("Group"), OPACITY_OPAQUE_U8);
    image->addNode(group, image->root());
    KisPaintLayerSP inGroup = addLayer(QStringLiteral("In group"), group);
    image->waitForDone();
    pump(5);
    auto alphaAt = [&](KisNodeSP n) {
        QColor q;
        n->paintDevice()->pixel(px.x(), px.y(), &q);
        return q.alpha();
    };
    lasso(true);
    const QString counts = QStringLiteral("visible %1, group %2, hidden %3, locked %4, alpha %5, background %6 (undo: %7)")
        .arg(alphaAt(visibleLayer)).arg(alphaAt(inGroup)).arg(alphaAt(hiddenLayer)).arg(alphaAt(lockedLayer))
        .arg(alphaAt(alphaLayer)).arg(alphaAt(layer)).arg(doc->undoStack()->undoText());
    report(alphaAt(visibleLayer) == 0 && alphaAt(inGroup) == 0, "lassofill-erase-all-clears", counts);
    report(alphaAt(hiddenLayer) == 255 && alphaAt(lockedLayer) == 255 && alphaAt(alphaLayer) == 255,
           "lassofill-erase-all-skips-hidden-locked", counts);
    report(alphaAt(layer) == 255, "lassofill-erase-all-keeps-background", counts);
    report(doc->undoStack()->undoText().contains(QStringLiteral("All Layers")), "lassofill-erase-all-undo-name", counts);
    doc->undoStack()->undo();
    image->waitForDone();
    pump(5);
    report(alphaAt(visibleLayer) == 255 && alphaAt(inGroup) == 255, "lassofill-erase-all-one-undo",
           QStringLiteral("visible %1, group %2").arg(alphaAt(visibleLayer)).arg(alphaAt(inGroup)));
    // E (eraser mode) erases on all layers too.
    erase->trigger();
    pump(10);
    lasso();
    report(alphaAt(visibleLayer) == 0 && alphaAt(inGroup) == 0 && alphaAt(layer) == 255,
           "lassofill-erase-all-with-e",
           QStringLiteral("visible %1, group %2, background %3").arg(alphaAt(visibleLayer)).arg(alphaAt(inGroup)).arg(alphaAt(layer)));
    doc->undoStack()->undo();
    image->waitForDone();
    pump(5);
    // Off again: E erases the current layer only.
    eraseAll->trigger();
    pump(5);
    lasso();
    report(!eraseAllBox->isChecked() && alphaAt(visibleLayer) == 255 && alphaAt(layer) == 0,
           "lassofill-erase-all-toggle-off",
           QStringLiteral("visible %1, background %2").arg(alphaAt(visibleLayer)).arg(alphaAt(layer)));
    erase->trigger();
    pump(10);
}

/// Edit > Transform Last Stroke: paint a blue line and a red line across it,
/// lift the red one into the Transform tool, cancel (nothing changes), then
/// move it and apply; check pixels and the undo history.
// Blender layer transform (feature/blender-layer-transform): Ctrl+T on a
// Blender layer puts the transform into a transform mask under it (added on
// first use, reused after), the layer stays active, and a new picture from
// Blender comes out with the same transform.
void testBlenderTransform(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);

    auto pass = [&](int ms) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        t.restart();
        while (!image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        pump(5);
    };
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
    auto picture = [&](const QColor &col) {
        KisPaintDeviceSP dev = new KisPaintDevice(cs);
        dev->fill(QRect(0, 0, image->width(), image->height()), KoColor(col, cs));
        return dev;
    };

    KisFileLayer *layer = new KisFileLayer(image, QString(), QString(), KisFileLayer::ToImageSize,
                                           QStringLiteral("Bicubic"), QStringLiteral("Blender: Camera"), OPACITY_OPAQUE_U8);
    layer->gigaSetBlenderLayer(true);
    KisNodeSP layerNode(layer);
    KisNodeCommandsAdapter(vm).addNode(layerNode, image->root(), image->root()->lastChild());
    layer->gigaSetPicture(picture(Qt::red));
    pass(300);
    vm->nodeManager()->slotNonUiActivatedNode(layerNode);
    pump(5);
    if (vm->activeNode() != layerNode) {
        view->setCurrentNode(layerNode);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layerNode)));
        pump(5);
    }

    const QPoint center(image->width() / 2, image->height() / 2);
    const QPoint corner(20, 20);
    auto at = [&](const QPoint &p) {
        QColor q;
        image->projection()->pixel(p.x(), p.y(), &q);
        return q;
    };
    auto masks = [&]() { return layerNode->childNodes(QStringList(QStringLiteral("KisTransformMask")), KoProperties()).size(); };
    auto name = [](const QColor &q) { return q.name(QColor::HexArgb); };
    auto isWhite = [](const QColor &q) { return q.red() > 230 && q.green() > 230 && q.blue() > 230; };
    report(at(corner).red() > 200 && at(corner).green() < 50, "blendertf-picture", name(at(corner)));

    // Ctrl+T: scale to 50 % around the center and apply.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolTransform"));
    pass(500);
    KoToolBase *transform = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolTransform"));
    if (!transform) { report(false, "blendertf-tool", QStringLiteral("no transform tool")); return; }
    report(masks() == 1, "blendertf-mask-added", QString::number(masks()));
    report(vm->activeNode() == layerNode, "blendertf-layer-stays-active",
           vm->activeNode() ? vm->activeNode()->name() : QStringLiteral("none"));
    transform->setProperty("scaleX", 50.0);
    transform->setProperty("scaleY", 50.0);
    QMetaObject::invokeMethod(transform, "requestImageRecalculation");
    pass(300);
    static_cast<KisTool *>(transform)->requestStrokeEnd();
    pass(1500);
    report(isWhite(at(corner)) && at(center).red() > 200, "blendertf-scaled",
           QStringLiteral("corner %1, center %2").arg(name(at(corner)), name(at(center))));

    // A new picture from Blender keeps the transform.
    layer->gigaSetPicture(picture(Qt::blue));
    pass(1500);
    report(isWhite(at(corner)) && at(center).blue() > 200 && at(center).red() < 50, "blendertf-refresh-keeps-scale",
           QStringLiteral("corner %1, center %2").arg(name(at(corner)), name(at(center))));

    // Saved in the .kra: the reopened Blender layer has its mask, still 50 %.
    {
        const QString kra = QDir::home().filePath(QStringLiteral("blendertf-test.kra"));
        const bool saved = doc->exportDocumentSync(kra, "application/x-krita");
        KisDocument *reopened = KisPart::instance()->createDocument();
        const bool opened = saved && reopened->openPath(kra, KisDocument::DontAddToRecent);
        KisFileLayer *loaded = nullptr;
        if (opened) {
            KisLayerUtils::recursiveApplyNodes(reopened->image()->root(), [&](KisNodeSP node) {
                if (KisFileLayer *fl = qobject_cast<KisFileLayer*>(node.data())) loaded = fl;
            });
        }
        KisTransformMask *tm = loaded ? dynamic_cast<KisTransformMask*>(loaded->firstChild().data()) : nullptr;
        const double sc = tm ? tm->transformParams()->finalAffineTransform().m11() : -1.0;
        report(loaded && loaded->gigaIsBlenderLayer() && tm && qAbs(sc - 0.5) < 0.01, "blendertf-kra-roundtrip",
               QStringLiteral("saved %1, opened %2, mask %3, scale %4").arg(saved).arg(opened).arg(tm != nullptr).arg(sc));
        delete reopened;
    }

    // Second Ctrl+T reuses the mask (and picks up its 50 %).
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pass(300);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolTransform"));
    pass(500);
    auto maskScale = [&]() {
        KisTransformMask *tm = dynamic_cast<KisTransformMask*>(layerNode->firstChild().data());
        return tm ? tm->transformParams()->finalAffineTransform().m11() : -1.0;
    };
    report(masks() == 1 && qAbs(transform->property("scaleX").toDouble() - 0.5) < 0.01, "blendertf-mask-reused",
           QStringLiteral("%1 mask(s), tool scale %2").arg(masks()).arg(transform->property("scaleX").toDouble()));
    // Esc = Krita's "Reset" (back to before the first transform), saved
    // when the tool is left; Ctrl+Z brings the 50 % back.
    static_cast<KisTool *>(transform)->requestStrokeCancellation();
    pass(500);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pass(3000);
    report(at(corner).blue() > 200 && qFuzzyCompare(maskScale(), 1.0), "blendertf-esc-resets",
           QStringLiteral("corner %1, mask scale %2").arg(name(at(corner))).arg(maskScale()));
    doc->undoStack()->undo();
    pass(3000);
    report(isWhite(at(corner)) && qFuzzyCompare(maskScale(), 0.5), "blendertf-undo-reset",
           QStringLiteral("corner %1, mask scale %2").arg(name(at(corner))).arg(maskScale()));
    doc->undoStack()->undo();
    pass(3000);
    report(at(corner).blue() > 200, "blendertf-undo-transform", name(at(corner)));
    doc->undoStack()->undo();
    pass(1000);
    report(masks() == 0 && at(corner).blue() > 200, "blendertf-undo-mask",
           QStringLiteral("%1 mask(s), corner %2").arg(masks()).arg(name(at(corner))));
}

void testLastStroke(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisNodeSP layer = image->root()->lastChild();
    if (!layer || !layer->paintDevice()) { report(false, "setup", QStringLiteral("no paint layer")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (!view->currentNode()) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    const KoColorSpace *cs = layer->paintDevice()->colorSpace();

    // Let time pass with the event loop running. With @p idle, also wait
    // (at most 5 s) for the image to finish its work; never while a stroke
    // is still open (waitForDone would hang on it).
    auto pass = [&](int ms, bool idle) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        if (idle) {
            t.restart();
            while (!image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        }
        pump(5);
    };
    auto wait = [&](int ms) { pass(ms, true); };

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KoToolBase *brush = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush"));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    brush->optionWidgets();
    pump(5);

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    const int r = qMin(cw->width(), cw->height()) / 4;
    auto line = [&](const QPoint &a, const QPoint &b) {
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(brush);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        for (int i = 1; i <= 40; ++i) {
            send(1, a + (b - a) * i / 40);
            pass(8, false);
        }
        send(2, b);
        wait(600); // let a Smooth Curve tail land
    };
    auto px = [&](const QPoint &widgetPt) {
        return canvas->coordinatesConverter()->widgetToImage(QPointF(widgetPt)).toPoint();
    };
    auto pixel = [&](const QPoint &imagePt) {
        QColor q;
        layer->paintDevice()->pixel(imagePt.x(), imagePt.y(), &q);
        return q;
    };
    auto isRed = [](const QColor &q) { return q.alpha() > 200 && q.red() > 200 && q.blue() < 80; };
    auto isBlue = [](const QColor &q) { return q.alpha() > 200 && q.blue() > 200 && q.red() < 80; };
    auto isEmpty = [](const QColor &q) { return q.alpha() < 30 || (q.red() > 230 && q.green() > 230 && q.blue() > 230); };
    auto name = [](const QColor &q) { return q.name(QColor::HexArgb); };

    canvas->resourceManager()->setForegroundColor(KoColor(Qt::blue, cs));
    line(c + QPoint(-r, 0), c + QPoint(r, 0));                 // blue, horizontal
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
    line(c + QPoint(0, -r), c + QPoint(0, r));                 // red, vertical, on top

    const QPoint cross = px(c);
    const QPoint onRed = px(c + QPoint(0, -r / 2));
    const QPoint onBlue = px(c + QPoint(-r / 2, 0));
    // Where the red line ends up after moving 60 image pixels to the right.
    const QPoint movedRed = onRed + QPoint(60, 0);
    KUndo2Stack *stack = doc->undoStack();
    const int countBefore = stack->count();
    const QString strokeName = stack->undoText();
    report(isRed(pixel(cross)) && isRed(pixel(onRed)) && isBlue(pixel(onBlue)), "laststroke-painted",
           QStringLiteral("cross %1, red %2, blue %3, undo '%4' (%5 entries)")
               .arg(name(pixel(cross)), name(pixel(onRed)), name(pixel(onBlue)), strokeName).arg(countBefore));

    KisAction *action = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_transform_last_stroke"));
    report(action != nullptr, "laststroke-action", action ? action->shortcut().toString() : QStringLiteral("missing"));
    if (!action) return;

    // Free transform for the test, so it can be moved by a number.
    KisConfig(false).writeEntry<int>("gigaLastStrokeTransformMode", 0);
    action->trigger();
    wait(400);
    KoToolBase *transform = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolTransform"));
    report(KoToolManager::instance()->activeToolId() == QLatin1String("KisToolTransform"), "laststroke-opens-transform",
           KoToolManager::instance()->activeToolId());
    if (!transform) return;
    // While transforming, the history ends at the blue line (red one lifted).
    report(stack->index() == countBefore - 1, "laststroke-lifted",
           QStringLiteral("index %1 of %2, undo '%3'").arg(stack->index()).arg(stack->count()).arg(stack->undoText()));

    // Cancel: the red line is back exactly, history as before.
    static_cast<KisTool *>(transform)->requestStrokeCancellation();
    wait(400);
    report(isRed(pixel(cross)) && isRed(pixel(onRed)) && stack->count() == countBefore && stack->index() == countBefore,
           "laststroke-cancel-restores",
           QStringLiteral("cross %1, red %2, %3/%4 entries, undo '%5'")
               .arg(name(pixel(cross)), name(pixel(onRed))).arg(stack->index()).arg(stack->count()).arg(stack->undoText()));

    // Again, this time move it 60 px right and apply.
    action->trigger();
    wait(400);
    const double tx = transform->property("translateX").toDouble();
    transform->setProperty("translateX", tx + 60.0);
    QMetaObject::invokeMethod(transform, "requestImageRecalculation");
    wait(300);
    static_cast<KisTool *>(transform)->requestStrokeEnd();
    wait(800);
    report(isBlue(pixel(cross)) && isEmpty(pixel(onRed)) && isRed(pixel(movedRed)) && isBlue(pixel(onBlue)),
           "laststroke-apply-moves-only-the-stroke",
           QStringLiteral("cross %1, old red %2, moved red %3, blue %4")
               .arg(name(pixel(cross)), name(pixel(onRed)), name(pixel(movedRed)), name(pixel(onBlue))));
    report(stack->count() == countBefore + 1 && stack->undoText() == i18n("Transform Last Stroke"),
           "laststroke-history",
           QStringLiteral("%1 entries (was %2), top '%3'").arg(stack->count()).arg(countBefore).arg(stack->undoText()));

    // One undo: the red line as drawn. Two: gone.
    stack->undo();
    wait(300);
    report(isRed(pixel(cross)) && isRed(pixel(onRed)) && isEmpty(pixel(movedRed)), "laststroke-undo-shows-as-drawn",
           QStringLiteral("cross %1, red %2, moved spot %3, undo '%4'")
               .arg(name(pixel(cross)), name(pixel(onRed)), name(pixel(movedRed)), stack->undoText()));
    {
        // Krita drops a Ctrl+Z while the image is busy (e.g. a thumbnail idle
        // task that just started after the last wait); try again like a user would.
        const int before = stack->index();
        for (int tries = 0; tries < 5 && stack->index() == before; ++tries) {
            stack->undo();
            wait(300);
        }
    }
    report(isBlue(pixel(cross)) && isEmpty(pixel(onRed)), "laststroke-undo-twice-removes",
           QStringLiteral("cross %1, red spot %2").arg(name(pixel(cross)), name(pixel(onRed))));
    info(QStringLiteral("before redo: %1/%2 canRedo %3 idle %4").arg(stack->index()).arg(stack->count()).arg(stack->canRedo()).arg(image->isIdle()));
    // Retried like the undo above: Krita drops a redo while the image is busy.
    auto redoOnce = [&](int ms) {
        const int before = stack->index();
        for (int tries = 0; tries < 5 && stack->index() == before; ++tries) {
            stack->redo();
            wait(ms);
        }
    };
    redoOnce(200);
    info(QStringLiteral("after redo 1: %1/%2 cross %3 red %4").arg(stack->index()).arg(stack->count()).arg(name(pixel(cross)), name(pixel(onRed))));
    redoOnce(300);
    info(QStringLiteral("after redo 2: %1/%2").arg(stack->index()).arg(stack->count()));
    report(isBlue(pixel(cross)) && isRed(pixel(movedRed)), "laststroke-redo",
           QStringLiteral("cross %1, moved red %2").arg(name(pixel(cross)), name(pixel(movedRed))));

    // Default Warp mode, finished by switching to another tool (applies).
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(200);
    line(c + QPoint(-r, r / 2), c + QPoint(r, r / 2));          // red, horizontal, lower
    const QPoint onLower = px(c + QPoint(r / 2, r / 2));
    const int countWarp = stack->count();
    KisConfig(false).writeEntry<int>("gigaLastStrokeTransformMode", 1);
    action->trigger();
    wait(400);
    int modeNow = -1;
    QMetaObject::invokeMethod(transform, "gigaCurrentMode", Q_RETURN_ARG(int, modeNow));
    report(KoToolManager::instance()->activeToolId() == QLatin1String("KisToolTransform") && modeNow == 1,
           "laststroke-opens-in-warp", QStringLiteral("tool %1, mode %2").arg(KoToolManager::instance()->activeToolId()).arg(modeNow));
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(800);
    report(isRed(pixel(onLower)) && stack->count() == countWarp && stack->index() == countWarp,
           "laststroke-tool-switch-keeps-stroke",
           QStringLiteral("lower line %1, %2/%3 entries (was %4), undo '%5'")
               .arg(name(pixel(onLower))).arg(stack->index()).arg(stack->count()).arg(countWarp).arg(stack->undoText()));

    // Unchanged, so it can be opened again; cancel this time.
    action->trigger();
    wait(400);
    report(KoToolManager::instance()->activeToolId() == QLatin1String("KisToolTransform")
               && stack->index() == countWarp - 1,
           "laststroke-reopens-unchanged-stroke",
           QStringLiteral("tool %1, %2/%3 entries").arg(KoToolManager::instance()->activeToolId()).arg(stack->index()).arg(stack->count()));
    static_cast<KisTool *>(transform)->requestStrokeCancellation();
    wait(400);
    report(isRed(pixel(onLower)) && stack->count() == countWarp && stack->index() == countWarp,
           "laststroke-reopen-cancel-restores",
           QStringLiteral("lower line %1, %2/%3 entries").arg(name(pixel(onLower))).arg(stack->index()).arg(stack->count()));

    // After any other action (here: a new layer), it must refuse and change nothing.
    view->viewManager()->nodeManager()->createNode(QStringLiteral("KisPaintLayer"));
    wait(300);
    const int countOther = stack->count();
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(200);
    action->trigger();
    wait(300);
    report(KoToolManager::instance()->activeToolId() != QLatin1String("KisToolTransform")
               && stack->count() == countOther && stack->index() == countOther && isRed(pixel(onLower)),
           "laststroke-refuses-after-other-action",
           QStringLiteral("tool %1, %2/%3 entries").arg(KoToolManager::instance()->activeToolId()).arg(stack->index()).arg(stack->count()));
}

/// Transform Last Stroke, Points mode: drag a dot of the last stroke, the
/// brush repaints it along the bent path; Ctrl+Z steps the dots back; apply,
/// cancel and switching to Pixels and back (feature/stroke-points).
void testStrokePoints(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisNodeSP layer = image->root()->lastChild();
    if (!layer || !layer->paintDevice()) { report(false, "setup", QStringLiteral("no paint layer")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (!view->currentNode()) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    const KoColorSpace *cs = layer->paintDevice()->colorSpace();
    auto pass = [&](int ms, bool idle) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        if (idle) {
            t.restart();
            while (!image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        }
        pump(5);
    };
    auto wait = [&](int ms) { pass(ms, true); };
    const QString pointsId = QStringLiteral("GigaToolStrokePoints");
    auto activeTool = []() { return KoToolManager::instance()->activeToolId(); };

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KoToolBase *brush = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush"));
    KoToolBase *points = KoToolManager::instance()->toolById(canvas, pointsId);
    KoToolBase *transform = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolTransform"));
    report(brush && points && transform, "strokepoints-tools", QStringLiteral("brush %1, points %2, transform %3")
           .arg(!!brush).arg(!!points).arg(!!transform));
    if (!brush || !points || !transform) return;
    brush->optionWidgets();
    pump(5);

    QWidget *cw = canvas->canvasWidget();
    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    // Send press / moves / release to a tool, at widget points.
    auto drive = [&](KoToolBase *tool, const QPoint &a, const QPoint &b, int steps) {
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, conv->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(tool);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        for (int i = 1; i <= steps; ++i) {
            send(1, a + (b - a) * i / steps);
            pass(8, false);
        }
        send(2, b);
    };
    const QPoint c = cw->rect().center();
    const int r = qMin(cw->width(), cw->height()) / 4;
    auto line = [&](const QPoint &a, const QPoint &b) {
        drive(brush, a, b, 40);
        wait(600);
    };
    auto toWidget = [&](const QPointF &imagePt) { return conv->imageToWidget(imagePt).toPoint(); };
    auto pixel = [&](const QPoint &imagePt) {
        QColor q;
        layer->paintDevice()->pixel(imagePt.x(), imagePt.y(), &q);
        return q;
    };
    auto isRed = [](const QColor &q) { return q.alpha() > 200 && q.red() > 200 && q.blue() < 80; };
    auto isBlue = [](const QColor &q) { return q.alpha() > 200 && q.blue() > 200 && q.red() < 80; };
    auto isEmpty = [](const QColor &q) { return q.alpha() < 30 || (q.red() > 230 && q.green() > 230 && q.blue() > 230); };
    auto name = [](const QColor &q) { return q.name(QColor::HexArgb); };
    auto vertexCount = [&]() {
        int n = 0;
        QMetaObject::invokeMethod(points, "gigaVertexCount", Q_RETURN_ARG(int, n));
        return n;
    };
    auto vertexPos = [&](int i) {
        QPointF p;
        QMetaObject::invokeMethod(points, "gigaVertexImagePos", Q_RETURN_ARG(QPointF, p), Q_ARG(int, i));
        return p;
    };

    KisAction *action = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_transform_last_stroke"));
    if (!action) { report(false, "strokepoints-action", QStringLiteral("missing")); return; }
    KUndo2Stack *stack = doc->undoStack();

    // Blue vertical, then red horizontal across it (the one we edit).
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::blue, cs));
    line(c + QPoint(0, -r), c + QPoint(0, r));
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
    line(c + QPoint(-r, 0), c + QPoint(r, 0));
    const int countBefore = stack->count();
    const QPoint cross = conv->widgetToImage(QPointF(c)).toPoint();
    const QPoint redEnd = conv->widgetToImage(QPointF(c + QPoint(-r + r / 8, 0))).toPoint();

    KisConfig(false).writeEntry<int>("gigaLastStrokeEditMode", 1);
    KisConfig(false).writeEntry<int>("gigaStrokePointSpacing", 40);
    action->trigger();
    wait(400);
    const int n = vertexCount();
    report(activeTool() == pointsId && n >= 3, "strokepoints-opens-with-dots",
           QStringLiteral("tool %1, %2 dots").arg(activeTool()).arg(n));
    report(stack->index() == countBefore - 1 && isRed(pixel(cross)) && isRed(pixel(redEnd)), "strokepoints-lifted-but-shown",
           QStringLiteral("index %1 of %2, cross %3, red end %4").arg(stack->index()).arg(stack->count())
               .arg(name(pixel(cross)), name(pixel(redEnd))));
    if (activeTool() != pointsId || n < 3) return;

    // Drag the dot nearest the middle 60 image px down.
    int mid = 0;
    for (int i = 0; i < n; ++i) {
        if (QLineF(vertexPos(i), QPointF(cross)).length() < QLineF(vertexPos(mid), QPointF(cross)).length()) mid = i;
    }
    const QPointF from = vertexPos(mid);
    const QPoint moved = (from + QPointF(0, 60)).toPoint();
    drive(points, toWidget(from), toWidget(from + QPointF(0, 60)), 12);
    wait(800);
    report(isRed(pixel(moved)) && isBlue(pixel(cross)) && isRed(pixel(redEnd)), "strokepoints-drag-repaints-bent",
           QStringLiteral("moved spot %1, cross %2 (blue = uncovered), red end %3")
               .arg(name(pixel(moved)), name(pixel(cross)), name(pixel(redEnd))));
    report(stack->index() == countBefore - 1, "strokepoints-no-history-while-editing",
           QStringLiteral("index %1 (want %2)").arg(stack->index()).arg(countBefore - 1));

    // Ctrl+Z steps the dot back (not the document's history), Ctrl+Shift+Z again.
    stack->undo();
    wait(800);
    report(activeTool() == pointsId && isRed(pixel(cross)) && isEmpty(pixel(moved)) && stack->index() == countBefore - 1,
           "strokepoints-undo-steps-dots", QStringLiteral("tool %1, cross %2, moved spot %3, index %4")
               .arg(activeTool(), name(pixel(cross)), name(pixel(moved))).arg(stack->index()));
    stack->redo();
    wait(800);
    report(isRed(pixel(moved)) && isBlue(pixel(cross)), "strokepoints-redo-steps-dots",
           QStringLiteral("moved spot %1, cross %2").arg(name(pixel(moved)), name(pixel(cross))));

    // Apply (Enter): two history entries, back to the brush.
    static_cast<KisTool *>(points)->requestStrokeEnd();
    wait(800);
    report(isRed(pixel(moved)) && isBlue(pixel(cross)) && stack->count() == countBefore + 1
               && stack->undoText() == i18n("Edit Stroke Points") && activeTool() != pointsId,
           "strokepoints-apply", QStringLiteral("moved %1, cross %2, %3 entries (was %4), top '%5', tool %6")
               .arg(name(pixel(moved)), name(pixel(cross))).arg(stack->count()).arg(countBefore)
               .arg(stack->undoText(), activeTool()));
    stack->undo();
    wait(400);
    report(isRed(pixel(cross)) && isEmpty(pixel(moved)), "strokepoints-undo-shows-as-drawn",
           QStringLiteral("cross %1, moved spot %2").arg(name(pixel(cross)), name(pixel(moved))));
    {
        const int before = stack->index();
        for (int tries = 0; tries < 5 && stack->index() == before; ++tries) {
            stack->undo(); // retried: Krita drops an undo while the image is busy
            wait(400);
        }
    }
    report(isBlue(pixel(cross)) && isEmpty(pixel(redEnd)), "strokepoints-undo-twice-removes",
           QStringLiteral("cross %1, red end %2").arg(name(pixel(cross)), name(pixel(redEnd))));

    // Esc: a new red line, bend it, cancel: as drawn, history unchanged.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(200);
    line(c + QPoint(-r, 0), c + QPoint(r, 0));
    const int countEsc = stack->count();
    action->trigger();
    wait(400);
    const QPointF from2 = vertexPos(qMax(1, vertexCount() / 2));
    drive(points, toWidget(from2), toWidget(from2 + QPointF(0, 60)), 12);
    wait(800);
    static_cast<KisTool *>(points)->requestStrokeCancellation();
    wait(600);
    report(isRed(pixel(from2.toPoint())) && isEmpty(pixel((from2 + QPointF(0, 60)).toPoint()))
               && stack->count() == countEsc && stack->index() == countEsc && activeTool() != pointsId,
           "strokepoints-cancel-restores", QStringLiteral("old spot %1, bent spot %2, %3/%4 entries (was %5), tool %6")
               .arg(name(pixel(from2.toPoint())), name(pixel((from2 + QPointF(0, 60)).toPoint())))
               .arg(stack->index()).arg(stack->count()).arg(countEsc).arg(activeTool()));

    // Points -> Pixels with the shortcut: the bent stroke goes to the Transform tool.
    action->trigger();
    wait(400);
    const QPointF from3 = vertexPos(qMax(1, vertexCount() / 2));
    drive(points, toWidget(from3), toWidget(from3 + QPointF(0, 60)), 12);
    wait(800);
    action->trigger();
    wait(600);
    report(activeTool() == QLatin1String("KisToolTransform"), "strokepoints-switch-to-pixels",
           QStringLiteral("tool %1").arg(activeTool()));
    static_cast<KisTool *>(transform)->requestStrokeEnd();
    wait(800);
    report(isRed(pixel((from3 + QPointF(0, 60)).toPoint())) && stack->count() == countEsc + 1,
           "strokepoints-pixels-applies-bent", QStringLiteral("bent spot %1, %2 entries (was %3), top '%4'")
               .arg(name(pixel((from3 + QPointF(0, 60)).toPoint()))).arg(stack->count()).arg(countEsc).arg(stack->undoText()));

    // Pixels -> Points: open in Pixels, press again: dots.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(200);
    line(c + QPoint(-r, r / 2), c + QPoint(r, r / 2));
    const int countSwitch = stack->count();
    KisConfig(false).writeEntry<int>("gigaLastStrokeEditMode", 0);
    action->trigger();
    wait(400);
    const bool openedPixels = activeTool() == QLatin1String("KisToolTransform");
    action->trigger();
    wait(800);
    report(openedPixels && activeTool() == pointsId && vertexCount() >= 2, "strokepoints-switch-to-points",
           QStringLiteral("opened in %1, now %2, %3 dots").arg(openedPixels ? QStringLiteral("Transform") : QStringLiteral("?"))
               .arg(activeTool()).arg(vertexCount()));
    static_cast<KisTool *>(points)->requestStrokeCancellation();
    wait(600);
    report(stack->count() == countSwitch && stack->index() == countSwitch, "strokepoints-switch-cancel-clean",
           QStringLiteral("%1/%2 entries (was %3)").arg(stack->index()).arg(stack->count()).arg(countSwitch));

    // Proportional editing: a new horizontal line higher up, drag its middle
    // dot 60 px down with a radius of a quarter of the line (Smooth falloff).
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    wait(200);
    line(c + QPoint(-r, -r / 2), c + QPoint(r, -r / 2));
    KisConfig(false).writeEntry<int>("gigaLastStrokeEditMode", 1);
    action->trigger();
    wait(400);
    const qreal scale = QLineF(conv->imageToWidget(QPointF(0, 0)), conv->imageToWidget(QPointF(100, 0))).length() / 100.0;
    const int radiusScreen = qMax(20, r / 2);           // = r/2 screen px = a quarter of the line
    const qreal radiusImage = radiusScreen / scale;
    QMetaObject::invokeMethod(points, "gigaSetProportional", Q_ARG(bool, true), Q_ARG(int, radiusScreen), Q_ARG(int, 0));
    const QPointF midTop = conv->widgetToImage(QPointF(c + QPoint(0, -r / 2)));
    int pmid = 0;
    for (int i = 0; i < vertexCount(); ++i) {
        if (QLineF(vertexPos(i), midTop).length() < QLineF(vertexPos(pmid), midTop).length()) pmid = i;
    }
    const QPointF pfrom = vertexPos(pmid);
    drive(points, toWidget(pfrom), toWidget(pfrom + QPointF(0, 60)), 12);
    wait(800);
    // Half the radius away along the line, Smooth gives weight 0.5 -> 30 px down.
    const QPoint half = (pfrom + QPointF(radiusImage * 0.5, 30)).toPoint();
    const QPoint halfOld = (pfrom + QPointF(radiusImage * 0.5, 0)).toPoint();
    const QPoint beyond = (pfrom + QPointF(radiusImage * 1.3, 0)).toPoint();
    report(isRed(pixel((pfrom + QPointF(0, 60)).toPoint())) && isRed(pixel(half)) && isEmpty(pixel(halfOld)) && isRed(pixel(beyond)),
           "strokepoints-proportional-falloff",
           QStringLiteral("center %1, half-radius bent %2 (old place %3), beyond radius %4; radius %5 image px")
               .arg(name(pixel((pfrom + QPointF(0, 60)).toPoint())), name(pixel(half)), name(pixel(halfOld)), name(pixel(beyond)))
               .arg(radiusImage, 0, 'f', 1));

    // Mouse wheel during a drag: radius grows 15%, no zoom.
    const qreal zoomBefore = scale;
    {
        const QPointF at = vertexPos(pmid);
        const QPoint a = toWidget(at);
        const QPoint b = toWidget(at + QPointF(0, 20));
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            KoPointerEvent ev(&e, conv->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(points);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        send(1, (a + b) / 2);
        QWheelEvent wheel(QPointF(b), QPointF(cw->mapToGlobal(b)), QPoint(), QPoint(0, 120), Qt::LeftButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(cw, &wheel);
        send(1, b);
        send(2, b);
    }
    wait(800);
    int radiusNow = 0;
    QMetaObject::invokeMethod(points, "gigaRadius", Q_RETURN_ARG(int, radiusNow));
    const qreal zoomAfter = QLineF(conv->imageToWidget(QPointF(0, 0)), conv->imageToWidget(QPointF(100, 0))).length() / 100.0;
    report(radiusNow == qRound(radiusScreen * 1.15) && qAbs(zoomAfter - zoomBefore) < 1e-6, "strokepoints-wheel-radius",
           QStringLiteral("radius %1 -> %2 (want %3), zoom %4 -> %5").arg(radiusScreen).arg(radiusNow)
               .arg(qRound(radiusScreen * 1.15)).arg(zoomBefore).arg(zoomAfter));

    // Ctrl+Z twice: both proportional moves gone, the line straight again.
    stack->undo();
    wait(600);
    stack->undo();
    wait(800);
    report(isRed(pixel(halfOld)) && isEmpty(pixel(half)) && activeTool() == pointsId, "strokepoints-proportional-undo",
           QStringLiteral("half-radius old place %1, bent place %2, tool %3").arg(name(pixel(halfOld)), name(pixel(half)), activeTool()));
    QMetaObject::invokeMethod(points, "gigaSetProportional", Q_ARG(bool, false), Q_ARG(int, 120), Q_ARG(int, 0));

    // Live: while the dot is still held, the stroke has already moved.
    {
        const QPointF at = vertexPos(pmid);
        const QPoint a = toWidget(at);
        const QPoint b = toWidget(at + QPointF(0, 40));
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            KoPointerEvent ev(&e, conv->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(points);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        for (int i = 1; i <= 10; ++i) {
            send(1, a + (b - a) * i / 10);
            pass(15, false);
        }
        pass(800, false); // button still down: no release yet
        // Held: no repaint (layer without the stroke), the tool draws the
        // last repaint bent to the new place on top.
        bool warping = false;
        QMetaObject::invokeMethod(points, "gigaWarping", Q_RETURN_ARG(bool, warping));
        const QColor layerNew = pixel((at + QPointF(0, 40)).toPoint());
        const QColor layerOld = pixel(at.toPoint());
        QImage overlay(cw->size(), QImage::Format_ARGB32_Premultiplied);
        overlay.fill(Qt::transparent);
        {
            QPainter p(&overlay);
            p.setTransform(conv->flakeToWidgetTransform());
            points->paint(p, *canvas->viewConverter());
        }
        // A little beside the held dot (the dot itself is drawn on top there).
        const QPoint shownAt = toWidget(at + QPointF(0, 40)) + QPoint(10, 0);
        const QPoint oldAt = toWidget(at) + QPoint(10, 0);
        const QColor drawnNew = overlay.pixelColor(shownAt);
        const QColor drawnOld = overlay.pixelColor(oldAt);
        report(warping && isEmpty(layerNew) && isEmpty(layerOld) && isRed(drawnNew) && drawnOld.alpha() < 30,
               "strokepoints-bent-preview-while-dragging",
               QStringLiteral("warping %1; layer new %2 old %3; preview new %4 old %5")
                   .arg(warping).arg(name(layerNew), name(layerOld), name(drawnNew), name(drawnOld)));
        send(2, b);
        wait(800);
        QMetaObject::invokeMethod(points, "gigaWarping", Q_RETURN_ARG(bool, warping));
        report(!warping && isRed(pixel((at + QPointF(0, 40)).toPoint())) && isEmpty(pixel(at.toPoint())),
               "strokepoints-repaint-on-release",
               QStringLiteral("warping %1, layer new %2, old %3").arg(warping)
                   .arg(name(pixel((at + QPointF(0, 40)).toPoint())), name(pixel(at.toPoint()))));
    }
    // Small radius, long drag: the bent preview must stay near the line (it
    // used to blow up into a huge fan: a perspective map of an over-stretched
    // piece). Count preview pixels far away from line, dot and drag.
    {
        QMetaObject::invokeMethod(points, "gigaSetProportional", Q_ARG(bool, true), Q_ARG(int, 15), Q_ARG(int, 0));
        const QPointF at = vertexPos(pmid);
        const QPointF target = at + QPointF(-120, -260);
        const QPoint a = toWidget(at);
        const QPoint b = toWidget(target);
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            KoPointerEvent ev(&e, conv->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(points);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        for (int i = 1; i <= 10; ++i) {
            send(1, a + (b - a) * i / 10);
            pass(15, false);
        }
        pass(400, false);
        QImage overlay(cw->size(), QImage::Format_ARGB32_Premultiplied);
        overlay.fill(Qt::transparent);
        {
            QPainter p(&overlay);
            p.setTransform(conv->flakeToWidgetTransform());
            points->paint(p, *canvas->viewConverter());
        }
        // Allowed area: the line, the drag and the dot, plus a generous margin.
        const QRectF lineArea = QRectF(toWidget(at + QPointF(-r * 2.0, 0)), toWidget(at + QPointF(r * 2.0, 0))).normalized()
                | QRectF(QPointF(b), QSizeF(1, 1)) | QRectF(QPointF(a), QSizeF(1, 1));
        const QRect allowed = lineArea.toAlignedRect().adjusted(-80, -80, 80, 80);
        int stray = 0;
        for (int y = 0; y < overlay.height(); y += 2) {
            for (int x = 0; x < overlay.width(); x += 2) {
                if (!allowed.contains(x, y) && qAlpha(overlay.pixel(x, y)) > 60) ++stray;
            }
        }
        send(2, b);
        wait(800);
        report(stray == 0, "strokepoints-no-fan-on-small-radius",
               QStringLiteral("%1 preview pixels far from the line (sampled every 2 px)").arg(stray));
        stack->undo();
        wait(600);
    }
    static_cast<KisTool *>(points)->requestStrokeCancellation();
    wait(600);
    KisConfig(false).writeEntry<int>("gigaLastStrokeEditMode", 0);
}

/// A shortcut the user gave to Alt+<letter> wins over a menu's Alt+letter
/// (e.g. Feather Selection on Alt+A vs "&Arrange & Documents").
void testMenuLetter(KisMainWindow *w)
{
    openTestDocument(w);
    KisView *view = w->activeView();
    KisAction *feather = view ? view->viewManager()->actionManager()->actionByName(QStringLiteral("featherselection")) : nullptr;
    // The top-level menu is "&Arrange && Documents" or "&Window", depending
    // on the layout earlier tests left behind. Use whichever is there.
    QAction *menu = nullptr;
    for (QAction *m : w->menuBar()->actions()) {
        if (m->text() == QStringLiteral("&Arrange && Documents") || m->text() == QStringLiteral("&Window")) menu = m;
    }
    if (!feather || !menu) {
        QStringList titles;
        for (QAction *m : w->menuBar()->actions()) titles << m->text();
        report(false, "menuletter-setup", QStringLiteral("feather %1, menu %2; menus: %3")
                                              .arg(!!feather).arg(!!menu).arg(titles.join(QStringLiteral(" | "))));
        return;
    }
    const QString before = menu->text();
    const QString letter = before.mid(1, 1); // the character after the leading '&'
    const QString altKey = QStringLiteral("Alt+") + letter;
    // Same path as Settings > Keyboard Shortcuts > OK: write the custom
    // shortcut file, then let the registry reload it and update every action.
    // (Setting the action directly would be undone by KisPart::updateShortcuts.)
    // selftest.sh runs in a throw-away config, so this never touches yours.
    const QList<QKeySequence> oldKeys = feather->shortcuts();
    KConfigGroup custom(KSharedConfig::openConfig(GigaBranding::shortcutsConfigFile()), QStringLiteral("Shortcuts"));
    auto shortcutsChanged = [&]() {
        custom.sync();
        KisActionRegistry::instance()->settingsPageSaved();
        pump(5);
    };
    custom.writeEntry("featherselection", altKey);
    shortcutsChanged();
    const QString during = menu->text();
    report(!during.contains(QStringLiteral("&") + letter) && during == QString(before).remove(0, 1)
               && feather->shortcut() == QKeySequence(altKey),
           "menuletter-user-shortcut-wins", QStringLiteral("%1: menu \"%2\" -> \"%3\"").arg(altKey, before, during));
    // Write the old key back (deleting the only entry would leave an empty
    // group, which the registry skips reloading).
    custom.writeEntry("featherselection", oldKeys.isEmpty() ? QStringLiteral("none")
                                                            : QKeySequence::listToString(oldKeys));
    shortcutsChanged();
    report(menu->text() == before, "menuletter-restored", QStringLiteral("menu \"%1\"").arg(menu->text()));
}

// Brush outline fade: hidden-while-painting outline fades to 0 during a stroke
// and back to 1 when hovering again (feature/brush-cursor-look).
void testCursorLook(KisMainWindow *w)
{
    {
        KisConfig cfg(false);
        cfg.setShowOutlineWhilePainting(false);   // the fade only runs when painting hides the outline
        cfg.setGigaTwoToneCursor(true);
        cfg.setGigaFadeOutlineWhilePainting(true);
    }
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisNodeSP layer = doc->image()->root()->lastChild();
    if (layer) {
        view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
        if (!view->currentNode()) {
            view->setCurrentNode(layer);
            canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        }
    }
    const QString brushId = QStringLiteral("KritaShape/KisToolBrush");
    KoToolManager::instance()->switchToolRequested(brushId);
    pump(20);
    KisToolPaint *tool = dynamic_cast<KisToolPaint *>(KoToolManager::instance()->toolById(canvas, brushId));
    if (!tool) { report(false, "cursorlook-tool", QStringLiteral("no brush tool")); return; }
    tool->optionWidgets();
    pump(5);

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    auto event = [&](QEvent::Type type, const QPoint &p, Qt::MouseButtons buttons) {
        QMouseEvent e(type, p, cw->mapToGlobal(p), Qt::LeftButton, buttons, Qt::NoModifier);
        return KoPointerEvent(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
    };
    auto wait = [&](int ms) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) pump(1);
    };
    {
        KoPointerEvent hover = event(QEvent::MouseMove, c, Qt::NoButton);
        tool->mouseMoveEvent(&hover);
    }
    wait(250);
    const qreal before = tool->gigaOutlineOpacity();
    {
        KoPointerEvent press = event(QEvent::MouseButtonPress, c, Qt::LeftButton);
        tool->beginPrimaryAction(&press);
    }
    for (int i = 1; i <= 10; i++) {
        KoPointerEvent move = event(QEvent::MouseMove, c + QPoint(i * 4, i), Qt::LeftButton);
        tool->continuePrimaryAction(&move);
        wait(30);
    }
    const qreal during = tool->gigaOutlineOpacity();
    {
        KoPointerEvent release = event(QEvent::MouseButtonRelease, c + QPoint(40, 10), Qt::NoButton);
        tool->endPrimaryAction(&release);
    }
    doc->image()->waitForDone();
    {
        KoPointerEvent hover = event(QEvent::MouseMove, c + QPoint(42, 10), Qt::NoButton);
        tool->mouseMoveEvent(&hover);
    }
    wait(300);
    const qreal after = tool->gigaOutlineOpacity();
    report(before > 0.99, "cursorlook-shown-on-hover", QString::number(before));
    report(during < 0.01, "cursorlook-faded-while-painting", QString::number(during));
    report(after > 0.99, "cursorlook-back-after-stroke", QString::number(after));
}

/// Note editing (fix/note-editing): the note draws the editor's text, so
/// the layout is identical at any zoom; the editor keeps the keyboard after
/// the double-click's release; clicks place the caret / select; the corner
/// grip resizes (one undo step), double-click fits the height; minHeight saved.
void testNoteFit(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("ToolReferenceImages"));
    pump(10);
    QWidget *cw = canvas->canvasWidget();
    const QString text = QStringLiteral("The quick brown fox jumps over the lazy dog, then some more words so this wraps "
                                        "onto several lines inside the note box.");
    w->activateWindow();
    w->raise();
    { QElapsedTimer t; t.start(); while (t.elapsed() < 300 && !w->isActiveWindow()) pump(1); }
    GigaNote *note = GigaNoteActions::addNote(canvas, canvas->coordinatesConverter()->widgetToDocument(QPointF(60, 60)),
                                              text, false);
    pump(5);
    if (!note) { report(false, "notefit-add", QString()); return; }
    auto toWidget = [&](const QPointF &shapePoint) {
        return canvas->coordinatesConverter()->documentToWidget(note->absoluteTransformation().map(shapePoint));
    };
    auto send = [&](QEvent::Type type, const QPointF &p, Qt::MouseButton b, Qt::MouseButtons bs, Qt::KeyboardModifiers m = Qt::NoModifier) {
        QMouseEvent e(type, p, cw->mapToGlobal(p), b, bs, m);
        QCoreApplication::sendEvent(cw, &e);
    };
    auto waitMs = [&](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
    auto lines = [](QTextDocument *d) {
        d->size();
        QVector<qreal> widths;
        for (QTextBlock b = d->begin(); b.isValid(); b = b.next()) {
            if (!b.layout()) continue;
            for (int i = 0; i < b.layout()->lineCount(); ++i) widths.append(b.layout()->lineAt(i).naturalTextWidth());
        }
        return widths;
    };
    auto openByDoubleClick = [&]() {
        const QPointF inside = note->absoluteTransformation().map(note->textRect().center());
        const QPointF wp = canvas->coordinatesConverter()->documentToWidget(inside);
        QEnterEvent enter(wp, wp, cw->mapToGlobal(wp));
        QCoreApplication::sendEvent(cw, &enter);
        QMouseEvent dbl(QEvent::MouseButtonDblClick, wp, cw->mapToGlobal(wp), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        KoPointerEvent pe(&dbl, inside);
        if (KoToolBase *t = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"))) {
            t->mouseDoubleClickEvent(&pe);
        }
        // The double-click's release reaches the canvas (which grabs the keyboard).
        send(QEvent::MouseButtonRelease, wp, Qt::LeftButton, Qt::NoButton);
        pump(5);
        return GigaNoteEditor::current();
    };
    auto measure = [&](const char *tag) {
        cw->setFocus(Qt::OtherFocusReason);
        pump(3);
        GigaNoteEditor *editor = openByDoubleClick();
        if (!editor) { report(false, "notefit-editor", QString()); return; }
        // The note's own layout, built the way the note builds it, right now.
        QTextDocument ref;
        GigaNote::setupDocument(&ref, note->textSize(), note->textWidthUnits());
        ref.setHtml(note->html());
        GigaNote::normalizeFonts(&ref);
        QWidget *focus = QApplication::focusWidget();
        if (!w->isActiveWindow()) focus = editor->hasFocus() ? editor : focus; // inactive test window: ask the widget
        report(focus == editor, qPrintable(QStringLiteral("notefit-%1-keeps-focus").arg(tag)),
               focus ? QString::fromLatin1(focus->metaObject()->className()) : QStringLiteral("none"));
        const QVector<qreal> a = lines(&ref), b = lines(editor->document());
        qreal worst = 0.0;
        for (int i = 0; i < qMin(a.size(), b.size()); ++i) worst = qMax(worst, qAbs(a[i] - b[i]));
        const bool drawsEditorText = note->editView() == editor && editor->size() == QSize(1, 1);
        report(a.size() == b.size() && worst < 0.01 && qAbs(ref.size().height() - editor->document()->size().height()) < 0.01
                   && drawsEditorText,
               qPrintable(QStringLiteral("notefit-%1-same-layout").arg(tag)),
               QStringLiteral("tw %7/%8 scale %9 lines %1/%2 worst %3 font %4/%5 view %6").arg(a.size()).arg(b.size()).arg(worst)
                   .arg(ref.defaultFont().pixelSize()).arg(editor->document()->defaultFont().pixelSize()).arg(drawsEditorText)
                   .arg(ref.textWidth()).arg(editor->document()->textWidth()).arg(note->contentScale()));
        GigaNoteEditor::finishCurrent();
        pump(3);
    };
    measure("zoom1");
    view->zoomManager()->slotZoomIn();
    pump(10);
    measure("zoomin");
    view->zoomManager()->slotZoomOut();
    view->zoomManager()->slotZoomOut();
    view->zoomManager()->slotZoomOut();
    pump(10);
    measure("zoomout");
    view->zoomManager()->slotZoomIn();
    view->zoomManager()->slotZoomIn();
    pump(10);

    // Click places the caret; drag selects; the editor stays open.
    GigaNoteEditor *editor = openByDoubleClick();
    if (!editor) { report(false, "notefit-reopen", QString()); return; }
    waitMs(300);
    {
        const QPointF a = toWidget(note->textRect().topLeft() + QPointF(2, 2));
        send(QEvent::MouseButtonPress, a, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, a, Qt::LeftButton, Qt::NoButton);
        pump(3);
        const int atStart = editor->textCursor().position();
        waitMs(QApplication::doubleClickInterval() + 50);
        const QPointF b = toWidget(note->textRect().center());
        send(QEvent::MouseButtonPress, a, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseMove, b, Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, b, Qt::LeftButton, Qt::NoButton);
        pump(3);
        report(GigaNoteEditor::current() == editor && atStart == 0 && editor->textCursor().hasSelection()
                   && editor->textCursor().selectionStart() == 0 && editor->textCursor().selectionEnd() > 10,
               "notefit-click-caret-drag-select",
               QStringLiteral("open %1 start %2 sel %3-%4").arg(GigaNoteEditor::current() == editor).arg(atStart)
                   .arg(editor->textCursor().selectionStart()).arg(editor->textCursor().selectionEnd()));
    }
    // Corner grip: wider and taller, one undo step; the editor stays open.
    {
        waitMs(QApplication::doubleClickInterval() + 50);
        const qreal ppsp = GigaNoteActions::pointsPerScreenPixel(canvas);
        const QPointF grip = toWidget(QPointF(note->size().width(), note->size().height()) - QPointF(3, 3) * ppsp);
        const int part = note->partAt(note->absoluteTransformation().inverted().map(
                                          canvas->coordinatesConverter()->widgetToDocument(grip)), ppsp);
        const QSizeF before = note->size();
        const int undoBefore = doc->undoStack()->index();
        send(QEvent::MouseButtonPress, grip, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseMove, grip + QPointF(30, 40), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseMove, grip + QPointF(60, 120), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, grip + QPointF(60, 120), Qt::LeftButton, Qt::NoButton);
        pump(3);
        const qreal dw = (note->size().width() - before.width()) / ppsp;
        const qreal dh = (note->size().height() - before.height()) / ppsp;
        report(part == GigaNote::CornerGrip && qAbs(dw - 60) < 2 && qAbs(dh - 120) < 2 && note->minHeightUnits() > 0
                   && doc->undoStack()->index() == undoBefore + 1 && GigaNoteEditor::current() == editor,
               "notefit-corner-resize",
               QStringLiteral("part %1 dw %2 dh %3 min %4 undo +%5 open %6").arg(part).arg(dw).arg(dh)
                   .arg(note->minHeightUnits()).arg(doc->undoStack()->index() - undoBefore).arg(GigaNoteEditor::current() == editor));
        // Typing still wraps like the note at the new width.
        QTextDocument ref;
        GigaNote::setupDocument(&ref, note->textSize(), note->textWidthUnits());
        ref.setHtml(note->html());
        GigaNote::normalizeFonts(&ref);
        report(lines(&ref) == lines(editor->document()), "notefit-resize-rewraps-editor",
               QStringLiteral("%1 vs %2 lines").arg(lines(&ref).size()).arg(lines(editor->document()).size()));
        // Saved and loaded.
        QDomDocument xml;
        QDomElement root = xml.createElement("root");
        note->saveXml(xml, root, 0);
        QScopedPointer<GigaNote> loaded(GigaNote::fromXml(root.firstChildElement()));
        report(loaded && qAbs(loaded->minHeightUnits() - note->minHeightUnits()) < 0.01, "notefit-minheight-saved",
               loaded ? QString::number(loaded->minHeightUnits()) : QStringLiteral("no note"));
        // Double-click the grip: fits the text again.
        const QPointF grip2 = toWidget(QPointF(note->size().width(), note->size().height()) - QPointF(3, 3) * ppsp);
        waitMs(QApplication::doubleClickInterval() + 50);
        send(QEvent::MouseButtonPress, grip2, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, grip2, Qt::LeftButton, Qt::NoButton);
        send(QEvent::MouseButtonDblClick, grip2, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, grip2, Qt::LeftButton, Qt::NoButton);
        pump(3);
        report(note->minHeightUnits() == 0.0 && qAbs(note->size().height() / note->contentScale() - note->contentHeightUnits()) < 0.5,
               "notefit-double-click-fits-height", QString::number(note->minHeightUnits()));
        doc->undoStack()->undo();
        pump(3);
        report(note->minHeightUnits() > 0.0, "notefit-fit-undo", QString::number(note->minHeightUnits()));
    }
    // Esc closes, the note draws its own text again.
    {
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(editor, &esc);
        pump(3);
        report(!GigaNoteEditor::current() && !note->editView() && !note->isEditing(), "notefit-esc-closes", QString());
    }
}

/// Notes from every tool (feature/note-ux): hover, move, click to type,
/// resize and collapse with the brush tool; fade while painting; click into
/// a selected note with the Reference Images tool; new-note offset/color/
/// appear; Add Note keeps the tool; shortcuts; the preference switch.
void testNoteUx(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    const QString brushId = QStringLiteral("KritaShape/KisToolBrush");
    KoToolManager::instance()->switchToolRequested(brushId);
    pump(10);
    QWidget *cw = canvas->canvasWidget();
    GigaNoteInteraction *interaction = view->findChild<GigaNoteInteraction *>();
    report(interaction != nullptr, "noteux-interaction", QString());
    if (!interaction) return;
    auto waitMs = [&](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) pump(1); };
    auto send = [&](QEvent::Type type, const QPointF &p, Qt::MouseButton b, Qt::MouseButtons bs) {
        if (type == QEvent::MouseButtonPress || type == QEvent::MouseMove) {
            QEnterEvent enter(p, p, cw->mapToGlobal(p)); // the input manager drops events before an Enter
            QCoreApplication::sendEvent(cw, &enter);
        }
        QMouseEvent e(type, p, cw->mapToGlobal(p), b, bs, Qt::NoModifier);
        QCoreApplication::sendEvent(cw, &e);
    };
    GigaNote *note = GigaNoteActions::addNote(canvas, canvas->coordinatesConverter()->widgetToDocument(QPointF(80, 80)),
                                              QStringLiteral("Fix the hand\nand the shadow under the chin"), false);
    pump(5);
    if (!note) { report(false, "noteux-add", QString()); return; }
    report(note->keepReadable(), "noteux-keep-readable-default", QString());
    auto toWidget = [&](const QPointF &shapePoint) {
        return canvas->coordinatesConverter()->documentToWidget(note->absoluteTransformation().map(shapePoint));
    };
    KisToolPaint *brush = dynamic_cast<KisToolPaint *>(KoToolManager::instance()->toolById(canvas, brushId));

    // Hover: the note lights up, the cursor changes, the brush outline hides.
    {
        const QPointF body = toWidget(note->textRect().center());
        send(QEvent::MouseMove, body, Qt::NoButton, Qt::NoButton);
        pump(3);
        const bool hovered = interaction->hoveredNote() == note && note->isHovered();
        const bool cursor = cw->cursor().shape() == Qt::IBeamCursor;
        const bool hidden = brush && brush->gigaOutlineSuppressed();
        send(QEvent::MouseMove, QPointF(cw->width() - 20, cw->height() - 20), Qt::NoButton, Qt::NoButton);
        pump(3);
        report(hovered && cursor && hidden && !note->isHovered() && cw->cursor().shape() != Qt::IBeamCursor
                   && !(brush && brush->gigaOutlineSuppressed()),
               "noteux-hover", QStringLiteral("hover %1 cursor %2 outline hidden %3 after: hover %4")
                   .arg(hovered).arg(cursor).arg(hidden).arg(note->isHovered()));
    }
    // Drag the strip: moves, one undo step, still the brush, no stroke.
    {
        const QPointF strip = toWidget(note->stripRect().center());
        const QPointF before = note->absolutePosition(KoFlake::Center);
        const int undoBefore = doc->undoStack()->index();
        send(QEvent::MouseButtonPress, strip, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseMove, strip + QPointF(20, 10), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseMove, strip + QPointF(40, 30), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, strip + QPointF(40, 30), Qt::LeftButton, Qt::NoButton);
        pump(5);
        doc->image()->waitForDone();
        const QPointF moved = (note->absolutePosition(KoFlake::Center) - before) / GigaNoteActions::pointsPerScreenPixel(canvas);
        const bool oneStep = doc->undoStack()->index() == undoBefore + 1;
        const QString text = doc->undoStack()->text(doc->undoStack()->index() - 1);
        const bool noPaint = oneStep && text == i18n("Move Note"); // a stroke would be an undo step of its own
        report(qAbs(moved.x() - 40) < 1.5 && qAbs(moved.y() - 30) < 1.5 && oneStep && text == i18n("Move Note") && noPaint
                   && KoToolManager::instance()->activeToolId() == brushId,
               "noteux-drag-moves", QStringLiteral("moved %1,%2 step %3 '%4' noPaint %5 tool %6").arg(moved.x()).arg(moved.y())
                   .arg(oneStep).arg(text).arg(noPaint).arg(KoToolManager::instance()->activeToolId()));
        doc->undoStack()->undo();
        pump(3);
        report((note->absolutePosition(KoFlake::Center) - before).manhattanLength() < 0.01, "noteux-move-undo", QString());
    }
    // Click the text: type in it, the brush stays the tool.
    {
        waitMs(QApplication::doubleClickInterval() + 50);
        const QPointF body = toWidget(note->textRect().topLeft() + QPointF(3, 3));
        send(QEvent::MouseButtonPress, body, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, body, Qt::LeftButton, Qt::NoButton);
        pump(5);
        GigaNoteEditor *editor = GigaNoteEditor::current();
        report(editor && editor->note() == note && editor->textCursor().position() == 0
                   && KoToolManager::instance()->activeToolId() == brushId,
               "noteux-click-types", editor ? QString::number(editor->textCursor().position()) : QStringLiteral("no editor"));
        GigaNoteEditor::finishCurrent();
        pump(3);
    }
    // Corner grip resize with the brush.
    {
        waitMs(QApplication::doubleClickInterval() + 50);
        const qreal ppsp = GigaNoteActions::pointsPerScreenPixel(canvas);
        const QPointF grip = toWidget(QPointF(note->size().width(), note->size().height()) - QPointF(3, 3) * ppsp);
        const QSizeF before = note->size();
        send(QEvent::MouseButtonPress, grip, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseMove, grip + QPointF(50, 60), Qt::NoButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, grip + QPointF(50, 60), Qt::LeftButton, Qt::NoButton);
        pump(3);
        const qreal dw = (note->size().width() - before.width()) / ppsp;
        const qreal dh = (note->size().height() - before.height()) / ppsp;
        report(qAbs(dw - 50) < 2 && qAbs(dh - 60) < 2 && !GigaNoteEditor::current(), "noteux-grip-resize",
               QStringLiteral("dw %1 dh %2").arg(dw).arg(dh));
    }
    // Double-click the strip: collapses.
    {
        waitMs(QApplication::doubleClickInterval() + 50);
        const QPointF strip = toWidget(note->stripRect().center());
        send(QEvent::MouseButtonPress, strip, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, strip, Qt::LeftButton, Qt::NoButton);
        send(QEvent::MouseButtonDblClick, strip, Qt::LeftButton, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, strip, Qt::LeftButton, Qt::NoButton);
        pump(3);
        report(note->isCollapsed() && !GigaNoteEditor::current(), "noteux-strip-double-click-collapses", QString());
        GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("expand"), [](GigaNote::State &st) { st.collapsed = false; });
        pump(3);
    }
    // Fade while painting (off by default, notes stay solid): a stroke away from the notes.
    {
        report(!GigaNoteInteraction::fadeWhilePaintingEnabled(), "noteux-fade-off-by-default", QString());
        GigaNoteInteraction::setFadeWhilePaintingEnabled(true);
        waitMs(QApplication::doubleClickInterval() + 50);
        const QPointF far(cw->width() - 60, cw->height() - 60);
        send(QEvent::MouseButtonPress, far, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 6; ++i) {
            send(QEvent::MouseMove, far - QPointF(i * 5, i * 3), Qt::NoButton, Qt::LeftButton);
            waitMs(30);
        }
        const qreal during = interaction->notesOpacity();
        send(QEvent::MouseButtonRelease, far - QPointF(30, 18), Qt::LeftButton, Qt::NoButton);
        doc->image()->waitForDone();
        waitMs(350);
        const qreal after = interaction->notesOpacity();
        report(during < 0.5 && after > 0.99, "noteux-fade-while-painting", QStringLiteral("%1 -> %2").arg(during).arg(after));
        GigaNoteInteraction::setFadeWhilePaintingEnabled(false);
    }
    // Reference Images tool: a click into the selected note types.
    {
        KoToolManager::instance()->switchToolRequested(QStringLiteral("ToolReferenceImages"));
        pump(10);
        KoToolBase *refTool = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"));
        KoSelection *selection = doc->referenceImagesLayer()->shapeManager()->selection();
        selection->deselectAll();
        selection->select(note);
        pump(3);
        const QPointF docPoint = note->absoluteTransformation().map(note->textRect().center());
        const QPointF wp = canvas->coordinatesConverter()->documentToWidget(docPoint);
        QMouseEvent press(QEvent::MouseButtonPress, wp, cw->mapToGlobal(wp), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        KoPointerEvent pPress(&press, docPoint);
        QMouseEvent release(QEvent::MouseButtonRelease, wp, cw->mapToGlobal(wp), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        KoPointerEvent pRelease(&release, docPoint);
        if (refTool) {
            refTool->mousePressEvent(&pPress);
            refTool->mouseReleaseEvent(&pRelease);
        }
        pump(5);
        report(GigaNoteEditor::current() && GigaNoteEditor::current()->note() == note, "noteux-click-selected-note-types", QString());
        GigaNoteEditor::finishCurrent();
        pump(3);
        KoToolManager::instance()->switchToolRequested(brushId);
        pump(10);
    }
    // New notes: not on top of each other, the next color, appear animation.
    {
        const QPointF at = canvas->coordinatesConverter()->widgetToDocument(QPointF(400, 300));
        GigaNote *a = GigaNoteActions::addNote(canvas, at, QStringLiteral("a"), false);
        GigaNote *b = GigaNoteActions::addNote(canvas, at, QStringLiteral("b"), false);
        const qreal apart = b && a ? QLineF(a->position(), b->position()).length() / GigaNoteActions::pointsPerScreenPixel(canvas) : 0;
        const QVector<QColor> presets = GigaNote::presetColors();
        const int ia = a ? presets.indexOf(a->color()) : -1;
        const int ib = b ? presets.indexOf(b->color()) : -1;
        report(apart > 10 && ia >= 0 && ib == (ia + 1) % presets.size(), "noteux-new-note-offset-and-color",
               QStringLiteral("apart %1 colors %2 %3").arg(apart).arg(ia).arg(ib));
        report(!GigaMotion::enabled() || (b && b->appearProgress() < 1.0), "noteux-appear-animation",
               b ? QString::number(b->appearProgress()) : QString());
        waitMs(250);
        report(!b || b->appearProgress() == 1.0, "noteux-appear-ends", b ? QString::number(b->appearProgress()) : QString());
    }
    // Edit > Add Note keeps the brush; shortcuts.
    {
        KisAction *add = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_add_note"));
        KisAction *show = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_show_annotations"));
        report(add && add->shortcut() == QKeySequence(QStringLiteral("Ctrl+Alt+N")) && show
                   && show->shortcut() == QKeySequence(QStringLiteral("Ctrl+Shift+H")),
               "noteux-shortcuts", QStringLiteral("%1 / %2").arg(add ? add->shortcut().toString() : QString(),
                                                                  show ? show->shortcut().toString() : QString()));
        if (add) add->trigger();
        pump(5);
        report(GigaNoteEditor::current() && KoToolManager::instance()->activeToolId() == brushId, "noteux-add-keeps-tool",
               KoToolManager::instance()->activeToolId());
        GigaNoteEditor::finishCurrent();
        pump(3);
    }
    // Preferences > General > Tools has the two note rows.
    {
        QScopedPointer<GeneralTab> tab(new GeneralTab(nullptr));
        auto *anyTool = tab->findChild<QComboBox *>(QStringLiteral("GigaNotesAnyTool"));
        auto *fade = tab->findChild<QCheckBox *>(QStringLiteral("GigaNotesFade"));
        QFormLayout *form = anyTool ? qobject_cast<QFormLayout *>(anyTool->parentWidget()->layout()) : nullptr;
        QWidget *label = form ? form->labelForField(anyTool) : nullptr;
        report(anyTool && fade && anyTool->currentIndex() == 0 && !fade->isChecked() && label,
               "noteux-preferences", QStringLiteral("combo %1 check %2 label %3").arg(anyTool != nullptr).arg(fade != nullptr)
                   .arg(label != nullptr));
    }
    // Preference off: the brush gets the click again.
    {
        GigaNoteInteraction::setAnyToolEnabled(false);
        const QPointF body = toWidget(note->textRect().center());
        send(QEvent::MouseMove, body, Qt::NoButton, Qt::NoButton);
        pump(3);
        report(!note->isHovered() && interaction->hoveredNote() == nullptr, "noteux-pref-off", QString());
        GigaNoteInteraction::setAnyToolEnabled(true);
    }
}

/// Sticky notes (feature/annotations): Edit > Add Note, look, color/size
/// undo, width resize re-wraps, paste text, copy, duplicate, right-click menu.
void testNotes(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }

    // Edit > Add Note from the brush tool.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(10);
    KisAction *addAction = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_add_note"));
    report(addAction != nullptr, "notes-action", addAction ? addAction->text() : QStringLiteral("missing"));
    if (!addAction) return;
    QMenu *editMenu = nullptr;
    Q_FOREACH (QAction *top, w->menuBar()->actions()) {
        if (top->menu() && top->menu()->actions().contains(addAction)) editMenu = top->menu();
    }
    report(editMenu != nullptr, "notes-in-menu", editMenu ? editMenu->title() : QStringLiteral("not in any menu"));
    addAction->trigger();
    pump(10);
    KisSharedPtr<KisReferenceImagesLayer> layer = doc->referenceImagesLayer();
    QVector<GigaNote *> notes = GigaNote::notesOf(layer.data());
    report(notes.size() == 1, "notes-added", QString::number(notes.size()));
    // Notes work from every tool (feature/note-ux): Add Note keeps the brush.
    report(KoToolManager::instance()->activeToolId() == QLatin1String("KritaShape/KisToolBrush"), "notes-keeps-tool",
           KoToolManager::instance()->activeToolId());
    if (notes.size() != 1) return;
    GigaNote *note = notes.first();
    KoSelection *selection = layer->shapeManager()->selection();
    report(selection->isSelected(note), "notes-selected", QString());

    // Typing: the editor opened on the new note. B must type, not switch tools.
    {
        QPointer<GigaNoteEditor> editor = GigaNoteEditor::current();
        report(editor && editor->note() == note, "notes-editor-open", editor ? QStringLiteral("open") : QStringLiteral("none"));
        if (!editor) return;
        QKeyEvent override(QEvent::ShortcutOverride, Qt::Key_B, Qt::NoModifier, QStringLiteral("b"));
        QCoreApplication::sendEvent(editor, &override);
        report(override.isAccepted(), "notes-editor-takes-keys", QString());
        QKeyEvent saveOverride(QEvent::ShortcutOverride, Qt::Key_S, Qt::ControlModifier);
        QCoreApplication::sendEvent(editor, &saveOverride);
        report(!saveOverride.isAccepted(), "notes-editor-lets-save-through", QString());
        {
            // The un-taken Ctrl+S went on to the canvas, which now thinks S is held: let it go.
            QKeyEvent release(QEvent::KeyRelease, Qt::Key_S, Qt::ControlModifier);
            QCoreApplication::sendEvent(canvas->canvasWidget(), &release);
        }
        for (const QChar c : QStringLiteral("Hello b")) {
            const int key = c.isSpace() ? int(Qt::Key_Space) : int(Qt::Key_A) + (c.toLower().unicode() - 'a');
            QKeyEvent press(QEvent::KeyPress, key, c.isUpper() ? Qt::ShiftModifier : Qt::NoModifier, QString(c));
            QCoreApplication::sendEvent(editor, &press);
        }
        pump(3);
        report(note->plainText() == QLatin1String("Hello b"), "notes-typing-live", note->plainText());
        if (!editor) { report(false, "notes-editor-stays-open", QStringLiteral("closed while typing")); return; }
        // Ctrl+B makes the next text bold.
        QKeyEvent bold(QEvent::KeyPress, Qt::Key_B, Qt::ControlModifier);
        QCoreApplication::sendEvent(editor, &bold);
        QKeyEvent x(QEvent::KeyPress, Qt::Key_X, Qt::NoModifier, QStringLiteral("x"));
        QCoreApplication::sendEvent(editor, &x);
        pump(3);
        report(note->html().contains(QLatin1String("font-weight:700")) || note->html().contains(QLatin1String("font-weight:600")),
               "notes-bold", note->plainText());
        const int undoBefore = doc->undoStack()->index();
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(editor, &esc);
        pump(5);
        report(!GigaNoteEditor::current() && !note->isEditing(), "notes-editor-esc", QString());
        report(doc->undoStack()->index() == undoBefore + 1 && note->plainText() == QLatin1String("Hello bx"),
               "notes-edit-one-undo-step", doc->undoStack()->text(doc->undoStack()->index() - 1));
        report(KoToolManager::instance()->activeToolId() == QLatin1String("KritaShape/KisToolBrush"), "notes-b-no-tool-switch",
               KoToolManager::instance()->activeToolId());
        doc->undoStack()->undo();
        pump(3);
        const bool undone = note->isEmpty();
        doc->undoStack()->redo();
        pump(3);
        report(undone && note->plainText() == QLatin1String("Hello bx"), "notes-edit-undo-redo", note->plainText());

        // A new note left empty disappears.
        GigaNoteActions::addNote(canvas, QPointF(10, 10), QString(), true);
        pump(3);
        const int withEmpty = GigaNote::notesOf(layer.data()).size();
        GigaNoteEditor::finishCurrent();
        pump(5);
        report(withEmpty == 2 && GigaNote::notesOf(layer.data()).size() == 1, "notes-empty-new-removed",
               QStringLiteral("%1 -> %2").arg(withEmpty).arg(GigaNote::notesOf(layer.data()).size()));

        // Edit > Add Note, then a click on the new note's strip (to move it): the
        // editor closes but the empty note stays, selected.
        {
            addAction->trigger();
            pump(5);
            GigaNote *fresh = GigaNoteEditor::current() ? GigaNoteEditor::current()->note() : nullptr;
            { QElapsedTimer gt; gt.start(); while (gt.elapsed() < 300) pump(1); }
            QWidget *cw = canvas->canvasWidget();
            if (fresh) {
                const QPointF onStrip = fresh->absoluteTransformation().map(fresh->stripRect().center());
                const QPointF p = canvas->coordinatesConverter()->documentToWidget(onStrip);
                QEnterEvent enter(p, p, cw->mapToGlobal(p));
                QCoreApplication::sendEvent(cw, &enter);
                QMouseEvent press(QEvent::MouseButtonPress, p, cw->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QCoreApplication::sendEvent(cw, &press);
                QMouseEvent release(QEvent::MouseButtonRelease, p, cw->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(cw, &release);
                pump(5);
            }
            const bool kept = fresh && layer->shapes().contains(fresh) && !GigaNoteEditor::current();
            report(kept, "notes-click-on-new-note-keeps-it", fresh ? QStringLiteral("in layer %1, editor %2")
                       .arg(layer->shapes().contains(fresh)).arg(GigaNoteEditor::current() != nullptr) : QStringLiteral("no editor"));
            if (kept) {
                // Tidy up so the counts below stay as before.
                canvas->addCommand(layer->removeReferenceImages(doc, {fresh}));
                pump(3);
            }
        }

        // Double-click opens the editor again (Reference Images tool).
        KoToolManager::instance()->switchToolRequested(QStringLiteral("ToolReferenceImages"));
        pump(10);
        KoToolBase *refTool = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"));
        const QPointF inside = note->absoluteTransformation().map(note->textRect().center());
        const QPointF widgetPoint = canvas->coordinatesConverter()->documentToWidget(inside);
        QMouseEvent dbl(QEvent::MouseButtonDblClick, widgetPoint, canvas->canvasWidget()->mapToGlobal(widgetPoint),
                        Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        KoPointerEvent pe(&dbl, inside);
        if (refTool) refTool->mouseDoubleClickEvent(&pe);
        pump(3);
        report(GigaNoteEditor::current() && GigaNoteEditor::current()->note() == note, "notes-double-click-edits", QString());
        // Middle-button (pan) keeps it open; a left click on the canvas closes it.
        { QElapsedTimer gt; gt.start(); while (gt.elapsed() < 300) pump(1); } // clicks right after opening are ignored
        QWidget *cw = canvas->canvasWidget();
        const QPointF far(5, 5);
        QMouseEvent middle(QEvent::MouseButtonPress, far, cw->mapToGlobal(far), Qt::MiddleButton, Qt::MiddleButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw, &middle);
        QMouseEvent middleUp(QEvent::MouseButtonRelease, far, cw->mapToGlobal(far), Qt::MiddleButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw, &middleUp);
        pump(5);
        const bool stillOpen = GigaNoteEditor::current() != nullptr;
        QMouseEvent left(QEvent::MouseButtonPress, far, cw->mapToGlobal(far), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw, &left);
        QMouseEvent leftUp(QEvent::MouseButtonRelease, far, cw->mapToGlobal(far), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw, &leftUp);
        pump(5);
        report(stillOpen && !GigaNoteEditor::current() && !note->isEditing(), "notes-click-outside-finishes",
               QStringLiteral("after middle: %1").arg(stillOpen));
        GigaNoteEditor::finishCurrent();
        pump(5);
    }

    // Notes are drawn by their own layer above the grid, guides and assistants.
    {
        KisCanvasDecorationSP top = canvas->decoration(QStringLiteral("gigaNotesDecoration"));
        KisCanvasDecorationSP grid = canvas->decoration(QStringLiteral("grid"));
        report(top && top->visible() && (!grid || top->priority() > grid->priority()) && top->priority() > 95,
               "notes-above-grid", top ? QString::number(top->priority()) : QStringLiteral("missing"));
    }

    // Same size on screen as interface text: ~220 screen px wide.
    const qreal screenWidth = canvas->coordinatesConverter()->documentToWidget(note->boundingRect()).width();
    report(qAbs(screenWidth - 220.0) < 3.0, "notes-screen-size", QString::number(screenWidth));

    // It draws its color.
    {
        QImage img(note->size().toSize() + QSize(2, 2), QImage::Format_ARGB32);
        img.fill(Qt::transparent);
        QPainter gc(&img);
        note->paintOnTop(gc);
        gc.end();
        const QColor mid = img.pixelColor(img.width() / 2, img.height() - qMax(3, img.height() / 6));
        report(qAbs(mid.red() - note->color().red()) < 8 && mid.alpha() > 250, "notes-paint",
               mid.name(QColor::HexArgb) + QStringLiteral(" vs ") + note->color().name());
    }

    // Color change is one undo step.
    const QColor before = note->color();
    const QColor blue = GigaNote::presetColors().at(3);
    GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("color"), [blue](GigaNote::State &st) { st.color = blue; });
    pump(3);
    const bool changed = note->color() == blue;
    doc->undoStack()->undo();
    pump(3);
    const bool undone = note->color() == before;
    doc->undoStack()->redo();
    pump(3);
    report(changed && undone && note->color() == blue, "notes-color-undo", note->color().name());

    // Long text in a narrower note wraps onto more lines: taller.
    note->setHtml(QStringLiteral("<p>one two three four five six seven eight nine ten eleven twelve</p>"));
    const qreal wideHeight = note->size().height();
    note->setSize(QSizeF(note->size().width() * 0.5, 1.0));
    const qreal narrowHeight = note->size().height();
    report(narrowHeight > wideHeight * 1.3, "notes-width-rewraps",
           QStringLiteral("%1 -> %2").arg(wideHeight).arg(narrowHeight));

    // Text size: Large is taller.
    GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("size"), [](GigaNote::State &st) { st.textSize = GigaNote::Large; });
    report(note->size().height() > narrowHeight * 1.2, "notes-text-size",
           QStringLiteral("%1 -> %2").arg(narrowHeight).arg(note->size().height()));

    // Styles: one undo step each, remembered for new notes, each draws its look.
    {
        GigaNoteActions::applyStyle(canvas, {note}, GigaNote::Card);
        pump(3);
        const bool card = note->style() == GigaNote::Card && GigaNote::defaultStyle() == GigaNote::Card;
        doc->undoStack()->undo();
        pump(3);
        const bool undone = note->style() == GigaNote::Sticky;
        doc->undoStack()->redo();
        pump(3);
        report(card && undone && note->style() == GigaNote::Card, "notes-style-undo", QString::number(note->style()));
        GigaNote *fresh = GigaNote::create(QPointF(), 1.0, QStringLiteral("x"));
        report(fresh->style() == GigaNote::Card, "notes-style-default-remembered", QString::number(fresh->style()));
        delete fresh;

        // Render all four on a mid-gray background.
        const QStringList names = GigaNote::styleNames();
        QImage sheet(4 * 240 + 20, 200, QImage::Format_ARGB32);
        sheet.fill(QColor(110, 110, 110));
        QPainter gc(&sheet);
        bool looks = true;
        QString detail;
        for (int st = GigaNote::Sticky; st <= GigaNote::Outline; ++st) {
            GigaNote *n = GigaNote::create(QPointF(), 1.0, QStringLiteral("%1 note: a few words that wrap onto two lines").arg(names[st]));
            n->setStyle(st);
            n->setColor(GigaNote::presetColors().at(st));
            gc.save();
            gc.translate(10 + st * 240, 10);
            n->paintOnTop(gc);
            gc.restore();
            // Pixel just inside the left edge, halfway down the text area.
            const QPointF probe(10 + st * 240 + 2.5, 10 + n->textRect().center().y());
            const QColor got = sheet.pixelColor(probe.toPoint());
            bool ok = true;
            if (st == GigaNote::Card) ok = qAbs(got.red() - n->color().red()) < 12; // the bar
            else if (st == GigaNote::Outline) ok = qAbs(got.red() - 110) < 20 || got != n->color(); // see-through
            else ok = qAbs(got.red() - n->color().red()) < 12;
            if (st == GigaNote::Outline) {
                const QColor inside = sheet.pixelColor(QPoint(10 + st * 240 + 120, 10 + int(n->size().height()) - 4));
                ok = inside.red() < 100 && inside.red() > 40; // darkened, but the background shows through
            }
            looks &= ok;
            detail += QStringLiteral("%1:%2 ").arg(st).arg(got.name());
            delete n;
        }
        gc.end();
        const QString out = qEnvironmentVariable("GIGA_NOTES_RENDER");
        if (!out.isEmpty()) sheet.save(out);
        report(looks, "notes-styles-draw", detail);
    }

    // Collapse shows one line.
    GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("collapse"), [](GigaNote::State &st) { st.collapsed = true; });
    const qreal collapsed = note->size().height();
    GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("expand"), [](GigaNote::State &st) { st.collapsed = false; });
    report(collapsed < note->size().height() * 0.6, "notes-collapse",
           QStringLiteral("%1 vs %2").arg(collapsed).arg(note->size().height()));

    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"));
    if (!tool) { report(false, "notes-tool", QStringLiteral("missing")); return; }

    // Copy puts the note's text on the clipboard; paste of text makes a note.
    selection->deselectAll();
    selection->select(note);
    tool->copy();
    report(QApplication::clipboard()->text().contains(QLatin1String("eleven twelve")), "notes-copy",
           QApplication::clipboard()->text().left(40));
    QApplication::clipboard()->setText(QStringLiteral("Pasted idea"));
    pump(3);
    tool->paste();
    pump(5);
    notes = GigaNote::notesOf(layer.data());
    report(notes.size() == 2 && notes.last()->plainText() == QLatin1String("Pasted idea"), "notes-paste-text",
           QString::number(notes.size()));

    // Right-click menu: Add Note always, note items with a note selected.
    selection->deselectAll();
    selection->select(note);
    QMenu *menu = tool->popupActionsMenu();
    QStringList texts;
    if (menu) {
        Q_FOREACH (QAction *a, menu->actions()) texts << a->text().remove(QLatin1Char('&'));
    }
    report(texts.contains(QStringLiteral("Add Note")) && texts.contains(QStringLiteral("Note Color"))
               && texts.contains(QStringLiteral("Duplicate Note")),
           "notes-context-menu", texts.join(QStringLiteral(", ")).right(160));

    // Duplicate: one more note, offset, selected.
    GigaNoteActions::duplicateNotes(canvas, {note});
    pump(5);
    notes = GigaNote::notesOf(layer.data());
    const bool dup = notes.size() == 3 && notes.last()->html() == note->html()
        && notes.last()->position().x() > note->position().x() && selection->isSelected(notes.last());
    report(dup, "notes-duplicate", QString::number(notes.size()));

    // Delete via the tool.
    tool->deleteSelection();
    pump(5);
    report(GigaNote::notesOf(layer.data()).size() == 2, "notes-delete",
           QString::number(GigaNote::notesOf(layer.data()).size()));

    // Normalize leaves notes alone.
    const QTransform noteTransform = note->transformation();
    QImage img(400, 300, QImage::Format_ARGB32);
    img.fill(Qt::red);
    KisReferenceImage *picture = KisReferenceImage::fromQImage(*canvas->coordinatesConverter(), img);
    picture->setZIndex(layer->shapes().size());
    canvas->addCommand(KisReferenceImagesLayer::addReferenceImages(doc, {picture}));
    pump(5);
    QVector<KisReferenceImage *> all = layer->referenceImages();
    if (GigaReferenceBoard::GeometryCommand *cmd = GigaReferenceBoard::normalizeOnCanvas(all, GigaReferenceLayout::NormalizeMode::SameArea, nullptr)) {
        canvas->addCommand(cmd);
    }
    pump(5);
    report(note->transformation() == noteTransform, "notes-normalize-skips", QString());

    // View > Show Annotations hides notes (not pictures) and is remembered.
    KisAction *showAction = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_show_annotations"));
    report(showAction && showAction->isChecked(), "notes-show-action", showAction ? QStringLiteral("checked") : QStringLiteral("missing"));
    if (showAction) {
        showAction->setChecked(false);
        pump(3);
        bool hidden = !GigaNote::notesShown() && picture->isVisible();
        for (GigaNote *n : GigaNote::notesOf(layer.data())) hidden &= !n->isVisible();
        report(hidden, "notes-hidden", QString());
        // Adding a note while hidden shows them again.
        GigaNoteActions::addNote(canvas, QPointF(5, 5), QStringLiteral("again"));
        pump(3);
        bool shown = GigaNote::notesShown() && showAction->isChecked();
        for (GigaNote *n : GigaNote::notesOf(layer.data())) shown &= n->isVisible();
        report(shown, "notes-add-shows-again", QString());
    }

    // Keep readable: same width on screen after zooming in; a normal note grows.
    GigaNote *other = GigaNote::notesOf(layer.data()).last();
    GigaNoteActions::changeNotes(canvas, {note}, kundo2_noi18n("readable"), [](GigaNote::State &st) { st.keepReadable = true; });
    // New notes keep readable by default (feature/note-ux): turn it off on the other one.
    GigaNoteActions::changeNotes(canvas, {other}, kundo2_noi18n("follows zoom"), [](GigaNote::State &st) { st.keepReadable = false; });
    GigaNoteActions::applyKeepReadable(canvas);
    pump(3);
    auto screenW = [canvas](GigaNote *n) { return canvas->coordinatesConverter()->documentToWidget(n->boundingRect()).width(); };
    const qreal readableBefore = screenW(note);
    const qreal otherBefore = screenW(other);
    view->zoomManager()->slotZoomIn();
    view->zoomManager()->slotZoomIn();
    pump(10);
    report(qAbs(screenW(note) - readableBefore) < 1.0 && screenW(other) > otherBefore * 1.3, "notes-keep-readable",
           QStringLiteral("readable %1 -> %2, other %3 -> %4").arg(readableBefore).arg(screenW(note)).arg(otherBefore).arg(screenW(other)));

    // Arrange with "Keep notes in place" (default) moves only pictures.
    {
        GigaReferenceBoard::Settings settings = GigaReferenceBoard::Settings::load();
        report(settings.keepNotesInPlace, "notes-keep-in-place-default", QString());
        const QTransform before = other->transformation();
        if (GigaReferenceBoard::GeometryCommand *cmd = GigaReferenceBoard::arrangeOnCanvas(
                layer->referenceImages(), settings, canvas, layer.data())) {
            canvas->addCommand(cmd);
        }
        pump(5);
        report(other->transformation() == before, "notes-arrange-keeps-notes", QString());
    }

    // Send a note to the Board and back.
    QDockWidget *dock = w->dockWidget(QStringLiteral("GigaReferenceBoard"));
    QWidget *boardView = dock ? dock->findChild<QWidget *>(QStringLiteral("GigaReferenceBoardView")) : nullptr;
    if (dock) { dock->show(); dock->raise(); }
    pump(10);
    canvas->addCommand(GigaReferenceBoard::sendToBoard({other}, layer.data(), GigaReferenceBoard::Settings::load()));
    pump(10);
    report(other->isOnBoard() && !other->isVisible() && (!boardView || boardView->property("imageCount").toInt() == 1),
           "notes-to-board", boardView ? QString::number(boardView->property("imageCount").toInt()) : QStringLiteral("no view"));
    if (boardView) {
        // The Board draws it (no crash, something painted).
        QImage shot(boardView->size(), QImage::Format_ARGB32);
        shot.fill(Qt::black);
        boardView->render(&shot);
        report(!shot.isNull(), "notes-board-paints", QString());
    }
    canvas->addCommand(GigaReferenceBoard::sendToCanvas({other}));
    pump(10);
    report(!other->isOnBoard() && other->isVisible(), "notes-back-to-canvas", QString());
}

/// Diagnostic: add a note on a real document (GIGA_NOTES_FILE) and time it.
void testNotesFreeze(KisMainWindow *w)
{
    if (qEnvironmentVariable("GIGA_SELFTEST") == QLatin1String("all")) return; // diagnostic, run by name only
    KisDocument *doc = nullptr;
    const QString file = qEnvironmentVariable("GIGA_NOTES_FILE");
    if (!file.isEmpty()) {
        doc = KisPart::instance()->createDocument();
        KisPart::instance()->addDocument(doc, false);
        if (!doc->openPath(file)) { report(false, "setup", QStringLiteral("cannot open ") + file); return; }
        w->showDocument(doc);
        pump(40);
        if (doc->image()) doc->image()->waitForDone();
        pump(40);
    } else {
        // Like the user's sketch: big, 100 ppi, several layers, no reference layer.
        doc = KisPart::instance()->createDocument();
        KisPart::instance()->addDocument(doc, false);
        const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();
        doc->newImage(QStringLiteral("big"), 7020, 3120, cs, KoColor(Qt::white, cs), KisConfig::RASTER_LAYER, 8,
                      QString(), 100.0 / 72.0);
        w->showDocument(doc);
        pump(20);
    }
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!canvas) { report(false, "setup", QStringLiteral("no canvas")); return; }
    view->zoomManager()->slotZoomToFit();
    pump(20);

    if (qEnvironmentVariableIsSet("GIGA_NOTES_PLACE_FIRST")) {
        KoToolManager::instance()->switchToolRequested(QStringLiteral("ToolReferenceImages"));
        pump(10);
        KoToolBase *tool0 = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"));
        QMetaObject::invokeMethod(tool0, "gigaAddNote", Qt::DirectConnection);
        pump(3);
        QWidget *cw0 = canvas->canvasWidget();
        const QPointF p(cw0->width() * 0.5, cw0->height() * 0.5);
        QElapsedTimer t0;
        t0.start();
        QMouseEvent press(QEvent::MouseButtonPress, p, cw0->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw0, &press);
        info(QStringLiteral("first place press %1 ms").arg(t0.restart()));
        for (int i = 0; i < 10; ++i) qApp->processEvents();
        info(QStringLiteral("after press rounds %1 ms").arg(t0.restart()));
        QMouseEvent release(QEvent::MouseButtonRelease, p, cw0->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(cw0, &release);
        for (int i = 0; i < 10; ++i) qApp->processEvents();
        info(QStringLiteral("after release %1 ms, layer %2, editor %3").arg(t0.restart())
                 .arg(doc->referenceImagesLayer() ? GigaNote::notesOf(doc->referenceImagesLayer().data()).size() : -1)
                 .arg(GigaNoteEditor::current() ? "open" : "none"));
    }

    int stateChanges = 0;
    QObject::connect(canvas, &KisCanvas2::sigCanvasStateChanged, canvas, [&stateChanges]() { ++stateChanges; });
    QElapsedTimer t;
    t.start();
    KisAction *addAction = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_add_note"));
    addAction->trigger();
    info(QStringLiteral("trigger took %1 ms").arg(t.restart()));
    if (qEnvironmentVariableIsSet("GIGA_NOTES_NO_TYPING")) {
        t.restart();
        GigaNoteEditor::finishCurrent(); // like the old focus-out: closes at once, image still busy
        for (int i = 0; i < 20; ++i) qApp->processEvents();
        info(QStringLiteral("immediate empty finish %1 ms, notes %2").arg(t.restart())
                 .arg(GigaNote::notesOf(doc->referenceImagesLayer().data()).size()));
    }
    for (int i = 0; i < 20; ++i) {
        QElapsedTimer one;
        one.start();
        qApp->processEvents();
        if (one.elapsed() > 200) info(QStringLiteral("processEvents round %1 took %2 ms").arg(i).arg(one.elapsed()));
    }
    info(QStringLiteral("20 rounds took %1 ms, state changes %2").arg(t.restart()).arg(stateChanges));
    QPointer<GigaNoteEditor> editor = GigaNoteEditor::current();
    info(QStringLiteral("editor %1").arg(editor ? "open" : "none"));
    if (editor && qEnvironmentVariableIsSet("GIGA_NOTES_NO_TYPING")) {
        t.restart();
        GigaNoteEditor::finishCurrent();
        pump(5);
        info(QStringLiteral("empty finish took %1 ms, notes %2").arg(t.elapsed())
                 .arg(GigaNote::notesOf(doc->referenceImagesLayer().data()).size()));
    } else if (editor) {
        for (const QChar c : QStringLiteral("hello")) {
            QKeyEvent press(QEvent::KeyPress, int(Qt::Key_A) + (c.unicode() - 'a'), Qt::NoModifier, QString(c));
            QElapsedTimer one;
            one.start();
            QCoreApplication::sendEvent(editor, &press);
            qApp->processEvents();
            info(QStringLiteral("key %1 took %2 ms").arg(c).arg(one.elapsed()));
        }
        t.restart();
        GigaNoteEditor::finishCurrent();
        pump(5);
        info(QStringLiteral("finish took %1 ms").arg(t.elapsed()));
    }

    // Add Note button, then a click on the canvas (mouse, then pen).
    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("ToolReferenceImages"));
    QWidget *cw = canvas->canvasWidget();
    for (int pass = 0; pass < 2 && tool; ++pass) {
        const bool pen = pass == 1;
        KoToolManager::instance()->switchToolRequested(QStringLiteral("ToolReferenceImages"));
        pump(5);
        QMetaObject::invokeMethod(tool, "gigaAddNote", Qt::DirectConnection);
        pump(3);
        info(QStringLiteral("active tool %1").arg(KoToolManager::instance()->activeToolId()));
        const int before = GigaNote::notesOf(doc->referenceImagesLayer().data()).size();
        const QPointF p(cw->width() * 0.4, cw->height() * 0.4);
        const QPointF g = cw->mapToGlobal(p);
        {
            QEnterEvent enter(p, p, g);
            QCoreApplication::sendEvent(cw, &enter);
            QMouseEvent move(QEvent::MouseMove, p, g, Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(cw, &move);
            pump(2);
        }
        t.restart();
        if (pen) {
            QTabletEvent press(QEvent::TabletPress, QPointingDevice::primaryPointingDevice(), p, g, 0.5, 0, 0, 0, 0, 0,
                               Qt::NoModifier, Qt::LeftButton, Qt::LeftButton);
            QCoreApplication::sendEvent(cw, &press);
        } else {
            QMouseEvent press(QEvent::MouseButtonPress, p, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(cw, &press);
        }
        info(QStringLiteral("%1 press took %2 ms, editor %3").arg(pen ? "pen" : "mouse").arg(t.restart())
                 .arg(GigaNoteEditor::current() ? "open" : "none"));
        pump(5);
        if (pen) {
            QTabletEvent release(QEvent::TabletRelease, QPointingDevice::primaryPointingDevice(), p, g, 0, 0, 0, 0, 0, 0,
                                 Qt::NoModifier, Qt::LeftButton, Qt::NoButton);
            QCoreApplication::sendEvent(cw, &release);
        } else {
            QMouseEvent release(QEvent::MouseButtonRelease, p, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(cw, &release);
        }
        for (int i = 0; i < 20; ++i) {
            QElapsedTimer one;
            one.start();
            qApp->processEvents();
            if (one.elapsed() > 200) info(QStringLiteral("round %1 took %2 ms").arg(i).arg(one.elapsed()));
        }
        info(QStringLiteral("%1 release+20 rounds %2 ms, notes %3 -> %4, editor %5")
                 .arg(pen ? "pen" : "mouse").arg(t.restart()).arg(before)
                 .arg(GigaNote::notesOf(doc->referenceImagesLayer().data()).size())
                 .arg(GigaNoteEditor::current() ? "open" : "none"));
        GigaNoteEditor::finishCurrent();
        pump(5);
    }
    report(true, "notesfreeze-done", QString());
}

/// Right-click brush popup (feature/brush-popup): paint tools hand out the
/// Giga brush popup (or the popup palette when Preferences says so); Size and
/// Hardness drive the canvas resources both ways; picking a brush switches the
/// preset and lands in the recent row; Esc and a click elsewhere close it.
// Blob Brush (feature/blob-brush): Blob on in the brush popup, two strokes with a
// gap smaller than the Merge distance join with a neck on pen lift, on a normal
// paint layer; one undo takes back the second stroke and its neck together; Blob
// off = no neck; the bundled Blob presets load with Blob on.
void testBlobBrush(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);

    auto pass = [&](int ms, bool waitIdle = true) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        t.restart();
        while (waitIdle && !image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        pump(5);
    };

    // a transparent layer to paint on (the test document's only layer is white)
    KisNodeSP layer = image->root()->firstChild();
    layer->paintDevice()->setDefaultPixel(KoColor::createTransparent(layer->paintDevice()->colorSpace()));
    layer->paintDevice()->clear();
    layer->setDirty();
    vm->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (vm->activeNode() != layer) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
    }
    vm->actionManager()->updateGUI();
    pass(100);

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KoToolBase *brush = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush"));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    brush->optionWidgets();
    pump(5);
    KoCanvasResourceProvider *res = canvas->resourceManager();
    res->setResource(KoCanvasResource::Size, 20.0);
    res->setResource(KoCanvasResource::Opacity, 1.0);
    pass(50);

    // 1. Blob on through the popup
    GigaBrushPopup::setRightClickMode(GigaBrushPopup::BrushPopup);
    GigaBrushPopup *popup = dynamic_cast<GigaBrushPopup *>(brush->popupWidget());
    if (!popup) { report(false, "setup", QStringLiteral("no brush popup")); return; }
    popup->setTool(static_cast<KisTool *>(brush));
    popup->popup(canvas->canvasWidget()->rect().center());
    pump(10);
    report(popup->blobSection()->isVisible(), "blobbrush-popup-section", QString());
    popup->blobCheck()->setChecked(true);
    popup->blobDistanceSlider()->setValue(40);
    pump(5);
    popup->dismiss();
    pump(5);
    KisPaintOpPresetSP preset = res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    const GigaBlobStroke::Options opts = GigaBlobStroke::read(preset ? preset->settings().data() : nullptr);
    report(opts.enabled && qRound(opts.settings.mergeDistance) == 40, "blobbrush-popup-writes-preset",
           QStringLiteral("enabled %1, distance %2").arg(opts.enabled).arg(opts.settings.mergeDistance));

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    const int len = qMin(cw->width(), cw->height()) / 3;
    auto toImage = [&](const QPointF &widgetPt) {
        return canvas->coordinatesConverter()->widgetToImage(widgetPt).toPoint();
    };
    auto toWidget = [&](const QPointF &imagePt) {
        return canvas->coordinatesConverter()->imageToWidget(imagePt).toPoint();
    };
    auto alpha = [&](const QPoint &imagePt) {
        QColor q;
        layer->paintDevice()->pixel(imagePt.x(), imagePt.y(), &q);
        return q.alpha();
    };
    auto line = [&](const QPoint &a, const QPoint &b) {
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
            KisTool *kt = static_cast<KisTool *>(brush);
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        send(0, a);
        for (int i = 1; i <= 40; ++i) {
            send(1, a + (b - a) * i / 40);
            pass(8, false);
        }
        send(2, b);
        pass(800); // a Smooth Curve tail lands, then the blob pass + merge
    };

    // 2. first stroke; measure its thickness in image pixels
    const QPoint top = toImage(QPointF(c.x(), c.y() - len / 4));
    line(toWidget(QPointF(top.x() - len / 2, top.y())), toWidget(QPointF(top.x() + len / 2, top.y())));
    int half = 0;
    while (half < 400 && alpha(top + QPoint(0, half + 1)) > 127) half++;
    info(QStringLiteral("active node %1 (layer %2), tool %3, undo index %4, layer extent %5,%6 %7x%8, probe %9,%10")
             .arg(vm->activeNode() ? vm->activeNode()->name() : QStringLiteral("none")).arg(layer->name())
             .arg(KoToolManager::instance()->activeToolId()).arg(doc->undoStack()->index())
             .arg(layer->paintDevice()->exactBounds().x()).arg(layer->paintDevice()->exactBounds().y())
             .arg(layer->paintDevice()->exactBounds().width()).arg(layer->paintDevice()->exactBounds().height())
             .arg(top.x()).arg(top.y()));
    report(alpha(top) == 255 && half > 2, "blobbrush-first-stroke",
           QStringLiteral("alpha %1, half thickness %2").arg(alpha(top)).arg(half));

    // 3. second stroke with a gap of 20 px (< Merge distance 40): a neck joins them
    const int gap = 20;
    const int secondY = top.y() + 2 * half + gap;
    const QPoint mid(top.x(), top.y() + half + gap / 2);
    const int undoBefore = doc->undoStack()->index();
    line(toWidget(QPointF(top.x() - len / 2, secondY)), toWidget(QPointF(top.x() + len / 2, secondY)));
    report(alpha(mid) > 250 && alpha(QPoint(top.x(), secondY)) == 255, "blobbrush-joins",
           QStringLiteral("gap %1 px, neck alpha %2").arg(gap).arg(alpha(mid)));
    report(doc->undoStack()->index() == undoBefore + 1, "blobbrush-one-undo-step",
           QString::number(doc->undoStack()->index() - undoBefore));

    // the canvas shows it too
    QColor shown;
    image->projection()->pixel(mid.x(), mid.y(), &shown);
    report(shown.alpha() > 250, "blobbrush-canvas", QString::number(shown.alpha()));

    // 4. undo: second stroke and its neck go away together, the first stays
    doc->undoStack()->undo();
    pass(500);
    report(alpha(mid) == 0 && alpha(QPoint(top.x(), secondY)) == 0 && alpha(top) == 255, "blobbrush-undo",
           QStringLiteral("neck %1, second %2, first %3").arg(alpha(mid)).arg(alpha(QPoint(top.x(), secondY))).arg(alpha(top)));

    // 5. Blob off: the same stroke leaves the gap open
    popup->popup(canvas->canvasWidget()->rect().center());
    pump(5);
    popup->blobCheck()->setChecked(false);
    popup->dismiss();
    pump(5);
    line(toWidget(QPointF(top.x() - len / 2, secondY)), toWidget(QPointF(top.x() + len / 2, secondY)));
    report(alpha(mid) == 0 && alpha(QPoint(top.x(), secondY)) > 200, "blobbrush-off-no-join",
           QStringLiteral("neck %1, stroke %2").arg(alpha(mid)).arg(alpha(QPoint(top.x(), secondY))));

    // 6. bundled presets
    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    QStringList bad;
    for (const QString &n : {QStringLiteral("Blob Clean"), QStringLiteral("Blob Gooey"), QStringLiteral("Blob Textured")}) {
        KisPaintOpPresetSP p = server->resource(QString(), QString(), n);
        if (!p || !GigaBlobStroke::read(p->settings().data()).enabled) bad << n;
    }
    report(bad.isEmpty(), "blobbrush-presets", bad.join(QStringLiteral(", ")));
}

// Giga Sketch: Alt+right-drag brush size/hardness and Alt+Shift+right-drag color picker
// (GigaCanvasHud). Synthetic events don't get through the input manager in a test run,
// so the actions are driven directly, like the shortcut matcher does.
void testBrushHud(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);

    KisInputProfileManager *pm = KisInputProfileManager::instance();
    GigaBrushHudAction *brushHud = nullptr;
    GigaColorHudAction *colorHud = nullptr;
    Q_FOREACH (KisAbstractInputAction *a, pm->actions()) {
        if (!brushHud) brushHud = dynamic_cast<GigaBrushHudAction *>(a);
        if (!colorHud) colorHud = dynamic_cast<GigaColorHudAction *>(a);
    }
    report(brushHud && colorHud, "brushhud-actions-registered", QString());
    if (!brushHud || !colorHud) return;

    // Default bindings in the Giga Sketch profile
    KisInputProfile *giga = pm->profile(QStringLiteral("Giga Sketch"));
    auto bound = [&](KisInputProfile *prof, KisAbstractInputAction *a, const QList<Qt::Key> &keys) {
        if (!prof) return false;
        Q_FOREACH (KisShortcutConfiguration *sc, prof->shortcutsForAction(a)) {
            const QList<Qt::Key> have = sc->keys();
            if (sc->buttons() == Qt::RightButton && QSet<Qt::Key>(have.begin(), have.end())
                    == QSet<Qt::Key>(keys.begin(), keys.end())) return true;
        }
        return false;
    };
    report(bound(giga, brushHud, {Qt::Key_Alt}), "brushhud-alt-right-bound", QString());
    report(bound(giga, colorHud, {Qt::Key_Alt, Qt::Key_Shift}), "colorhud-alt-shift-right-bound", QString());

    // A Giga Sketch profile saved before these actions existed still gets them.
    {
        const QString dir = KoResourcePaths::saveLocation("data", QStringLiteral("input/"), true);
        const QString local = dir + QStringLiteral("gigasketch.profile");
        const QString shipped = KoResourcePaths::findAsset("data", QStringLiteral("input/gigasketch.profile"));
        QFile in(shipped);
        QString text;
        if (in.open(QIODevice::ReadOnly)) text = QString::fromUtf8(in.readAll());
        text.remove(QRegularExpression(QStringLiteral("\\[Giga [^\\]]*\\]\\n[^\\[]*")));
        QFile out(local);
        if (out.open(QIODevice::WriteOnly)) out.write(text.toUtf8());
        out.close();
        pm->loadProfiles();
        pump(5);
        KisInputProfile *reloaded = pm->profile(QStringLiteral("Giga Sketch"));
        report(!text.contains(QLatin1String("[Giga ")) && bound(reloaded, brushHud, {Qt::Key_Alt})
                   && bound(reloaded, colorHud, {Qt::Key_Alt, Qt::Key_Shift}),
               "brushhud-old-profile-filled-in", local);
        QFile::remove(local);
        pm->loadProfiles();
        pump(5);
    }

    KoCanvasResourceProvider *res = canvas->resourceManager();
    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    auto ev = [&](QEvent::Type t, const QPoint &p) {
        return QMouseEvent(t, p, cw->mapToGlobal(p), Qt::RightButton,
                           t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::RightButton, Qt::AltModifier);
    };
    auto dragWith = [&](KisAbstractInputAction *a, const QPoint &from, const QList<QPoint> &path,
                        const std::function<void()> &during = {}) {
        QMouseEvent press = ev(QEvent::MouseButtonPress, from);
        a->begin(0, &press);
        for (const QPoint &p : path) {
            QMouseEvent move = ev(QEvent::MouseMove, p);
            a->inputEvent(&move);
            pump(1);
        }
        if (during) during();
        QMouseEvent release = ev(QEvent::MouseButtonRelease, path.isEmpty() ? from : path.last());
        a->end(&release);
        pump(5);
    };
    auto overlayShown = [&]() {
        QWidget *o = cw->findChild<QWidget *>(QStringLiteral("GigaCanvasHudOverlay"));
        return o && o->isVisible();
    };

    const bool hasHardness = GigaBrushPopup::presetHasHardness(
        res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>());
    info(QStringLiteral("current brush has hardness: %1").arg(hasHardness));

    // Sideways: size grows, hardness unchanged
    res->setResource(KoCanvasResource::Size, 20.0);
    res->setResource(KoCanvasResource::Fade, 0.5);
    pump(5);
    QList<QPoint> right;
    for (int i = 1; i <= 10; ++i) right << c + QPoint(8 * i, (i % 2) * 3);
    int axis = -1;
    dragWith(brushHud, c, right, [&]() { axis = brushHud->axis(); });
    const qreal sizeAfter = res->resource(KoCanvasResource::Size).toDouble();
    const qreal fadeAfter = res->resource(KoCanvasResource::Fade).toDouble();
    report(axis == 1 && sizeAfter > 21.0 && qAbs(fadeAfter - 0.5) < 1e-6, "brushhud-sideways-size",
           QStringLiteral("axis %1 size %2 fade %3").arg(axis).arg(sizeAfter).arg(fadeAfter));

    // Up: harder, size unchanged, disc shown while dragging
    res->setResource(KoCanvasResource::Size, 20.0);
    pump(5);
    QList<QPoint> up;
    for (int i = 1; i <= 10; ++i) up << c + QPoint((i % 2) * 3, -10 * i);
    bool shown = false;
    dragWith(brushHud, c, up, [&]() { axis = brushHud->axis(); shown = overlayShown(); });
    const qreal fadeUp = res->resource(KoCanvasResource::Fade).toDouble();
    const qreal sizeUp = res->resource(KoCanvasResource::Size).toDouble();
    if (hasHardness) {
        report(axis == 2 && fadeUp > 0.85 && fadeUp < 0.95 && qAbs(sizeUp - 20.0) < 0.01, "brushhud-up-harder",
               QStringLiteral("axis %1 fade %2 size %3").arg(axis).arg(fadeUp).arg(sizeUp));
    } else {
        info(QStringLiteral("skipping hardness value check (picture tip)"));
    }
    report(shown, "brushhud-disc-shown", QString());
    report(!overlayShown(), "brushhud-disc-gone", QString());

    // Color picker: opens on the current color, picks live, release keeps
    const KoColor red(QColor(255, 0, 0), res->foregroundColor().colorSpace());
    res->setForegroundColor(red);
    pump(5);
    QRectF square;
    QRectF hue;
    QColor mid;
    QPoint bottomLeft;
    {
        QMouseEvent press = ev(QEvent::MouseButtonPress, c);
        colorHud->begin(0, &press);
        square = colorHud->squareRect();
        hue = colorHud->hueRect();
        report(overlayShown(), "colorhud-shown", QString());
        // red = s 1, v 1: the pointer is at the square's top-right
        report((square.topRight() - QPointF(c)).manhattanLength() < 3, "colorhud-opens-on-current-color",
               QStringLiteral("square %1,%2 %3x%4, pointer %5,%6").arg(square.x()).arg(square.y())
                   .arg(square.width()).arg(square.height()).arg(c.x()).arg(c.y()));
        // drag into the square, toward the middle
        const QPoint m = square.center().toPoint();
        for (int i = 1; i <= 5; ++i) {
            QMouseEvent move = ev(QEvent::MouseMove, c + (m - c) * i / 5);
            colorHud->inputEvent(&move);
        }
        mid = canvas->displayColorConverter()->toQColor(res->foregroundColor());
        // into the hue strip, a third of the way down (green-ish)
        const QPoint h(qRound(hue.center().x()), qRound(hue.top() + hue.height() / 3.0));
        QMouseEvent move2 = ev(QEvent::MouseMove, h);
        colorHud->inputEvent(&move2);
        QMouseEvent release = ev(QEvent::MouseButtonRelease, h);
        colorHud->end(&release);
        pump(5);
    }
    report(mid.saturation() > 90 && mid.saturation() < 170 && mid.value() > 90 && mid.value() < 170 && mid.hue() < 10,
           "colorhud-square-picks", mid.name());
    const QColor kept = canvas->displayColorConverter()->toQColor(res->foregroundColor());
    report(kept.hue() > 100 && kept.hue() < 140, "colorhud-hue-picks-and-keeps", kept.name());
    report(!overlayShown(), "colorhud-gone", QString());

    // Released far outside: the old color comes back
    res->setForegroundColor(red);
    pump(5);
    dragWith(colorHud, c, {c + QPoint(-20, 20), c + QPoint(-600, 400)});
    const QColor back = canvas->displayColorConverter()->toQColor(res->foregroundColor());
    report(back == QColor(255, 0, 0), "colorhud-outside-cancels", back.name());
}


// Giga Sketch: "Undo: <name>" pill after Undo / Redo (GigaUndoToast).
void testUndoToast(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    pump(20);
    GigaUndoToast *toast = GigaUndoToast::of(view);
    report(toast != nullptr, "undotoast-exists", QString());
    if (!toast) return;
    QAction *undo = w->actionCollection()->action(QStringLiteral("edit_undo"));
    QAction *redo = w->actionCollection()->action(QStringLiteral("edit_redo"));
    if (!undo || !redo) { report(false, "undotoast-actions", QString()); return; }

    struct Step : public KUndo2Command {
        Step() : KUndo2Command(kundo2_noi18n("Test Step")) {}
        void redo() override {}
        void undo() override {}
    };
    // Empty history first.
    while (doc->undoStack()->canUndo()) doc->undoStack()->undo();
    doc->undoStack()->clear();
    pump(5);
    undo->setEnabled(true);
    undo->trigger();
    pump(5);
    report(toast->isVisible() && toast->text() == QStringLiteral("Nothing to undo"), "undotoast-nothing", toast->text());

    doc->undoStack()->push(new Step());
    pump(5);
    toast->hide();
    undo->setEnabled(true);
    undo->trigger();
    QElapsedTimer t;
    t.start();
    while (!toast->isVisible() && t.elapsed() < 1500) pump(2);
    report(toast->isVisible() && toast->text() == QStringLiteral("Undo: Test Step"), "undotoast-undo", toast->text());
    QWidget *cw = view->canvasBase()->canvasWidget();
    const QPoint c = cw->mapFrom(view, toast->geometry().center());
    report(qAbs(c.x() - cw->width() / 2) < 3 && c.y() < 60, "undotoast-top-center", QStringLiteral("%1,%2").arg(c.x()).arg(c.y()));
    report(toast->testAttribute(Qt::WA_TransparentForMouseEvents), "undotoast-mouse-transparent", QString());

    toast->hide();
    redo->setEnabled(true);
    redo->trigger();
    t.start();
    while (!toast->isVisible() && t.elapsed() < 1500) pump(2);
    report(toast->isVisible() && toast->text() == QStringLiteral("Redo: Test Step"), "undotoast-redo", toast->text());

    // Fades away by itself.
    t.start();
    while (toast->isVisible() && t.elapsed() < 3000) pump(5);
    report(!toast->isVisible(), "undotoast-goes-away", QString::number(t.elapsed()));

    // Off in Preferences = no message.
    GigaUndoToast::setEnabled(false);
    undo->setEnabled(true);
    undo->trigger();
    pump(20);
    report(!toast->isVisible(), "undotoast-pref-off", QString());
    GigaUndoToast::setEnabled(true);
}

// Giga Sketch: rounded, filled handles (GigaHandleLook) drawn through Krita's handle helper,
// plus the Transform and Crop tools painting with it on a real canvas.
void testHandleLook(KisMainWindow *w)
{
    auto drawOne = [](bool giga) {
        GigaHandleLook::setEnabled(giga);
        QImage img(40, 40, QImage::Format_ARGB32);
        img.fill(Qt::black);
        QPainter p(&img);
        KisHandlePainterHelper helper(&p, 6.0, 1);
        helper.setHandleStyle(KisHandleStyle::primarySelection());
        helper.drawHandleRect(QPointF(20, 20));
        return img;
    };
    const QImage giga = drawOne(true);
    const QImage krita = drawOne(false);
    const QColor center = giga.pixelColor(20, 20);
    report(center.red() > 240 && center.green() > 240 && center.blue() > 240, "handlelook-white-fill", center.name());
    // The edge (radius 6) carries the accent color, not gray
    const QColor edge = giga.pixelColor(26, 20);
    report(edge.saturation() > 60, "handlelook-accent-edge", edge.name());
    report(giga != krita, "handlelook-off-is-krita", QString());
    GigaHandleLook::setEnabled(false);
    const QImage again = drawOne(false);
    report(again == krita, "handlelook-off-stable", QString());
    GigaHandleLook::setEnabled(true);

    // Transform + Crop tools paint without trouble.
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    layer->paintDevice()->fill(QRect(300, 300, 400, 300), KoColor(Qt::red, layer->paintDevice()->colorSpace()));
    layer->setDirty();
    image->waitForDone();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(10);
    for (const QString &tool : {QStringLiteral("KisToolTransform"), QStringLiteral("KisToolCrop")}) {
        KoToolManager::instance()->switchToolRequested(tool);
        pump(30);
        canvas->canvasWidget()->update();
        pump(20);
        report(KoToolManager::instance()->activeToolId() == tool, "handlelook-tool-active", tool);
    }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(10);
}

// Giga Sketch: document tabs (GigaDocumentTabs): our close buttons, unsaved dot, hover picture.
void testDocumentTabs(KisMainWindow *w)
{
    KisDocument *doc1 = openTestDocument(w);
    pump(10);
    KisDocument *doc2 = openTestDocument(w);
    pump(20);
    if (!doc1 || !doc2) { report(false, "setup", QStringLiteral("no documents")); return; }
    w->gigaSyncDocumentTabs();
    pump(10);
    GigaDocumentTabs *tabs = w->gigaDocumentTabs();
    QTabBar *bar = tabs ? tabs->tabBar() : nullptr;
    report(bar && bar->count() >= 2, "doctabs-tab-bar", bar ? QString::number(bar->count()) : QStringLiteral("none"));
    if (!bar || bar->count() < 2) return;
    bool allOurs = true;
    for (int i = 0; i < bar->count(); ++i) {
        QWidget *b = tabs->closeButton(i);
        if (!b || b->objectName() != QStringLiteral("GigaTabCloseButton")) allOurs = false;
    }
    report(allOurs, "doctabs-own-close-buttons", QString());

    doc2->setModified(true);
    pump(10);
    QStringList texts;
    for (int i = 0; i < bar->count(); ++i) texts << bar->tabText(i);
    report(!texts.join(QLatin1Char('|')).contains(QLatin1Char('*')), "doctabs-no-star", texts.join(QLatin1Char('|')));
    // The modified document's button paints a dot: grab it and look for ink in its middle.
    int modifiedIndex = -1;
    for (int i = 0; i < bar->count(); ++i) {
        QMdiSubWindow *sub = w->findChildren<QMdiArea *>().value(0)->subWindowList(QMdiArea::CreationOrder).value(i);
        KisView *v = sub ? qobject_cast<KisView *>(sub->widget()) : nullptr;
        if (v && v->document() == doc2) modifiedIndex = i;
    }
    report(modifiedIndex >= 0, "doctabs-find-modified-tab", QString::number(modifiedIndex));
    if (modifiedIndex >= 0) {
        // Make the other tab current, so the modified one isn't "hot".
        bar->setCurrentIndex(modifiedIndex == 0 ? 1 : 0);
        pump(10);
        QWidget *b = tabs->closeButton(modifiedIndex);
        const QImage img = b ? b->grab().toImage() : QImage();
        const QColor bg = img.isNull() ? QColor() : img.pixelColor(0, 0);
        const QColor mid = img.isNull() ? QColor() : img.pixelColor(img.width() / 2, img.height() / 2);
        report(!img.isNull() && mid != bg, "doctabs-unsaved-dot", QStringLiteral("mid %1 corner %2").arg(mid.name(), bg.name()));
        const QColor midEdge = img.isNull() ? QColor() : img.pixelColor(img.width() / 2 - 5, img.height() / 2 - 5);
        report(!img.isNull() && midEdge == bg, "doctabs-dot-not-cross", midEdge.name());
    }

    tabs->showPreview(0);
    pump(10);
    QFrame *preview = tabs->previewPopup();
    QLabel *picture = preview ? preview->findChild<QLabel *>() : nullptr;
    report(preview && preview->isVisible(), "doctabs-preview-shows", QString());
    report(picture && !picture->pixmap().isNull() && picture->pixmap().width() > 20, "doctabs-preview-picture",
           picture ? QStringLiteral("%1x%2").arg(picture->pixmap().width()).arg(picture->pixmap().height()) : QString());
    tabs->hidePreview();
    report(!preview || !preview->isVisible(), "doctabs-preview-hides", QString());

    GigaDocumentTabs::setEnabled(false);
    w->gigaSyncDocumentTabs();
    pump(10);
    report(tabs->closeButton(0) && tabs->closeButton(0)->objectName() != QStringLiteral("GigaTabCloseButton"),
           "doctabs-off-restores-qt-buttons", tabs->closeButton(0) ? tabs->closeButton(0)->metaObject()->className() : QString());
    GigaDocumentTabs::setEnabled(true);
    w->gigaSyncDocumentTabs();
    pump(5);
    doc2->setModified(false);
}

// Giga Sketch: zoom / rotation steps glide (GigaViewAnimator).
void testSmoothView(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(20);
    KisCanvasController *controller = view->canvasController();
    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    KisActionManager *am = view->viewManager()->actionManager();
    auto settle = [&]() { QElapsedTimer t; t.start(); while (GigaViewAnimator::isRunning(controller) && t.elapsed() < 2000) pump(2); pump(3); };
    auto act = [&](const char *name) { QAction *a = am->actionByName(QLatin1String(name)); if (a) a->trigger(); return a != nullptr; };

    controller->setZoom(KoZoomMode::ZOOM_CONSTANT, 0.25);
    pump(5);
    report(act("zoom_to_100pct"), "smoothview-action", QString());
    const bool running = GigaViewAnimator::isRunning(controller);
    report(running, "smoothview-glides", QString());
    // Somewhere in between after a few frames
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 50) pump(1);
    const qreal mid = conv->zoom();
    report(!running || (mid > 0.26 && mid < 0.99), "smoothview-in-between", QString::number(mid));
    settle();
    report(qAbs(conv->zoom() - 1.0) < 1e-6 && conv->zoomMode() == KoZoomMode::ZOOM_CONSTANT, "smoothview-ends-at-100",
           QString::number(conv->zoom()));

    // The picture point at the widget center stays there for a 100% step (the step's own still point).
    act("zoom_to_fit");
    settle();
    report(conv->zoomMode() == KoZoomMode::ZOOM_PAGE, "smoothview-fit-mode-kept", QString::number(int(conv->zoomMode())));
    const QPointF imageCenter = conv->imageCenterInWidgetPixel();
    const QPointF widgetCenter = conv->widgetCenterPoint();
    report(QLineF(imageCenter, widgetCenter).length() < 2.0, "smoothview-fit-centered",
           QStringLiteral("%1,%2 vs %3,%4").arg(imageCenter.x()).arg(imageCenter.y()).arg(widgetCenter.x()).arg(widgetCenter.y()));

    act("rotate_canvas_right");
    t.start();
    while (t.elapsed() < 60) pump(1);
    const qreal midAngle = conv->rotationAngle();
    report(midAngle > 0.5 && midAngle < 14.5, "smoothview-rotation-in-between", QString::number(midAngle));
    settle();
    report(qAbs(conv->rotationAngle() - 15.0) < 0.01, "smoothview-rotation-ends", QString::number(conv->rotationAngle()));
    // A second step while gliding finishes the first one first.
    act("rotate_canvas_right");
    act("rotate_canvas_right");
    settle();
    report(qAbs(conv->rotationAngle() - 45.0) < 0.01, "smoothview-two-quick-steps", QString::number(conv->rotationAngle()));
    act("reset_canvas_rotation");
    settle();
    report(qAbs(conv->rotationAngle()) < 0.01, "smoothview-reset-rotation", QString::number(conv->rotationAngle()));

    GigaViewAnimator::setEnabled(false);
    controller->setZoom(KoZoomMode::ZOOM_CONSTANT, 0.5);
    act("zoom_to_100pct");
    report(!GigaViewAnimator::isRunning(controller) && qAbs(conv->zoom() - 1.0) < 1e-6, "smoothview-off-jumps",
           QString::number(conv->zoom()));
    GigaViewAnimator::setEnabled(true);
}

// Giga Sketch: bar of actions under the selection (GigaSelectionBar).
void testSelectionBar(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisImageSP image = doc->image();
    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    image->waitForDone();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    if (view->viewManager()->nodeManager()->activeNode() != layer) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
    }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);

    GigaSelectionBar *bar = view->findChild<GigaSelectionBar *>(QStringLiteral("GigaSelectionBar"));
    report(bar != nullptr, "selbar-exists", QString());
    if (!bar) return;
    bar->refreshNow();
    pump(5);
    report(!bar->isVisible(), "selbar-hidden-without-selection", QString());

    const QRect rect(500, 400, 600, 400);
    auto select = [&]() {
        KisPixelSelectionSP ps = new KisPixelSelection();
        ps->select(rect);
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test select"));
        helper.selectPixelSelection(ps, SELECTION_REPLACE);
        image->waitForDone();
        QElapsedTimer t;
        t.start();
        while (!bar->isVisible() && t.elapsed() < 1500) pump(2);
        const bool bySignal = bar->isVisible();
        bar->refreshNow();
        pump(5);
        return bySignal;
    };
    report(select(), "selbar-shows-on-selection-change", QString());
    QWidget *cw = canvas->canvasWidget();
    const QRectF selW = canvas->coordinatesConverter()->imageToWidget(QRectF(rect));
    const QRect barInCanvas(cw->mapFrom(view, bar->geometry().topLeft()), bar->size());
    report(bar->isVisible() && bar->selectionBoundsInImage() == rect, "selbar-shown",
           QStringLiteral("bounds %1").arg(rectText(bar->selectionBoundsInImage())));
    report(barInCanvas.top() > selW.bottom() && qAbs(barInCanvas.center().x() - selW.center().x()) < 3,
           "selbar-under-selection",
           QStringLiteral("bar %1, selection %2").arg(rectText(barInCanvas)).arg(rectText(selW.toRect())));

    // Pan: the bar follows
    const QPoint before = bar->pos();
    view->canvasController()->pan(QPoint(40, 30));
    pump(10);
    report(bar->pos() != before, "selbar-follows-pan",
           QStringLiteral("%1,%2 -> %3,%4").arg(before.x()).arg(before.y()).arg(bar->pos().x()).arg(bar->pos().y()));

    // Hidden while the pointer is down on the canvas, back after release
    {
        const QPoint p = cw->rect().center();
        QMouseEvent press(QEvent::MouseButtonPress, p, cw->mapToGlobal(p), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        bar->eventFilter(cw, &press);
        pump(2);
        report(!bar->isVisible(), "selbar-hides-while-drawing", QString());
        QMouseEvent release(QEvent::MouseButtonRelease, p, cw->mapToGlobal(p), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        bar->eventFilter(cw, &release);
        QElapsedTimer t;
        t.start();
        while (!bar->isVisible() && t.elapsed() < 1000) pump(2);
        report(bar->isVisible(), "selbar-back-after-release", QString::number(t.elapsed()));
    }

    // Fill with the foreground color
    canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, image->colorSpace()));
    QToolButton *fill = bar->button(QStringLiteral("fill_selection_foreground_color"));
    if (fill) fill->click();
    image->waitForDone();
    pump(10);
    QColor c;
    layer->paintDevice()->pixel(rect.center().x(), rect.center().y(), &c);
    QColor outside;
    layer->paintDevice()->pixel(rect.left() - 20, rect.top() - 20, &outside);
    report(fill && c == QColor(Qt::red) && outside.alpha() == 0, "selbar-fill",
           QStringLiteral("inside %1 outside %2").arg(c.name(QColor::HexArgb)).arg(outside.name(QColor::HexArgb)));

    // Transform tool: hidden; back to the brush: shown
    QToolButton *transform = bar->button(QStringLiteral("KisToolTransform"));
    if (transform) transform->click();
    pump(20);
    report(KoToolManager::instance()->activeToolId() == QLatin1String("KisToolTransform") && !bar->isVisible(),
           "selbar-transform", KoToolManager::instance()->activeToolId());
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    image->waitForDone();
    bar->refreshNow();
    pump(5);
    report(bar->isVisible(), "selbar-back-after-transform", KoToolManager::instance()->activeToolId());

    // × hides it until the next selection
    if (QToolButton *close = bar->button(QStringLiteral("close"))) close->click();
    pump(5);
    report(!bar->isVisible(), "selbar-close", QString());
    select();
    report(bar->isVisible(), "selbar-new-selection-shows", QString());

    // Deselect
    if (QToolButton *deselect = bar->button(QStringLiteral("deselect"))) deselect->click();
    image->waitForDone();
    pump(10);
    bar->refreshNow();
    pump(5);
    report(!image->globalSelection() && !bar->isVisible(), "selbar-deselect", QString());

    // Preference off: never shown
    GigaSelectionBar::setEnabled(false);
    select();
    report(!bar->isVisible(), "selbar-preference-off", QString());
    GigaSelectionBar::setEnabled(true);
}

// Giga Sketch: smart guides (GigaSmartGuides): edges and centers snap to other layers
// and the canvas within the threshold; Shift axis lock; the preference.
void testSmartGuides(KisMainWindow *w)
{
    // The snapping math alone
    {
        GigaSmartGuides::Targets t;
        t.canvas = QRectF(0, 0, 1000, 800);
        t.rects << t.canvas << QRectF(100, 100, 200, 100);
        const GigaSmartGuides::Snap a = GigaSmartGuides::snap(QRectF(303, 410, 50, 50), t, 6);
        report(a.snappedX && qAbs(a.offset.x() + 3) < 1e-6 && !a.snappedY && a.lines.size() == 1,
               "smartguides-edge-to-edge", QStringLiteral("dx %1 lines %2").arg(a.offset.x()).arg(a.lines.size()));
        const GigaSmartGuides::Snap b = GigaSmartGuides::snap(QRectF(472, 372, 50, 50), t, 6);
        report(b.snappedX && b.snappedY && qAbs(b.offset.x() - 3) < 1e-6 && qAbs(b.offset.y() - 3) < 1e-6,
               "smartguides-canvas-center", QStringLiteral("%1,%2").arg(b.offset.x()).arg(b.offset.y()));
        const GigaSmartGuides::Snap c = GigaSmartGuides::snap(QRectF(303, 410, 50, 50), t, 6, false, true);
        report(!c.snappedX, "smartguides-axis-lock", QString());
        const GigaSmartGuides::Snap d = GigaSmartGuides::snap(QRectF(320, 420, 50, 50), t, 6);
        report(!d.snappedX && !d.snappedY && d.lines.isEmpty(), "smartguides-far-no-snap", QString());
    }

    // The tools themselves (Move/Transform drags) don't run headless (a Move tool drag
    // never moves the layer in a test run), so they are checked by hand.
    Q_UNUSED(w);
    GigaSmartGuides::setEnabled(false);
    report(!GigaSmartGuides::enabled() && !GigaSmartGuides::activeNow(), "smartguides-preference-off", QString());
    GigaSmartGuides::setEnabled(true);
    report(GigaSmartGuides::enabled(), "smartguides-preference-on", QString());
    report(GigaSmartGuides::signedPx(12.4) == QLatin1String("+12") && GigaSmartGuides::signedPx(-3) == QString(QChar(0x2212)) + QLatin1String("3"),
           "smartguides-readout-text", GigaSmartGuides::signedPx(-3));
}

// Giga Sketch: "Brush resize speed" (GigaBrushSize::resizeSpeed). The same Shift+drag should change
// the size 3x as much at 3x speed; the preference is saved and kept within 0.25 .. 5.
void testResizeSpeed(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisTool *brush = dynamic_cast<KisTool *>(KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush")));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    KoCanvasResourceProvider *res = canvas->resourceManager();
    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();

    const bool wasRounding = GigaBrushSize::roundingEnabled();
    const qreal wasSpeed = GigaBrushSize::resizeSpeed();
    GigaBrushSize::setRoundingEnabled(false); // exact sizes for the comparison

    // One Shift+drag of 'dx' widget pixels to the right; returns the size change.
    auto drag = [&](int dx) {
        res->setResource(KoCanvasResource::Size, 20.0);
        pump(5);
        const qreal before = res->resource(KoCanvasResource::Size).toDouble();
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::ShiftModifier);
            KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
            if (phase == 0) brush->beginAlternateAction(&ev, KisTool::ChangeSize);
            else if (phase == 1) brush->continueAlternateAction(&ev, KisTool::ChangeSize);
            else brush->endAlternateAction(&ev, KisTool::ChangeSize);
        };
        brush->activateAlternateAction(KisTool::ChangeSize);
        send(0, c);
        for (int i = 1; i <= 10; ++i) { send(1, c + QPoint(dx * i / 10, 0)); pump(1); }
        send(2, c + QPoint(dx, 0));
        brush->deactivateAlternateAction(KisTool::ChangeSize);
        pump(5);
        return res->resource(KoCanvasResource::Size).toDouble() - before;
    };

    GigaBrushSize::setResizeSpeed(1.0);
    const qreal d1 = drag(60);
    GigaBrushSize::setResizeSpeed(3.0);
    const qreal d3 = drag(60);
    GigaBrushSize::setResizeSpeed(0.5);
    const qreal dHalf = drag(60);
    const QString detail = QStringLiteral("1x %1, 3x %2, 0.5x %3").arg(d1).arg(d3).arg(dHalf);
    report(d1 > 1.0, "resizespeed-drag-changes-size", detail);
    report(d1 > 1.0 && qAbs(d3 / d1 - 3.0) < 0.05, "resizespeed-3x", detail);
    report(d1 > 1.0 && qAbs(dHalf / d1 - 0.5) < 0.05, "resizespeed-half", detail);

    GigaBrushSize::setResizeSpeed(2.5);
    report(qAbs(KisConfig(true).readEntry<qreal>("gigaBrushResizeSpeed", 0) - 2.5) < 1e-6, "resizespeed-saved",
           QString::number(KisConfig(true).readEntry<qreal>("gigaBrushResizeSpeed", 0)));
    GigaBrushSize::setResizeSpeed(10.0);
    report(qAbs(GigaBrushSize::resizeSpeed() - GigaBrushSize::maxResizeSpeed) < 1e-6, "resizespeed-clamped-max",
           QString::number(GigaBrushSize::resizeSpeed()));
    GigaBrushSize::setResizeSpeed(0.0);
    report(qAbs(GigaBrushSize::resizeSpeed() - GigaBrushSize::minResizeSpeed) < 1e-6, "resizespeed-clamped-min",
           QString::number(GigaBrushSize::resizeSpeed()));

    GigaBrushSize::setResizeSpeed(wasSpeed);
    GigaBrushSize::setRoundingEnabled(wasRounding);
}

void testBrushPopup(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KoToolBase *brush = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush"));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    KoCanvasResourceProvider *res = canvas->resourceManager();

    GigaBrushPopup::setRightClickMode(GigaBrushPopup::BrushPopup);
    KisPopupWidgetInterface *popupIf = brush->popupWidget();
    GigaBrushPopup *popup = dynamic_cast<GigaBrushPopup *>(popupIf);
    report(popup != nullptr, "brushpopup-default", popup ? QStringLiteral("brush popup") : QStringLiteral("something else"));
    if (!popup) return;
    report(GigaBrushPopup::forCanvas(canvas) == popup, "brushpopup-one-per-canvas", QString());

    // Open it the way the right-click action does.
    view->viewManager()->inputManager()->registerPopupWidget(popup);
    const QPoint at = canvas->canvasWidget()->rect().center();
    popup->popup(at);
    pump(10);
    report(popup->onScreen(), "brushpopup-opens", QStringLiteral("at %1,%2 size %3x%4")
           .arg(popup->x()).arg(popup->y()).arg(popup->width()).arg(popup->height()));
    report(canvas->canvasWidget()->rect().contains(popup->geometry()), "brushpopup-inside-canvas", QString());

    const double sizeNow = res->resource(KoCanvasResource::Size).toDouble();
    report(qAbs(popup->sizeSlider()->value() - sizeNow) < 0.02, "brushpopup-size-synced",
           QStringLiteral("slider %1, brush %2").arg(popup->sizeSlider()->value()).arg(sizeNow));
    popup->sizeSlider()->setValue(42.0);
    pump(5);
    report(qAbs(res->resource(KoCanvasResource::Size).toDouble() - 42.0) < 0.02, "brushpopup-size-sets-brush",
           QString::number(res->resource(KoCanvasResource::Size).toDouble()));
    res->setResource(KoCanvasResource::Size, 17.0); // e.g. the [ key while open
    pump(5);
    report(qAbs(popup->sizeSlider()->value() - 17.0) < 0.02, "brushpopup-size-follows-brush",
           QString::number(popup->sizeSlider()->value()));

    // Giga Sketch: "Round brush size to whole pixels" (GigaBrushSize).
    {
        const bool wasRounding = GigaBrushSize::roundingEnabled();
        auto brushSize = [res]() { return res->resource(KoCanvasResource::Size).toDouble(); };
        GigaBrushSize::setRoundingEnabled(true);
        res->setResource(KoCanvasResource::Size, 90.9);
        pump(5);
        report(qAbs(brushSize() - 91.0) < 1e-6, "brushsize-round-whole", QString::number(brushSize()));
        report(popup->sizeSlider()->text() == QStringLiteral("91 px"), "brushsize-round-text", popup->sizeSlider()->text());
        res->setResource(KoCanvasResource::Size, 2.47);
        pump(5);
        report(qAbs(brushSize() - 2.5) < 1e-6, "brushsize-round-small", QString::number(brushSize()));
        report(popup->sizeSlider()->text() == QLocale().toString(2.5, 'f', 1) + QStringLiteral(" px"),
               "brushsize-round-small-text", popup->sizeSlider()->text());
        GigaBrushSize::setRoundingEnabled(false);
        res->setResource(KoCanvasResource::Size, 90.9);
        pump(5);
        report(qAbs(brushSize() - 90.9) < 1e-6, "brushsize-off-keeps", QString::number(brushSize()));
        report(popup->sizeSlider()->text() == QLocale().toString(90.9, 'f', 2) + QStringLiteral(" px"),
               "brushsize-off-text", popup->sizeSlider()->text());
        GigaBrushSize::setRoundingEnabled(wasRounding);
        res->setResource(KoCanvasResource::Size, 17.0);
        pump(5);
    }

    info(QStringLiteral("preset %1, hardness enabled %2").arg(
        res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>()
            ? res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>()->name() : QStringLiteral("none"))
        .arg(popup->hardnessSlider()->isEnabled()));
    if (popup->hardnessSlider()->isEnabled()) {
        popup->hardnessSlider()->setValue(40);
        pump(5);
        const double fade = res->resource(KoCanvasResource::Fade).toDouble();
        report(qAbs(fade - 0.40) < 0.011, "brushpopup-hardness-sets-fade", QString::number(fade));
        popup->hardnessSlider()->setValue(100);
        pump(5);
    }

    // Pick another brush through the popup's preset list.
    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    KisPaintOpPresetSP before = res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    KisPaintOpPresetSP other;
    for (const QString &name : {QStringLiteral("b) Basic-5 Size Opacity"), QStringLiteral("c) Pencil-2"),
                                QStringLiteral("a) Eraser Soft"), QStringLiteral("b) Basic-2 Opacity")}) {
        KisPaintOpPresetSP p = server->resource(QString(), QString(), name);
        if (p && (!before || p->name() != before->name())) { other = p; break; }
    }
    if (other) {
        KisPaintOpPresetsChooserPopup *list = popup->findChild<KisPaintOpPresetsChooserPopup *>();
        if (list) Q_EMIT list->resourceSelected(other);
        pump(10);
        KisPaintOpPresetSP now = res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
        report(list && now && now->name() == other->name(), "brushpopup-pick-brush", now ? now->name() : QStringLiteral("none"));
        report(popup->onScreen(), "brushpopup-stays-open-after-pick", QString());
        const QStringList recent = GigaBrushPopup::recentPresetNames();
        report(!recent.isEmpty() && recent.first() == other->name(), "brushpopup-recent",
               recent.mid(0, 3).join(QStringLiteral(" | ")));
        // Back to the first brush.
        if (before) view->viewManager()->paintOpBox()->resourceSelected(before);
        pump(5);
    } else {
        info(QStringLiteral("no second bundled brush found; pick test skipped"));
    }

    // Stabilizer section (feature/brush-popup-stabilizer): mode dropdown + that
    // mode's settings, edits the brush tool's smoothing options and keeps Tool
    // Options in sync. The user's settings are put back afterwards.
    {
        QObject *optObj = nullptr;
        QMetaObject::invokeMethod(brush, "gigaSmoothingOptions", Qt::DirectConnection, Q_RETURN_ARG(QObject *, optObj));
        KisSmoothingOptions *opts = qobject_cast<KisSmoothingOptions *>(optObj);
        report(opts != nullptr, "brushpopup-stab-options", QString());
        if (opts) {
            const KisSmoothingOptions::SmoothingType oldType = opts->smoothingType();
            const qreal oldAmount = opts->curveAmount();
            const qreal oldMin = opts->smoothnessDistanceMin();
            const qreal oldMax = opts->smoothnessDistanceMax();

            // The Tool Options mode combo (the one with a "Smooth Curve" item).
            QComboBox *toolCombo = nullptr;
            for (const QPointer<QWidget> &ow : brush->optionWidgets()) {
                if (!ow) continue;
                for (QComboBox *c : ow->findChildren<QComboBox *>()) {
                    if (c->count() == 6 && c->itemText(5) == i18nc("@item:inlistbox Brush Smoothing", "Smooth Curve")) toolCombo = c;
                }
            }
            if (!toolCombo) info(QStringLiteral("Tool Options not built in this run; widget sync not checked"));

            popup->setTool(dynamic_cast<KisTool *>(brush));
            popup->popup(at);
            pump(5);
            report(popup->smoothingSection()->isVisible(), "brushpopup-stab-shown-for-brush", QString());
            report(popup->smoothingModeCombo()->currentIndex() == int(oldType), "brushpopup-stab-mode-synced",
                   QString::number(popup->smoothingModeCombo()->currentIndex()));

            const int heightBefore = popup->height();
            popup->smoothingModeCombo()->setCurrentIndex(KisSmoothingOptions::CURVE_SMOOTHING);
            pump(5);
            report(opts->smoothingType() == KisSmoothingOptions::CURVE_SMOOTHING, "brushpopup-stab-mode-sets-tool", QString());
            if (toolCombo) report(toolCombo->currentIndex() == KisSmoothingOptions::CURVE_SMOOTHING, "brushpopup-stab-mode-tooloptions",
                                  QString::number(toolCombo->currentIndex()));
            report(popup->curveAmountSlider()->isVisible() && !popup->distanceSlowSlider()->isVisible(),
                   "brushpopup-stab-curve-rows", QString());
            popup->curveAmountSlider()->setValue(73);
            pump(5);
            report(qAbs(opts->curveAmount() - 0.73) < 1e-6, "brushpopup-stab-curve-amount", QString::number(opts->curveAmount()));
            if (toolCombo) {
                bool found = false;
                for (KisSliderSpinBox *sl : toolCombo->parentWidget()->findChildren<KisSliderSpinBox *>()) {
                    if (sl->suffix() == i18n("%") && sl->value() == 73) found = true;
                }
                report(found, "brushpopup-stab-curve-tooloptions", QString());
            }

            popup->smoothingModeCombo()->setCurrentIndex(KisSmoothingOptions::STABILIZER);
            pump(5);
            report(!popup->curveAmountSlider()->isVisible() && popup->distanceSlowSlider()->isVisible(),
                   "brushpopup-stab-stabilizer-rows", QString());
            const bool locked = opts->smoothnessDistanceKeepAspectRatio();
            const qreal ratio = opts->smoothnessDistanceMin() / qMax(1.0, opts->smoothnessDistanceMax());
            popup->distanceSlowSlider()->setValue(60);
            pump(5);
            report(qAbs(opts->smoothnessDistanceMax() - 60) < 0.5, "brushpopup-stab-samples",
                   QString::number(opts->smoothnessDistanceMax()));
            if (locked) {
                report(qAbs(opts->smoothnessDistanceMin() - qBound(3.0, 60 * ratio, 1000.0)) < 1.0, "brushpopup-stab-samples-locked",
                       QStringLiteral("fast %1, expected %2").arg(opts->smoothnessDistanceMin()).arg(60 * ratio));
            }
            report(popup->geometry().bottom() <= canvas->canvasWidget()->rect().bottom(), "brushpopup-stab-fits",
                   QStringLiteral("height %1 -> %2").arg(heightBefore).arg(popup->height()));

            // Put the user's settings back (through the popup, so Tool Options follow).
            popup->smoothingModeCombo()->setCurrentIndex(int(oldType));
            opts->setCurveAmount(oldAmount);
            opts->setSmoothnessDistanceMin(oldMin);
            opts->setSmoothnessDistanceMax(oldMax);
            QMetaObject::invokeMethod(brush, "gigaSyncSmoothingWidgets", Qt::DirectConnection);
            pump(5);
            report(opts->smoothingType() == oldType && qAbs(opts->smoothnessDistanceMax() - oldMax) < 0.5,
                   "brushpopup-stab-restored", QString());
            popup->dismiss();
            pump(5);

            // A tool without smoothing (Fill) gets no section.
            KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaFill/KisToolFill"));
            pump(20);
            KoToolBase *fill = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaFill/KisToolFill"));
            if (fill && dynamic_cast<GigaBrushPopup *>(fill->popupWidget()) == popup) {
                popup->popup(at);
                pump(5);
                report(!popup->smoothingSection()->isVisible(), "brushpopup-stab-hidden-for-fill", QString());
                popup->dismiss();
                pump(5);
            } else {
                info(QStringLiteral("no Fill tool popup; hidden-for-fill not checked"));
            }
            KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
            pump(20);
            brush->popupWidget(); // hand the popup back to the brush
            view->viewManager()->inputManager()->registerPopupWidget(popup);
            popup->popup(at);
            pump(5);
        }
    }

    // Esc closes it.
    popup->setFocus();
    QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(popup, &esc);
    pump(5);
    report(!popup->onScreen(), "brushpopup-esc-closes", QString());

    // A click on another part of the window closes it too.
    view->viewManager()->inputManager()->registerPopupWidget(popup);
    popup->popup(at);
    pump(5);
    QWidget *elsewhere = nullptr;
    for (QToolButton *b : w->findChildren<QToolButton *>()) {
        if (b->isVisible() && !canvas->canvasWidget()->isAncestorOf(b) && b->window() == w) { elsewhere = b; break; }
    }
    if (elsewhere) {
        const QPoint c = elsewhere->rect().center();
        QMouseEvent press(QEvent::MouseButtonPress, c, elsewhere->mapToGlobal(c), Qt::RightButton, Qt::RightButton, Qt::NoModifier);
        QCoreApplication::sendEvent(elsewhere, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, c, elsewhere->mapToGlobal(c), Qt::RightButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(elsewhere, &release);
        pump(5);
        report(!popup->onScreen(), "brushpopup-click-outside-closes", elsewhere->objectName());
    }

    // Preference: Krita's popup palette instead.
    GigaBrushPopup::setRightClickMode(GigaBrushPopup::PopupPalette);
    KisPopupWidgetInterface *paletteIf = brush->popupWidget();
    report(paletteIf && paletteIf == static_cast<KisPopupWidgetInterface *>(canvas->popupPalette()), "brushpopup-pref-palette", QString());
    GigaBrushPopup::setRightClickMode(GigaBrushPopup::BrushPopup);
    report(dynamic_cast<GigaBrushPopup *>(brush->popupWidget()) == popup, "brushpopup-pref-back", QString());

    // The "Show Popup Palette" action opens the palette whatever the preference.
    KisAction *showPalette = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_show_popup_palette"));
    report(showPalette != nullptr, "brushpopup-palette-action", QString());
    if (showPalette && canvas->popupPalette()) {
        showPalette->trigger();
        pump(10);
        report(canvas->popupPalette()->onScreen(), "brushpopup-palette-action-opens", QString());
        showPalette->trigger();
        pump(5);
        report(!canvas->popupPalette()->onScreen(), "brushpopup-palette-action-toggles", QString());
    }
}

/// Background memory trim (feature/background-memory-trim): swap out, give
/// the memory back, load it again, and the pixels are unchanged.
void testMemoryTrim(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisImageSP image = doc->image();
    const KoColorSpace *cs = image->colorSpace();
    const QRect rect(0, 0, 2000, 1500);

    // Four layers full of a pattern (so the tiles are real and not all alike).
    QList<KisPaintLayerSP> layers;
    QByteArray pattern(rect.width() * rect.height() * 4, 0);
    for (int i = 0; i < 4; i++) {
        for (int p = 0; p < pattern.size(); p++) {
            pattern[p] = char((p * (i + 3) / 7 + (p >> 13)) & 0xff);
        }
        KisPaintLayerSP layer = new KisPaintLayer(image, QStringLiteral("Trim %1").arg(i), OPACITY_OPAQUE_U8, cs);
        layer->paintDevice()->writeBytes((const quint8 *)pattern.constData(), rect);
        image->addNode(layer, image->root());
        layer->setDirty();
        layers << layer;
    }
    image->waitForDone();
    pump(10);

    auto checksum = [&]() {
        QByteArray all;
        for (KisPaintLayerSP l : layers) {
            QByteArray buf(rect.width() * rect.height() * 4, 0);
            l->paintDevice()->readBytes((quint8 *)buf.data(), rect);
            all += QCryptographicHash::hash(buf, QCryptographicHash::Md5);
        }
        return QCryptographicHash::hash(all, QCryptographicHash::Md5).toHex();
    };
    const QByteArray before = checksum();
    const int tilesBefore = GigaTileMemoryTrim::tilesInMemory();

    GigaBackgroundMemoryTrimmer *trimmer = GigaBackgroundMemoryTrimmer::instance();
    bool trimmed = false;
    bool poolsReleased = false;
    int rssBefore = -1, rssAfter = -1;
    QMetaObject::Connection c1 = QObject::connect(trimmer, &GigaBackgroundMemoryTrimmer::sigTrimmed,
        [&](bool released, int b, int a) { trimmed = true; poolsReleased = released; rssBefore = b; rssAfter = a; });

    QElapsedTimer clock;
    clock.start();
    trimmer->trimNow();
    while (!trimmed && clock.elapsed() < 60000) pump(2);
    QObject::disconnect(c1);
    const int tilesTrimmed = GigaTileMemoryTrim::tilesInMemory();

    report(trimmed, "memtrim-finished", QStringLiteral("%1 ms").arg(clock.elapsed()));
    report(tilesTrimmed < 100, "memtrim-swapped-out",
           QStringLiteral("tiles in memory %1 -> %2 (of %3)").arg(tilesBefore).arg(tilesTrimmed).arg(GigaTileMemoryTrim::tilesTotal()));
    report(poolsReleased && rssAfter < rssBefore, "memtrim-memory-returned",
           QStringLiteral("resident %1 -> %2 MiB").arg(rssBefore).arg(rssAfter));

    // Back in front: the tiles come back in a worker thread.
    bool warmed = false;
    int warmTiles = 0, warmMs = 0, visibleMs = 0;
    QMetaObject::Connection c2 = QObject::connect(trimmer, &GigaBackgroundMemoryTrimmer::sigPrewarmFinished,
        [&](int tiles, int ms, int vis) { warmed = true; warmTiles = tiles; warmMs = ms; visibleMs = vis; });
    trimmer->restoreNow();
    clock.restart();
    while (!warmed && clock.elapsed() < 60000) pump(2);
    QObject::disconnect(c2);
    report(warmed && GigaTileMemoryTrim::tilesInMemory() > tilesBefore / 2, "memtrim-prewarm",
           QStringLiteral("%1 tiles in %2 ms (visible area after %3 ms), now %4 in memory, %5 MiB resident")
               .arg(warmTiles).arg(warmMs).arg(visibleMs).arg(GigaTileMemoryTrim::tilesInMemory()).arg(GigaTileMemoryTrim::residentMiB()));
    // the view shows only part of the image, so the visible pass is the shorter one
    report(warmed && visibleMs <= warmMs, "memtrim-visible-first", QStringLiteral("%1 <= %2 ms").arg(visibleMs).arg(warmMs));

    report(checksum() == before, "memtrim-pixels-intact", QString::fromLatin1(before));

    // Painting still works after a trim (new tiles come from the fresh pools).
    layers[0]->paintDevice()->fill(QRect(10, 10, 300, 300), KoColor(Qt::red, cs));
    layers[0]->setDirty();
    image->waitForDone();
    KoColor px;
    layers[0]->paintDevice()->pixel(20, 20, &px);
    report(px.toQColor() == QColor(Qt::red), "memtrim-paint-after", px.toQColor().name());
    const QByteArray afterPaint = checksum();

    // Second round, so a trim right after a prewarm also works.
    trimmed = false;
    QMetaObject::Connection c3 = QObject::connect(trimmer, &GigaBackgroundMemoryTrimmer::sigTrimmed,
        [&](bool released, int b, int a) { trimmed = true; poolsReleased = released; rssBefore = b; rssAfter = a; });
    trimmer->trimNow();
    clock.restart();
    while (!trimmed && clock.elapsed() < 60000) pump(2);
    QObject::disconnect(c3);
    report(trimmed && poolsReleased, "memtrim-second-round",
           QStringLiteral("resident %1 -> %2 MiB").arg(rssBefore).arg(rssAfter));

    // The pointer entering a window (while unfocused) starts loading back too.
    warmed = false;
    QMetaObject::Connection c4 = QObject::connect(trimmer, &GigaBackgroundMemoryTrimmer::sigPrewarmFinished,
        [&](int, int, int) { warmed = true; });
    trimmer->pointerEnteredNow();
    clock.restart();
    while (!warmed && clock.elapsed() < 60000) pump(2);
    QObject::disconnect(c4);
    report(warmed && !trimmer->isTrimmed() && GigaTileMemoryTrim::tilesInMemory() > tilesBefore / 2,
           "memtrim-hover-prewarm", QStringLiteral("%1 tiles in memory").arg(GigaTileMemoryTrim::tilesInMemory()));
    report(checksum() == afterPaint, "memtrim-hover-pixels", QString::fromLatin1(afterPaint));
}

/// Right-click menus for the tools that had none (feature/tool-context-menus):
/// Move = layers with paint under the pointer (top first, pick = active layer),
/// Hand/Zoom = Krita's view zoom actions, Color Sampler = sample size/source +
/// copy hex, selection menu = Fill entries.
void testRightClickMenus(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisImageSP image = doc->image();
    const KoColorSpace *cs = image->colorSpace();

    // Two overlapping layers: A (lower) and B (upper).
    KisPaintLayerSP a = new KisPaintLayer(image, QStringLiteral("Layer A"), OPACITY_OPAQUE_U8, cs);
    KisPaintLayerSP b = new KisPaintLayer(image, QStringLiteral("Layer B"), OPACITY_OPAQUE_U8, cs);
    a->paintDevice()->fill(QRect(100, 100, 500, 500), KoColor(Qt::red, cs));
    b->paintDevice()->fill(QRect(400, 400, 500, 500), KoColor(Qt::blue, cs));
    image->addNode(a, image->root());
    image->addNode(b, image->root());
    a->setDirty();
    b->setDirty();
    image->waitForDone();
    pump(10);

    auto menuNames = [](QMenu *menu) {
        QStringList names;
        if (!menu) return names;
        for (QAction *act : menu->actions()) {
            if (!act->isSeparator() && !act->text().isEmpty()) names << act->text().remove(QLatin1Char('&'));
        }
        return names;
    };
    auto hover = [&](KoToolBase *tool, const QPoint &imagePoint) {
        QWidget *cw = canvas->canvasWidget();
        const QPoint p = canvas->coordinatesConverter()->imageToWidget(QPointF(imagePoint)).toPoint();
        QMouseEvent e(QEvent::MouseMove, p, cw->mapToGlobal(p), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
        tool->mouseMoveEvent(&ev);
    };

    // --- Move tool: layer picker
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaTransform/KisToolMove"));
    pump(20);
    KoToolBase *move = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaTransform/KisToolMove"));
    if (move) {
        hover(move, QPoint(500, 500)); // both layers have paint here
        QMenu *menu = move->popupActionsMenu();
        const QStringList names = menuNames(menu);
        const int ib = names.indexOf(QStringLiteral("Layer B")), ia = names.indexOf(QStringLiteral("Layer A"));
        report(menu && ib >= 0 && ia > ib, "move-layer-picker", names.join(QStringLiteral(" | ")));
        view->viewManager()->nodeManager()->slotNonUiActivatedNode(b);
        pump(5);
        const bool canActivate = view->viewManager()->nodeManager()->activeNode() == KisNodeSP(b);
        if (!canActivate) info(QStringLiteral("headless: the node manager has no view here, so picking a layer can't be checked"));
        if (menu && ia >= 0 && canActivate) {
            for (QAction *act : menu->actions()) {
                if (act->text().remove(QLatin1Char('&')) == QLatin1String("Layer A")) { act->trigger(); break; }
            }
            pump(10);
            // Headless, the view manager may not track the active node (see
            // lassofill); the node manager / view do.
            KisNodeSP picked = view->viewManager()->nodeManager()->activeNode();
            if (!picked) picked = view->currentNode();
            report(picked == KisNodeSP(a), "move-pick-layer", picked ? picked->name() : QStringLiteral("none"));
        }
        hover(move, QPoint(800, 800)); // only B
        const QStringList onlyB = menuNames(move->popupActionsMenu());
        report(onlyB.contains(QStringLiteral("Layer B")) && !onlyB.contains(QStringLiteral("Layer A")), "move-picker-only-under-pointer",
               onlyB.join(QStringLiteral(" | ")));
    } else {
        report(false, "move-layer-picker", QStringLiteral("no move tool"));
    }

    // --- Hand and Zoom tools: view menu
    for (const QString &id : {QStringLiteral("PanTool"), QStringLiteral("ZoomTool")}) {
        KoToolManager::instance()->switchToolRequested(id);
        pump(10);
        KoToolBase *tool = KoToolManager::instance()->toolById(canvas, id);
        QMenu *menu = tool ? tool->popupActionsMenu() : nullptr;
        QAction *hundred = nullptr;
        if (menu) {
            for (QAction *act : menu->actions()) if (act->objectName() == QLatin1String("zoom_to_100pct")) hundred = act;
        }
        report(menu && hundred, QStringLiteral("zoom-menu-%1").arg(id).toLatin1().constData(), menuNames(menu).join(QStringLiteral(" | ")));
        if (hundred) {
            hundred->trigger();
            GigaViewAnimator::finish(view->canvasController()); // the step glides (smooth view)
            pump(10);
            report(qAbs(canvas->coordinatesConverter()->zoom() - 1.0) < 0.01,
                   QStringLiteral("zoom-menu-100-%1").arg(id).toLatin1().constData(), QString::number(canvas->coordinatesConverter()->zoom()));
        }
    }

    // --- Color sampler
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaSelected/KisToolColorSampler"));
    pump(10);
    KoToolBase *sampler = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaSelected/KisToolColorSampler"));
    QMenu *sampleMenu = sampler ? sampler->popupActionsMenu() : nullptr;
    report(sampleMenu != nullptr, "sampler-menu", menuNames(sampleMenu).join(QStringLiteral(" | ")));
    if (sampleMenu) {
        for (QAction *act : sampleMenu->actions()) {
            if (act->text().contains(QLatin1String("11 by 11"))) act->trigger();
        }
        pump(5);
        KisToolUtils::ColorSamplerConfig cfg;
        cfg.load();
        report(cfg.radius == 7, "sampler-size-sets-radius", QString::number(cfg.radius));
        bool checked = false;
        for (QAction *act : sampler->popupActionsMenu()->actions()) {
            if (act->text().contains(QLatin1String("11 by 11"))) checked = act->isChecked();
        }
        report(checked, "sampler-size-checked-next-time", QString());
        canvas->resourceManager()->setForegroundColor(KoColor(QColor(0x12, 0x34, 0x56), cs));
        for (QAction *act : sampler->popupActionsMenu()->actions()) {
            if (act->text().contains(QLatin1String("Hex"))) act->trigger();
        }
        report(QApplication::clipboard()->text() == QLatin1String("#123456"), "sampler-copy-hex", QApplication::clipboard()->text());
    }

    // --- Selection menu: Fill entries when there is a selection
    if (KisAction *all = view->viewManager()->actionManager()->actionByName(QStringLiteral("select_all"))) all->trigger();
    image->waitForDone();
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectRectangular"));
    pump(10);
    KoToolBase *rect = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolSelectRectangular"));
    QMenu *selMenu = rect ? rect->popupActionsMenu() : nullptr;
    bool hasFill = false;
    if (selMenu) {
        for (QAction *act : selMenu->actions()) if (act->objectName() == QLatin1String("fill_selection_foreground_color")) hasFill = true;
    }
    report(hasFill, "selection-menu-fill", menuNames(selMenu).join(QStringLiteral(" | ")));
}

// Eraser toggle (E): by default the selected brush just erases (Krita's
// behavior); with "Switch to a separate eraser brush" the eraser has its own.
void testEraserToggle(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisCanvasResourceProvider *provider = view->viewManager()->canvasResourceProvider();
    KisAction *erase = view->viewManager()->actionManager()->actionByName(QStringLiteral("erase_action"));
    if (!erase) { report(false, "setup", QStringLiteral("no erase_action")); return; }

    // Three different presets to pick from.
    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    KisResourceModel model(ResourceType::PaintOpPresets);
    QList<KisPaintOpPresetSP> presets;
    for (int row = 0; row < model.rowCount() && presets.size() < 3; row++) {
        const QString n = model.data(model.index(row, 0), Qt::UserRole + KisAbstractResourceModel::Name).toString();
        KisPaintOpPresetSP p = server->resource(QString(), QString(), n);
        if (p && p->valid()) presets << p;
    }
    if (presets.size() < 3) { report(false, "setup", QStringLiteral("fewer than 3 presets")); return; }
    KisPaintopBox *box = view->viewManager()->paintOpBox();
    auto pick = [&](int i) { box->resourceSelected(presets[i]); pump(10); };
    auto current = [&]() { return provider->currentPreset() ? provider->currentPreset()->name() : QString(); };
    auto toggle = [&](bool on) { if (erase->isChecked() != on) erase->trigger(); pump(10); };

    // 1. default: E keeps the selected brush
    report(!KisConfig(true).readEntry<bool>("gigaSeparateEraser", false), "eraser-default-selected-brush", QString());
    pick(0);
    toggle(true);
    report(provider->eraserMode() && current() == presets[0]->name(), "eraser-keeps-brush",
           QStringLiteral("eraser %1, brush %2").arg(provider->eraserMode()).arg(current()));
    pick(1);   // pick another brush while erasing
    toggle(false);
    report(!provider->eraserMode() && current() == presets[1]->name(), "eraser-off-keeps-picked-brush",
           QStringLiteral("eraser %1, brush %2 (picked %3)").arg(provider->eraserMode()).arg(current(), presets[1]->name()));

    // 2. separate eraser brush: E saves the painting brush and swaps
    //    (KisPaintopBox::gigaSwapEraserBrush). Krita keeps the eraser on/off
    //    state in each preset, and preset 0 is still erasing from part 1.
    pick(0);
    toggle(false);
    KisConfig(false).writeEntry("gigaSeparateEraser", true);
    toggle(true);
    const QString savedPaint = KisConfig(true).readEntry("gigaBrushPaintPreset", QString());
    toggle(false);
    const QString savedEraser = KisConfig(true).readEntry("gigaBrushEraserPreset", QString());
    report(savedPaint == presets[0]->name() && savedEraser == presets[0]->name() && current() == presets[0]->name(),
           "eraser-separate-brush-swaps",
           QStringLiteral("saved paint %1, saved eraser %2, now %3 (want %4)").arg(savedPaint, savedEraser, current(), presets[0]->name()));
    KisConfig(false).writeEntry("gigaSeparateEraser", false);

}

// Giga Sketch: the two brushes Z swaps between come back after a restart with
// their erase mode, size and opacity (KisPaintopBox::gigaSave/RestoreBrushPair).
void testBrushPair(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "brushpair-setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisCanvasResourceProvider *provider = view->viewManager()->canvasResourceProvider();
    KisAction *erase = view->viewManager()->actionManager()->actionByName(QStringLiteral("erase_action"));
    QAction *previous = view->viewManager()->actionCollection()->action(QStringLiteral("previous_preset")); // Z
    if (!erase || !previous) { report(false, "brushpair-setup", QStringLiteral("no erase_action/previous_preset")); return; }

    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    KisResourceModel model(ResourceType::PaintOpPresets);
    QList<KisPaintOpPresetSP> presets;
    for (int row = 0; row < model.rowCount() && presets.size() < 3; row++) {
        const QString n = model.data(model.index(row, 0), Qt::UserRole + KisAbstractResourceModel::Name).toString();
        KisPaintOpPresetSP p = server->resource(QString(), QString(), n);
        if (p && p->valid() && p->paintOp().id() == QLatin1String("paintbrush")) presets << p;
    }
    if (presets.size() < 3) { report(false, "brushpair-setup", QStringLiteral("fewer than 3 pixel-brush presets")); return; }
    KisPaintopBox *box = view->viewManager()->paintOpBox();
    auto pick = [&](int i) { box->resourceSelected(presets[i]); pump(10); };
    auto current = [&]() { return provider->currentPreset() ? provider->currentPreset()->name() : QString(); };
    auto toggle = [&](bool on) { if (erase->isChecked() != on) erase->trigger(); pump(10); };
    auto state = [&]() {
        return QStringLiteral("%1 eraser %2 size %3 opacity %4").arg(current()).arg(provider->eraserMode())
            .arg(provider->size()).arg(provider->opacity());
    };

    // The setup the user does by hand: A = eraser 13 px, B = brush 21 px at 60%.
    pick(0); toggle(true); provider->setSize(13); pump(5);
    pick(1); toggle(false); provider->setSize(21); provider->setOpacity(0.6); pump(5);
    box->gigaSaveBrushPair();
    const QString saved = KisConfig(true).readEntry<QString>("gigaZPairPreviousPreset", QString());
    report(saved == presets[0]->name(), "brushpair-saved", QStringLiteral("previous saved as '%1'").arg(saved));

    // "Restart": both brushes lose their changes, another brush is current.
    for (int i = 0; i < 2; ++i) {
        presets[i]->settings()->setEraserMode(false);
        presets[i]->settings()->setPaintOpSize(40);
        presets[i]->settings()->setPaintOpOpacity(1.0);
    }
    pick(2);
    box->gigaRestoreBrushPair(presets[1], true);
    pump(10);
    const bool brushOk = current() == presets[1]->name() && !provider->eraserMode()
            && qRound(provider->size()) == 21 && qAbs(provider->opacity() - 0.6) < 0.01;
    report(brushOk, "brushpair-brush-back", state());
    previous->trigger(); pump(10); // Z
    const bool eraserOk = current() == presets[0]->name() && provider->eraserMode() && qRound(provider->size()) == 13;
    report(eraserOk, "brushpair-z-gives-eraser", state());
    previous->trigger(); pump(10); // Z again
    report(current() == presets[1]->name() && !provider->eraserMode(), "brushpair-z-back", state());

    // A remembered brush that no longer exists is skipped.
    KisConfig(true).writeEntry<QString>("gigaZPairPreviousPreset", QStringLiteral("no such brush 1234"));
    box->gigaRestoreBrushPair(presets[1], true);
    pump(10);
    report(current() == presets[1]->name(), "brushpair-missing-brush-skipped", state());
    toggle(false);
}

// Giga Sketch: the "⋯" handle left of the feather handle opens the selection menu.
void testSelectionMenuHandle(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "selectmenu-setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(image->root()->lastChild());
    pump(5);
    {
        KisPixelSelectionSP ps = new KisPixelSelection();
        ps->select(QRect(500, 400, 600, 400));
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test select"));
        helper.selectPixelSelection(ps, SELECTION_REPLACE);
    }
    image->waitForDone();
    pump(30);
    KisSelectionSP sel = view->viewManager()->selection();
    for (int i = 0; sel && i < 50 && !sel->outlineCacheValid(); ++i) { QThread::msleep(20); pump(2); }
    if (!sel || !sel->outlineCacheValid()) { report(false, "selectmenu-setup", QStringLiteral("no selection outline")); return; }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectRectangular"));
    pump(20);
    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolSelectRectangular"));
    GigaSelectionEdge *edge = GigaSelectionEdge::forCanvas(canvas);
    if (!tool || !edge) { report(false, "selectmenu-setup", QStringLiteral("no tool/helper")); return; }
    tool->optionWidgets();
    pump(5);
    KisTool *kt = static_cast<KisTool *>(tool);
    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    QWidget *cw = canvas->canvasWidget();

    const QPointF move = edge->handleCenterInWidget();
    const QPointF feather = edge->featherHandleCenterInWidget();
    const QPointF menuAt = edge->menuHandleCenterInWidget();
    report(!menuAt.isNull() && menuAt.x() < feather.x() && feather.x() < move.x() && qFuzzyCompare(menuAt.y(), move.y()),
           "selectmenu-order",
           QStringLiteral("menu %1, feather %2, move %3").arg(menuAt.x()).arg(feather.x()).arg(move.x()));
    report(edge->hitTest(conv->widgetToImage(menuAt), Qt::NoModifier, 4) == GigaSelectionEdge::HitMenuHandle,
           "selectmenu-hit", QString());
    report(edge->hitTest(conv->widgetToImage(feather), Qt::NoModifier, 4) == GigaSelectionEdge::HitFeatherHandle,
           "selectmenu-feather-still-hit", QString());

    auto send = [&](int phase, const QPointF &widgetPos) {
        const QEvent::Type type = phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease;
        QMouseEvent e(type, widgetPos, cw->mapToGlobal(widgetPos), Qt::LeftButton,
                      phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
        KoPointerEvent ev(&e, conv->widgetToDocument(widgetPos));
        if (phase == 0) kt->beginPrimaryAction(&ev);
        else if (phase == 1) kt->continuePrimaryAction(&ev);
        else kt->endPrimaryAction(&ev);
    };
    const int undoBefore = doc->undoStack()->index();
    send(0, menuAt);
    send(1, menuAt + QPointF(3, 1));
    send(2, menuAt + QPointF(3, 1));
    pump(10);
    QMenu *menu = nullptr;
    for (QWidget *top : QApplication::topLevelWidgets()) {
        if (top->objectName() == QLatin1String("GigaSelectionMenu") && top->isVisible()) menu = qobject_cast<QMenu *>(top);
    }
    report(menu != nullptr, "selectmenu-opens", QString());
    int entries = 0;
    bool hasDeselect = false;
    if (menu) {
        for (QAction *a : menu->actions()) {
            if (!a->isSeparator()) ++entries;
            if (a->objectName() == QLatin1String("deselect")) hasDeselect = true;
        }
        menu->close();
        pump(5);
    }
    report(entries > 8 && hasDeselect, "selectmenu-entries", QStringLiteral("%1 entries").arg(entries));
    image->waitForDone();
    pump(5);
    report(doc->undoStack()->index() == undoBefore && view->viewManager()->selection(), "selectmenu-click-changes-nothing",
           QStringLiteral("%1 -> %2").arg(undoBefore).arg(doc->undoStack()->index()));
}

/// Selection edge (feature/selection-edge-feather): dragging the marching ants
/// with a selection tool feathers the selection on release (one undo step),
/// dragging again starts from the hard edge (pull back to 0 = hard again),
/// the move handle fades in near the bottom-right corner and moves the
/// selection; the edge no longer moves it.
void testSelectionEdge(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisNodeSP layer = image->root()->lastChild();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);

    // A 600x400 rectangle selection.
    const QRect rect(500, 400, 600, 400);
    {
        KisPixelSelectionSP ps = new KisPixelSelection();
        ps->select(rect);
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test select"));
        helper.selectPixelSelection(ps, SELECTION_REPLACE);
    }
    image->waitForDone();
    pump(30);
    KisSelectionSP sel = view->viewManager()->selection();
    if (!sel) { report(false, "setup", QStringLiteral("no selection")); return; }
    for (int i = 0; i < 50 && !sel->outlineCacheValid(); ++i) { QThread::msleep(20); pump(2); }
    report(sel->outlineCacheValid(), "selectedge-outline", QString());

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectRectangular"));
    pump(20);
    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolSelectRectangular"));
    if (!tool) { report(false, "setup", QStringLiteral("no rectangle selection tool")); return; }
    tool->optionWidgets();
    pump(5);
    KisTool *kt = static_cast<KisTool *>(tool);
    GigaSelectionEdge *edge = GigaSelectionEdge::forCanvas(canvas);
    report(edge != nullptr, "selectedge-helper", QString());
    if (!edge) return;

    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    QWidget *cw = canvas->canvasWidget();
    auto send = [&](int phase, const QPointF &widgetPos) {
        const QEvent::Type type = phase == 0 ? QEvent::MouseButtonPress : phase == 3 ? QEvent::MouseMove
                                : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease;
        const Qt::MouseButtons buttons = (phase == 0 || phase == 1) ? Qt::LeftButton : Qt::NoButton;
        QMouseEvent e(type, widgetPos, cw->mapToGlobal(widgetPos), phase == 3 ? Qt::NoButton : Qt::LeftButton, buttons,
                      Qt::NoModifier);
        QSpontaneKeyEvent::setSpontaneous(&e);
        KoPointerEvent ev(&e, conv->widgetToDocument(widgetPos));
        if (phase == 0) kt->beginPrimaryAction(&ev);
        else if (phase == 1) kt->continuePrimaryAction(&ev);
        else if (phase == 2) kt->endPrimaryAction(&ev);
        else kt->mouseMoveEvent(&ev);
    };
    auto value = [&](int x, int y) {
        quint8 v = 0;
        view->viewManager()->selection()->pixelSelection()->readBytes(&v, x, y, 1, 1);
        return int(v);
    };
    // After a change Krita recomputes the marching ants in the background;
    // the edge can only be grabbed once they are there.
    auto waitOutline = [&]() {
        for (int i = 0; i < 100; ++i) {
            KisSelectionSP s = view->viewManager()->selection();
            if (s && s->outlineCacheValid()) return true;
            QThread::msleep(20);
            pump(2);
        }
        return false;
    };
    const qreal zoom = conv->effectiveZoom();
    const QPointF edgeImage(rect.right() + 1, rect.center().y());
    const QPointF edgeWidget = conv->imageToWidget(edgeImage);
    info(QStringLiteral("zoom %1, edge at %2,%3 on screen").arg(zoom).arg(edgeWidget.x()).arg(edgeWidget.y()));

    // Default "With the handle": dragging the ants does nothing special.
    const GigaSelectionEdge::EdgeMode userEdgeMode = GigaSelectionEdge::edgeMode();
    GigaSelectionEdge::setEdgeMode(GigaSelectionEdge::EdgeOff);
    report(edge->hitTest(edgeImage, Qt::NoModifier, 7) == GigaSelectionEdge::HitNone
               && edge->hitTest(edgeImage, Qt::ControlModifier, 7) == GigaSelectionEdge::HitNone,
           "selectedge-off-by-default", QString());
    // The edge checks below: "Handle or drag the edge".
    GigaSelectionEdge::setEdgeMode(GigaSelectionEdge::EdgeDrag);
    report(edge->hitTest(edgeImage, Qt::NoModifier, 7) == GigaSelectionEdge::HitEdge, "selectedge-hit-edge", QString());
    report(edge->hitTest(QPointF(rect.center()), Qt::NoModifier, 7) == GigaSelectionEdge::HitNone, "selectedge-inside-none",
           QString());
    report(edge->hitTest(edgeImage, Qt::ShiftModifier, 7) == GigaSelectionEdge::HitNone, "selectedge-shift-none", QString());
    // Not pixel perfect: 10 screen pixels either side of the ants still grab the edge.
    report(edge->hitTest(conv->widgetToImage(edgeWidget + QPointF(10, 0)), Qt::NoModifier, 7) == GigaSelectionEdge::HitEdge
               && edge->hitTest(conv->widgetToImage(edgeWidget - QPointF(10, 0)), Qt::NoModifier, 7) == GigaSelectionEdge::HitEdge,
           "selectedge-wide-band", QString());
    // Preference "Ctrl + drag the edge": plain = no feather, Ctrl = feather.
    GigaSelectionEdge::setEdgeMode(GigaSelectionEdge::EdgeCtrlDrag);
    report(edge->hitTest(edgeImage, Qt::NoModifier, 7) == GigaSelectionEdge::HitNone
               && edge->hitTest(edgeImage, Qt::ControlModifier, 7) == GigaSelectionEdge::HitEdge,
           "selectedge-ctrl-pref", QString());
    {
        QMouseEvent e(QEvent::MouseButtonPress, edgeWidget, cw->mapToGlobal(edgeWidget), Qt::LeftButton, Qt::LeftButton,
                      Qt::ControlModifier);
        QSpontaneKeyEvent::setSpontaneous(&e);
        KoPointerEvent ev(&e, conv->widgetToDocument(edgeWidget));
        kt->beginPrimaryAction(&ev);
        const bool started = edge->isFeathering();
        QMouseEvent r(QEvent::MouseButtonRelease, edgeWidget, cw->mapToGlobal(edgeWidget), Qt::LeftButton, Qt::NoButton,
                      Qt::ControlModifier);
        KoPointerEvent rev(&r, conv->widgetToDocument(edgeWidget));
        kt->endPrimaryAction(&rev);
        image->waitForDone();
        pump(5);
        report(started, "selectedge-ctrl-drag-starts", QString());
    }
    GigaSelectionEdge::setEdgeMode(GigaSelectionEdge::EdgeDrag);

    // 1. Pull 60 screen pixels outward.
    const int undoBefore = doc->undoStack()->index();
    send(3, edgeWidget);
    send(0, edgeWidget);
    report(edge->isFeathering(), "selectedge-feather-starts", QString());
    for (int i = 1; i <= 6; ++i) { send(1, edgeWidget + QPointF(10 * i, 0)); pump(1); }
    const int r1 = edge->featherRadius();
    const int want = qRound(60 / zoom);
    report(qAbs(r1 - want) <= 2, "selectedge-radius-from-distance", QStringLiteral("radius %1, want ~%2").arg(r1).arg(want));
    report(value(rect.right() + r1 / 2, rect.center().y()) == 0, "selectedge-preview-only",
           QStringLiteral("selection unchanged while dragging"));
    send(2, edgeWidget + QPointF(60, 0));
    image->waitForDone();
    pump(10);
    const int outside = value(rect.right() + qMax(2, r1 / 3), rect.center().y());
    const int inside = value(rect.right() - qMax(2, r1 / 3), rect.center().y());
    report(outside > 5 && outside < 250 && inside > outside, "selectedge-feathered",
           QStringLiteral("outside %1, inside %2").arg(outside).arg(inside));
    report(value(rect.center().x(), rect.center().y()) > 250, "selectedge-not-moved", QString());
    report(doc->undoStack()->index() == undoBefore + 1 && doc->undoStack()->undoText() == QLatin1String("Feather Selection"),
           "selectedge-one-undo", doc->undoStack()->undoText());

    // 2. Drag again: starts at the same radius; pulling back by it = hard edge.
    waitOutline();
    // The ants now run around everything that is a little selected: at the
    // outer end of the fade. That is where the edge is grabbed again.
    const QPointF softEdgeImage(view->viewManager()->selection()->outlineCache().boundingRect().right(), rect.center().y());
    const QPointF softEdge = conv->imageToWidget(softEdgeImage);
    info(QStringLiteral("soft edge at image x %1 (hard edge %2)").arg(softEdgeImage.x()).arg(rect.right() + 1));
    report(edge->hitTest(softEdgeImage, Qt::NoModifier, 7) == GigaSelectionEdge::HitEdge, "selectedge-hit-soft-edge", QString());
    send(0, softEdge);
    report(edge->isFeathering() && edge->featherRadius() == r1, "selectedge-second-starts-at-radius",
           QStringLiteral("radius %1, first %2").arg(edge->featherRadius()).arg(r1));
    for (int i = 1; i <= 8; ++i) { send(1, softEdge - QPointF(10 * i, 0)); pump(1); }
    report(edge->featherRadius() == 0, "selectedge-pull-back-zero", QString::number(edge->featherRadius()));
    send(2, softEdge - QPointF(80, 0));
    image->waitForDone();
    pump(10);
    report(value(rect.right() + 3, rect.center().y()) == 0 && value(rect.right() - 3, rect.center().y()) == 255,
           "selectedge-hard-again",
           QStringLiteral("outside %1, inside %2").arg(value(rect.right() + 3, rect.center().y())).arg(value(rect.right() - 3, rect.center().y())));

    // 3. Undo goes back to the feathered edge.
    doc->undoStack()->undo();
    image->waitForDone();
    pump(10);
    report(value(rect.right() + qMax(2, r1 / 3), rect.center().y()) == outside, "selectedge-undo",
           QString::number(value(rect.right() + qMax(2, r1 / 3), rect.center().y())));

    // 4. Esc cancels a drag.
    waitOutline();
    send(0, softEdge);
    report(edge->isFeathering(), "selectedge-esc-drag-starts", QString());
    send(1, softEdge + QPointF(40, 0));
    {
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        kt->keyPressEvent(&esc);
    }
    send(2, softEdge + QPointF(40, 0));
    image->waitForDone();
    pump(10);
    report(!edge->isFeathering() && value(rect.right() + qMax(2, r1 / 3), rect.center().y()) == outside, "selectedge-esc-cancels",
           QString());

    // 5. The feather handle, left of the move handle: right = softer, left = sharper.
    //    Starts from a fresh hard rectangle (and with edge dragging off, the default).
    GigaSelectionEdge::setEdgeMode(GigaSelectionEdge::EdgeOff);
    {
        KisPixelSelectionSP ps = new KisPixelSelection();
        ps->select(rect);
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test select"));
        helper.selectPixelSelection(ps, SELECTION_REPLACE);
    }
    image->waitForDone();
    pump(20);
    waitOutline();
    {
        const QPointF moveHandle = edge->handleCenterInWidget();
        const QPointF fh = edge->featherHandleCenterInWidget();
        report(!fh.isNull() && fh.x() < moveHandle.x() && qAbs(fh.y() - moveHandle.y()) < 0.5, "selectfh-left-of-move",
               QStringLiteral("feather %1,%2 move %3,%4").arg(fh.x()).arg(fh.y()).arg(moveHandle.x()).arg(moveHandle.y()));
        report(edge->hitTest(conv->widgetToImage(fh), Qt::NoModifier, 7) == GigaSelectionEdge::HitFeatherHandle
                   && edge->hitTest(conv->widgetToImage(fh), Qt::ShiftModifier, 7) == GigaSelectionEdge::HitNone,
               "selectfh-hit", QString());
        const int undoBeforeFh = doc->undoStack()->index();
        send(3, fh);
        send(0, fh);
        report(edge->isFeathering(), "selectfh-starts", QString());
        // Up/down does nothing, right softens.
        send(1, fh + QPointF(0, 40));
        pump(1);
        const int vertical = edge->featherRadius();
        for (int i = 1; i <= 4; ++i) { send(1, fh + QPointF(10 * i, 0)); pump(1); }
        const int rh = edge->featherRadius();
        const int wantH = qRound(40 / zoom);
        report(vertical == 0 && qAbs(rh - wantH) <= 2, "selectfh-right-softens",
               QStringLiteral("vertical %1, radius %2, want ~%3").arg(vertical).arg(rh).arg(wantH));
        send(2, fh + QPointF(40, 0));
        image->waitForDone();
        pump(10);
        const int out = value(rect.right() + qMax(2, rh / 3), rect.center().y());
        report(out > 5 && out < 250, "selectfh-feathered", QString::number(out));
        report(doc->undoStack()->index() == undoBeforeFh + 1 && doc->undoStack()->undoText() == QLatin1String("Feather Selection"),
               "selectfh-one-undo", doc->undoStack()->undoText());
        // Second drag continues from rh; left by as much = hard again.
        waitOutline();
        const QPointF fh2 = edge->featherHandleCenterInWidget();
        send(3, fh2);
        send(0, fh2);
        report(edge->isFeathering() && edge->featherRadius() == rh, "selectfh-second-starts-at-radius",
               QString::number(edge->featherRadius()));
        for (int i = 1; i <= 6; ++i) { send(1, fh2 - QPointF(10 * i, 0)); pump(1); }
        report(edge->featherRadius() == 0, "selectfh-left-sharpens", QString::number(edge->featherRadius()));
        send(2, fh2 - QPointF(60, 0));
        image->waitForDone();
        pump(10);
        report(value(rect.right() + 3, rect.center().y()) == 0 && value(rect.right() - 3, rect.center().y()) == 255,
               "selectfh-hard-again", QString());
    }

    // 5b. A vector selection (Krita's default mode for rectangle/ellipse/...) shows the
    //     feather handle too; feathering turns it into a pixel selection.
    {
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test vector select"));
        helper.addSelectionShape(KisShapeToolHelper::createRectangleShape(QRectF(rect), 0, 0), SELECTION_REPLACE);
    }
    image->waitForDone();
    pump(30);
    for (int i = 0; i < 50 && !(view->viewManager()->selection() && view->viewManager()->selection()->hasShapeSelection()); ++i) {
        QThread::msleep(20);
        pump(2);
    }
    waitOutline();
    {
        // Grabbed right away, before Krita drew the vector selection's pixels.
        KisSelectionSP vsel = view->viewManager()->selection();
        const bool isVector = vsel && vsel->hasShapeSelection();
        report(isVector, "selectfh-vector-setup", QString());
        info(QStringLiteral("vector pixels drawn before the grab: %1").arg(value(rect.center().x(), rect.center().y()) == 255));
        const QPointF fh = edge->featherHandleCenterInWidget();
        report(isVector && edge->hitTest(conv->widgetToImage(fh), Qt::NoModifier, 7) == GigaSelectionEdge::HitFeatherHandle,
               "selectfh-vector-hit", QString());
        send(3, fh);
        send(0, fh);
        report(edge->isFeathering(), "selectfh-vector-starts", QString());
        for (int i = 1; i <= 4; ++i) { send(1, fh + QPointF(10 * i, 0)); pump(1); }
        const int rv = edge->featherRadius();
        send(2, fh + QPointF(40, 0));
        image->waitForDone();
        pump(20);
        vsel = view->viewManager()->selection();
        report(vsel, "selectfh-vector-kept", QString());
        if (!vsel) return;
        const int out = value(rect.right() + qMax(2, rv / 3), rect.center().y());
        report(vsel && !vsel->hasShapeSelection() && out > 5 && out < 250, "selectfh-vector-feathered",
               QStringLiteral("radius %1, outside %2, still vector %3").arg(rv).arg(out).arg(vsel && vsel->hasShapeSelection()));
        doc->undoStack()->undo();
        image->waitForDone();
        pump(20);
        vsel = view->viewManager()->selection();
        report(vsel && vsel->hasShapeSelection(), "selectfh-vector-undo", QString());
        // Back to a plain pixel rectangle for the move-handle checks.
        KisPixelSelectionSP ps = new KisPixelSelection();
        ps->select(rect);
        KisSelectionToolHelper helper(canvas, kundo2_noi18n("test select"));
        helper.selectPixelSelection(ps, SELECTION_REPLACE);
    }
    image->waitForDone();
    pump(20);

    // 6. The move handle fades in near the bottom-right corner, and moves the selection.
    waitOutline();
    sel = view->viewManager()->selection();
    const QPointF handle = edge->handleCenterInWidget();
    const QPointF corner = conv->imageToWidget(QPointF(sel->outlineCache().boundingRect().bottomRight()));
    report(!handle.isNull() && handle.x() > corner.x() && handle.y() > corner.y(), "selectedge-handle-bottom-right",
           QStringLiteral("handle %1,%2 corner %3,%4").arg(handle.x()).arg(handle.y()).arg(corner.x()).arg(corner.y()));
    send(3, handle + QPointF(200, 200));
    for (int i = 0; i < 30; ++i) { QThread::msleep(10); pump(1); }
    report(edge->handleOpacity() < 0.05, "selectedge-handle-hidden-far", QString::number(edge->handleOpacity()));
    send(3, handle + QPointF(30, 0));
    for (int i = 0; i < 30; ++i) { QThread::msleep(10); pump(1); }
    report(edge->handleOpacity() > 0.95, "selectedge-handle-reveals-near", QString::number(edge->handleOpacity()));
    report(edge->hitTest(conv->widgetToImage(handle), Qt::NoModifier, 7) == GigaSelectionEdge::HitHandle, "selectedge-hit-handle",
           QString());
    // The handle starts Krita's own move stroke on the selection mask (the one
    // the edge used to start). In a headless run that stroke records its undo
    // step but leaves the mask where it is (Krita's own MoveStrokeStrategy on
    // the mask, called directly, does the same), so only the start is checked
    // here; that the selection follows the pointer is checked by hand.
    const int undoBeforeMove = doc->undoStack()->index();
    send(3, handle);
    send(0, handle);
    for (int i = 1; i <= 5; ++i) { send(1, handle + QPointF(-10 * i, -10 * i)); pump(1); }
    report(!edge->isFeathering(), "selectedge-handle-no-feather", QString());
    send(2, handle + QPointF(-50, -50));
    image->waitForDone();
    pump(10);
    report(doc->undoStack()->index() == undoBeforeMove + 1 && doc->undoStack()->undoText() == QLatin1String("Move"),
           "selectedge-handle-starts-move", doc->undoStack()->undoText());
    GigaSelectionEdge::setEdgeMode(userEdgeMode);
}

// Lasso stabilizer (feature/lasso-stabilizer): the Freehand Selection tool and
// the Lasso Fill tool get a Stabilizer section (shared settings); a zigzag
// lasso gives a much shorter (smoother) selection outline with smoothing on.
void testLassoStabilizer(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisNodeSP layer = image->root()->lastChild();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (!view->currentNode()) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }

    GigaLassoSmoothingSettings *settings = GigaLassoSmoothingSettings::instance();
    const GigaLassoSmoothingSettings::Values userValues = settings->values();

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectOutline"));
    pump(20);
    KoToolBase *tool = KoToolManager::instance()->toolById(canvas, QStringLiteral("KisToolSelectOutline"));
    if (!tool) { report(false, "setup", QStringLiteral("no freehand selection tool")); return; }
    QList<QPointer<QWidget>> widgets = tool->optionWidgets();
    pump(5);
    QComboBox *selectCombo = nullptr;
    for (const QPointer<QWidget> &ow : widgets) {
        if (ow && !selectCombo) selectCombo = ow->findChild<QComboBox *>(QStringLiteral("GigaLassoStabilizerMode"));
    }
    report(selectCombo != nullptr, "lassostab-select-section", QString());

    // A tool reads its config on activation; build its options only after that.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("GigaToolLassoFill"));
    pump(20);
    KoToolBase *fillTool = KoToolManager::instance()->toolById(canvas, QStringLiteral("GigaToolLassoFill"));
    QComboBox *fillCombo = nullptr;
    if (fillTool) {
        for (const QPointer<QWidget> &ow : fillTool->optionWidgets()) {
            if (ow && !fillCombo) fillCombo = ow->findChild<QComboBox *>(QStringLiteral("GigaLassoStabilizerMode"));
        }
    }
    report(fillCombo != nullptr, "lassostab-fill-section", QString());
    if (selectCombo && fillCombo) {
        selectCombo->setCurrentIndex(selectCombo->findData(int(GigaLassoSmoothingSettings::Stabilizer)));
        pump(2);
        report(fillCombo->currentData().toInt() == int(GigaLassoSmoothingSettings::Stabilizer)
                   && settings->values().mode == GigaLassoSmoothingSettings::Stabilizer,
               "lassostab-shared-settings", QStringLiteral("fill combo %1").arg(fillCombo->currentData().toInt()));
        // Rows are hidden through a wrapper in the section, so ask "visible
        // within the section".
        QWidget *section = selectCombo->parentWidget();
        while (section && section->objectName() != QLatin1String("GigaLassoStabilizer")) section = section->parentWidget();
        QWidget *samples = section ? section->findChild<QWidget *>(QStringLiteral("GigaLassoStabilizerSamples")) : nullptr;
        QWidget *amount = section ? section->findChild<QWidget *>(QStringLiteral("GigaLassoStabilizerAmount")) : nullptr;
        const bool samplesShown = samples && samples->isVisibleTo(section);
        const bool amountShown = amount && amount->isVisibleTo(section);
        report(samplesShown && !amountShown, "lassostab-mode-rows",
               QStringLiteral("samples %1 amount %2").arg(samplesShown).arg(amountShown));
    }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectOutline"));
    pump(20);

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
    // The Deselect action may be disabled in a test window; call it directly.
    // Without it the next lasso would start inside the old selection and drag it.
    auto deselectAll = [&]() {
        view->viewManager()->selectionManager()->deselect();
        image->waitForDone();
        pump(5);
        return !view->viewManager()->selection();
    };

    // Zigzag circle: radius r, +-8 screen px in/out on every sample.
    auto lasso = [&](KoToolBase *t, bool restInMiddle) {
        KisTool *kt = static_cast<KisTool *>(t);
        auto send = [&](int phase, const QPointF &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, conv->widgetToDocument(p));
            if (phase == 0) kt->beginPrimaryAction(&ev);
            else if (phase == 1) kt->continuePrimaryAction(&ev);
            else kt->endPrimaryAction(&ev);
        };
        const qreal r = qMin(cw->width(), cw->height()) / 4.0;
        const int n = 180;
        QPointF last;
        send(0, QPointF(c) + QPointF(r, 0));
        for (int i = 1; i <= n; ++i) {
            const qreal a = i * 2 * M_PI / n;
            const qreal rr = r + ((i % 2) ? 8.0 : -8.0);
            last = QPointF(c) + QPointF(rr * std::cos(a), rr * std::sin(a));
            send(1, last);
            QThread::msleep(2);
            pump(1);
            if (restInMiddle && i == n / 2) {
                // Pen rests: the rest timer keeps pulling the line in.
                for (int k = 0; k < 15; ++k) { QThread::msleep(10); pump(1); }
            }
        }
        send(2, last);
        pump(5);
        image->waitForDone();
        pump(10);
    };
    auto outlineLength = [&]() -> qreal {
        for (int i = 0; i < 100; ++i) {
            KisSelectionSP s = view->viewManager()->selection();
            if (s && s->outlineCacheValid()) return s->outlineCache().length() * conv->effectiveZoom();
            QThread::msleep(20);
            pump(2);
        }
        return -1;
    };
    auto runMode = [&](GigaLassoSmoothingSettings::Mode mode) {
        if (!deselectAll()) info(QStringLiteral("deselect left a selection"));
        GigaLassoSmoothingSettings::Values v = settings->values();
        v.mode = mode;
        v.stabilizerSamples = 20;
        v.stabilizerDelay = 0;
        v.weightedDistance = 50;
        v.curveAmount = 0.6;
        v.finishAtPen = true;
        settings->setValues(v);
        lasso(tool, mode == GigaLassoSmoothingSettings::Stabilizer);
        return outlineLength();
    };

    const qreal r = qMin(cw->width(), cw->height()) / 4.0;
    const qreal circle = 2 * M_PI * r;
    const qreal none = runMode(GigaLassoSmoothingSettings::None);
    report(none > circle * 1.5, "lassostab-none-zigzag",
           QStringLiteral("outline %1 screen px, circle %2").arg(none).arg(circle));
    const QList<QPair<GigaLassoSmoothingSettings::Mode, const char *>> modes = {
        {GigaLassoSmoothingSettings::Stabilizer, "lassostab-stabilizer"},
        {GigaLassoSmoothingSettings::Weighted, "lassostab-weighted"},
        {GigaLassoSmoothingSettings::SmoothCurve, "lassostab-curve"},
    };
    for (const auto &m : modes) {
        const qreal len = runMode(m.first);
        report(len > circle * 0.6 && len < none * 0.75, m.second,
               QStringLiteral("outline %1 screen px (none %2, circle %3)").arg(len).arg(none).arg(circle));
    }
    const qreal basic = runMode(GigaLassoSmoothingSettings::Basic);
    report(basic > 0, "lassostab-basic", QStringLiteral("outline %1 screen px").arg(basic));
    deselectAll();

    // Lasso Fill with Smooth Curve still fills.
    if (fillTool) {
        const KoColorSpace *cs = layer->paintDevice()->colorSpace();
        canvas->resourceManager()->setForegroundColor(KoColor(Qt::red, cs));
        GigaLassoSmoothingSettings::Values v = settings->values();
        v.mode = GigaLassoSmoothingSettings::SmoothCurve;
        settings->setValues(v);
        KoToolManager::instance()->switchToolRequested(QStringLiteral("GigaToolLassoFill"));
        pump(20);
        lasso(fillTool, false);
        const QPoint px = conv->widgetToImage(QPointF(c)).toPoint();
        QColor q;
        layer->paintDevice()->pixel(px.x(), px.y(), &q);
        report(q.red() > 200 && q.green() < 50 && q.alpha() == 255, "lassostab-fill-fills", q.name(QColor::HexArgb));
    }

    settings->setValues(userValues);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KisToolSelectOutline"));
    pump(10);
}


// Giga Sketch: quick bar on the right of the top bar (recent brushes, recent
// colors, palette swatches).
// Giga Sketch: the "Mochi" workspace (krita/data/workspaces/Mochi.kws).
// Toolbox alone on the left; one narrow column on the right: Color on top,
// Layers below with Brushes and History as tabs behind it.
const QStringList &mochiVisibleDocks()
{
    static const QStringList ids = {
        QStringLiteral("ToolBox"), QStringLiteral("WideGamutColorSelector"), QStringLiteral("KisLayerBox"),
        QStringLiteral("PresetDocker"), QStringLiteral("History")};
    return ids;
}

/// Builds the Mochi arrangement in the window (same Qt calls as
/// KisMainWindow::applyGigaLayout) and writes it as a workspace file.
/// Run by hand only (not part of "all"):
///   GIGA_WORKSPACE_OUT=/path/Mochi.kws giga-tools/selftest.sh makeworkspace
void makeMochiWorkspace(KisMainWindow *w)
{
    const QString out = qEnvironmentVariable("GIGA_WORKSPACE_OUT");
    if (out.isEmpty()) { report(false, "makeworkspace-out", QStringLiteral("set GIGA_WORKSPACE_OUT")); return; }
    openTestDocument(w);
    w->showNormal();
    w->resize(1600, 1000);
    pump(20);

    Q_FOREACH (QDockWidget *dock, w->dockWidgets()) {
        dock->setFloating(false);
        dock->hide();
    }
    QDockWidget *toolBox = w->dockWidget(QStringLiteral("ToolBox"));
    QDockWidget *color = w->dockWidget(QStringLiteral("WideGamutColorSelector"));
    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    QDockWidget *brushes = w->dockWidget(QStringLiteral("PresetDocker"));
    QDockWidget *history = w->dockWidget(QStringLiteral("History"));
    if (!toolBox || !color || !layers || !brushes || !history) {
        report(false, "makeworkspace-docks", QStringLiteral("a panel is missing"));
        return;
    }
    w->addDockWidget(Qt::LeftDockWidgetArea, toolBox);
    toolBox->show();
    w->addDockWidget(Qt::RightDockWidgetArea, color);
    color->show();
    w->addDockWidget(Qt::RightDockWidgetArea, layers);
    w->splitDockWidget(color, layers, Qt::Vertical);
    layers->show();
    w->tabifyDockWidget(layers, brushes);
    w->tabifyDockWidget(layers, history);
    brushes->show();
    history->show();
    layers->raise();
    pump(10);
    w->resizeDocks({toolBox}, {56}, Qt::Horizontal);
    w->resizeDocks({color}, {270}, Qt::Horizontal);
    w->resizeDocks({color, layers}, {240, 640}, Qt::Vertical);
    pump(20);

    KisWorkspaceResourceSP ws(new KisWorkspaceResource(QStringLiteral("Mochi")));
    ws->setName(QStringLiteral("Mochi"));
    ws->setDockerState(w->saveState());
    ws->setImage(w->layoutThumbnail());
    ws->setValid(true);
    QFile file(out);
    const bool ok = file.open(QIODevice::WriteOnly) && ws->saveToDevice(&file);
    file.close();
    report(ok, "makeworkspace-written", out);
}

/// Picks Mochi like Window > Workspace does and checks the arrangement.
void testMochiWorkspace(KisMainWindow *w)
{
    openTestDocument(w);
    KoResourceServer<KisWorkspaceResource> *server = KisResourceServerProvider::instance()->workspaceServer();
    KisWorkspaceResourceSP ws = server->resource(QString(), QString(), QStringLiteral("Mochi"));
    report(ws && ws->valid(), "mochi-installed", QString());
    if (!ws) return;
    report(w->restoreWorkspace(ws), "mochi-restores", QString());
    pump(30);

    QStringList shown;
    Q_FOREACH (QDockWidget *dock, w->dockWidgets()) {
        if (dock->isVisible() || (!dock->isHidden() && !w->tabifiedDockWidgets(dock).isEmpty())) {
            shown << dock->objectName();
        }
    }
    QStringList expected = mochiVisibleDocks();
    std::sort(shown.begin(), shown.end());
    std::sort(expected.begin(), expected.end());
    report(shown == expected, "mochi-only-these-panels", shown.join(QLatin1Char(',')));

    QDockWidget *toolBox = w->dockWidget(QStringLiteral("ToolBox"));
    QDockWidget *color = w->dockWidget(QStringLiteral("WideGamutColorSelector"));
    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    if (!toolBox || !color || !layers) return;
    report(w->dockWidgetArea(toolBox) == Qt::LeftDockWidgetArea && !toolBox->isFloating(), "mochi-toolbox-left", QString());
    report(w->dockWidgetArea(color) == Qt::RightDockWidgetArea && w->dockWidgetArea(layers) == Qt::RightDockWidgetArea
               && !color->isFloating() && !layers->isFloating(),
           "mochi-column-right", QString());
    report(color->isVisible() && layers->isVisible() && color->geometry().bottom() < layers->geometry().top(),
           "mochi-color-above-layers",
           QStringLiteral("%1 / %2").arg(color->geometry().bottom()).arg(layers->geometry().top()));
    const QStringList tabs = [&]() {
        QStringList t;
        Q_FOREACH (QDockWidget *d, w->tabifiedDockWidgets(layers)) t << d->objectName();
        std::sort(t.begin(), t.end());
        return t;
    }();
    report(tabs == QStringList({QStringLiteral("History"), QStringLiteral("PresetDocker")}), "mochi-tabs-behind-layers",
           tabs.join(QLatin1Char(',')));
    // Tabs behind stay "visible" to Qt; what's on screen is what has a visible region.
    auto onScreen = [&](const char *id) {
        QDockWidget *d = w->dockWidget(QLatin1String(id));
        return d && !d->visibleRegion().isEmpty();
    };
    report(onScreen("KisLayerBox") && !onScreen("PresetDocker") && !onScreen("History"), "mochi-layers-in-front",
           QStringLiteral("layers %1 brushes %2 history %3").arg(onScreen("KisLayerBox"))
               .arg(onScreen("PresetDocker")).arg(onScreen("History")));
    info(QStringLiteral("mochi column width %1, color height %2, layers height %3")
             .arg(color->width()).arg(color->height()).arg(layers->height()));
}

void testQuickBar(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    KisViewManager *vm = view->viewManager();
    vm->setCurrentView(view);
    // The bar is in the Photoshop/Procreate menu layout (Studio keeps Krita's).
    if (GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>()) {
        modes->setMode(GigaInterfaceModes::Photoshop);
        pump(20);
    }
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);

    const QSize oldSize = w->size();
    w->resize(qMax(oldSize.width(), 2000), oldSize.height());
    pump(10);
    GigaQuickBar *bar = w->findChild<GigaQuickBar *>(QStringLiteral("GigaQuickBar"));
    report(bar != nullptr, "quickbar-exists", QString());
    if (!bar) return;
    for (int s = 0; s < 3; ++s) bar->setSectionVisible(GigaQuickBar::Section(s), true);
    pump(5);
    QToolBar *toolbar = qobject_cast<QToolBar *>(bar->parentWidget());
    report(bar->isVisible() && toolbar, "quickbar-in-top-bar",
           toolbar ? toolbar->objectName() : QStringLiteral("parent %1").arg(bar->parentWidget() ? bar->parentWidget()->metaObject()->className() : "none"));
    if (toolbar) {
        const QRect g = bar->geometry();
        info(QStringLiteral("toolbar %1x%2, bar x=%3 w=%4 h=%5 min=%6 hint=%7; visible bar %8 toolbar %9 window %10")
             .arg(toolbar->width()).arg(toolbar->height()).arg(g.x()).arg(g.width()).arg(g.height())
             .arg(bar->minimumSizeHint().width()).arg(bar->sizeHint().width())
             .arg(bar->isVisible()).arg(toolbar->isVisible()).arg(w->isVisible()));
        report(g.right() > toolbar->width() * 0.6, "quickbar-on-the-right", QString::number(g.right()));
    }

    KisCanvasResourceProvider *provider = vm->canvasResourceProvider();
    const KoColorSpace *cs = KoColorSpaceRegistry::instance()->rgb8();

    // Recent brushes.
    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    KisResourceModel presets(ResourceType::PaintOpPresets);
    QList<KisPaintOpPresetSP> picked;
    for (int i = 0; i < presets.rowCount() && picked.size() < 3; ++i) {
        KisPaintOpPresetSP p = presets.resourceForIndex(presets.index(i, 0)).dynamicCast<KisPaintOpPreset>();
        if (p) picked << p;
    }
    for (KisPaintOpPresetSP p : picked) { vm->paintOpBox()->resourceSelected(p); pump(5); }
    pump(5);
    QList<QToolButton *> brushes = bar->brushButtons();
    report(brushes.size() >= qMin(3, int(picked.size())), "quickbar-recent-brushes", QString::number(brushes.size()));
    if (brushes.size() >= 2 && picked.size() >= 2) {
        QToolButton *other = nullptr;
        for (QToolButton *b : brushes) if (b->property("gigaPresetName").toString() == picked[0]->name()) other = b;
        if (other) other->click();
        pump(10);
        report(provider->currentPreset() && provider->currentPreset()->name() == picked[0]->name(), "quickbar-brush-click",
               provider->currentPreset() ? provider->currentPreset()->name() : QString());
    }
    Q_UNUSED(server);

    // Recent colors: a color counts once a stroke starts with it.
    const QColor qs[3] = {Qt::red, Qt::green, Qt::blue};
    for (const QColor &q : qs) {
        provider->setFGColor(KoColor(q, cs));
        provider->slotPainting();
    }
    pump(3);
    report(bar->recentColorCount() == 3 && bar->recentColor(0).toQColor() == QColor(Qt::blue), "quickbar-recent-colors",
           QStringLiteral("%1, first %2").arg(bar->recentColorCount()).arg(bar->recentColor(0).toQColor().name()));
    provider->setFGColor(KoColor(Qt::red, cs));
    provider->slotPainting();
    pump(3);
    report(bar->recentColorCount() == 3 && bar->recentColor(0).toQColor() == QColor(Qt::red), "quickbar-recent-dedupe",
           QString::number(bar->recentColorCount()));
    bar->pickRecentColor(1, false);
    report(provider->fgColor().toQColor() == QColor(Qt::blue), "quickbar-recent-pick", provider->fgColor().toQColor().name());
    bar->pickRecentColor(2, true);
    report(provider->bgColor().toQColor() == QColor(Qt::green), "quickbar-recent-pick-bg", provider->bgColor().toQColor().name());

    // Palette.
    if (!bar->palette()) {
        KisResourceModel palettes(ResourceType::Palettes);
        if (palettes.rowCount() > 0) bar->setPalette(palettes.resourceForIndex(palettes.index(0, 0)).dynamicCast<KoColorSet>());
        pump(3);
    }
    KoColorSetSP palette = bar->palette();
    report(palette != nullptr, "quickbar-palette", palette ? palette->name() : QString());
    if (palette) {
        info(QStringLiteral("palette %1: %2 swatches, %3 shown, locked %4").arg(palette->name()).arg(bar->paletteSwatchCount())
             .arg(bar->paletteSwatchesShown()).arg(palette->isLocked()));
        report(bar->paletteSwatchCount() == palette->colorCount(), "quickbar-palette-count",
               QStringLiteral("%1 vs %2").arg(bar->paletteSwatchCount()).arg(palette->colorCount()));
        report(bar->paletteSwatchesShown() > 0, "quickbar-palette-shown", QString::number(bar->paletteSwatchesShown()));
        if (bar->paletteSwatchCount() > 0) {
            bar->pickPaletteSwatch(0, false);
            report(provider->fgColor().toQColor() == bar->paletteSwatchColor(0).toQColor(), "quickbar-swatch-pick", QString());
        }
        palette->setLocked(false);
        const int before = bar->paletteSwatchCount();
        provider->setFGColor(KoColor(QColor(12, 34, 56), cs));
        bar->addCurrentColor();
        pump(3);
        report(bar->paletteSwatchCount() == before + 1, "quickbar-add", QString::number(bar->paletteSwatchCount()));
        int added = -1;
        for (int i = 0; i < bar->paletteSwatchCount(); ++i) if (bar->paletteSwatchColor(i).toQColor() == QColor(12, 34, 56)) added = i;
        report(added >= 0, "quickbar-add-color", QString::number(added));
        report(palette->isDirty(), "quickbar-add-marks-dirty", QString());
        if (added >= 0) {
            provider->setFGColor(KoColor(QColor(200, 100, 50), cs));
            bar->setSwatchToCurrentColor(added);
            pump(3);
            report(bar->paletteSwatchColor(added).toQColor() == QColor(200, 100, 50), "quickbar-set-to-current",
                   bar->paletteSwatchColor(added).toQColor().name());
            bar->renameSwatch(added, QStringLiteral("Giga test"));
            pump(3);
            report(bar->swatchName(added) == QStringLiteral("Giga test"), "quickbar-rename", bar->swatchName(added));
            bar->removeSwatch(added);
            pump(3);
            report(bar->paletteSwatchCount() == before, "quickbar-remove", QString::number(bar->paletteSwatchCount()));
            palette->undoStack()->undo();
            pump(3);
            report(bar->paletteSwatchCount() == before + 1, "quickbar-undo-follows", QString::number(bar->paletteSwatchCount()));
            for (int u = 0; u < 3 && palette->undoStack()->canUndo(); ++u) palette->undoStack()->undo();
            pump(3);
            report(bar->paletteSwatchCount() == before, "quickbar-undo-all", QString::number(bar->paletteSwatchCount()));
        }
    }

    // How much of the free room the bar takes (the palette row fills it with
    // empty "add" slots; Krita's spacer before the bar should get little).
    for (int width : {2000, 1700}) {
        w->resize(width, oldSize.height());
        pump(10);
        int spacer = -1;
        if (QToolBar *tb = qobject_cast<QToolBar *>(bar->parentWidget())) {
            for (QAction *a : tb->actions()) {
                if (a->objectName() == QLatin1String("expanding_spacer_1")) {
                    if (QWidget *sw = tb->widgetForAction(a)) spacer = sw->isVisible() ? sw->width() : 0;
                }
            }
        }
        info(QStringLiteral("window %1: bar visible %2 w=%3, spacer w=%4, palette shown %5 of %6")
             .arg(width).arg(bar->isVisible()).arg(bar->width()).arg(spacer)
             .arg(bar->paletteSwatchesShown()).arg(bar->paletteSwatchCount()));
        if (width == 2000) report(bar->isVisible() && spacer <= 10, "quickbar-fills-space", QStringLiteral("spacer %1").arg(spacer));
    }

    // Narrow window: the bar must stay on the bar (not in the >> overflow).
    w->resize(1500, oldSize.height());
    pump(10);
    info(QStringLiteral("narrow: bar min %1").arg(bar->minimumSizeHint().width()));
    {
        // Too little room: Qt moves it into the toolbar's >> menu like any other item.
        bool extension = false;
        if (QToolBar *tb = qobject_cast<QToolBar *>(bar->parentWidget())) {
            for (QWidget *child : tb->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
                if (QString(child->metaObject()->className()).contains(QStringLiteral("Extension")) && child->isVisible()) extension = true;
            }
        }
        report((bar->isVisible() && bar->width() > 0) || extension, "quickbar-narrow-reachable",
               QStringLiteral("visible %1 w=%2 shown=%3, >> menu %4").arg(bar->isVisible()).arg(bar->width())
               .arg(bar->paletteSwatchesShown()).arg(extension));
    }
    w->resize(oldSize);
    pump(10);

    // Non-paint tools: brushes hide, colors stay.
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaTransform/KisToolMove"));
    pump(20);
    report(bar->isVisible() && (bar->brushButtons().isEmpty() || !bar->brushButtons().first()->isVisibleTo(bar)),
           "quickbar-move-tool", QString());
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    report(!bar->brushButtons().isEmpty() && bar->brushButtons().first()->isVisibleTo(bar), "quickbar-brush-tool-again", QString());

    bar->setSectionVisible(GigaQuickBar::Brushes, false);
    pump(3);
    report(bar->brushButtons().isEmpty() || !bar->brushButtons().first()->isVisibleTo(bar), "quickbar-hide-section", QString());
    bar->setSectionVisible(GigaQuickBar::Brushes, true);
}


// Giga Sketch: brush taper (brushengine/GigaTaper.h). Paints straight strokes with the mouse and
// measures the line's thickness near the start, in the middle and near the end.
void testBrushTaper(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);

    auto pass = [&](int ms, bool waitIdle = true) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        t.restart();
        while (waitIdle && !image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        pump(5);
    };

    KisNodeSP layer = image->root()->firstChild();
    layer->paintDevice()->setDefaultPixel(KoColor::createTransparent(layer->paintDevice()->colorSpace()));
    layer->paintDevice()->clear();
    layer->setDirty();
    vm->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (vm->activeNode() != layer) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
    }
    vm->actionManager()->updateGUI();
    pass(100);

    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisTool *brush = dynamic_cast<KisTool *>(
        KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush")));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    brush->optionWidgets();
    pump(5);
    KoCanvasResourceProvider *res = canvas->resourceManager();
    res->setResource(KoCanvasResource::Size, 20.0);
    res->setResource(KoCanvasResource::Opacity, 1.0);
    pass(50);
    KisPaintOpPresetSP preset = res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    if (!preset) { report(false, "setup", QStringLiteral("no preset")); return; }
    info(QStringLiteral("preset %1 (%2), size %3").arg(preset->name()).arg(preset->paintOp().id())
             .arg(preset->settings()->paintOpSize()));

    // the Taper page is in the brush editor
    bool pageFound = false;
    for (QWidget *wd : QApplication::allWidgets()) {
        KisCategorizedListView *list = qobject_cast<KisCategorizedListView *>(wd);
        if (!list || !list->model()) continue;
        QAbstractItemModel *m = list->model();
        for (int r = 0; r < m->rowCount(); r++) {
            if (m->index(r, 0).data(Qt::DisplayRole).toString() == i18nc("brush option", "Taper")) pageFound = true;
        }
    }
    report(pageFound, "taper-editor-page", QString());

    QWidget *cw = canvas->canvasWidget();
    const QPoint c = cw->rect().center();
    auto toImage = [&](const QPointF &widgetPt) {
        return canvas->coordinatesConverter()->widgetToImage(widgetPt);
    };
    auto toWidget = [&](const QPointF &imagePt) {
        return canvas->coordinatesConverter()->imageToWidget(imagePt).toPoint();
    };
    auto thickness = [&](qreal x, qreal y) {
        int n = 0;
        for (int dy = -40; dy <= 40; dy++) {
            QColor q;
            layer->paintDevice()->pixel(qRound(x), qRound(y) + dy, &q);
            if (q.alpha() > 127) n++;
        }
        return n;
    };
    auto setTaper = [&](qreal start, qreal end) {
        preset->settings()->setProperty("GigaTaper/StartLength", start);
        preset->settings()->setProperty("GigaTaper/EndLength", end);
        preset->settings()->setProperty("GigaTaper/Size", 1.0);
        preset->settings()->setProperty("GigaTaper/Opacity", 0.0);
        preset->settings()->setProperty("GigaTaper/UsePressure", false);
        pump(5);
    };
    QObject *optObj = nullptr;
    QMetaObject::invokeMethod(brush, "gigaSmoothingOptions", Qt::DirectConnection, Q_RETURN_ARG(QObject *, optObj));
    KisSmoothingOptions *smoothing = qobject_cast<KisSmoothingOptions *>(optObj);
    if (!smoothing) { report(false, "setup", QStringLiteral("no smoothing options")); return; }
    auto setMode = [&](KisSmoothingOptions::SmoothingType type) {
        smoothing->setSmoothingType(type);
        if (type == KisSmoothingOptions::CURVE_SMOOTHING) {
            smoothing->setCurveCatchUp(true);
        }
        pump(5);
    };

    // One stroke: 300 image px long, left to right. Returns {start, middle, end} thickness.
    const QPointF centerImg = toImage(QPointF(c));
    int row = 0;
    auto stroke = [&]() {
        const qreal y = centerImg.y() - 120 + 60 * row++;
        const qreal x0 = centerImg.x() - 150, x1 = centerImg.x() + 150;
        auto send = [&](int phase, const QPoint &p) {
            QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : phase == 1 ? QEvent::MouseMove : QEvent::MouseButtonRelease,
                          p, cw->mapToGlobal(p), Qt::LeftButton, phase == 2 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            KoPointerEvent ev(&e, canvas->coordinatesConverter()->widgetToDocument(QPointF(p)));
            if (phase == 0) brush->beginPrimaryAction(&ev);
            else if (phase == 1) brush->continuePrimaryAction(&ev);
            else brush->endPrimaryAction(&ev);
        };
        const QPoint a = toWidget(QPointF(x0, y)), b = toWidget(QPointF(x1, y));
        send(0, a);
        for (int i = 1; i <= 60; ++i) {
            send(1, a + (b - a) * i / 60);
            pass(8, false);
        }
        send(2, b);
        pass(900);
        const QRect r = layer->paintDevice()->exactBounds();
        Q_UNUSED(r);
        // find where this row's paint starts and ends
        qreal first = -1, last = -1;
        for (qreal x = x0 - 30; x <= x1 + 30; x += 1) {
            if (thickness(x, y) > 0) { if (first < 0) first = x; last = x; }
        }
        return QVector<int>{thickness(first + 8, y), thickness((x0 + x1) / 2, y), thickness(last - 8, y)};
    };
    auto str = [](const QVector<int> &v) {
        return QStringLiteral("start %1, middle %2, end %3").arg(v[0]).arg(v[1]).arg(v[2]);
    };

    // 1. no taper: ends as thick as the middle (round dabs: a bit less 8 px in)
    setMode(KisSmoothingOptions::CURVE_SMOOTHING);
    setTaper(0, 0);
    QVector<int> t = stroke();
    report(t[1] >= 15 && t[0] >= t[1] - 4 && t[2] >= t[1] - 4, "taper-off", str(t));

    // 2. start taper only (3 x size = 60 px)
    setTaper(3, 0);
    t = stroke();
    report(t[0] <= t[1] / 2 && t[2] >= t[1] - 4, "taper-start", str(t));

    // 3. end taper only, Smooth Curve (held-back end, tail)
    setTaper(0, 3);
    t = stroke();
    report(t[2] <= t[1] / 2 && t[0] >= t[1] - 4, "taper-end-smooth-curve", str(t));

    // 4. both, and the stroke is one undo step
    const int undoBefore = doc->undoStack()->index();
    setTaper(3, 3);
    t = stroke();
    report(t[0] <= t[1] / 2 && t[2] <= t[1] / 2, "taper-both", str(t));
    report(doc->undoStack()->index() == undoBefore + 1, "taper-one-undo-step",
           QString::number(doc->undoStack()->index() - undoBefore));

    // 5. end taper without Smooth Curve: only the start is tapered (by design)
    setMode(KisSmoothingOptions::SIMPLE_SMOOTHING);
    t = stroke();
    report(t[0] <= t[1] / 2 && t[2] >= t[1] - 4, "taper-basic-start-only", str(t));

    // 6. settings round trip through the editor page
    GigaTaperSettings ts;
    ts.startLength = 2.5; ts.endLength = 4; ts.sizeAmount = 0.8; ts.opacityAmount = 0.3; ts.usePressure = true;
    KisPropertiesConfigurationSP cfg(new KisPropertiesConfiguration());
    ts.write(cfg.data());
    const GigaTaperSettings back = GigaTaperSettings::read(cfg.data());
    report(back.startLength == 2.5 && back.endLength == 4 && qFuzzyCompare(back.sizeAmount, 0.8)
           && qFuzzyCompare(back.opacityAmount, 0.3) && back.usePressure, "taper-settings-roundtrip", QString());
    KisPropertiesConfigurationSP empty(new KisPropertiesConfiguration());
    GigaTaperSettings().write(empty.data());
    report(!empty->hasProperty("GigaTaper/StartLength"), "taper-off-writes-nothing", QString());

    setTaper(0, 0);
    setMode(KisSmoothingOptions::CURVE_SMOOTHING);
}


// Giga Sketch: stabilizer saved with the brush (KisSmoothingOptions::gigaSetCurrentPreset).
void testBrushStabilizer(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisTool *brush = dynamic_cast<KisTool *>(KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush")));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    brush->optionWidgets();
    pump(5);
    QObject *optObj = nullptr;
    QMetaObject::invokeMethod(brush, "gigaSmoothingOptions", Qt::DirectConnection, Q_RETURN_ARG(QObject *, optObj));
    KisSmoothingOptions *o = qobject_cast<KisSmoothingOptions *>(optObj);
    if (!o) { report(false, "setup", QStringLiteral("no smoothing options")); return; }
    KoCanvasResourceProvider *res = canvas->resourceManager();
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    KisPaintOpPresetSP a = server->resource(QString(), QString(), QStringLiteral("b) Basic-5 Size Opacity"));
    KisPaintOpPresetSP b = server->resource(QString(), QString(), QStringLiteral("c) Pencil-2"));
    if (!a || !b) { report(false, "setup", QStringLiteral("presets missing")); return; }
    auto current = [&]() { return res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>(); };
    auto pick = [&](KisPaintOpPresetSP p) { vm->paintOpBox()->resourceSelected(p); pump(20); };

    // the tool's own setting: Basic
    pick(a);
    o->setSmoothingType(KisSmoothingOptions::SIMPLE_SMOOTHING);
    wait(700); // the config write is delayed 500 ms
    report(!o->gigaIsSavedWithPreset(), "brushstab-default-not-saved", QString());

    // 1. popup checkbox: brush A keeps its own stabilizer
    GigaBrushPopup::setRightClickMode(GigaBrushPopup::BrushPopup);
    GigaBrushPopup *popup = dynamic_cast<GigaBrushPopup *>(brush->popupWidget());
    if (!popup) { report(false, "setup", QStringLiteral("no brush popup")); return; }
    popup->setTool(brush);
    popup->popup(canvas->canvasWidget()->rect().center());
    pump(10);
    report(popup->smoothingSavedCheck() && popup->smoothingSavedCheck()->isVisible()
           && !popup->smoothingSavedCheck()->isChecked(), "brushstab-popup-checkbox", QString());
    popup->smoothingSavedCheck()->setChecked(true);
    pump(5);
    popup->smoothingModeCombo()->setCurrentIndex(KisSmoothingOptions::STABILIZER);
    pump(5);
    popup->dismiss();
    wait(700);
    KisPaintOpPresetSP cur = current();
    report(cur && cur->settings()->getBool("GigaStabilizer/Saved")
           && cur->settings()->getInt("GigaStabilizer/Type") == KisSmoothingOptions::STABILIZER,
           "brushstab-written-to-brush", cur ? QString::number(cur->settings()->getInt("GigaStabilizer/Type", -1)) : QString());
    report(KisConfig(true).lineSmoothingType() == KisSmoothingOptions::SIMPLE_SMOOTHING, "brushstab-tool-config-untouched",
           QString::number(KisConfig(true).lineSmoothingType()));

    // 2. brush B (no saved stabilizer): the tool's own comes back
    pick(b);
    report(o->smoothingType() == KisSmoothingOptions::SIMPLE_SMOOTHING && !o->gigaIsSavedWithPreset(),
           "brushstab-other-brush-tool-setting", QString::number(o->smoothingType()));

    // 3. back to A: its stabilizer again, Tool Options shows it
    pick(a);
    report(o->smoothingType() == KisSmoothingOptions::STABILIZER && o->gigaIsSavedWithPreset(),
           "brushstab-back-to-brush", QString::number(o->smoothingType()));
    QComboBox *toolCombo = nullptr;
    for (QWidget *ow : brush->optionWidgets()) {
        for (QComboBox *cb : ow->findChildren<QComboBox *>()) {
            if (cb->count() == 6 && cb->itemText(5).contains(QStringLiteral("Curve"))) toolCombo = cb;
        }
    }
    report(!toolCombo || toolCombo->currentIndex() == KisSmoothingOptions::STABILIZER, "brushstab-tooloptions",
           toolCombo ? QString::number(toolCombo->currentIndex()) : QStringLiteral("no combo found"));

    // 4. edits while A is current go to A, not to the tool
    o->setCurveAmount(0.9);
    wait(700);
    report(qAbs(current()->settings()->getDouble("GigaStabilizer/CurveAmount") - 0.9) < 1e-6
           && qAbs(KisConfig(true).readEntry<qreal>("GigaCurveSmoothingAmount", 0.5) - 0.9) > 1e-6,
           "brushstab-edits-go-to-brush", QStringLiteral("brush %1, config %2, bound %3")
               .arg(current()->settings()->getDouble("GigaStabilizer/CurveAmount", -1))
               .arg(KisConfig(true).readEntry<qreal>("GigaCurveSmoothingAmount", -1)).arg(o->gigaIsSavedWithPreset()));

    // 4b. a change in the brush editor rewrites the preset from its pages: the saved stabilizer stays
    QMetaObject::invokeMethod(vm->paintOpBox(), "slotGuiChangedCurrentPreset", Qt::DirectConnection);
    pump(5);
    report(current()->settings()->getBool("GigaStabilizer/Saved", false)
           && current()->settings()->getInt("GigaStabilizer/Type", -1) == KisSmoothingOptions::STABILIZER,
           "brushstab-survives-editor-change", QString());

    // 5. unchecking: A forgets it, the tool's own comes back
    popup->popup(canvas->canvasWidget()->rect().center());
    pump(10);
    report(popup->smoothingSavedCheck()->isChecked(), "brushstab-popup-shows-saved", QString());
    popup->smoothingSavedCheck()->setChecked(false);
    pump(5);
    popup->dismiss();
    pump(5);
    report(!current()->settings()->getBool("GigaStabilizer/Saved", false)
           && o->smoothingType() == KisSmoothingOptions::SIMPLE_SMOOTHING, "brushstab-unsave",
           QString::number(o->smoothingType()));
}


// Giga Sketch: moving grain (KisTextureOptionData::gigaGrainMode). Fixed to the canvas, two dabs
// at different places show different parts of the pattern; moving with the stroke, they get the
// same part (identical pixels).
void testMovingGrain(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    KisImageSP image = doc->image();
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto pass = [&](int ms, bool waitIdle = true) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
        t.restart();
        while (waitIdle && !image->isIdle() && t.elapsed() < 5000) { pump(1); QThread::msleep(5); }
        pump(5);
    };
    KisNodeSP layer = image->root()->firstChild();
    layer->paintDevice()->setDefaultPixel(KoColor::createTransparent(layer->paintDevice()->colorSpace()));
    layer->paintDevice()->clear();
    layer->setDirty();
    vm->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (vm->activeNode() != layer) {
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
    }
    pass(100);

    // a bundled pixel brush with a pattern
    KisPaintOpPresetSP textured;
    KisResourceModel model(ResourceType::PaintOpPresets);
    for (int r = 0; r < model.rowCount() && !textured; r++) {
        KisPaintOpPresetSP p = model.resourceForIndex(model.index(r, 0)).dynamicCast<KisPaintOpPreset>();
        if (p && p->paintOp().id() == QLatin1String("paintbrush") && p->settings()->getBool("Texture/Pattern/Enabled")) textured = p;
    }
    if (!textured) { report(false, "setup", QStringLiteral("no textured preset")); return; }
    // a plain round brush with that preset's pattern (the bundled textured brushes have
    // fades and wet edges that hide what this test looks at)
    KisPaintOpPresetSP plain = KisResourceServerProvider::instance()->paintOpPresetServer()
                                   ->resource(QString(), QString(), QStringLiteral("b) Basic-5 Size Opacity"));
    if (plain) {
        Q_FOREACH (const QString &key, textured->settings()->getPropertiesKeys()) {
            if (key.startsWith(QLatin1String("Texture/"))) plain->settings()->setProperty(key, textured->settings()->getProperty(key));
        }
        textured = plain;
    }
    vm->paintOpBox()->resourceSelected(textured);
    pump(20);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisTool *brush = dynamic_cast<KisTool *>(KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush")));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    KoCanvasResourceProvider *res = canvas->resourceManager();
    KisPaintOpPresetSP preset = res->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    preset->settings()->setPaintOpSize(40.0);
    res->setResource(KoCanvasResource::Opacity, 1.0);
    pass(50);
    info(QStringLiteral("preset %1, texture mode %2").arg(preset->name())
             .arg(preset->settings()->getInt("Texture/Pattern/TexturingMode")));

    QWidget *cw = canvas->canvasWidget();
    const QPointF centerImg = canvas->coordinatesConverter()->widgetToImage(QPointF(cw->rect().center()));
    auto toWidget = [&](const QPointF &imagePt) { return canvas->coordinatesConverter()->imageToWidget(imagePt).toPoint(); };
    auto setGrain = [&](int mode, qreal movement) {
        preset->settings()->setProperty("Texture/Pattern/GigaGrainMode", mode);
        preset->settings()->setProperty("Texture/Pattern/GigaGrainMovement", movement);
        pump(5);
    };

    // Two taps at different places: moving grain gives both dabs the same part of the
    // pattern (identical pixels), fixed grain shows different parts of it.
    auto tapPair = [&](int idx) {
        const QPointF p1(centerImg.x() - 200 + 0.5, centerImg.y() - 170 - 60 * idx + 0.5);
        const QPointF p2 = p1 + QPointF(137, 0);
        auto tap = [&](const QPointF &img) {
            const QPoint wp = toWidget(img);
            const QPointF doc = canvas->coordinatesConverter()->imageToDocument(img);
            for (int phase = 0; phase < 2; phase++) {
                QMouseEvent e(phase == 0 ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease, wp, cw->mapToGlobal(wp),
                              Qt::LeftButton, phase == 1 ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
                QSpontaneKeyEvent::setSpontaneous(&e);
                KoPointerEvent ev(&e, doc);
                if (phase == 0) brush->beginPrimaryAction(&ev); else brush->endPrimaryAction(&ev);
            }
            pass(300);
        };
        tap(p1);
        tap(p2);
        int diff = 0, painted = 0;
        for (int dy = -15; dy <= 15; dy++) for (int dx = -15; dx <= 15; dx++) {
            QColor a, b;
            layer->paintDevice()->pixel(int(p1.x()) + dx, int(p1.y()) + dy, &a);
            layer->paintDevice()->pixel(int(p2.x()) + dx, int(p2.y()) + dy, &b);
            diff += qAbs(a.alpha() - b.alpha());
            if (a.alpha() > 0) painted++;
        }
        return QPair<int, int>(diff, painted);
    };
    setGrain(0, 0.5);
    const QPair<int, int> fixedTaps = tapPair(0);
    setGrain(1, 0.0);
    const QPair<int, int> movingTaps = tapPair(1);
    const QString tapDetail = QStringLiteral("fixed diff %1 (%2 px), moving diff %3 (%4 px)")
                                  .arg(fixedTaps.first).arg(fixedTaps.second).arg(movingTaps.first).arg(movingTaps.second);
    report(fixedTaps.second > 50 && fixedTaps.first > 200, "grain-fixed-taps-differ", tapDetail);
    report(movingTaps.second > 50 && movingTaps.first < fixedTaps.first / 4, "grain-moving-taps-same", tapDetail);

    setGrain(0, 0.5);
}


// Giga Sketch: undo/redo in the brush editor (GigaPresetEditorUndo).
void testEditorUndo(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    QWidget *editor = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (wd->objectName() == QLatin1String("KisPaintOpPresetsEditor")) editor = wd;
    }
    GigaPresetEditorUndo *undo = editor ? editor->findChild<GigaPresetEditorUndo *>() : nullptr;
    report(undo && undo->undoButton() && undo->redoButton(), "editorundo-buttons", QString());
    if (!undo) return;

    KisPaintOpPresetSP preset = KisResourceServerProvider::instance()->paintOpPresetServer()
                                    ->resource(QString(), QString(), QStringLiteral("c) Pencil-2"));
    if (!preset) { report(false, "setup", QStringLiteral("no preset")); return; }
    vm->paintOpBox()->resourceSelected(preset);
    pump(20);
    KisPaintOpPresetSP cur = view->canvasBase()->resourceManager()->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    const qreal original = cur->settings()->paintOpSize();
    const bool wasDirty = cur->isDirty();
    report(!undo->canUndo(), "editorundo-empty-at-start", QString());

    cur->settings()->setPaintOpSize(33);
    wait(600);
    report(undo->undoCount() == 1, "editorundo-one-step", QString::number(undo->undoCount()));
    // a quick burst (slider drag) is one step
    cur->settings()->setPaintOpSize(44);
    wait(100);
    cur->settings()->setPaintOpSize(55);
    wait(600);
    report(undo->undoCount() == 2, "editorundo-burst-is-one-step", QString::number(undo->undoCount()));

    undo->undo();
    pump(10);
    report(qRound(cur->settings()->paintOpSize()) == 33, "editorundo-undo", QString::number(cur->settings()->paintOpSize()));
    undo->undo();
    pump(10);
    report(qAbs(cur->settings()->paintOpSize() - original) < 0.01 && cur->isDirty() == wasDirty, "editorundo-undo-to-start-clean",
           QStringLiteral("size %1 (was %2), dirty %3 (was %4)").arg(cur->settings()->paintOpSize()).arg(original)
               .arg(cur->isDirty()).arg(wasDirty));
    report(!undo->canUndo() && undo->canRedo(), "editorundo-stacks", QString());
    undo->redo();
    pump(10);
    report(qRound(cur->settings()->paintOpSize()) == 33 && cur->isDirty(), "editorundo-redo",
           QString::number(cur->settings()->paintOpSize()));

    // Ctrl+Z while the editor has the keyboard: the brush, not the canvas
    const bool shown = editor->isVisible();
    QWidget *editorWindow = editor->window();
    if (!shown) { editorWindow->show(); editor->show(); }
    pump(5);
    info(QStringLiteral("editor visible %1, window %2").arg(editor->isVisible()).arg(editorWindow->metaObject()->className()));
    const int canvasUndoIndex = doc->undoStack()->index();
    QKeyEvent ov(QEvent::ShortcutOverride, Qt::Key_Z, Qt::ControlModifier);
    QApplication::sendEvent(editor, &ov);
    QKeyEvent press(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
    QApplication::sendEvent(editor, &press);
    pump(10);
    report(ov.isAccepted() && qAbs(cur->settings()->paintOpSize() - original) < 0.01 && doc->undoStack()->index() == canvasUndoIndex,
           "editorundo-ctrl-z", QString::number(cur->settings()->paintOpSize()));
    if (!shown) editorWindow->hide();

    // another brush: a fresh history
    KisPaintOpPresetSP other = KisResourceServerProvider::instance()->paintOpPresetServer()
                                   ->resource(QString(), QString(), QStringLiteral("b) Basic-5 Size Opacity"));
    if (other) {
        vm->paintOpBox()->resourceSelected(other);
        pump(20);
        report(!undo->canUndo() && !undo->canRedo(), "editorundo-new-brush-new-history", QString());
    }
}


// Giga Sketch: clearer saving in the brush editor (GigaSavedPresets, badge, Compare, Reset this
// section, asking before overwriting a bundled brush).
void testBrushSave(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    QWidget *editor = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (wd->objectName() == QLatin1String("KisPaintOpPresetsEditor")) editor = wd;
    }
    if (!editor) { report(false, "setup", QStringLiteral("no brush editor")); return; }
    QWidget *editorWindow = editor->window();
    editorWindow->show();
    pump(10);

    KisPaintOpPresetSP preset = KisResourceServerProvider::instance()->paintOpPresetServer()
                                    ->resource(QString(), QString(), QStringLiteral("c) Pencil-2"));
    if (!preset) { report(false, "setup", QStringLiteral("no preset")); return; }
    vm->paintOpBox()->resourceSelected(preset);
    pump(20);
    KisPaintOpPresetSP cur = view->canvasBase()->resourceManager()->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    info(QStringLiteral("storage '%1'").arg(cur->storageLocation()));
    report(GigaSavedPresets::isBundled(cur), "brushsave-bundled-detected", cur->storageLocation());
    report(!GigaSavedPresets::saved(cur).isEmpty(), "brushsave-saved-state-known", QString());
    const qreal original = cur->settings()->paintOpSize();

    // change it: badge in words + Compare
    cur->settings()->setPaintOpSize(original + 17);
    wait(300);
    QMetaObject::invokeMethod(editor, "slotUpdatePresetSettings", Qt::DirectConnection);
    pump(5);
    QPushButton *badge = nullptr;
    for (QPushButton *b : editor->findChildren<QPushButton *>()) if (b->objectName() == QLatin1String("dirtyPresetIndicatorButton")) badge = b;
    QToolButton *compare = editor->findChild<QToolButton *>(QStringLiteral("GigaBrushEditorCompare"));
    report(badge && badge->isVisibleTo(editor) && QString(badge->text()).remove(QLatin1Char('&')) == i18nc("brush editor badge", "Unsaved changes"),
           "brushsave-badge", badge ? badge->text() : QStringLiteral("none"));
    report(compare && compare->isVisibleTo(editor), "brushsave-compare-shown", QString());

    // holding Compare shows the saved brush, the preset keeps the change
    QMetaObject::invokeMethod(editor, "gigaShowSaved", Qt::DirectConnection, Q_ARG(bool, true));
    pump(5);
    const bool badgeSays = badge && QString(badge->text()).remove(QLatin1Char('&')) != i18nc("brush editor badge", "Unsaved changes");
    QMetaObject::invokeMethod(editor, "gigaShowSaved", Qt::DirectConnection, Q_ARG(bool, false));
    wait(400);
    report(badgeSays && qAbs(cur->settings()->paintOpSize() - (original + 17)) < 0.01 && cur->isDirty(),
           "brushsave-compare-keeps-changes", QString::number(cur->settings()->paintOpSize()));

    // Reset this section (the brush tip page holds the size)
    KisCategorizedListView *list = nullptr;
    for (KisCategorizedListView *l : editor->findChildren<KisCategorizedListView *>()) if (l->isVisibleTo(editor)) list = l;
    QModelIndex tipIndex;
    if (list) {
        for (int r = 0; r < list->model()->rowCount(); r++) {
            const QModelIndex i = list->model()->index(r, 0);
            // the first one; Masked Brush has a "Brush Tip" page too
            if (!tipIndex.isValid() && i.data(Qt::DisplayRole).toString() == i18n("Brush Tip")) tipIndex = i;
        }
    }
    {
        const GigaSavedPresets::Snapshot sv = GigaSavedPresets::saved(cur);
        const QMap<QString, QVariant> now = cur->settings()->getProperties();
        QStringList diff;
        for (auto it = now.constBegin(); it != now.constEnd(); ++it) if (sv.value(it.key()) != it.value()) diff << it.key();
        info(QStringLiteral("changed keys: %1; list %2, tip %3").arg(diff.join(QStringLiteral(", "))).arg(list != nullptr).arg(tipIndex.isValid()));
    }
    if (tipIndex.isValid()) {
        Q_EMIT list->gigaResetSectionTriggered(tipIndex);
        wait(600);
        report(qAbs(cur->settings()->paintOpSize() - original) < 0.01, "brushsave-reset-section",
               QStringLiteral("size %1, saved %2").arg(cur->settings()->paintOpSize()).arg(original));
    } else {
        report(false, "brushsave-reset-section", QStringLiteral("no Brush Tip page"));
    }

    // Save on a bundled brush asks; Cancel keeps it unsaved
    cur->settings()->setPaintOpSize(original + 5);
    wait(200);
    GigaSavedPresets::testAnswer() = 0;
    QMetaObject::invokeMethod(editor, "slotSaveBrushPreset", Qt::DirectConnection);
    pump(5);
    GigaSavedPresets::testAnswer() = -1;
    report(cur->isDirty() && qAbs(cur->settings()->paintOpSize() - (original + 5)) < 0.01, "brushsave-overwrite-cancel", QString());
    editorWindow->hide();
}


// Giga Sketch: live pen pressure on the brush editor's pressure curves (GigaPenPressure,
// KisCurveWidget::setGigaShowPenInput).
void testPressureDot(KisMainWindow *w)
{
    Q_UNUSED(w);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    // 1. throttled: many reports, few signals, the last value wins
    int count = 0;
    qreal lastMapped = -1;
    QMetaObject::Connection c = QObject::connect(GigaPenPressure::instance(), &GigaPenPressure::sigPressure,
                                                 [&](qreal, qreal mapped) { count++; lastMapped = mapped; });
    QElapsedTimer t;
    t.start();
    for (int i = 0; i <= 100; i++) { GigaPenPressure::report(i / 100.0, i / 200.0); if (i % 10 == 0) pump(1); }
    const qint64 took = t.elapsed();
    wait(100);
    QObject::disconnect(c);
    report(count >= 1 && count <= 2 + int(took / 30), "pressuredot-throttled", QStringLiteral("%1 signals in %2 ms").arg(count).arg(took));
    report(qAbs(lastMapped - 0.5) < 1e-9, "pressuredot-last-value", QString::number(lastMapped));

    // 2. the dot is drawn on the curve at the pen's (mapped) pressure
    KisCurveWidget curve;
    curve.resize(200, 200);
    curve.show();
    curve.setGigaShowPenInput(true);
    pump(5);
    GigaPenPressure::report(0.3, 0.6);
    wait(80);
    const QImage img = curve.grab().toImage();
    const QColor accent = QApplication::palette().color(QPalette::Highlight);
    const int w1 = curve.width() - 1, h1 = curve.height() - 1;
    const QPoint dot(qRound(0.6 * w1), qRound(h1 - 0.6 * h1)); // default curve: a straight line
    const QColor at = img.pixelColor(dot.x() * img.width() / curve.width(), dot.y() * img.height() / curve.height());
    const bool near = qAbs(at.red() - accent.red()) < 40 && qAbs(at.green() - accent.green()) < 40 && qAbs(at.blue() - accent.blue()) < 40;
    report(near, "pressuredot-drawn", QStringLiteral("pixel %1, accent %2").arg(at.name()).arg(accent.name()));
    curve.setGigaShowPenInput(false);
    report(!curve.gigaShowsPenInput(), "pressuredot-off", QString());

    // 3. the brush editor's Size page (Pressure sensor) shows it
    bool editorHasDot = false;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (KisCurveWidget *cw = qobject_cast<KisCurveWidget *>(wd)) {
            if (cw->gigaShowsPenInput() && cw != &curve) editorHasDot = true;
        }
    }
    report(editorHasDot, "pressuredot-editor-pressure-curve", QString());
}


// Giga Sketch: the scratchpad repeats the last test stroke after a brush change (GigaScratchReplay).
void testScratchReplay(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(4); } };

    QWidget *editor = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (wd->objectName() == QLatin1String("KisPaintOpPresetsEditor")) editor = wd;
    }
    KisScratchPad *pad = editor ? editor->findChild<KisScratchPad *>() : nullptr;
    GigaScratchReplay *replay = pad ? pad->findChild<GigaScratchReplay *>() : nullptr;
    if (!pad || !replay) { report(false, "setup", QStringLiteral("no scratchpad / replay")); return; }
    QWidget *editorWindow = editor->window();
    editorWindow->show();
    pump(10);
    report(replay->toggleButton() && replay->toggleButton()->isVisibleTo(pad), "testpad-toggle", QString());
    replay->setEnabled(true);

    KisPaintOpPresetSP preset = KisResourceServerProvider::instance()->paintOpPresetServer()
                                    ->resource(QString(), QString(), QStringLiteral("b) Basic-5 Size Opacity"));
    if (!preset) { report(false, "setup", QStringLiteral("no preset")); return; }
    vm->paintOpBox()->resourceSelected(preset);
    pump(20);
    KisPaintOpPresetSP cur = view->canvasBase()->resourceManager()->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    cur->settings()->setPaintOpSize(24);
    wait(400);
    pad->fillDefault();
    pump(5);

    // draw a horizontal line across the pad (widget coordinates -> pad events)
    const int y = pad->height() / 2;
    const int x0 = pad->width() / 5, x1 = pad->width() * 4 / 5;
    auto ev = [&](QEvent::Type type, const QPoint &p, Qt::MouseButtons buttons) {
        QMouseEvent me(type, p, pad->mapToGlobal(p), Qt::LeftButton, buttons, Qt::NoModifier);
        KoPointerEvent kev(&me, pad->gigaWidgetToDocumentForTests().map(QPointF(p)));
        if (type == QEvent::MouseButtonPress) pad->pointerPress(&kev);
        else if (type == QEvent::MouseButtonRelease) pad->pointerRelease(&kev);
        else pad->pointerMove(&kev);
    };
    ev(QEvent::MouseButtonPress, QPoint(x0, y), Qt::LeftButton);
    for (int i = 1; i <= 30; i++) { ev(QEvent::MouseMove, QPoint(x0 + (x1 - x0) * i / 30, y), Qt::LeftButton); wait(8); }
    ev(QEvent::MouseButtonRelease, QPoint(x1, y), Qt::NoButton);
    wait(400);
    report(replay->recordedEvents() > 10, "testpad-recorded", QString::number(replay->recordedEvents()));

    auto thickness = [&]() {
        // count painted rows at the middle of the line, in the pad's image
        KisPaintDeviceSP d = pad->gigaPaintDeviceForTests();
        const QPointF mid = pad->gigaWidgetToDocumentForTests().map(QPointF((x0 + x1) / 2, y));
        const QPoint m = mid.toPoint();
        int n = 0;
        const QColor bg(Qt::white);
        for (int dy = -60; dy <= 60; dy++) {
            QColor q;
            d->pixel(m.x(), m.y() + dy, &q);
            if (qAbs(q.red() - bg.red()) + qAbs(q.green() - bg.green()) + qAbs(q.blue() - bg.blue()) > 120) n++;
        }
        return n;
    };
    const int thick = thickness();

    // a smaller brush: the pad goes back to before the stroke and paints it again, thinner
    // (only possible if the thick one was taken away first)
    cur->settings()->setPaintOpSize(6);
    wait(150 + 700);
    while (replay->isReplaying()) wait(20);
    wait(300);
    const int thin = thickness();
    report(thick >= 10 && thin >= 2 && thin * 2 <= thick, "testpad-replays-with-new-size",
           QStringLiteral("before %1, after %2").arg(thick).arg(thin));

    // regression (user report 2026-11-28: "Waiting for the action to complete" hung): brush
    // changes while a replay runs, and clearing the pad mid-replay, never block or hang
    {
        QElapsedTimer total;
        total.start();
        qint64 longest = 0;
        for (int i = 0; i < 12; i++) {
            cur->settings()->setPaintOpSize(i % 2 ? 20 : 8);
            QElapsedTimer one;
            one.start();
            wait(i == 6 ? 0 : 160); // lets replays start, then interrupts them
            if (i == 6) { replay->replayNow(); pad->fillDefault(); }
            longest = qMax(longest, one.elapsed());
        }
        QElapsedTimer settle;
        settle.start();
        while ((replay->isReplaying() || !doc) && settle.elapsed() < 5000) wait(20);
        bool dialog = false;
        for (QWidget *tl : QApplication::topLevelWidgets()) {
            if (tl->isVisible() && tl->metaObject()->className() == QByteArray("KisAsyncActionFeedback")) dialog = true;
        }
        report(!replay->isReplaying() && longest < 1500 && !dialog, "testpad-no-hang-on-quick-changes",
               QStringLiteral("longest step %1 ms, settled after %2 ms, total %3 ms").arg(longest).arg(settle.elapsed()).arg(total.elapsed()));
        wait(600);
        while (replay->isReplaying()) wait(20);
    }

    // replay off: a change leaves the pad alone
    // regression (user report 2026-11-28, 2nd): drawing on the pad while a replay plays
    {
        cur->settings()->setPaintOpSize(12);
        QElapsedTimer t;
        t.start();
        while (!replay->isReplaying() && t.elapsed() < 2000) wait(5);
        const bool wasReplaying = replay->isReplaying();
        wait(60); // mid-replay
        QElapsedTimer one;
        one.start();
        const int y2 = y + 30;
        ev(QEvent::MouseButtonPress, QPoint(x0, y2), Qt::LeftButton);
        for (int i = 1; i <= 15; i++) { ev(QEvent::MouseMove, QPoint(x0 + (x1 - x0) * i / 15, y2), Qt::LeftButton); wait(8); }
        ev(QEvent::MouseButtonRelease, QPoint(x1, y2), Qt::NoButton);
        const qint64 took = one.elapsed();
        wait(400);
        // the pad must not be stuck: a fill (Krita's waiting lock) finishes quickly
        QElapsedTimer f;
        f.start();
        pad->fillDefault();
        const qint64 fillTook = f.elapsed();
        report(wasReplaying && !replay->isReplaying() && replay->recordedEvents() >= 10 && took < 1500 && fillTook < 1500,
               "testpad-draw-during-replay",
               QStringLiteral("was replaying %1, recorded %2, stroke %3 ms, fill %4 ms").arg(wasReplaying)
                   .arg(replay->recordedEvents()).arg(took).arg(fillTook));
        wait(600);
        while (replay->isReplaying()) wait(20);
    }

    const int beforeOff = thickness();
    replay->setEnabled(false);
    cur->settings()->setPaintOpSize(beforeOff > 12 ? 6 : 24);
    wait(900);
    report(!replay->isReplaying() && thickness() == beforeOff, "testpad-off",
           QStringLiteral("%1 (was %2)").arg(thickness()).arg(beforeOff));
    replay->setEnabled(true);
    editorWindow->hide();
}


// Giga Sketch: sample strokes in the right-click brush popup's list (KisPresetDelegate stroke rows).
void testPopupStrokes(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KoToolBase *brush = KoToolManager::instance()->toolById(canvas, QStringLiteral("KritaShape/KisToolBrush"));
    if (!brush) { report(false, "setup", QStringLiteral("no brush tool")); return; }
    GigaBrushPopup::setRightClickMode(GigaBrushPopup::BrushPopup);
    GigaBrushPopup *popup = dynamic_cast<GigaBrushPopup *>(brush->popupWidget());
    if (!popup) { report(false, "setup", QStringLiteral("no brush popup")); return; }
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };
    const int globalModeBefore = KisConfig(true).presetChooserViewMode();
    view->viewManager()->inputManager()->registerPopupWidget(popup);
    popup->popup(canvas->canvasWidget()->rect().center());
    pump(10);

    KisPaintOpPresetsChooserPopup *list = popup->findChild<KisPaintOpPresetsChooserPopup *>();
    KisPresetChooser *chooser = list ? list->findChild<KisPresetChooser *>() : nullptr;
    report(list && list->gigaDisplayMode() == 2, "popupstrokes-default-mode", list ? QString::number(list->gigaDisplayMode()) : QString());
    report(chooser && chooser->gigaStrokeRows(), "popupstrokes-rows-on", QString());
    if (!chooser) return;
    QAbstractItemView *itemView = chooser->itemChooser()->itemView();
    report(itemView && itemView->model() && itemView->model()->rowCount() > 0, "popupstrokes-has-brushes", QString());
    if (!itemView || !itemView->model() || itemView->model()->rowCount() == 0) return;

    // Wait for the first row's stroke, then look at the row's pixels.
    const QModelIndex first = itemView->model()->index(0, 0);
    const int id = first.data(Qt::UserRole + KisAbstractResourceModel::Id).toInt();
    const QString md5 = first.data(Qt::UserRole + KisAbstractResourceModel::MD5).toString();
    QElapsedTimer t;
    t.start();
    QImage stroke = GigaPresetStrokeThumbnails::instance()->thumbnail(id, md5);
    while (stroke.isNull() && t.elapsed() < 10000) { wait(50); stroke = GigaPresetStrokeThumbnails::instance()->thumbnail(id, md5); }
    report(!stroke.isNull(), "popupstrokes-thumbnail-made", QString::number(t.elapsed()));
    itemView->scrollToTop();
    itemView->viewport()->update();
    pump(10);
    const QRect row = itemView->visualRect(first);
    const QImage shot = itemView->viewport()->grab(row).toImage();
    // The stroke sits under the name, right of the icon: count pixels that differ from the row's background.
    const QColor bg = shot.pixelColor(shot.width() - 3, shot.height() - 3);
    int ink = 0;
    for (int y = shot.height() / 2; y < shot.height() - 2; ++y) {
        for (int x = row.height() + 10; x < shot.width() - 4; ++x) {
            const QColor c = shot.pixelColor(x, y);
            if (qAbs(c.red() - bg.red()) + qAbs(c.green() - bg.green()) + qAbs(c.blue() - bg.blue()) > 60) ++ink;
        }
    }
    report(ink > 40, "popupstrokes-stroke-drawn", QStringLiteral("%1 ink pixels in %2x%3").arg(ink).arg(row.width()).arg(row.height()));

    list->gigaSetDisplayMode(0);
    pump(5);
    report(!chooser->gigaStrokeRows() && KisConfig(true).readEntry<int>("gigaBrushPopupDisplay", 2) == 0,
           "popupstrokes-thumbnails", QString());
    report(KisConfig(true).presetChooserViewMode() == globalModeBefore, "popupstrokes-panel-setting-untouched", QString());
    list->gigaSetDisplayMode(2);
    pump(5);
    popup->dismiss();
    pump(5);
}

// Giga Sketch: finding things in the brush editor: option search, page descriptions, sample
// strokes in the brush list (GigaPresetStrokeThumbnails), size range per brush.
void testBrushFind(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    QWidget *editor = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (wd->objectName() == QLatin1String("KisPaintOpPresetsEditor")) editor = wd;
    }
    if (!editor) { report(false, "setup", QStringLiteral("no editor")); return; }
    QWidget *editorWindow = editor->window();
    editorWindow->show();
    KisPaintOpPresetSP preset = KisResourceServerProvider::instance()->paintOpPresetServer()
                                    ->resource(QString(), QString(), QStringLiteral("b) Basic-5 Size Opacity"));
    if (!preset) { report(false, "setup", QStringLiteral("no preset")); return; }
    vm->paintOpBox()->resourceSelected(preset);
    pump(20);

    // 1. search
    QLineEdit *search = nullptr;
    for (QLineEdit *e : editor->findChildren<QLineEdit *>(QStringLiteral("GigaBrushOptionSearch"))) if (e->isVisibleTo(editor)) search = e;
    KisCategorizedListView *list = nullptr;
    for (KisCategorizedListView *l : editor->findChildren<KisCategorizedListView *>()) if (l->isVisibleTo(editor)) list = l;
    report(search && list, "brushfind-search-box", QString());
    if (search && list) {
        auto visibleOptions = [&]() {
            QStringList v;
            for (int r = 0; r < list->model()->rowCount(); r++) {
                const QModelIndex i = list->model()->index(r, 0);
                if (!list->isRowHidden(r) && !i.data(__CategorizedListModelBase::IsHeaderRole).toBool()) v << i.data().toString();
            }
            return v;
        };
        const int all = visibleOptions().size();
        search->setText(QStringLiteral("grain"));
        pump(5);
        const QStringList grain = visibleOptions();
        report(grain.contains(i18n("Pattern")) && grain.size() < all, "brushfind-keyword", grain.join(QStringLiteral(", ")));
        search->setText(QStringLiteral("dual"));
        pump(5);
        const QStringList dual = visibleOptions();
        report(!dual.isEmpty() && dual.size() < all, "brushfind-dual-finds-masked-brush", dual.join(QStringLiteral(", ")));
        search->clear();
        pump(5);
        report(visibleOptions().size() == all, "brushfind-clear-shows-all", QString::number(visibleOptions().size()));

        // 2. description above the page
        QLabel *desc = editor->findChild<QLabel *>(QStringLiteral("GigaBrushOptionDescription"));
        for (QLabel *l : editor->findChildren<QLabel *>(QStringLiteral("GigaBrushOptionDescription"))) if (l->isVisibleTo(editor) || l->parentWidget()->isVisibleTo(editor)) desc = l;
        for (int r = 0; r < list->model()->rowCount(); r++) {
            const QModelIndex i = list->model()->index(r, 0);
            if (i.data().toString() == i18n("Size")) { list->setCurrentIndex(i); Q_EMIT list->clicked(i); break; }
        }
        pump(5);
        report(desc && !desc->text().isEmpty() && desc->isVisibleTo(editor), "brushfind-description", desc ? desc->text() : QString());
    }

    // 3. a sample stroke for the brush list
    KisResourceModel model(ResourceType::PaintOpPresets);
    const QModelIndex idx = model.indexForResourceId(preset->resourceId());
    const QString md5 = idx.data(Qt::UserRole + KisAbstractResourceModel::MD5).toString();
    QImage stroke = GigaPresetStrokeThumbnails::instance()->thumbnail(preset->resourceId(), md5);
    QElapsedTimer t;
    t.start();
    while (stroke.isNull() && t.elapsed() < 10000) { wait(50); stroke = GigaPresetStrokeThumbnails::instance()->thumbnail(preset->resourceId(), md5); }
    int painted = 0;
    for (int y = 0; y < stroke.height(); y += 2) for (int x = 0; x < stroke.width(); x += 2) if (qAlpha(stroke.pixel(x, y)) > 64) painted++;
    report(!stroke.isNull() && painted > 50, "brushfind-stroke-thumbnail",
           QStringLiteral("%1x%2, %3 painted samples, %4 ms").arg(stroke.width()).arg(stroke.height()).arg(painted).arg(t.elapsed()));
    report(!QDir(GigaPresetStrokeThumbnails::instance()->cacheDir()).entryList(QStringList() << QStringLiteral("*.png")).isEmpty(),
           "brushfind-stroke-cached-on-disk", GigaPresetStrokeThumbnails::instance()->cacheDir());

    // 4. size range per brush: the options bar slider follows
    KisPaintOpPresetSP cur = view->canvasBase()->resourceManager()->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
    cur->settings()->setProperty("GigaSizeRange/Min", 2.0);
    cur->settings()->setProperty("GigaSizeRange/Max", 40.0);
    wait(300);
    KisDoubleSliderSpinBox *sizeSlider = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        // the options bar's size sliders (the brush popup's is made on first use)
        if (QLatin1String(wd->metaObject()->className()) == QLatin1String("GigaBrushSizeSpinBox")
                && !wd->window()->inherits("GigaBrushPopup")) sizeSlider = static_cast<KisDoubleSliderSpinBox *>(wd);
    }
    report(sizeSlider && qAbs(sizeSlider->maximum() - 40.0) < 0.01 && qAbs(sizeSlider->minimum() - 2.0) < 0.01,
           "brushfind-size-range", sizeSlider ? QStringLiteral("%1..%2").arg(sizeSlider->minimum()).arg(sizeSlider->maximum()) : QStringLiteral("no slider"));
    cur->settings()->setProperty("GigaSizeRange/Min", 0.0);
    cur->settings()->setProperty("GigaSizeRange/Max", 0.0);
    wait(300);
    report(sizeSlider && sizeSlider->maximum() > 100, "brushfind-size-range-off", sizeSlider ? QString::number(sizeSlider->maximum()) : QString());
    editorWindow->hide();
}


// Giga Sketch: the brush editor as a panel (GigaBrushEditorDock).
void testBrushEditorPanel(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    KisViewManager *vm = view->viewManager();
    w->setActiveView(view);
    vm->setCurrentView(view);
    pump(10);
    auto wait = [](int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) { pump(1); QThread::msleep(5); } };

    GigaBrushEditorDock *dock = w->findChild<GigaBrushEditorDock *>();
    QWidget *editor = nullptr;
    for (QWidget *wd : QApplication::allWidgets()) {
        if (wd->objectName() == QLatin1String("KisPaintOpPresetsEditor")) editor = wd;
    }
    report(dock && editor, "brusheditorpanel-exists", QString());
    if (!dock || !editor) return;
    report(dock->isHidden() && !dock->hostsEditor(), "brusheditorpanel-hidden-by-default", QString());
    KisPaintopBox *box = vm->paintOpBox();

    // open the panel: the editor moves in
    dock->show();
    wait(100);
    report(dock->hostsEditor() && editor->window() == w && editor->isVisible(), "brusheditorpanel-hosts-editor",
           QStringLiteral("window %1").arg(editor->window()->metaObject()->className()));

    // the toolbar button / shortcut brings the panel forward, no empty popup
    QMetaObject::invokeMethod(box, "togglePresetEditor", Qt::DirectConnection);
    wait(50);
    bool emptyPopup = false;
    for (QWidget *tl : QApplication::topLevelWidgets()) {
        if (tl->isVisible() && tl->inherits("KisPopupButtonFrame")) emptyPopup = true;
    }
    report(!emptyPopup && dock->isVisible() && editor->isVisible(), "brusheditorpanel-button-raises-panel", QString());

    // floating keeps it inside
    dock->setFloating(true);
    wait(100);
    report(dock->hostsEditor() && editor->isVisible(), "brusheditorpanel-floating", QString());
    dock->setFloating(false);
    wait(50);

    // close the panel: back to the popup
    dock->close();
    wait(100);
    report(!dock->hostsEditor() && editor->window() != w, "brusheditorpanel-closed-back-to-popup",
           QStringLiteral("window %1").arg(editor->window()->metaObject()->className()));
    QMetaObject::invokeMethod(box, "togglePresetEditor", Qt::DirectConnection);
    wait(100);
    report(editor->isVisible(), "brusheditorpanel-popup-works-again", QString());
    QMetaObject::invokeMethod(box, "togglePresetEditor", Qt::DirectConnection);
    wait(50);
}

// Sketch layers (feature/sketch-layers): Layer > Sketch Layer flags the active
// paint layer (undoable), the image shows it tinted + fainter while the
// layer's own pixels stay black, "All layers" fill references skip it, PNG
// exports leave it out, and .kra keeps the flag.
// Check views (feature/check-views): View > Grayscale View grays only the
// canvas display (shader), per view, with a corner tag, Ctrl+Y in the
// Photoshop scheme; the Check View panel shows the image mirrored and/or gray
// and a click there centers the main view on that spot.
void testCheckView(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisImageSP image = doc->image();
    KisCanvas2 *canvas = view->canvasBase();

    // Pure red block on the image's left side (white elsewhere)
    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Red"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    const QRect red(0, 0, 600, 1500);
    layer->paintDevice()->fill(red, KoColor(Qt::red, layer->paintDevice()->colorSpace()));
    layer->setDirty(red);
    image->waitForDone();
    pump(10);

    // --- Grayscale View
    KisAction *action = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_grayscale_view"));
    report(action != nullptr, "gray-action-exists", QString());
    if (!action) return;
    report(action->shortcut() == QKeySequence(QStringLiteral("Ctrl+Y")), "gray-shortcut-ctrl-y", action->shortcut().toString());
    KisAction *softProof = view->viewManager()->actionManager()->actionByName(QStringLiteral("softProof"));
    // "none" in a scheme is kept as a blank placeholder key: just make sure Ctrl+Y is gone
    report(softProof && !softProof->shortcuts().contains(QKeySequence(QStringLiteral("Ctrl+Y"))), "softproof-no-ctrl-y",
           softProof ? softProof->shortcut().toString() : QStringLiteral("no action"));
    QMenu *viewMenu = qobject_cast<QMenu *>(w->guiFactory()->container(QStringLiteral("view"), w));
    report(viewMenu && viewMenu->actions().contains(action), "gray-in-view-menu", QString());

    const bool gl = GigaGrayscaleView::isSupported(canvas);
    info(QStringLiteral("OpenGL canvas: %1").arg(gl));
    if (gl) {
        KisOpenGLCanvas2 *glw = qobject_cast<KisOpenGLCanvas2 *>(canvas->canvasWidget());
        // Where the red block's middle is on screen
        const QPoint redOnScreen = canvas->coordinatesConverter()->imageToWidget(QPointF(300, 750)).toPoint();
        auto screenPixel = [&]() {
            pump(10);
            const QImage fb = glw->grabFramebuffer();
            const qreal dpr = fb.devicePixelRatio();
            const QPoint pt(qRound(redOnScreen.x() * dpr), qRound(redOnScreen.y() * dpr));
            return fb.rect().contains(pt) ? fb.pixelColor(pt) : QColor();
        };
        QColor before = screenPixel();
        for (int i = 0; i < 40 && !(before.isValid() && before.red() > 200 && before.green() < 60); ++i) {
            QThread::msleep(50); // first frames may still be on their way
            before = screenPixel();
        }
        info(QStringLiteral("red block on screen at %1,%2: %3").arg(redOnScreen.x()).arg(redOnScreen.y()).arg(before.name()));

        action->trigger();
        pump(10);
        report(GigaGrayscaleView::isOn(canvas), "gray-on", QString());
        report(action->isChecked(), "gray-action-checked", QString());
        pump(5);
        GigaCanvasTags *tags = GigaCanvasTags::of(view);
        report(tags && tags->tag(QStringLiteral("grayscale")), "gray-corner-tag", QString());
        const QColor after = screenPixel();
        const bool grayish = after.isValid() && qAbs(after.red() - after.green()) < 6 && qAbs(after.green() - after.blue()) < 6;
        // Red's perceived brightness ~ 49% (sRGB/2.2 approx.) => ~126
        report(before.isValid() && before.red() > 200 && before.green() < 60 && grayish
                   && after.red() > 100 && after.red() < 150,
               "gray-canvas-pixels", QStringLiteral("before %1 after %2").arg(before.name(), after.isValid() ? after.name() : QStringLiteral("none")));
        QColor own;
        layer->paintDevice()->pixel(300, 750, &own);
        report(own == QColor(Qt::red), "gray-image-unchanged", own.name());

        // Second view of the same document keeps its own state
        KisView *view2 = w->newView(doc);
        pump(20);
        if (view2) {
            report(!GigaGrayscaleView::isOn(view2->canvasBase()), "gray-per-view", QString());
            w->setActiveView(view);
            view->viewManager()->setCurrentView(view);
            pump(10);
        }

        action->trigger();
        pump(10);
        report(!GigaGrayscaleView::isOn(canvas) && !action->isChecked(), "gray-off", QString());
        pump(5);
        report(!glw->findChild<QLabel *>(QStringLiteral("gigaGrayscaleTag"))
                   && !(GigaCanvasTags::of(view) && GigaCanvasTags::of(view)->tag(QStringLiteral("grayscale"))),
               "gray-tag-gone", QString());
        const QColor back = screenPixel();
        report(back.isValid() && back.red() > 200 && back.green() < 60, "gray-canvas-back-to-color", back.name());
    }

    // --- Check View panel
    QDockWidget *dock = w->dockWidget(QStringLiteral("GigaCheckView"));
    report(dock != nullptr, "checkview-dock-exists", QString());
    if (!dock) return;
    dock->setFloating(false);
    dock->show();
    dock->raise();
    pump(20);
    QWidget *pv = dock->findChild<QWidget *>(QStringLiteral("gigaCheckViewWidget"));
    report(pv != nullptr, "checkview-widget", QString());
    if (!pv) return;
    if (pv->width() < 120 || pv->height() < 120) {
        dock->setFloating(true);
        dock->resize(320, 300);
        pump(20);
    }
    info(QStringLiteral("panel %1x%2").arg(pv->width()).arg(pv->height()));
    report(pv->property("flipH").toBool() && !pv->property("flipV").toBool() && !pv->property("gray").toBool(),
           "checkview-defaults", QString());

    // Wait for the background thumbnail
    bool hasPicture = false;
    for (int i = 0; i < 60 && !hasPicture; ++i) {
        pump(5);
        QThread::msleep(50);
        QMetaObject::invokeMethod(pv, "hasPicture", Q_RETURN_ARG(bool, hasPicture));
    }
    report(hasPicture, "checkview-thumbnail", QString());

    auto previewOf = [&](const QPointF &imagePt) {
        QPointF r;
        QMetaObject::invokeMethod(pv, "imageToPreview", Q_RETURN_ARG(QPointF, r), Q_ARG(QPointF, imagePt));
        return r.toPoint();
    };
    auto panelPixel = [&](const QPoint &pt) {
        pump(3);
        const QImage img = pv->grab().toImage();
        const qreal dpr = img.devicePixelRatio();
        return img.pixelColor(qRound(pt.x() * dpr), qRound(pt.y() * dpr));
    };
    // Mirrored: the image's left (red) shows on the panel's right side
    const QPoint redInPanel = previewOf(QPointF(300, 750));
    const QPoint whiteInPanel = previewOf(QPointF(1700, 750));
    report(redInPanel.x() > pv->width() / 2 && whiteInPanel.x() < pv->width() / 2, "checkview-mirror-mapping",
           QStringLiteral("red at %1, white at %2, width %3").arg(redInPanel.x()).arg(whiteInPanel.x()).arg(pv->width()));
    const QColor rp = panelPixel(redInPanel);
    const QColor wp = panelPixel(whiteInPanel);
    // (the test image is transparent outside the red block: checkerboard there)
    report(rp.red() > 200 && rp.green() < 60 && wp.green() > 150, "checkview-mirrored-picture",
           QStringLiteral("red side %1, white side %2").arg(rp.name(), wp.name()));

    QToolButton *grayBtn = dock->findChild<QToolButton *>(QStringLiteral("gigaCheckGray"));
    QToolButton *flipBtn = dock->findChild<QToolButton *>(QStringLiteral("gigaCheckFlipH"));
    if (grayBtn) grayBtn->click();
    const QColor gp = panelPixel(redInPanel);
    report(grayBtn && qAbs(gp.red() - gp.green()) < 6 && gp.red() > 100 && gp.red() < 150, "checkview-gray", gp.name());
    if (grayBtn) grayBtn->click();
    if (flipBtn) flipBtn->click();
    report(flipBtn && previewOf(QPointF(300, 750)).x() < pv->width() / 2, "checkview-unflip", QString());
    if (flipBtn) flipBtn->click();

    // Click on the panel => main view centered on that image point
    const QPointF target(1500, 400);
    const QPoint at = previewOf(target);
    QMouseEvent press(QEvent::MouseButtonPress, at, pv->mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, at, pv->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(pv, &press);
    QApplication::sendEvent(pv, &release);
    pump(10);
    const QPointF onScreen = canvas->coordinatesConverter()->imageToWidget(target);
    const QPointF center = QRectF(canvas->canvasWidget()->rect()).center();
    report(QLineF(onScreen, center).length() < 20, "checkview-click-centers",
           QStringLiteral("target at %1,%2, center %3,%4").arg(onScreen.x()).arg(onScreen.y()).arg(center.x()).arg(center.y()));
}

// Giga Sketch: Alt+click between layers = clipping mask (GigaClipping), Alt+click eye = solo.
void testClipping(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);

    KisImageSP image = doc->image();
    // background (white) | Base: black square | Color: red everywhere
    KisNodeSP base = new KisPaintLayer(image, QStringLiteral("Base"), OPACITY_OPAQUE_U8);
    KisNodeSP color = new KisPaintLayer(image, QStringLiteral("Color"), OPACITY_OPAQUE_U8);
    image->addNode(base, image->root());
    image->addNode(color, image->root());
    const QRect square(900, 650, 200, 200);
    const KoColorSpace *cs = base->paintDevice()->colorSpace();
    base->paintDevice()->fill(square, KoColor(Qt::black, cs));
    color->paintDevice()->fill(image->bounds(), KoColor(Qt::red, cs));
    base->setDirty();
    color->setDirty();
    image->waitForDone();
    pump(5);

    auto pixel = [&](const QPoint &pt) {
        image->waitForDone();
        QColor c;
        image->projection()->pixel(pt.x(), pt.y(), &c);
        return c;
    };
    const QPoint inside = square.center();
    const QPoint outside(100, 100);
    report(pixel(outside).red() > 200 && pixel(outside).green() < 40, "clip-before-red-everywhere",
           pixel(outside).name());

    // Find the Layers panel's list and Alt+click the line between Color and Base.
    if (QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"))) {
        layers->show();
        layers->raise();
        pump(10);
    }
    QTreeView *list = w->findChild<QTreeView *>(QStringLiteral("listLayers"));
    {
        QElapsedTimer t;
        t.start();
        while (list && list->model() && list->model()->rowCount() == 0 && t.elapsed() < 3000) pump(5);
    }
    info(QStringLiteral("layers list %1 visible %2 rows %3").arg(list != nullptr).arg(list && list->isVisible())
             .arg(list && list->model() ? list->model()->rowCount() : -1));
    bool clickedInPanel = false;
    if (list && list->isVisible() && list->model()) {
        list->expandAll();
        pump(5);
        // Rows top to bottom: Color, Base, Background
        const QModelIndex top = list->model()->index(0, 0);
        const QRect r = list->visualRect(top);
        if (r.isValid()) {
            const QPoint at(r.center().x(), r.bottom());
            QMouseEvent move(QEvent::MouseMove, at, list->viewport()->mapToGlobal(at), Qt::NoButton, Qt::NoButton, Qt::AltModifier);
            QCoreApplication::sendEvent(list->viewport(), &move);
            pump(2);
            report(list->viewport()->cursor().shape() == Qt::BitmapCursor, "clip-hover-cursor", QString());
            QMouseEvent press(QEvent::MouseButtonPress, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, Qt::AltModifier);
            QCoreApplication::sendEvent(list->viewport(), &press);
            QMouseEvent release(QEvent::MouseButtonRelease, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, Qt::AltModifier);
            QCoreApplication::sendEvent(list->viewport(), &release);
            clickedInPanel = true;
        }
    }
    if (!clickedInPanel) {
        info(QStringLiteral("Layers list empty (headless), calling GigaClipping directly"));
        GigaClipping::toggle(color, base);
    }
    pump(10);
    image->waitForDone();
    pump(5);

    KisLayer *colorLayer = qobject_cast<KisLayer *>(color.data());
    report(colorLayer && colorLayer->alphaChannelDisabled(), "clip-inherit-alpha-on", QString());
    report(color->parent() && color->parent() == base->parent() && color->parent() != image->root()
               && GigaClipping::isClipGroup(color->parent()),
           "clip-group-made", color->parent() ? color->parent()->name() : QStringLiteral("none"));
    report(pixel(inside).red() > 200 && pixel(inside).green() < 40, "clip-inside-red", pixel(inside).name());
    report(pixel(outside).lightness() > 240, "clip-outside-background", pixel(outside).name());
    report(doc->undoStack()->undoText() == i18n("Create Clipping Mask"), "clip-one-undo-step", doc->undoStack()->undoText());

    // A second layer clipped onto the clip group joins it.
    KisNodeSP shade = new KisPaintLayer(image, QStringLiteral("Shade"), OPACITY_OPAQUE_U8);
    image->addNode(shade, image->root());
    image->waitForDone();
    GigaClipping::toggle(shade, color->parent());
    image->waitForDone();
    pump(5);
    report(shade->parent() == color->parent() && shade->parent()->lastChild() == shade, "clip-joins-group",
           shade->parent() ? shade->parent()->name() : QString());
    doc->undoStack()->undo();
    image->waitForDone();
    pump(5);

    // Release: Inherit Alpha off again
    GigaClipping::toggle(color, base);
    image->waitForDone();
    pump(5);
    report(colorLayer && !colorLayer->alphaChannelDisabled(), "clip-release", doc->undoStack()->undoText());
    for (int i = 0; i < 2; ++i) {
        info(QStringLiteral("undo: %1").arg(doc->undoStack()->undoText()));
        doc->undoStack()->undo();
        image->waitForDone();
        pump(10);
    }
    report(color->parent() == image->root() && base->parent() == image->root() && colorLayer
               && !colorLayer->alphaChannelDisabled(),
           "clip-undo-restores", color->parent() ? color->parent()->name() : QString());
}

// Giga Sketch: background layers (GigaBackgroundLayer): new documents mark their background,
// Layer > Background Layer toggles it (undoable), .kra keeps it. The solo click itself needs the
// Layers panel, which stays empty headless: checked by hand.
void testBackgroundLayer(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);
    KisImageSP image = doc->image();
    KisNodeSP bottom = image->root()->firstChild();
    report(bottom && GigaBackgroundLayer::isBackground(bottom), "bglayer-new-document-marked",
           bottom ? bottom->name() : QStringLiteral("none"));
    bool rowIcon = false;
    if (bottom) {
        Q_FOREACH (const KisBaseNode::Property &prop, bottom->sectionModelProperties()) {
            if (prop.id == GigaBackgroundLayer::propertyId().id() && prop.state.toBool()) rowIcon = !prop.onIcon.isNull();
        }
    }
    report(rowIcon, "bglayer-row-icon", QString());

    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    image->waitForDone();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (view->viewManager()->nodeManager()->activeNode() != layer) {
        // Headless: no active layer yet (see testSketchLayer)
        view->setCurrentNode(layer);
        view->canvasBase()->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    report(!GigaBackgroundLayer::isBackground(layer), "bglayer-new-layer-not-marked", QString());

    KisAction *action = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_toggle_background_layer"));
    report(action != nullptr, "bglayer-action-exists", QString());
    if (action && view->viewManager()->nodeManager()->activeNode() == layer) {
        GigaBackgroundLayerActions::syncAction(action, view->viewManager());
        action->trigger();
        image->waitForDone();
        pump(5);
        report(GigaBackgroundLayer::isBackground(layer) && action->isChecked(), "bglayer-toggle-on", doc->undoStack()->undoText());
        doc->undoStack()->undo();
        image->waitForDone();
        pump(5);
        report(!GigaBackgroundLayer::isBackground(layer), "bglayer-undo", QString());
    } else {
        info(QStringLiteral("headless: no active layer for the action, setting the flag directly"));
    }
    layer->setNodeProperty(GigaBackgroundLayer::propertyId().id(), true);

    // Layers panel, real clicks. The panel's rows come from synchronized events that
    // KisApplication postpones while a test runs inside a timer callback: deliver them.
    KisNodeSP other = new KisPaintLayer(image, QStringLiteral("Other"), OPACITY_OPAQUE_U8);
    image->addNode(other, image->root());
    image->waitForDone();
    if (QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"))) {
        layers->show();
        layers->raise();
    }
    QTreeView *list = w->findChild<QTreeView *>(QStringLiteral("listLayers"));
    {
        QElapsedTimer t;
        t.start();
        while (list && list->model() && list->model()->rowCount() < 3 && t.elapsed() < 3000) {
            if (KisApplication *app = qobject_cast<KisApplication *>(qApp)) app->processPostponedSynchronizationEvents();
            pump(2);
        }
    }
    const int rows = list && list->model() ? list->model()->rowCount() : -1;
    report(rows == 3, "bglayer-panel-rows", QString::number(rows));
    if (rows == 3) {
        list->setColumnWidth(0, qMax(list->columnWidth(0), 200));
        pump(5);
        KisNodeFilterProxyModel *proxy = qobject_cast<KisNodeFilterProxyModel *>(list->model());
        auto nodeAt = [&](int row) { return proxy ? proxy->nodeFromIndex(list->model()->index(row, 0)) : KisNodeSP(); };
        // Rows top to bottom: Other, Paint, Background
        int rowOther = -1, rowPaint = -1;
        for (int r = 0; r < 3; ++r) {
            if (nodeAt(r) == other) rowOther = r;
            if (nodeAt(r) == layer) rowPaint = r;
        }
        auto altClick = [&](const QPoint &at) {
            QMouseEvent press(QEvent::MouseButtonPress, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, Qt::AltModifier);
            QCoreApplication::sendEvent(list->viewport(), &press);
            QMouseEvent release(QEvent::MouseButtonRelease, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, Qt::AltModifier);
            QCoreApplication::sendEvent(list->viewport(), &release);
            if (KisApplication *app = qobject_cast<KisApplication *>(qApp)) app->processPostponedSynchronizationEvents();
            pump(5);
            image->waitForDone();
            pump(5);
        };
        auto state = [&]() {
            return QStringLiteral("other %1 paint %2 background %3 isolated %4").arg(other->visible()).arg(layer->visible())
                .arg(bottom->visible()).arg(image->isIsolatingLayer() || image->isIsolatingGroup());
        };
        layer->setNodeProperty(GigaBackgroundLayer::propertyId().id(), false); // only Background is flagged here
        {
            const QRect eyeOther = list->visualRect(list->model()->index(rowOther, 1));
            auto shiftClick = [&](const QPoint &at) {
                QMouseEvent press(QEvent::MouseButtonPress, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier);
                QCoreApplication::sendEvent(list->viewport(), &press);
                QMouseEvent release(QEvent::MouseButtonRelease, at, list->viewport()->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, Qt::ShiftModifier);
                QCoreApplication::sendEvent(list->viewport(), &release);
                if (KisApplication *app = qobject_cast<KisApplication *>(qApp)) app->processPostponedSynchronizationEvents();
                pump(5);
                image->waitForDone();
                pump(5);
            };
            shiftClick(eyeOther.center());
            report(other->visible() && !layer->visible() && bottom->visible(), "bglayer-shiftclick-eye-solo", state());
            shiftClick(eyeOther.center());
            report(other->visible() && layer->visible() && bottom->visible(), "bglayer-shiftclick-eye-restore", state());
        }
        // Alt+click on the "Other" row's name (Photoshop: show only this layer)
        const QRect r = list->visualRect(list->model()->index(rowOther, 0));
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        report(other->visible() && !layer->visible() && bottom->visible() && !(image->isIsolatingLayer()),
               "bglayer-altclick-row-solo", state());
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        report(other->visible() && layer->visible() && bottom->visible(), "bglayer-altclick-row-restore", state());
        // Alt+click on the "Paint" row's eye
        const QRect eye = list->visualRect(list->model()->index(rowPaint, 1 /* NodeView::VISIBILITY_COL */));
        altClick(eye.center());
        report(!other->visible() && layer->visible() && bottom->visible(), "bglayer-altclick-eye-solo", state());
        altClick(eye.center());
        report(other->visible() && layer->visible() && bottom->visible(), "bglayer-altclick-eye-restore", state());
        // Solo moves to another layer, then back: the original states come back
        const QRect rPaint = list->visualRect(list->model()->index(rowPaint, 0));
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        altClick(QPoint(rPaint.left() + rPaint.width() / 2, rPaint.center().y()));
        report(!other->visible() && layer->visible() && bottom->visible(), "bglayer-solo-moves", state());
        altClick(QPoint(rPaint.left() + rPaint.width() / 2, rPaint.center().y()));
        report(other->visible() && layer->visible() && bottom->visible(), "bglayer-solo-moves-restore", state());
        // A hidden background stays hidden through a solo and its restore
        bottom->setVisible(false);
        image->waitForDone();
        pump(5);
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        report(other->visible() && !layer->visible() && !bottom->visible(), "bglayer-hidden-stays-hidden", state());
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        report(other->visible() && layer->visible() && !bottom->visible(), "bglayer-hidden-restore", state());
        bottom->setVisible(true);
        image->waitForDone();
        pump(5);
        // Krita's isolate mode as the preference
        GigaClipping::setAltClickSolo(false);
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        report(image->isIsolatingLayer(), "bglayer-altclick-pref-isolate", state());
        altClick(QPoint(r.left() + r.width() / 2, r.center().y()));
        GigaClipping::setAltClickSolo(true);
        report(!image->isIsolatingLayer(), "bglayer-altclick-pref-isolate-off", state());
    }

    const QString kra = QDir::home().filePath(QStringLiteral("bglayer-test.kra"));
    const bool saved = doc->exportDocumentSync(kra, "application/x-krita");
    KisDocument *reopened = KisPart::instance()->createDocument();
    const bool opened = saved && reopened->openPath(kra, KisDocument::DontAddToRecent);
    int count = 0;
    if (opened) {
        KisLayerUtils::recursiveApplyNodes(reopened->image()->root(), [&](KisNodeSP node) {
            if (GigaBackgroundLayer::isBackground(node)) ++count;
        });
    }
    report(opened && count == 1, "bglayer-kra-roundtrip", QStringLiteral("saved %1 opened %2 marked %3").arg(saved).arg(opened).arg(count));
    delete reopened;

}

void testSketchLayer(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);

    KisImageSP image = doc->image();
    // A layer above the white background
    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Sketch"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    image->waitForDone();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    pump(5);
    if (view->viewManager()->nodeManager()->activeNode() != layer) {
        // Headless: no active layer yet (see testLassoFill)
        view->setCurrentNode(layer);
        view->canvasBase()->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }

    // Black square in the middle of a white image (white = background color)
    const QRect square(900, 650, 200, 200);
    const QPoint inside = square.center();
    const KoColorSpace *cs = layer->paintDevice()->colorSpace();
    layer->paintDevice()->fill(square, KoColor(Qt::black, cs));
    layer->setDirty(square);
    image->waitForDone();
    pump(5);

    auto projPixel = [&]() {
        image->waitForDone();
        QColor c;
        image->projection()->pixel(inside.x(), inside.y(), &c);
        return c;
    };
    const QColor before = projPixel();
    report(before.red() < 10 && before.blue() < 10, "sketch-before-black", before.name(QColor::HexArgb));

    KisAction *action = view->viewManager()->actionManager()->actionByName(QStringLiteral("giga_toggle_sketch_layer"));
    report(action != nullptr, "sketch-action-exists", QString());
    if (!action) return;
    // Headless runs never refresh action states: do what opening the Layer menu does
    GigaSketchLayerActions::syncAction(action, view->viewManager());
    {
        KisNodeSP an = view->viewManager()->nodeManager()->activeNode();
        info(QStringLiteral("action enabled %1, active node %2, selected %3")
                 .arg(action->isEnabled()).arg(an ? an->name() : QStringLiteral("none"))
                 .arg(view->viewManager()->nodeManager()->selectedNodes().size()));
    }
    action->trigger();
    pump(10);
    image->waitForDone();
    pump(5);
    report(GigaSketchLayer::isSketch(layer), "sketch-flag-on", doc->undoStack()->undoText());
    report(action->isChecked(), "sketch-action-checked", QString());

    bool rowIcon = false;
    Q_FOREACH (const KisBaseNode::Property &prop, layer->sectionModelProperties()) {
        if (prop.id == GigaSketchLayer::propertyId().id() && prop.state.toBool()) rowIcon = !prop.onIcon.isNull();
    }
    report(rowIcon, "sketch-layers-panel-icon", QString());

    const QColor tinted = projPixel();
    report(tinted.blue() > tinted.red() + 30 && tinted.red() > 60, "sketch-tinted",
           QStringLiteral("projection %1").arg(tinted.name(QColor::HexArgb)));
    QColor own;
    layer->paintDevice()->pixel(inside.x(), inside.y(), &own);
    report(own == QColor(Qt::black), "sketch-pixels-unchanged", own.name(QColor::HexArgb));
    QColor layerProj;
    layer->projection()->pixel(inside.x(), inside.y(), &layerProj);
    report(layerProj == QColor(Qt::black), "sketch-layer-projection-untinted", layerProj.name(QColor::HexArgb));

    // Fill reference ("All layers"): merged copy without sketch layers
    report(KisMergeLabeledLayersCommand::gigaAllLayersNeedsMerge(image), "sketch-fill-needs-merge", QString());
    {
        KisPaintDeviceSP ref = KisMergeLabeledLayersCommand::createRefPaintDevice(image);
        KisMergeLabeledLayersCommand cmd(image, ref, KisMergeLabeledLayersCommand::gigaAllLayersLabels(),
                                         KisMergeLabeledLayersCommand::GroupSelectionPolicy_SelectIfColorLabeled);
        cmd.redo();
        QColor c;
        ref->pixel(inside.x(), inside.y(), &c);
        report(c.alpha() == 0 || c.lightness() > 240, "sketch-fill-reference-skips",
               QStringLiteral("reference %1").arg(c.name(QColor::HexArgb)));
    }

    // Export: PNG without the sketch layer
    const QString png = QDir::home().filePath(QStringLiteral("sketch-test.png"));
    // Same path as File > Export / Save Dated JPG (background save of a copy)
    doc->setFileBatchMode(true);
    bool exported = doc->exportDocument(png, "image/png", false, false);
    doc->setFileBatchMode(false);
    QElapsedTimer exportTimer;
    exportTimer.start();
    while (exported && (doc->isSaving() || !QFileInfo::exists(png)) && exportTimer.elapsed() < 20000) pump(5);
    pump(10);
    exported = exported && QFileInfo::exists(png);
    const QImage out(png);
    const QColor outC = out.isNull() ? QColor() : out.pixelColor(inside);
    report(exported && !out.isNull() && outC.lightness() > 240, "sketch-export-leaves-out",
           QStringLiteral("exported %1, pixel %2").arg(exported).arg(outC.name(QColor::HexArgb)));
    report(GigaSketchLayer::isSketch(layer) && layer->visible(), "sketch-export-keeps-document", QString());
    report(projPixel() == tinted, "sketch-export-canvas-unchanged", QString());

    // .kra keeps the flag
    const QString kra = QDir::home().filePath(QStringLiteral("sketch-test.kra"));
    const bool saved = doc->exportDocumentSync(kra, "application/x-krita");
    KisDocument *reopened = KisPart::instance()->createDocument();
    const bool opened = saved && reopened->openPath(kra, KisDocument::DontAddToRecent);
    int sketchCount = 0;
    if (opened) {
        KisLayerUtils::recursiveApplyNodes(reopened->image()->root(), [&](KisNodeSP node) {
            if (GigaSketchLayer::isSketch(node)) ++sketchCount;
        });
    }
    report(opened && sketchCount == 1, "sketch-kra-roundtrip", QStringLiteral("saved %1 opened %2 sketch layers %3").arg(saved).arg(opened).arg(sketchCount));
    delete reopened;

    // Undo turns it off and the black comes back
    doc->undoStack()->undo();
    pump(10);
    const QColor undone = projPixel();
    report(!GigaSketchLayer::isSketch(layer) && undone.red() < 10 && undone.blue() < 10, "sketch-undo",
           undone.name(QColor::HexArgb));
}

/// Krita's Recorder panel (fix/recorder-crashes): frames are captured, stopping
/// never freezes the GUI (the old code waited up to 5 s, then killed threads),
/// and closing a document while recording does not crash.
int countRecorderFrames()
{
    int n = 0;
    QDirIterator it(QDir::homePath(), QStringList() << QStringLiteral("*.jpg") << QStringLiteral("*.png"),
                    QDir::Files, QDirIterator::Subdirectories);
    static const QRegularExpression frameName(QStringLiteral("^\\d{7}\\.(jpg|png)$"));
    while (it.hasNext()) {
        it.next();
        if (frameName.match(it.fileName()).hasMatch()) ++n;
    }
    return n;
}

void testRecorder(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    KisImageSP image = doc->image();
    // The Recorder panel puts its action straight into the window's collection.
    QAction *record = w->actionCollection()->action(QStringLiteral("recorder_record_toggle"));
    if (!record) record = w->findChild<QAction *>(QStringLiteral("recorder_record_toggle"));
    report(record != nullptr, "recorder-action", QString());
    if (!record) return;
    // The recorder only captures while the main window is the active window.
    w->raise();
    w->activateWindow();
    QApplication::setActiveWindow(w);
    pump(10);
    info(QStringLiteral("active window is main window: %1").arg(qobject_cast<KisMainWindow *>(QApplication::activeWindow()) != nullptr));

    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    int stamp = 0;
    auto paintSome = [&]() {
        const QRect r((stamp * 97) % 1800, (stamp * 53) % 1300, 150, 150);
        layer->paintDevice()->fill(r, KoColor(QColor::fromHsv((stamp * 37) % 360, 200, 220), layer->paintDevice()->colorSpace()));
        layer->setDirty(r);
        ++stamp;
    };
    auto paintFor = [&](int ms) {
        QElapsedTimer t; t.start();
        while (t.elapsed() < ms) { paintSome(); pump(2); QThread::msleep(40); }
        image->waitForDone();
    };

    if (!record->isChecked()) record->trigger();
    pump(5);
    report(record->isChecked(), "recorder-started", QString());
    paintFor(4000);
    pump(10);
    QThread::msleep(500);
    const int frames = countRecorderFrames();
    report(frames >= 2, "recorder-captures", QStringLiteral("%1 frames").arg(frames));

    // Stop/start while painting, many times: each stop must return quickly.
    qint64 slowest = 0;
    for (int i = 0; i < 12; ++i) {
        paintFor(300);
        QElapsedTimer t; t.start();
        record->trigger(); // off
        pump(2);
        slowest = qMax(slowest, t.elapsed());
        record->trigger(); // on
        pump(2);
    }
    report(slowest < 1000, "recorder-stop-fast", QStringLiteral("slowest stop %1 ms").arg(slowest));
    report(record->isChecked(), "recorder-still-on", QString());

    // A big image: frames take a while, stop while one is being written.
    // Turn the first document's recording off, so stopping the big one really
    // stops the writer threads (they keep running while any document records).
    if (record->isChecked()) record->trigger();
    pump(5);
    KisDocument *big = KisPart::instance()->createDocument();
    KisPart::instance()->addDocument(big, false);
    const KoColorSpace *cs16 = KoColorSpaceRegistry::instance()->rgb16();
    big->newImage(QStringLiteral("big"), 7000, 7000, cs16, KoColor(Qt::white, cs16), KisConfig::RASTER_LAYER, 1, QString(), 1.0);
    w->showDocument(big);
    pump(20);
    KisView *bigView = w->activeView();
    KisImageSP bigImage = big->image();
    KisNodeSP bigLayer = new KisPaintLayer(bigImage, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    bigImage->addNode(bigLayer, bigImage->root());
    if (!record->isChecked()) record->trigger();
    qint64 slowestBig = 0;
    for (int i = 0; i < 6; ++i) {
        QElapsedTimer pt; pt.start();
        while (pt.elapsed() < 1300) {
            const QRect r((i * 900 + pt.elapsed()) % 6500, 3000, 300, 300);
            bigLayer->paintDevice()->fill(r, KoColor(Qt::blue, bigLayer->paintDevice()->colorSpace()));
            bigLayer->setDirty(r);
            pump(2);
            QThread::msleep(40);
        }
        QElapsedTimer t; t.start();
        record->trigger(); // off, likely with a big frame in flight
        pump(2);
        slowestBig = qMax(slowestBig, t.elapsed());
        record->trigger();
        pump(2);
    }
    info(QStringLiteral("frames after big-image phase: %1").arg(countRecorderFrames()));
    {
        // The frame copy now happens in the GUI thread: it must stay cheap
        // (copy-on-write tiles), even for a 7000x7000 16-bit image.
        bigImage->waitForDone();
        QElapsedTimer t; t.start();
        for (int i = 0; i < 10; ++i) {
            KisPaintDeviceSP copy = new KisPaintDevice(bigImage->colorSpace());
            copy->makeCloneFromRough(bigImage->projection(), bigImage->bounds());
        }
        const qreal ms = t.nsecsElapsed() / 1e7;
        report(ms < 30, "recorder-gui-copy-cheap", QStringLiteral("%1 ms per copy of 7000x7000 16-bit").arg(ms, 0, 'f', 2));
    }
    report(slowestBig < 1000, "recorder-stop-fast-big", QStringLiteral("slowest stop %1 ms").arg(slowestBig));

    // Close the big document while recording (and while a frame may be in flight).
    for (int i = 0; i < 5; ++i) {
        bigLayer->paintDevice()->fill(QRect(i * 100, 100, 300, 300), KoColor(Qt::red, bigLayer->paintDevice()->colorSpace()));
        bigLayer->setDirty(QRect(i * 100, 100, 300, 300));
        pump(2);
        QThread::msleep(300);
    }
    big->setModified(false);
    if (bigView) bigView->closeView();
    bigLayer.clear();
    bigImage.clear();
    pump(30);
    QThread::msleep(2000);
    pump(30);
    report(true, "recorder-close-while-recording", QStringLiteral("still alive"));

    // Recording goes on in the first document.
    KisView *back = w->activeView();
    if (back) { w->setActiveView(back); back->viewManager()->setCurrentView(back); }
    pump(10);
    if (!record->isChecked()) record->trigger();
    pump(5);
    info(QStringLiteral("active view after close: %1").arg(back ? back->document()->caption() : QStringLiteral("none")));
    const int before = countRecorderFrames();
    paintFor(3000);
    QThread::msleep(800);
    pump(10);
    const int after = countRecorderFrames();
    report(!record->isChecked() || after > before, "recorder-keeps-recording",
           QStringLiteral("%1 -> %2 frames, recording %3").arg(before).arg(after).arg(record->isChecked()));
    if (record->isChecked()) record->trigger();
    pump(5);
    doc->setModified(false);
}

/// Giga timelapse (feature/timelapse-button): the top-bar button, one frame per
/// change, no frames while nothing changes, parts survive stop/start, a canvas
/// resize keeps the video size, export (full / 30 s) gives a playable MP4, the
/// recording resumes after save + reopen, closing while recording is safe.
QString probeVideo(const QString &path)
{
    QProcess probe;
    probe.start(QStandardPaths::findExecutable(QStringLiteral("ffprobe")),
                {QStringLiteral("-v"), QStringLiteral("error"), QStringLiteral("-count_frames"),
                 QStringLiteral("-select_streams"), QStringLiteral("v:0"),
                 QStringLiteral("-show_entries"), QStringLiteral("stream=nb_read_frames,width,height"),
                 QStringLiteral("-of"), QStringLiteral("csv=p=0"), path});
    probe.waitForFinished(30000);
    return QString::fromUtf8(probe.readAllStandardOutput()).trimmed(); // "width,height,frames"
}

void testTimelapse(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document/view")); return; }
    KisImageSP image = doc->image();
    GigaTimelapse *t = GigaTimelapse::instance();
    // The button is in the Photoshop/Procreate menu layout (Studio keeps Krita's).
    if (GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>()) {
        modes->setMode(GigaInterfaceModes::Photoshop);
        pump(20);
    }
    view = w->activeView();
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10);

    GigaTimelapseButton *button = w->findChild<GigaTimelapseButton *>(QStringLiteral("gigaTimelapseButton"));
    report(button != nullptr, "button-exists", QString());
    report(button && qobject_cast<QToolBar *>(button->parentWidget()), "button-in-top-bar",
           button && button->parentWidget() ? QString::fromLatin1(button->parentWidget()->metaObject()->className()) : QString());
    info(QStringLiteral("button visible: %1, ffmpeg: %2").arg(button && button->isVisible()).arg(GigaTimelapse::ffmpegPath()));
    QAction *record = w->actionCollection()->action(QStringLiteral("giga_timelapse_record"));
    report(record != nullptr, "record-action", QString());
    if (!record) return;

    // The checks below count one frame per change (Whole Strokes); "Show
    // Lines Being Drawn" is checked further down.
    const GigaTimelapse::Detail wasDetail = GigaTimelapse::detail();
    GigaTimelapse::setDetail(GigaTimelapse::WholeStrokes);

    KisNodeSP layer = new KisPaintLayer(image, QStringLiteral("Paint"), OPACITY_OPAQUE_U8);
    image->addNode(layer, image->root());
    int stamp = 0;
    auto paintAndSettle = [&]() {
        const QRect r((stamp * 131) % 1800, (stamp * 71) % 1300, 180, 180);
        layer->paintDevice()->fill(r, KoColor(QColor::fromHsv((stamp * 47) % 360, 220, 230), layer->paintDevice()->colorSpace()));
        layer->setDirty(r);
        image->setModifiedWithoutUndo(); // what a real stroke's undo step does
        ++stamp;
        image->waitForDone();
        // The idle task runs ~200 ms after the image settles.
        for (int i = 0; i < 15; ++i) { pump(2); QThread::msleep(50); }
    };

    // Start: one frame for the current picture.
    if (button) button->click(); else record->trigger();
    pump(5);
    report(t->isRecording(doc), "recording-on", QString());
    report(record->isChecked(), "record-action-checked", QString());
    auto redPixels = [&]() {
        if (!button) return -1;
        pump(5);
        const QImage img = button->grab().toImage();
        int n = 0;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x) {
                const QColor c = img.pixelColor(x, y);
                if (c.red() > 180 && c.green() < 110 && c.blue() < 110) ++n;
            }
        info(QStringLiteral("button %1x%2 at %3,%4 in %5, text '%6', red pixels %7")
                 .arg(img.width()).arg(img.height()).arg(button->x()).arg(button->y())
                 .arg(QString::fromLatin1(button->parentWidget()->metaObject()->className()), button->text()).arg(n));
        if (qEnvironmentVariableIsSet("GIGA_TLGRAB")) img.save(QString::fromLocal8Bit(qgetenv("GIGA_TLGRAB")));
        return n;
    };
    report(redPixels() > 20, "button-shows-red-dot", QString());
    {
        // The button shows the recording time, which moves on its own.
        const QString before = button ? button->text() : QString();
        for (int i = 0; i < 25; ++i) { pump(2); QThread::msleep(50); }
        const QString after = button ? button->text() : QString();
        report(before != after && after.contains(QLatin1Char(':')), "button-time-moves", before + QStringLiteral(" -> ") + after);
    }
    for (int i = 0; i < 15; ++i) { pump(2); QThread::msleep(50); }
    const int start = t->frameCount(doc);
    for (int i = 0; i < 5; ++i) paintAndSettle();
    const int afterPaint = t->frameCount(doc);
    report(afterPaint - start >= 4, "frame-per-change", QStringLiteral("%1 -> %2").arg(start).arg(afterPaint));
    report(button && button->text().contains(QLatin1Char(':')), "button-shows-length", button ? button->text() : QString());

    // Nothing changes: no new frames.
    for (int i = 0; i < 30; ++i) { pump(2); QThread::msleep(50); }
    report(t->frameCount(doc) == afterPaint, "no-frames-when-idle", QString::number(t->frameCount(doc)));

    // Second view of the same document: switching views must not add a duplicate frame.
    const int dupBefore = t->skippedDuplicates();
    KisView *view2 = w->newView(doc);
    for (int i = 0; i < 15; ++i) { pump(2); QThread::msleep(50); }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    for (int i = 0; i < 15; ++i) { pump(2); QThread::msleep(50); }
    report(t->frameCount(doc) == afterPaint, "no-duplicate-on-view-switch",
           QStringLiteral("frames %1, skipped duplicates %2").arg(t->frameCount(doc)).arg(t->skippedDuplicates() - dupBefore));
    // (view2 stays open: closing a second view here can crash in Krita's input
    // manager in this headless setup, unrelated to the timelapse.)

    const QString dir = t->recordingFolder(doc);
    info(QStringLiteral("recording folder: %1").arg(dir));

    // Canvas grows mid-recording: the part keeps its size (bars), frames go on.
    image->resizeImage(QRect(0, 0, 3000, 1500));
    image->waitForDone();
    pump(10);
    const int beforeResize = t->frameCount(doc);
    paintAndSettle();
    report(t->frameCount(doc) > beforeResize, "frames-after-canvas-resize", QString::number(t->frameCount(doc)));

    // Stop and start again: a second part.
    record->trigger();
    pump(5);
    report(!t->isRecording(doc), "recording-off", QString());
    // ffmpeg writes the file once it has encoded something; give it a moment after the stop.
    for (int i = 0; i < 40 && QDir(dir).entryList({QStringLiteral("part-*.mkv")}, QDir::Files).isEmpty(); ++i) { pump(2); QThread::msleep(50); }
    const QStringList parts1 = QDir(dir).entryList({QStringLiteral("part-*.mkv")}, QDir::Files);
    report(parts1.size() == 1, "one-part-file", parts1.join(QLatin1Char(',')));
    paintAndSettle();
    const int whileOff = t->frameCount(doc);
    paintAndSettle();
    report(t->frameCount(doc) == whileOff, "no-frames-while-off", QString());
    record->trigger();
    pump(5);
    for (int i = 0; i < 3; ++i) paintAndSettle();

    // Export (full length): MP4 with every frame plus 3 s of the final picture.
    const int total = t->frameCount(doc);
    auto runExport = [&](GigaTimelapse::ExportLength length, QString *path) {
        bool done = false, ok = false;
        QMetaObject::Connection c = QObject::connect(t, &GigaTimelapse::exportFinished, [&](bool success, const QString &result) {
            done = true; ok = success; *path = result;
        });
        QElapsedTimer timer; timer.start();
        const bool started = t->exportVideo(doc, length, w);
        while (started && !done && timer.elapsed() < 120000) { pump(2); QThread::msleep(20); }
        QObject::disconnect(c);
        info(QStringLiteral("export took %1 ms").arg(timer.elapsed()));
        return started && ok;
    };
    // Fast = one recorded frame per video frame (exact count below); Normal is checked after.
    GigaTimelapse::setPlaybackSpeed(GigaTimelapse::FastSpeed);
    QString fullPath;
    const bool fullOk = runExport(GigaTimelapse::FullLength, &fullPath);
    // Export closed the current part: now both parts are on disk.
    const QStringList parts2 = QDir(dir).entryList({QStringLiteral("part-*.mkv")}, QDir::Files);
    // (A frame that arrives during the export correctly starts part 3.)
    report(parts2.mid(0, 2) == QStringList({QStringLiteral("part-0001.mkv"), QStringLiteral("part-0002.mkv")}), "second-part-file",
           parts2.join(QLatin1Char(',')));
    report(fullOk && QFileInfo(fullPath).size() > 0, "export-full", fullPath);
    if (fullOk && !QStandardPaths::findExecutable(QStringLiteral("ffprobe")).isEmpty()) {
        const QString probed = probeVideo(fullPath);
        const QStringList f = probed.split(QLatin1Char(','));
        const int frames = f.value(2).toInt();
        report(f.size() == 3 && frames == total + 90, "export-full-frames",
               QStringLiteral("%1 (expected %2 frames)").arg(probed).arg(total + 90));
    }
    {
        // Normal speed: each recorded frame lasts 1/12 s = 2.5 video frames, still an .mp4 at 30 fps.
        GigaTimelapse::setPlaybackSpeed(GigaTimelapse::NormalSpeed);
        QString normalPath;
        const bool normalOk = runExport(GigaTimelapse::FullLength, &normalPath);
        const QStringList f = probeVideo(normalPath).split(QLatin1Char(','));
        const int frames = f.value(2).toInt();
        const int want = qCeil(total * 30.0 / 12.0) + 90;
        report(normalOk && normalPath.endsWith(QLatin1String(".mp4")) && qAbs(frames - want) <= 3, "export-normal-speed",
               QStringLiteral("%1 frames (expected about %2)").arg(frames).arg(want));
    }
    QString shortPath;
    const bool shortOk = runExport(GigaTimelapse::ThirtySeconds, &shortPath);
    report(shortOk && shortPath.endsWith(QLatin1String("-30s.mp4")), "export-30s", shortPath);
    report(t->isRecording(doc), "still-recording-after-export", QString());
    paintAndSettle();
    {
        QElapsedTimer waited; waited.start();
        while (t->frameCount(doc) < total + 1 && waited.elapsed() < 5000) { pump(2); QThread::msleep(20); }
        info(QStringLiteral("frame after export arrived after %1 ms extra").arg(waited.elapsed()));
    }
    report(t->frameCount(doc) >= total + 1, "frames-after-export", QStringLiteral("%1 -> %2").arg(total).arg(t->frameCount(doc)));

    // A long stroke: the image is busy (a stroke is open) while the picture
    // keeps changing for ~1.5 s. Lines Being Drawn takes frames during it,
    // Whole Strokes doesn't.
    int strokeRow = 0;
    auto longStroke = [&]() {
        const QColor color = strokeRow ? Qt::darkGreen : Qt::darkBlue; // each run must change the picture
        const int y = 600 + 100 * strokeRow++;
        KisStrokeId id = image->startStroke(new KisSimpleStrokeStrategy(QLatin1String("giga-test-long-stroke")));
        QElapsedTimer timer; timer.start();
        int step = 0;
        while (timer.elapsed() < 1500) {
            const QRect r(100 + step * 30, y, 60, 60);
            layer->paintDevice()->fill(r, KoColor(color, layer->paintDevice()->colorSpace()));
            layer->setDirty(r);
            ++step;
            for (int i = 0; i < 5; ++i) { pump(1); QThread::msleep(10); }
        }
        image->endStroke(id);
        image->waitForDone();
        for (int i = 0; i < 15; ++i) { pump(2); QThread::msleep(50); }
    };
    {
        const int before = t->drawingFrames();
        longStroke();
        report(t->drawingFrames() == before, "whole-strokes-no-frames-mid-stroke", QString::number(t->drawingFrames() - before));
    }
    GigaTimelapse::setDetail(GigaTimelapse::LinesBeingDrawn);
    {
        const int before = t->drawingFrames();
        const int framesBefore = t->frameCount(doc);
        longStroke();
        const int during = t->drawingFrames() - before;
        // 1.5 s at one every 0.25 s = up to 6 (fewer if a shrink is still running).
        report(during >= 3 && during <= 7, "lines-being-drawn-frames", QStringLiteral("%1 frames during the stroke").arg(during));
        // (The settled frame after the stroke is skipped when the last snapshot already shows it.)
        report(t->frameCount(doc) >= framesBefore + during, "lines-being-drawn-recorded",
               QStringLiteral("%1 -> %2").arg(framesBefore).arg(t->frameCount(doc)));
        info(QStringLiteral("snapshot: copy %1 us (GUI thread), shrink %2 ms (pool thread), image %3x%4")
                 .arg(t->lastSnapshotCopyUs()).arg(t->lastSnapshotShrinkMs()).arg(image->width()).arg(image->height()));
        report(t->lastSnapshotCopyUs() < 5000, "snapshot-copy-cheap", QStringLiteral("%1 us").arg(t->lastSnapshotCopyUs()));
    }
    {
        // Mixed parts (whole strokes + lines being drawn) export with each part's own rate.
        GigaTimelapse::setPlaybackSpeed(GigaTimelapse::NormalSpeed);
        QString mixedPath;
        const bool mixedOk = runExport(GigaTimelapse::FullLength, &mixedPath);
        const QStringList f = probeVideo(mixedPath).split(QLatin1Char(','));
        report(mixedOk && f.value(2).toInt() > 90, "export-mixed-parts", QStringLiteral("%1 frames").arg(f.value(2)));
    }
    GigaTimelapse::setDetail(wasDetail);

    // Save, close, reopen: same recording, recording resumes.
    const QString kra = QDir::home().filePath(QStringLiteral("timelapse-test.kra"));
    const int framesSaved = t->frameCount(doc);
    // A background idle stroke (e.g. the timelapse frame) can make a
    // synchronous save fail with "busy": retry like a user would.
    bool saved = false;
    for (int i = 0; i < 10 && !saved; ++i) {
        image->waitForDone();
        pump(5);
        saved = doc->exportDocumentSync(kra, "application/x-krita");
        if (!saved) QThread::msleep(200);
    }
    report(saved, "save-kra", kra);
    doc->setModified(false);
    view->closeView();
    pump(20);
    KisDocument *reopened = KisPart::instance()->createDocument();
    const bool opened = saved && reopened->openPath(kra, KisDocument::DontAddToRecent);
    if (opened) {
        KisPart::instance()->addDocument(reopened, false);
        w->showDocument(reopened);
        pump(20);
    }
    report(opened && t->isRecording(reopened), "resumes-after-reopen", QString());
    report(opened && t->frameCount(reopened) == framesSaved, "same-recording-after-reopen",
           opened ? QStringLiteral("%1 vs %2").arg(t->frameCount(reopened)).arg(framesSaved) : QString());

    // Close while recording, with a frame on its way.
    if (opened) {
        KisImageSP img2 = reopened->image();
        KisNodeSP l2 = img2->root()->lastChild();
        if (l2 && l2->paintDevice()) {
            l2->paintDevice()->fill(QRect(10, 10, 300, 300), KoColor(Qt::black, l2->paintDevice()->colorSpace()));
            l2->setDirty(QRect(10, 10, 300, 300));
        }
        reopened->setModified(false);
        if (KisView *v = w->activeView()) v->closeView();
        pump(30);
        QThread::msleep(1000);
        pump(10);
        report(true, "close-while-recording", QStringLiteral("still alive"));
    }
}


// Giga Sketch: "Mirrored" / rotation / "Soft Proof" / "Grayscale" tags (GigaCanvasTags).
void testCanvasTags(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (!doc || !canvas) { report(false, "setup", QStringLiteral("no document/canvas")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(20);
    GigaCanvasTags *tags = GigaCanvasTags::of(view);
    report(tags != nullptr, "tags-exist", QString());
    if (!tags) return;
    auto settle = [&]() { pump(10); tags->refresh(); pump(5); };
    settle();
    report(tags->shownTags().isEmpty() && !tags->isVisible(), "tags-none-at-start", tags->shownTags().join(QLatin1Char(',')));

    KisActionManager *am = view->viewManager()->actionManager();
    QAction *mirror = am->actionByName(QStringLiteral("mirror_canvas"));
    if (!mirror) mirror = w->actionCollection()->action(QStringLiteral("mirror_canvas"));
    report(mirror != nullptr, "tags-mirror-action", QString());
    if (mirror) {
        mirror->trigger();
        settle();
        report(tags->tag(QStringLiteral("mirror")) != nullptr, "tags-mirrored-shows", tags->shownTags().join(QLatin1Char(',')));
        QWidget *cw = canvas->canvasWidget();
        const QPoint inCanvas = cw->mapFrom(view, tags->geometry().topLeft());
        report(tags->isVisible() && inCanvas.x() >= 0 && inCanvas.x() < 40 && inCanvas.y() >= 0 && inCanvas.y() < 40,
               "tags-top-left", QStringLiteral("%1,%2").arg(inCanvas.x()).arg(inCanvas.y()));
        QToolButton *b = tags->tag(QStringLiteral("mirror"));
        if (b) b->click();
        settle();
        const KisCoordinatesConverter *conv = canvas->coordinatesConverter();
        report(!conv->xAxisMirrored() && !conv->yAxisMirrored() && !tags->tag(QStringLiteral("mirror"))
                   && !mirror->isChecked(),
               "tags-mirror-click-unmirrors", QString());
    }

    view->canvasController()->rotateCanvas(30.0);
    settle();
    QToolButton *rot = tags->tag(QStringLiteral("rotation"));
    report(rot && rot->text().startsWith(QStringLiteral("30")), "tags-rotation-shows", rot ? rot->text() : QString());
    if (rot) rot->click();
    settle();
    report(qAbs(canvas->coordinatesConverter()->rotationAngle()) < 0.01 && !tags->tag(QStringLiteral("rotation")),
           "tags-rotation-click-resets", QString::number(canvas->coordinatesConverter()->rotationAngle()));

    QAction *softProof = am->actionByName(QStringLiteral("softProof"));
    if (softProof) {
        softProof->trigger();
        settle();
        report(view->softProofing() && tags->tag(QStringLiteral("softproof")), "tags-softproof-shows", QString());
        if (QToolButton *b = tags->tag(QStringLiteral("softproof"))) b->click();
        settle();
        report(!view->softProofing() && !softProof->isChecked() && !tags->tag(QStringLiteral("softproof")),
               "tags-softproof-click-off", QString());
    }

    if (GigaGrayscaleView::isSupported(canvas)) {
        view->canvasController()->rotateCanvas(-45.0);
        GigaGrayscaleView::setOn(canvas, true);
        settle();
        report(tags->shownTags().size() == 2 && tags->shownTags().first() == QStringLiteral("Grayscale"),
               "tags-grayscale-in-row", tags->shownTags().join(QLatin1Char(',')));
        GigaCanvasTags::setEnabled(false);
        settle();
        report(tags->shownTags() == QStringList{QStringLiteral("Grayscale")}, "tags-pref-off-keeps-grayscale",
               tags->shownTags().join(QLatin1Char(',')));
        GigaCanvasTags::setEnabled(true);
        if (QToolButton *b = tags->tag(QStringLiteral("grayscale"))) b->click();
        settle();
        report(!GigaGrayscaleView::isOn(canvas), "tags-grayscale-click-off", QString());
        view->canvasController()->resetCanvasRotation();
        settle();
    }
}


// Giga Sketch: Shift+Tab hides the panels but keeps the toolbox (KisMainWindow::gigaSetSidePanelsHidden).
void testSidePanels(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    if (!doc || !w->activeView()) { report(false, "setup", QStringLiteral("no document")); return; }
    pump(30);
    QAction *action = w->actionCollection()->action(QStringLiteral("giga_toggle_side_panels"));
    report(action != nullptr, "sidepanels-action", QString());
    if (!action) return;
    report(action->shortcut() == QKeySequence(QStringLiteral("Shift+Tab")), "sidepanels-shortcut", action->shortcut().toString());
    // Nothing else may share the key (Qt would then fire neither).
    QStringList clash;
    for (QAction *a : w->actionCollection()->actions()) {
        if (a != action && a->shortcuts().contains(QKeySequence(QStringLiteral("Shift+Tab")))) clash << a->objectName();
    }
    report(clash.isEmpty(), "sidepanels-no-clash", clash.join(QLatin1Char(',')));
    QMenu *viewMenu = qobject_cast<QMenu *>(w->guiFactory()->container(QStringLiteral("view"), w));
    report(viewMenu && viewMenu->actions().contains(action), "sidepanels-in-view-menu", QString());

    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    QDockWidget *toolbox = w->dockWidget(QStringLiteral("ToolBox"));
    if (layers) { layers->show(); layers->raise(); }
    if (toolbox) toolbox->show();
    pump(20);
    auto visibleDocks = [&]() {
        QStringList out;
        for (QDockWidget *d : w->dockWidgets()) if (d->isVisible()) out << d->objectName();
        out.sort();
        return out;
    };
    const QStringList before = visibleDocks();
    info(QStringLiteral("visible before: %1").arg(before.join(QLatin1Char(','))));
    QToolBar *strip = w->findChild<QToolBar *>(QStringLiteral("GigaPanelStrip"));
    const bool stripBefore = strip && strip->isVisible();

    action->trigger();
    pump(20);
    const QStringList hidden = visibleDocks();
    report(hidden == QStringList{QStringLiteral("ToolBox")} || (hidden.isEmpty() && !toolbox),
           "sidepanels-only-toolbox", hidden.join(QLatin1Char(',')));
    report(!strip || !strip->isVisible(), "sidepanels-strip-hidden", QString());
    report(action->isChecked() && w->gigaSidePanelsHidden(), "sidepanels-checked", QString());
    report(w->menuBar()->isVisible(), "sidepanels-menu-stays", QString());

    action->trigger();
    pump(20);
    report(visibleDocks() == before, "sidepanels-restored", visibleDocks().join(QLatin1Char(',')));
    report(!strip || strip->isVisible() == stripBefore, "sidepanels-strip-back", QString());
    report(!action->isChecked() && !w->gigaSidePanelsHidden(), "sidepanels-unchecked", QString());

    // A floating panel hides and comes back too.
    if (GigaFloatingPanelManager *fm = w->gigaFloatingPanels()) {
        QDockWidget *history = w->dockWidget(QStringLiteral("History"));
        if (history) {
            history->show();
            fm->floatPanel(history, QRect(300, 300, 260, 300));
            pump(20);
            QWidget *frame = history->parentWidget();
            const bool floated = frame && frame->isVisible() && fm->isFloating(history);
            info(QStringLiteral("history floated: %1").arg(floated));
            if (floated) {
                action->trigger();
                pump(20);
                report(!frame->isVisible(), "sidepanels-floating-hidden", QString());
                action->trigger();
                pump(20);
                report(frame->isVisible(), "sidepanels-floating-back", QString());
                fm->dockPanel(history);
                pump(10);
            }
        }
    }
}

// Giga Sketch: Help > Giga Sketch Guide (feature/giga-guide).
void testGuide(KisMainWindow *w)
{
    pump(20);
    QAction *action = w->actionCollection()->action(QStringLiteral("giga_show_guide"));
    report(action != nullptr, "guide-action", QString());
    if (!action) return;
    report(action->shortcut() == QKeySequence(QStringLiteral("Ctrl+F1")), "guide-shortcut", action->shortcut().toString());
    QStringList clash;
    for (QAction *a : w->actionCollection()->actions()) {
        if (a != action && a->shortcuts().contains(QKeySequence(QStringLiteral("Ctrl+F1")))) clash << a->objectName();
    }
    report(clash.isEmpty(), "guide-no-clash", clash.join(QLatin1Char(',')));
    QMenu *helpMenu = qobject_cast<QMenu *>(w->guiFactory()->container(QStringLiteral("help"), w));
    report(helpMenu && helpMenu->actions().contains(action), "guide-in-help-menu", QString());
    // In every interface mode's menus.
    if (GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>()) {
        modes->setMode(GigaInterfaceModes::Photoshop);
        pump(20);
        helpMenu = qobject_cast<QMenu *>(w->guiFactory()->container(QStringLiteral("help"), w));
        report(helpMenu && helpMenu->actions().contains(action), "guide-in-help-menu-photoshop", QString());
    }

    action->trigger();
    pump(20);
    GigaGuideDialog *guide = w->findChild<GigaGuideDialog *>();
    report(guide && guide->isVisible() && !guide->isModal(), "guide-opens", QString());
    if (!guide) return;
    info(QStringLiteral("topics: %1").arg(guide->topicCount()));
    report(guide->topicCount() >= 14 && guide->brokenPages().isEmpty(), "guide-pages-load",
           guide->brokenPages().join(QLatin1Char(',')));
    report(guide->visibleTopicCount() == guide->topicCount() && !guide->currentTitle().isEmpty(),
           "guide-first-page-shown", guide->currentTitle());

    guide->setSearchText(QStringLiteral("points"));
    pump(5);
    report(guide->visibleTopicCount() >= 1 && guide->visibleTopicCount() < guide->topicCount(),
           "guide-search-filters", QString::number(guide->visibleTopicCount()));
    report(guide->currentPage() == QStringLiteral("last-stroke.html"), "guide-search-finds-points", guide->currentPage());
    report(guide->highlightCount() > 0, "guide-search-highlights", QString::number(guide->highlightCount()));
    guide->setSearchText(QStringLiteral("zzqqxx"));
    pump(5);
    report(guide->visibleTopicCount() == 0, "guide-search-nothing", QString());
    guide->setSearchText(QString());
    pump(5);

    report(guide->openPage(QStringLiteral("reference-board.html"))
               && guide->currentPage() == QStringLiteral("reference-board.html"),
           "guide-open-page", guide->currentPage());
    // A search that hides the page is cleared when the page is opened.
    guide->setSearchText(QStringLiteral("quickshape"));
    pump(5);
    report(guide->openPage(QStringLiteral("notes.html")) && guide->currentPage() == QStringLiteral("notes.html")
               && guide->visibleTopicCount() == guide->topicCount(),
           "guide-open-page-clears-search", guide->currentPage());

    // Second trigger reuses the same window.
    action->trigger();
    pump(10);
    report(w->findChildren<GigaGuideDialog *>().size() == 1, "guide-single-window", QString());
    guide->close();
    pump(10);
}

// Giga Sketch: top-bar Reference Board on/off button (feature/refboard-toggle-button).
void testBoardToggle(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    if (!doc || !w->activeView()) { report(false, "setup", QStringLiteral("no document")); return; }
    pump(30);
    QAction *action = w->actionCollection()->action(QStringLiteral("giga_toggle_reference_board"));
    QDockWidget *board = w->dockWidget(QStringLiteral("GigaReferenceBoard"));
    report(action && action->isCheckable(), "boardtoggle-action", QString());
    report(board != nullptr, "boardtoggle-dock", QString());
    if (!action || !board) return;
    // The button is in the Photoshop/Procreate menu layout (Studio keeps Krita's).
    if (GigaInterfaceModes *modes = w->findChild<GigaInterfaceModes *>()) {
        modes->setMode(GigaInterfaceModes::Photoshop);
        pump(20);
    }
    QMenu *viewMenu = qobject_cast<QMenu *>(w->guiFactory()->container(QStringLiteral("view"), w));
    report(viewMenu && viewMenu->actions().contains(action), "boardtoggle-in-view-menu", QString());
    bool inToolbar = false;
    for (QToolBar *bar : w->findChildren<QToolBar *>()) {
        if (bar->actions().contains(action) && bar->widgetForAction(action)) inToolbar = true;
    }
    report(inToolbar, "boardtoggle-in-top-bar", QString());

    auto onScreen = [&]() { return board->isVisible() && !board->visibleRegion().isEmpty(); };

    board->hide();
    pump(20);
    report(!action->isChecked(), "boardtoggle-off-when-closed", QString());
    action->trigger();
    pump(20);
    report(onScreen() && action->isChecked(), "boardtoggle-opens", QString());
    action->trigger();
    pump(20);
    report(!board->isVisible() && !action->isChecked(), "boardtoggle-closes", QString());

    // Opened some other way: the button lights up.
    board->show();
    pump(20);
    report(action->isChecked(), "boardtoggle-lit-when-opened-elsewhere", QString());

    // Behind another panel's tab: still lit; a click brings it to the front.
    QDockWidget *layers = w->dockWidget(QStringLiteral("KisLayerBox"));
    info(QStringLiteral("layers visible %1 floating %2, board floating %3")
             .arg(layers && layers->isVisible()).arg(layers && layers->isFloating()).arg(board->isFloating()));
    if (layers && !board->isFloating()) {
        layers->show();
        w->tabifyDockWidget(layers, board);
        layers->raise();
        pump(20);
        info(QStringLiteral("board on screen behind tab: %1").arg(onScreen()));
        if (!onScreen()) {
            report(action->isChecked(), "boardtoggle-lit-behind-tab", QString());
            action->trigger();
            pump(20);
            report(onScreen() && action->isChecked(), "boardtoggle-raises-from-tab", QString());
        }
    }

    // Floating inside the window.
    if (GigaFloatingPanelManager *fm = w->gigaFloatingPanels()) {
        fm->floatPanel(board, QRect(300, 300, 360, 320));
        pump(20);
        if (fm->isFloating(board)) {
            action->trigger();
            pump(20);
            report(!board->isVisible() && !action->isChecked(), "boardtoggle-floating-closes", QString());
            action->trigger();
            pump(20);
            report(board->isVisible() && fm->isFloating(board) && action->isChecked(),
                   "boardtoggle-floating-reopens", QString());
            fm->dockPanel(board);
            pump(10);
        } else {
            info(QStringLiteral("board did not float"));
        }
    }
    board->hide();
    pump(10);
    report(!action->isChecked(), "boardtoggle-off-at-end", QString());
}

// Giga Sketch: Drawing Timer panel (feature/drawing-timer).
void testDrawingTimer(KisMainWindow *w)
{
    KisDocument *doc = openTestDocument(w);
    KisView *view = w->activeView();
    if (!doc || !view) { report(false, "setup", QStringLiteral("no document")); return; }
    w->setActiveView(view);
    view->viewManager()->setCurrentView(view);
    pump(10); // the new view picks its own layer first
    KisNodeSP layer = doc->image()->root()->lastChild();
    view->viewManager()->nodeManager()->slotNonUiActivatedNode(layer);
    KoToolManager::instance()->switchToolRequested(QStringLiteral("KritaShape/KisToolBrush"));
    pump(20);
    KisCanvas2 *canvas = view->canvasBase();
    if (view->viewManager()->activeNode() != layer) {
        // Headless: no active layer yet (see testSketchLayer)
        view->setCurrentNode(layer);
        canvas->resourceManager()->setResource(KoCanvasResource::CurrentKritaNode, QVariant::fromValue(KisNodeWSP(layer)));
        pump(5);
    }
    report(view->viewManager()->activeNode() == layer && canvas->viewManager() == view->viewManager() && canvas->imageView(),
           "drawtimer-setup", QStringLiteral("active %1, expected %2, view %3")
               .arg(view->viewManager()->activeNode() ? view->viewManager()->activeNode()->name() : QStringLiteral("none"))
               .arg(layer ? layer->name() : QStringLiteral("none")).arg(canvas->imageView() ? 1 : 0));
    GigaDrawingTimer *timer = GigaDrawingTimer::instance();
    auto pass = [](int ms) {
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) { pump(1); QThread::msleep(5); }
    };

    QDockWidget *dock = w->dockWidget(QStringLiteral("GigaDrawingTimer"));
    report(dock != nullptr, "drawtimer-dock", QString());
    if (!dock) return;
    report(!KisIconUtils::loadIcon("giga_drawing_timer").isNull(), "drawtimer-icon", QString());
    dock->show();
    dock->raise();
    pump(20);
    QPushButton *startStop = dock->findChild<QPushButton *>(QStringLiteral("gigaTimerStartStop"));
    QPushButton *reset = dock->findChild<QPushButton *>(QStringLiteral("gigaTimerReset"));
    QSpinBox *pause = dock->findChild<QSpinBox *>(QStringLiteral("gigaTimerPause"));
    QLabel *clock = dock->findChild<QLabel *>(QStringLiteral("gigaTimerClock"));
    QToolButton *details = dock->findChild<QToolButton *>(QStringLiteral("gigaTimerDetails"));
    QTreeWidget *list = dock->findChild<QTreeWidget *>(QStringLiteral("gigaTimerList"));
    QComboBox *scope = dock->findChild<QComboBox *>(QStringLiteral("gigaTimerScope"));
    report(startStop && reset && pause && clock && details && list && scope, "drawtimer-widgets", QString());
    if (!startStop || !reset || !pause || !clock || !details || !list || !scope) return;

    report(pause->value() == 5 && timer->pauseSeconds() == 5, "drawtimer-default-5s", QString());
    timer->penDown(canvas);
    pass(300);
    report(timer->state() == GigaDrawingTimer::Stopped && timer->session().ms == 0, "drawtimer-stopped-ignores-strokes", QString());
    timer->penUp();

    startStop->click();
    report(timer->state() == GigaDrawingTimer::Paused, "drawtimer-start-waits-for-stroke", QString());
    pause->setValue(1);
    report(timer->pauseSeconds() == 1, "drawtimer-setting", QString());

    // Pen held longer than the pause time: keeps counting
    timer->penDown(canvas);
    pass(1500);
    report(timer->state() == GigaDrawingTimer::Counting, "drawtimer-counts-while-down", QString());
    timer->penUp();
    pass(1500);
    qint64 ms = timer->session().ms;
    report(timer->state() == GigaDrawingTimer::Paused && ms > 2300 && ms < 2800, "drawtimer-auto-pause", QString::number(ms));
    pass(500);
    report(timer->session().ms == ms, "drawtimer-paused-stands-still", QString());
    report(clock->text() == QLatin1String("0:00:02"), "drawtimer-clock-text", clock->text());

    // A real pen stroke through the input manager, so the hook is covered too
    {
        QWidget *cw = canvas->canvasWidget();
        const QPoint c = cw->rect().center();
        const int before = timer->session().strokes;
        auto send = [&](QEvent::Type type, const QPoint &p, Qt::MouseButtons buttons) {
            QMouseEvent e(type, p, cw->mapToGlobal(p), type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          buttons, Qt::NoModifier);
            QSpontaneKeyEvent::setSpontaneous(&e);
            QApplication::sendEvent(cw, &e);
            pass(20);
        };
        QEnterEvent enter(c, c, cw->mapToGlobal(c));
        QApplication::sendEvent(cw, &enter);
        send(QEvent::MouseMove, c, Qt::NoButton);
        send(QEvent::MouseButtonPress, c, Qt::LeftButton);
        for (int i = 1; i < 10; ++i) send(QEvent::MouseMove, c + QPoint(i * 5, 0), Qt::LeftButton);
        send(QEvent::MouseButtonRelease, c + QPoint(50, 0), Qt::NoButton);
        report(timer->session().strokes == before + 1, "drawtimer-real-stroke",
               QStringLiteral("%1 -> %2").arg(before).arg(timer->session().strokes));
        report(timer->state() == GigaDrawingTimer::Counting, "drawtimer-resumes", QString());
        pass(1300);
        report(timer->state() == GigaDrawingTimer::Paused, "drawtimer-real-pen-up", QString());
    }

    // Other app
    timer->penDown(canvas);
    pass(250);
    timer->setAppActive(false);
    ms = timer->session().ms;
    report(timer->state() == GigaDrawingTimer::Paused, "drawtimer-focus-loss-pauses", QString());
    pass(400);
    report(timer->session().ms == ms, "drawtimer-focus-loss-stands-still", QString());
    timer->setAppActive(true);
    report(timer->state() == GigaDrawingTimer::Paused, "drawtimer-focus-back-waits", QString());

    // Where the time went
    const GigaDrawingTimer::Tally &s = timer->session();
    qint64 brushMs = 0;
    for (const auto &item : s.brushes) brushMs += item.ms;
    report(s.brushes.size() == 1 && brushMs == s.ms && s.brushes.first().strokes == s.strokes, "drawtimer-brush", QString());
    report(s.layers.size() == 1 && s.layers.first().name == layer->name() && s.layers.first().ms == s.ms,
           "drawtimer-layer", s.layers.isEmpty() ? QString() : s.layers.first().name);
    view->viewManager()->canvasResourceProvider()->setEraserMode(true);
    timer->penDown(canvas);
    pass(50);
    timer->penUp();
    view->viewManager()->canvasResourceProvider()->setEraserMode(false);
    report(s.tools.size() == 2, "drawtimer-erasing-separate", QString::number(s.tools.size()));

    // First save: the layer's time moves to the new document name
    doc->setPath(QDir::home().filePath(QStringLiteral("timer-test.kra")));
    layer->setName(QStringLiteral("Renamed"));
    timer->penDown(canvas);
    timer->penUp();
    report(s.layers.size() == 1 && s.layers.first().document == QLatin1String("timer-test.kra")
               && s.layers.first().name == QLatin1String("Renamed"), "drawtimer-renames", QString::number(s.layers.size()));

    details->click();
    pump(10);
    QStringList rows;
    for (QTreeWidgetItemIterator it(list); *it; ++it) rows << (*it)->text(0) + QLatin1Char('|') + (*it)->text(2);
    info(rows.join(QStringLiteral("; ")));
    report(list->isVisible() && rows.filter(QStringLiteral("Renamed|")).size() == 1
               && rows.filter(QStringLiteral("Layers in timer-test.kra")).size() == 1, "drawtimer-listing", QString());
    list->topLevelItem(1)->setExpanded(false);
    scope->setCurrentIndex(2);
    Q_EMIT scope->activated(2);
    report(list->topLevelItemCount() > 5 && !list->topLevelItem(1)->isExpanded() && list->topLevelItem(0)->isExpanded(),
           "drawtimer-listing-all-time", QString::number(list->topLevelItemCount()));

    // Survives a restart (still started), then Reset keeps the totals
    startStop->click();
    report(timer->state() == GigaDrawingTimer::Stopped, "drawtimer-stop", QString());
    startStop->click();
    timer->saveNow();
    ms = timer->session().ms;
    const int strokes = timer->session().strokes;
    timer->load();
    report(timer->session().ms == ms && timer->session().strokes == strokes && timer->today().ms == ms
               && timer->state() == GigaDrawingTimer::Paused && timer->session().layers.size() == 1,
           "drawtimer-save-load", QString::number(timer->session().ms));
    reset->click();
    report(timer->session().ms == 0 && timer->total().ms == ms && timer->pastSessions().size() == 1
               && timer->pastSessions().first().ms == ms && timer->dayMs(QDate::currentDate()) == ms,
           "drawtimer-reset", QString());
    startStop->click();
    doc->setPath(QString());
    dock->hide();
    pump(10);
}

bool runNamed(const QString &name, KisMainWindow *w)
{
    const QList<QPair<QString, std::function<void(KisMainWindow *)>>> tests = {
        {QStringLiteral("panels"), testPanels},
        {QStringLiteral("undotoast"), testUndoToast},
        {QStringLiteral("tabswitch"), testTabSwitch},
        {QStringLiteral("panelcollapse"), testPanelCollapse},
        {QStringLiteral("panelstack"), testPanelStack},
        {QStringLiteral("slatemode"), testSlateMode},
        {QStringLiteral("panelmove"), testPanelMove},
        {QStringLiteral("panelsnap"), testPanelSnap},
        {QStringLiteral("modecrash"), testModeSwitchTabDrag},
        {QStringLiteral("modeswitch"), testModeSwitchRestore},
        {QStringLiteral("smoothview"), testSmoothView},
        {QStringLiteral("modefloat"), testModeFloating},
        {QStringLiteral("motion"), testMotion},
        {QStringLiteral("autosave"), testAutosaveName},
        {QStringLiteral("accent"), testAccentColor},
        {QStringLiteral("refboard"), testReferenceBoard},
        {QStringLiteral("refsearch"), testReferenceBoardSearch},
        {QStringLiteral("icons"), testToolIcons},
        {QStringLiteral("blender"), testBlenderBridge},
        {QStringLiteral("doctabs"), testDocumentTabs},
        {QStringLiteral("canvaslook"), testCanvasLook},
        {QStringLiteral("handlelook"), testHandleLook},
        {QStringLiteral("layerbuttons"), testLayerButtons},
        {QStringLiteral("popupstrokes"), testPopupStrokes},
        {QStringLiteral("sketchlayer"), testSketchLayer},
        {QStringLiteral("backgroundlayer"), testBackgroundLayer},
        {QStringLiteral("clipping"), testClipping},
        {QStringLiteral("checkview"), testCheckView},
        {QStringLiteral("sidepanels"), testSidePanels},
        {QStringLiteral("boardtoggle"), testBoardToggle},
        {QStringLiteral("drawtimer"), testDrawingTimer},
        {QStringLiteral("guide"), testGuide},
        {QStringLiteral("canvastags"), testCanvasTags},
        {QStringLiteral("timelapse"), testTimelapse},
        {QStringLiteral("recorder"), testRecorder},
        {QStringLiteral("colordrop"), testColorDrop},
        {QStringLiteral("lassofill"), testLassoFill},
        {QStringLiteral("menuletter"), testMenuLetter},
        {QStringLiteral("cursorlook"), testCursorLook},
        {QStringLiteral("brushtaper"), testBrushTaper},
        {QStringLiteral("brushstab"), testBrushStabilizer},
        {QStringLiteral("movinggrain"), testMovingGrain},
        {QStringLiteral("editorundo"), testEditorUndo},
        {QStringLiteral("brushsave"), testBrushSave},
        {QStringLiteral("pressuredot"), testPressureDot},
        {QStringLiteral("testpad"), testScratchReplay},
        {QStringLiteral("brushfind"), testBrushFind},
        {QStringLiteral("brusheditorpanel"), testBrushEditorPanel},
        {QStringLiteral("laststroke"), testLastStroke},
        {QStringLiteral("blendertransform"), testBlenderTransform},
        {QStringLiteral("strokepoints"), testStrokePoints},
        {QStringLiteral("notes"), testNotes},
        {QStringLiteral("notefit"), testNoteFit},
        {QStringLiteral("noteux"), testNoteUx},
        {QStringLiteral("notesfreeze"), testNotesFreeze},
        {QStringLiteral("brushpopup"), testBrushPopup},
        {QStringLiteral("resizespeed"), testResizeSpeed},
        {QStringLiteral("smartguides"), testSmartGuides},
        {QStringLiteral("brushhud"), testBrushHud},
        {QStringLiteral("selectionbar"), testSelectionBar},
        {QStringLiteral("blobbrush"), testBlobBrush},
        {QStringLiteral("rightclick"), testRightClickMenus},
        {QStringLiteral("memtrim"), testMemoryTrim},
        {QStringLiteral("harmony"), testHarmonyWheel},
        {QStringLiteral("eraser"), testEraserToggle},
        {QStringLiteral("brushpair"), testBrushPair},
        {QStringLiteral("selectfeather"), testSelectionEdge},
        {QStringLiteral("selectmenu"), testSelectionMenuHandle},
        {QStringLiteral("lassostab"), testLassoStabilizer},
        {QStringLiteral("quickbar"), testQuickBar},
        {QStringLiteral("workspace"), testMochiWorkspace},
    };
    if (name == QLatin1String("makeworkspace")) { // writes a file: never part of "all"
        makeMochiWorkspace(w);
        return true;
    }
    bool found = false;
    for (const auto &test : tests) {
        if (name == test.first || name == QLatin1String("all")) {
            info(QStringLiteral("running ") + test.first);
            test.second(w);
            found = true;
        }
    }
    return found;
}
} // namespace

void GigaSelfTest::maybeRun(KisMainWindow *window)
{
    static bool started = false;
    const QString name = qEnvironmentVariable("GIGA_SELFTEST");
    if (started || name.isEmpty() || !window) return;
    started = true;

    const int delay = qEnvironmentVariableIntValue("GIGA_SELFTEST_DELAY") > 0
        ? qEnvironmentVariableIntValue("GIGA_SELFTEST_DELAY") : 5000;
    QPointer<KisMainWindow> w = window;
    QTimer::singleShot(delay, qApp, [w, name]() {
        if (!w) return;
        if (!runNamed(name, w)) report(false, "setup", QStringLiteral("unknown test ") + name);
        fprintf(stderr, "GIGA_SELFTEST DONE %d failed\n", s_failures);
        fflush(stderr);
        // Skip Krita's normal shutdown (save prompts, session saving): this is
        // a throw-away config anyway.
        _Exit(s_failures);
    });
}
