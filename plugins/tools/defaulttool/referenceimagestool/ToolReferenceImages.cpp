/*
 * SPDX-FileCopyrightText: 2017 Boudewijn Rempt <boud@valdyas.org>
 *
 *  SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "ToolReferenceImages.h"

#include <QLineF>

#include <QDesktopServices>
#include <QFile>
#include <QLayout>
#include <QMenu>
#include <QMessageBox>
#include <QAction>
#include <QApplication>

#include <KoSelection.h>
#include <KoShapeRegistry.h>
#include <KoShapeManager.h>
#include <KoShapeController.h>
#include <KoFileDialog.h>
#include "KisMimeDatabase.h"

#include <kis_action_registry.h>
#include <kis_canvas2.h>
#include <kis_canvas_resource_provider.h>
#include <kis_node_manager.h>
#include <KisViewManager.h>
#include <KisDocument.h>
#include <KisReferenceImagesLayer.h>
#include <kis_image.h>
#include "QClipboard"
#include "kis_action.h"
#include <KisCursorOverrideLock.h>
#include <GigaReferenceBoard.h>
#include <KisMainWindow.h>
#include <QDockWidget>
#include <QKeyEvent>
#include <QMimeData>
#include <KoPointerEvent.h>
#include <GigaNote.h>
#include <GigaNoteActions.h>
#include <GigaNoteEditor.h>
#include <kis_clipboard.h>

#include "ToolReferenceImagesWidget.h"
#include "KisReferenceImageCollection.h"

ToolReferenceImages::ToolReferenceImages(KoCanvasBase * canvas)
    : DefaultTool(canvas, false)
{
    setObjectName("ToolReferenceImages");
}

ToolReferenceImages::~ToolReferenceImages()
{
}

void ToolReferenceImages::activate(const QSet<KoShape*> &shapes)
{
    DefaultTool::activate(shapes);

    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT(kisCanvas);
    connect(kisCanvas->image(), SIGNAL(sigNodeAddedAsync(KisNodeSP, KisNodeAdditionFlags)), this, SLOT(slotNodeAdded(KisNodeSP, KisNodeAdditionFlags)));
    connect(kisCanvas->imageView()->document(), &KisDocument::sigReferenceImagesLayerChanged, this, qOverload<KisNodeSP>(&ToolReferenceImages::slotNodeAdded));

    auto referenceImageLayer = document()->referenceImagesLayer();
    if (referenceImageLayer) {
        setReferenceImageLayer(referenceImageLayer);
    }
}

void ToolReferenceImages::deactivate()
{
    gigaSetPlacingNote(false);
    GigaNoteEditor::finishCurrent();
    DefaultTool::deactivate();
}

void ToolReferenceImages::slotNodeAdded(KisNodeSP node)
{
    slotNodeAdded(node, KisNodeAdditionFlag::None);
}

void ToolReferenceImages::slotNodeAdded(KisNodeSP node, KisNodeAdditionFlags flags)
{
    Q_UNUSED(flags)

    auto *referenceImagesLayer = dynamic_cast<KisReferenceImagesLayer*>(node.data());

    if (referenceImagesLayer) {
        setReferenceImageLayer(referenceImagesLayer);
    }
}

void ToolReferenceImages::setReferenceImageLayer(KisSharedPtr<KisReferenceImagesLayer> layer)
{
    m_layer = layer;
    connect(layer.data(), SIGNAL(selectionChanged()), this, SLOT(slotSelectionChanged()));
    connect(layer->shapeManager(), SIGNAL(selectionChanged()), this, SLOT(repaintDecorations()));
    connect(layer->shapeManager(), SIGNAL(selectionContentChanged()), this, SLOT(repaintDecorations()));
}

bool ToolReferenceImages::hasSelection()
{
    const KoShapeManager *manager = shapeManager();
    return manager && manager->selection()->count() != 0;
}

void ToolReferenceImages::addReferenceImage()
{
    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);

            KoFileDialog dialog(kisCanvas->viewManager()->mainWindowAsQWidget(), KoFileDialog::OpenFile, "OpenReferenceImage");
    dialog.setCaption(i18n("Select a Reference Image"));

    QStringList locations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    if (!locations.isEmpty()) {
        dialog.setDefaultDir(locations.first());
    }

    QString filename = dialog.filename();
    if (filename.isEmpty()) return;
    if (!QFileInfo(filename).exists()) return;

    auto *reference = KisReferenceImage::fromFile(filename, *kisCanvas->coordinatesConverter(), canvas()->canvasWidget());
    if (reference) {
        if (document()->referenceImagesLayer()) {
            reference->setZIndex(document()->referenceImagesLayer()->shapes().size());
        }
        canvas()->addCommand(KisReferenceImagesLayer::addReferenceImages(document(), {reference}));
    }
}

void ToolReferenceImages::addReferenceImageFromLayer()
{
    KisCanvas2* kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);
    kisCanvas->viewManager()->nodeManager()->createReferenceImageFromLayer();
}

void ToolReferenceImages::addReferenceImageFromVisible()
{
    KisCanvas2* kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);
    kisCanvas->viewManager()->nodeManager()->createReferenceImageFromVisible();
}

void ToolReferenceImages::pasteReferenceImage()
{
    KisCanvas2* kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);

    KisReferenceImage* reference = KisReferenceImage::fromClipboard(*kisCanvas->coordinatesConverter());
    if (reference) {
        if (document()->referenceImagesLayer()) {
            reference->setZIndex(document()->referenceImagesLayer()->shapes().size());
        }
        canvas()->addCommand(KisReferenceImagesLayer::addReferenceImages(document(), {reference}));
    } else {
        if (canvas()->canvasWidget()) {
            QMessageBox::critical(canvas()->canvasWidget(), i18nc("@title:window", "Krita"), i18n("Could not load reference image from clipboard"));
        }
    }
}

void ToolReferenceImages::removeSelectedReferenceImages()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;
    if (!koSelection()) return;
    if (koSelection()->selectedEditableShapes().isEmpty()) return;

    canvas()->addCommand(layer->removeReferenceImages(document(), koSelection()->selectedEditableShapes()));
}

void ToolReferenceImages::removeAllReferenceImages()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;

    canvas()->addCommand(layer->removeReferenceImages(document(), layer->shapes()));
}

void ToolReferenceImages::loadReferenceImages()
{
    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);

            KoFileDialog dialog(kisCanvas->viewManager()->mainWindowAsQWidget(), KoFileDialog::OpenFile, "OpenReferenceImageCollection");
    dialog.setMimeTypeFilters(QStringList() << "application/x-krita-reference-images");
    dialog.setCaption(i18n("Load Reference Images"));

    QStringList locations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    if (!locations.isEmpty()) {
        dialog.setDefaultDir(locations.first());
    }

    QString filename = dialog.filename();
    if (filename.isEmpty()) return;
    if (!QFileInfo(filename).exists()) return;

    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krita"), i18n("Could not open '%1'.", filename));
        return;
    }

    KisReferenceImageCollection collection;

    int currentZIndex = 0;
    if (document()->referenceImagesLayer()) {
        currentZIndex = document()->referenceImagesLayer()->shapes().size();
    }

    if (collection.load(&file)) {
        QList<KoShape*> shapes;
        Q_FOREACH(auto *reference, collection.referenceImages()) {
            reference->setZIndex(currentZIndex);
            shapes.append(reference);
            currentZIndex += 1;
        }

        canvas()->addCommand(KisReferenceImagesLayer::addReferenceImages(document(), shapes));
    } else {
        QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krita"), i18n("Could not load reference images from '%1'.", filename));
    }
    file.close();
}

void ToolReferenceImages::saveReferenceImages()
{
    KisCursorOverrideLock cursorLock(Qt::BusyCursor);

    auto layer = m_layer.toStrongRef();
    if (!layer || layer->shapeCount() == 0) return;

    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT_RECOVER_RETURN(kisCanvas);

            KoFileDialog dialog(kisCanvas->viewManager()->mainWindowAsQWidget(), KoFileDialog::SaveFile, "SaveReferenceImageCollection");
    QString mimetype = "application/x-krita-reference-images";
    dialog.setMimeTypeFilters(QStringList() << mimetype, mimetype);
    dialog.setCaption(i18n("Save Reference Images"));

    QStringList locations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
    if (!locations.isEmpty()) {
        dialog.setDefaultDir(locations.first());
    }

    QString filename = dialog.filename();
    if (filename.isEmpty()) return;

    QString fileMime = KisMimeDatabase::mimeTypeForFile(filename, false);
    if (fileMime != "application/x-krita-reference-images") {
        filename.append(filename.endsWith(".") ? "krf" : ".krf");
    }

    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krita"), i18n("Could not open '%1' for saving.", filename));
        return;
    }

    KisReferenceImageCollection collection(layer->referenceImages());
    bool ok = collection.save(&file);
    file.close();

    if (!ok) {
        QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krita"), i18n("Failed to save reference images."));
    }
}

void ToolReferenceImages::slotSelectionChanged()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;

    m_optionsWidget->selectionChanged(layer->shapeManager()->selection());
    updateActions();
}

QList<QPointer<QWidget>> ToolReferenceImages::createOptionWidgets()
{
    // Instead of inheriting DefaultTool's multi-tab implementation, inherit straight from KoToolBase
    return KoToolBase::createOptionWidgets();
}

QWidget *ToolReferenceImages::createOptionWidget()
{
    if (!m_optionsWidget) {
        m_optionsWidget = new ToolReferenceImagesWidget(this);
        // See https://bugs.kde.org/show_bug.cgi?id=316896
        QWidget *specialSpacer = new QWidget(m_optionsWidget);
        specialSpacer->setObjectName("SpecialSpacer");
        specialSpacer->setFixedSize(0, 0);
        m_optionsWidget->layout()->addWidget(specialSpacer);
    }
    return m_optionsWidget;
}

bool ToolReferenceImages::isValidForCurrentLayer() const
{
    return true;
}

KoShapeManager *ToolReferenceImages::shapeManager() const
{
    auto layer = m_layer.toStrongRef();
    return layer ? layer->shapeManager() : nullptr;
}

KoSelection *ToolReferenceImages::koSelection() const
{
    auto manager = shapeManager();
    return manager ? manager->selection() : nullptr;
}

void ToolReferenceImages::updateDistinctiveActions(const QList<KoShape*> &)
{
    action("object_group")->setEnabled(false);
    action("object_unite")->setEnabled(false);
    action("object_intersect")->setEnabled(false);
    action("object_subtract")->setEnabled(false);
    action("object_split")->setEnabled(false);
    action("object_ungroup")->setEnabled(false);
}

void ToolReferenceImages::deleteSelection()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;

    QList<KoShape *> shapes = koSelection()->selectedShapes();

    if (!shapes.empty()) {
        canvas()->addCommand(layer->removeReferenceImages(document(), shapes));
    }
}

QMenu* ToolReferenceImages::popupActionsMenu()
{
    if (m_contextMenu) {
        m_contextMenu->clear();
        m_contextMenu->addSection(i18n("Reference Image Actions"));
        m_contextMenu->addSeparator();

        QMenu *transform = m_contextMenu->addMenu(i18n("Transform"));

        transform->addAction(action("object_transform_rotate_90_cw"));
        transform->addAction(action("object_transform_rotate_90_ccw"));
        transform->addAction(action("object_transform_rotate_180"));
        transform->addSeparator();
        transform->addAction(action("object_transform_mirror_horizontally"));
        transform->addAction(action("object_transform_mirror_vertically"));
        transform->addSeparator();
        transform->addAction(action("object_transform_reset"));

        m_contextMenu->addSeparator();

        m_contextMenu->addAction(action("edit_cut"));
        m_contextMenu->addAction(action("edit_copy"));
        m_contextMenu->addAction(action("edit_paste"));

        m_contextMenu->addSeparator();

        m_contextMenu->addAction(action("object_order_front"));
        m_contextMenu->addAction(action("object_order_raise"));
        m_contextMenu->addAction(action("object_order_lower"));
        m_contextMenu->addAction(action("object_order_back"));

        // Giga Sketch: Reference Board
        m_contextMenu->addSeparator();
        m_contextMenu->addAction(i18n("Normalize Sizes"), this, SLOT(gigaNormalize()));
        m_contextMenu->addAction(i18n("Arrange"), this, SLOT(gigaArrange()));
        m_contextMenu->addAction(KisIconUtils::loadIcon("krita_tool_reference_images"), i18n("Send to Reference Board"),
                                 this, SLOT(gigaSendToBoard()));
        const QString summary = GigaReferenceBoard::resampleSummary(gigaTargets());
        QAction *resample = m_contextMenu->addAction(
            summary.isEmpty() ? i18n("Resample to Current Size (already small)")
                              : i18n("Resample to Current Size (%1)", summary),
            this, SLOT(gigaResample()));
        resample->setEnabled(!summary.isEmpty());

        // Giga Sketch: sticky notes. "Add Note" puts it where you right-clicked.
        m_contextMenu->addSeparator();
        auto *kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
        const QPointF clickPos = GigaNoteActions::defaultPosition(kisCanvas);
        m_contextMenu->addAction(i18n("Add Note"), this, [kisCanvas, clickPos]() {
            GigaNoteActions::addNote(kisCanvas, clickPos, QString(), true);
        });
        const QVector<GigaNote*> notes = GigaNoteActions::selectedNotes(koSelection());
        if (!notes.isEmpty()) {
            GigaNoteActions::addNoteMenuItems(m_contextMenu.data(), kisCanvas, notes);
            m_contextMenu->addAction(KisIconUtils::loadIcon("edit-delete"), i18n("Delete"), this, SLOT(gigaDeleteSelected()));
        }
    }

    return m_contextMenu.data();
}

void ToolReferenceImages::cut()
{
    copy();
    deleteSelection();
}

void ToolReferenceImages::copy() const
{
    QList<KoShape *> shapes = koSelection()->selectedShapes();
    if (!shapes.isEmpty()) {
        KoShape* shape = shapes.at(0);
        KisReferenceImage *reference = dynamic_cast<KisReferenceImage*>(shape);
        KIS_SAFE_ASSERT_RECOVER_RETURN(reference);
        QClipboard *cb = QApplication::clipboard();
        if (reference->isNote()) {
            // Giga Sketch: a note copies its text (rich and plain).
            GigaNote *note = static_cast<GigaNote*>(reference);
            QMimeData *data = new QMimeData();
            data->setHtml(note->html());
            data->setText(note->plainText());
            cb->setMimeData(data);
            return;
        }
        cb->setImage(reference->getImage());
    }
}

bool ToolReferenceImages::paste()
{
    // Giga Sketch: text without a picture on the clipboard becomes a note.
    const QMimeData *data = QApplication::clipboard()->mimeData();
    if (data && data->hasText() && !data->text().trimmed().isEmpty()
        && !KisClipboard::instance()->hasClip() && !KisClipboard::instance()->hasUrls()) {
        GigaNoteActions::addNote(dynamic_cast<KisCanvas2*>(canvas()),
                                 GigaNoteActions::defaultPosition(dynamic_cast<KisCanvas2*>(canvas())),
                                 data->text());
        return true;
    }
    pasteReferenceImage();
    return true;
}

bool ToolReferenceImages::selectAll()
{
    Q_FOREACH(KoShape *shape, shapeManager()->shapes()) {
        if (!shape->isSelectable()) continue;
        if (!shape->isVisible()) continue; // Giga Sketch: skip images on the Reference Board
        koSelection()->select(shape);
    }
    repaintDecorations();

    return true;
}

void ToolReferenceImages::deselect()
{
    koSelection()->deselectAll();
    repaintDecorations();
}

KisDocument *ToolReferenceImages::document() const
{
    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KIS_ASSERT(kisCanvas);
    return kisCanvas->imageView()->document();
}

QList<QAction *> ToolReferenceImagesFactory::createActionsImpl()
{
    QList<QAction *> defaultActions = DefaultToolFactory::createActionsImpl();
    QList<QAction *> actions;

    QStringList actionNames;
    actionNames << "object_order_front"
                << "object_order_raise"
                << "object_order_lower"
                << "object_order_back"
                << "object_transform_rotate_90_cw"
                << "object_transform_rotate_90_ccw"
                << "object_transform_rotate_180"
                << "object_transform_mirror_horizontally"
                << "object_transform_mirror_vertically"
                << "object_transform_reset";

    Q_FOREACH(QAction *action, defaultActions) {
        if (actionNames.contains(action->objectName())) {
            actions << action;
        } else {
            delete action;
        }
    }
    return actions;
}

// --- Giga Sketch: Reference Board -------------------------------------------

QVector<KisReferenceImage*> ToolReferenceImages::gigaTargets() const
{
    QVector<KisReferenceImage*> images;
    if (koSelection()) {
        Q_FOREACH (KoShape *shape, koSelection()->selectedEditableShapes()) {
            auto *reference = dynamic_cast<KisReferenceImage*>(shape);
            if (reference && !reference->isOnBoard()) images.append(reference);
        }
    }
    if (images.isEmpty()) {
        images = GigaReferenceBoard::canvasImages(m_layer.toStrongRef().data());
    }
    return images;
}

void ToolReferenceImages::gigaNormalize()
{
    const GigaReferenceBoard::Settings settings = GigaReferenceBoard::Settings::load();
    KisReferenceImage *matchTo = nullptr;
    if (koSelection() && !koSelection()->selectedEditableShapes().isEmpty()) {
        // "Match selected" = the image selected last.
        matchTo = dynamic_cast<KisReferenceImage*>(koSelection()->selectedEditableShapes().last());
    }
    GigaReferenceBoard::GeometryCommand *cmd = GigaReferenceBoard::normalizeOnCanvas(gigaTargets(), settings.normalizeMode, matchTo);
    if (!cmd) return;
    canvas()->addCommand(cmd);
    GigaReferenceBoard::animateOnCanvas(cmd);
}

void ToolReferenceImages::gigaArrange()
{
    const GigaReferenceBoard::Settings settings = GigaReferenceBoard::Settings::load();
    GigaReferenceBoard::GeometryCommand *cmd =
        GigaReferenceBoard::arrangeOnCanvas(gigaTargets(), settings, canvas(), m_layer.toStrongRef().data());
    if (!cmd) return;
    canvas()->addCommand(cmd);
    GigaReferenceBoard::animateOnCanvas(cmd);
}

void ToolReferenceImages::gigaSendToBoard()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;
    KUndo2Command *cmd = GigaReferenceBoard::sendToBoard(gigaTargets(), layer.data(), GigaReferenceBoard::Settings::load());
    if (!cmd) return;
    canvas()->addCommand(cmd);
    repaintDecorations();

    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    if (kisCanvas && kisCanvas->viewManager()) {
        // Open the Board panel if it is hidden, so the images don't seem to vanish.
        if (KisMainWindow *window = kisCanvas->viewManager()->mainWindow()) {
            QDockWidget *board = window->dockWidget(QStringLiteral("GigaReferenceBoard"));
            if (board && !board->isVisible()) {
                board->show();
                board->raise();
            }
        }
        kisCanvas->viewManager()->showFloatingMessage(i18n("Sent to the Reference Board panel"),
                                                      KisIconUtils::loadIcon("krita_tool_reference_images"));
    }
}

void ToolReferenceImages::gigaSendAllToCanvas()
{
    auto layer = m_layer.toStrongRef();
    if (!layer) return;
    KUndo2Command *cmd = GigaReferenceBoard::sendToCanvas(GigaReferenceBoard::boardImages(layer.data()));
    if (cmd) canvas()->addCommand(cmd);
}

void ToolReferenceImages::gigaResample()
{
    const QVector<KisReferenceImage*> images = gigaTargets();
    const QString summary = GigaReferenceBoard::resampleSummary(images);
    KUndo2Command *cmd = nullptr;
    {
        KisCursorOverrideLock cursorLock(Qt::BusyCursor); // big images take a moment to scale
        cmd = GigaReferenceBoard::resample(images);
    }
    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    if (!cmd) {
        if (kisCanvas && kisCanvas->viewManager()) {
            kisCanvas->viewManager()->showFloatingMessage(i18n("These references are already about their shown size"), QIcon());
        }
        return;
    }
    canvas()->addCommand(cmd);
    if (kisCanvas && kisCanvas->viewManager()) {
        kisCanvas->viewManager()->showFloatingMessage(i18n("Resampled: %1", summary), QIcon());
    }
}

// --- Giga Sketch: sticky notes ----------------------------------------------

void ToolReferenceImages::gigaAddNote()
{
    gigaSetPlacingNote(true);
    auto kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    if (kisCanvas && kisCanvas->viewManager()) {
        kisCanvas->viewManager()->showFloatingMessage(i18n("Click on the canvas to place the note (Esc cancels)"), QIcon());
    }
}

void ToolReferenceImages::gigaSetPlacingNote(bool placing)
{
    if (m_gigaPlacingNote == placing) return;
    m_gigaPlacingNote = placing;
    if (placing) {
        useCursor(Qt::CrossCursor);
    } else {
        // DefaultTool picks its cursor again on the next mouse move.
        useCursor(Qt::ArrowCursor);
    }
}

void ToolReferenceImages::mousePressEvent(KoPointerEvent *event)
{
    if (m_gigaPlacingNote && event->button() == Qt::LeftButton) {
        gigaSetPlacingNote(false);
        GigaNoteActions::addNote(dynamic_cast<KisCanvas2*>(canvas()), event->point, QString(), true);
        event->accept();
        return;
    }
    // A click (no drag) on the text of a note that is already the only
    // selected shape starts typing on release, like renaming a file.
    m_gigaClickNote = nullptr;
    if (event->button() == Qt::LeftButton && event->modifiers() == Qt::NoModifier && koSelection()
        && koSelection()->selectedShapes().size() == 1 && shapeManager()) {
        KoShape *shape = shapeManager()->shapeAt(event->point, KoFlake::ShapeOnTop);
        auto *reference = dynamic_cast<KisReferenceImage*>(shape);
        if (reference && reference->isNote() && koSelection()->isSelected(shape)) {
            GigaNote *note = static_cast<GigaNote*>(reference);
            const QPointF local = note->absoluteTransformation().inverted().map(event->point);
            auto *kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
            if (note->partAt(local, GigaNoteActions::pointsPerScreenPixel(kisCanvas), false) == GigaNote::BodyPart) {
                m_gigaClickNote = shape;
                m_gigaPressPoint = event->point;
            }
        }
    }
    DefaultTool::mousePressEvent(event);
}

void ToolReferenceImages::mouseReleaseEvent(KoPointerEvent *event)
{
    DefaultTool::mouseReleaseEvent(event);
    KoShape *pressed = m_gigaClickNote;
    m_gigaClickNote = nullptr;
    if (!pressed || event->button() != Qt::LeftButton) return;
    auto *kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    KisSharedPtr<KisReferenceImagesLayer> layer = m_layer.toStrongRef();
    if (!kisCanvas || !layer || !layer->shapes().contains(pressed)) return;
    // Moved more than a few screen pixels: it was a drag, not a click.
    const qreal moved = QLineF(event->point, m_gigaPressPoint).length() / GigaNoteActions::pointsPerScreenPixel(kisCanvas);
    if (moved > 3.0) return;
    GigaNote *note = static_cast<GigaNote*>(static_cast<KisReferenceImage*>(pressed));
    if (!note->isVisible() || note->isEditing()) return;
    const QPointF at = event->point;
    GigaNoteEditor::edit(kisCanvas, note, false, &at);
}

void ToolReferenceImages::mouseMoveEvent(KoPointerEvent *event)
{
    if (m_gigaPlacingNote) {
        useCursor(Qt::CrossCursor); // keep the crosshair over shapes too
        return;
    }
    DefaultTool::mouseMoveEvent(event);
}

void ToolReferenceImages::keyPressEvent(QKeyEvent *event)
{
    if (m_gigaPlacingNote && event->key() == Qt::Key_Escape) {
        gigaSetPlacingNote(false);
        event->accept();
        return;
    }
    DefaultTool::keyPressEvent(event);
}

void ToolReferenceImages::mouseDoubleClickEvent(KoPointerEvent *event)
{
    // Giga Sketch: double-click a note to type in it; on its top strip, to
    // collapse/expand it. Double-clicking a picture still does nothing.
    KoShapeManager *manager = shapeManager();
    if (!manager) return;
    KoShape *shape = manager->shapeAt(event->point, KoFlake::ShapeOnTop);
    auto *reference = dynamic_cast<KisReferenceImage*>(shape);
    if (!reference || !reference->isNote() || !reference->isVisible()) return;
    GigaNote *note = static_cast<GigaNote*>(reference);
    auto *kisCanvas = dynamic_cast<KisCanvas2*>(canvas());
    const QPointF local = note->absoluteTransformation().inverted().map(event->point);
    if (note->stripRect().contains(local)) {
        const bool collapse = !note->isCollapsed();
        GigaNoteActions::changeNotes(kisCanvas, {note}, collapse ? kundo2_i18n("Collapse Note") : kundo2_i18n("Expand Note"),
                                     [collapse](GigaNote::State &s) { s.collapsed = collapse; });
    } else {
        GigaNoteEditor::edit(kisCanvas, note, false, &event->point); // caret where you clicked
    }
    event->accept();
}

void ToolReferenceImages::gigaDeleteSelected()
{
    deleteSelection();
}
