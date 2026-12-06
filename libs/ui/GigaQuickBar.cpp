/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaQuickBar.h"
#include "GigaColorDrop.h"

#include <functional>

#include <QApplication>
#include <QContextMenuEvent>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QInputDialog>
#include <QMenu>
#include <QPainter>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>

#include <klocalizedstring.h>
#include <kundo2stack.h>

#include <KisDocument.h>
#include <KisPaletteChooser.h>
#include <KisPaletteEditor.h>
#include <KisPaletteModel.h>
#include <KisPopupButton.h>
#include <KisResourceLocator.h>
#include <KisResourceModel.h>
#include <KisResourceStorage.h>
#include <KisResourceUserOperations.h>
#include <KisStorageModel.h>
#include <KisViewManager.h>
#include <KoColorDisplayRendererInterface.h>
#include <KoFileDialog.h>
#include <KoResourceServerProvider.h>
#include <KisSwatch.h>
#include <KoResourceServer.h>
#include "KisResourceServerProvider.h"
#include "kis_paintop_preset.h"
#include <kis_canvas2.h>
#include <kis_canvas_resource_provider.h>
#include <kis_config.h>
#include <QHash>
#include <kis_display_color_converter.h>
#include <kis_icon.h>
#include <kis_paintop_box.h>
#include <kis_palette_view.h>

#include "GigaBrushPopup.h"

namespace {
const char kPaletteKey[] = "gigaQuickBarPalette";
const char kSectionsKey[] = "gigaQuickBarSections";
const int kRecentColors = 10;
const int kCell = 22;
const int kGap = 3;
} // namespace

/**
 * A row of color squares. Not a QObject (no moc needed): the owner sets the
 * callbacks. With fixedCells > 0 it always takes that many cells and draws the
 * unused ones as faint outlines (recent colors: no jumping width).
 */
class GigaSwatchStrip : public QWidget
{
public:
    struct Cell {
        QColor color;
        QString tip;
    };

    std::function<void(int, Qt::KeyboardModifiers)> onClick;
    std::function<void(int, const QPoint &)> onMenu; // -1 = not on a swatch
    int minCells {4};
    int preferredCells {12}; ///< asked for in sizeHint; more show if there is room
    int fixedCells {0};
    /// Palette row: fill the rest of the width with empty slots; a click on
    /// one calls onEmptyClick (adds the current color).
    bool fillWithEmpty {false};
    std::function<void()> onEmptyClick;
    QString emptyTip;

    explicit GigaSwatchStrip(QWidget *parent)
        : QWidget(parent)
    {
        setMouseTracking(true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setCells(const QVector<Cell> &cells)
    {
        m_cells = cells;
        m_hover = -1;
        // Never wider than all the swatches (the bar puts the rest of the
        // space on its left, so everything stays right-aligned).
        if (fixedCells <= 0 && !fillWithEmpty) setMaximumWidth(qMax(widthFor(m_cells.size()), widthFor(minCells)));
        updateGeometry();
        update();
    }

    int cellCount() const { return m_cells.size(); }

    void setCurrent(const QColor &color)
    {
        if (color == m_current) return;
        m_current = color;
        update();
    }

    /// Swatches that fit in the current width.
    int shown() const
    {
        const int fit = (width() + kGap) / (kCell + kGap);
        return qMax(0, qMin(int(m_cells.size()), fit));
    }

    /// Cells drawn, swatches plus empty slots.
    int slotCount() const
    {
        const int fit = (width() + kGap) / (kCell + kGap);
        if (fixedCells > 0) return qMin(fixedCells, fit);
        if (fillWithEmpty) return qMax(0, fit);
        return shown();
    }

    int slotAt(const QPoint &p) const
    {
        if (p.x() < 0 || p.y() < 0 || p.y() >= height()) return -1;
        const int i = p.x() / (kCell + kGap);
        if (i >= slotCount() || p.x() - i * (kCell + kGap) >= kCell) return -1;
        return i;
    }

    static int widthFor(int n) { return n <= 0 ? 0 : n * kCell + (n - 1) * kGap; }

    QSize sizeHint() const override
    {
        const int n = fixedCells > 0 ? fixedCells
            : fillWithEmpty ? preferredCells // not all swatches: a huge hint sends the bar into >>
                            : qMin(int(m_cells.size()), preferredCells);
        return QSize(widthFor(qMax(n, 1)), kCell + 4);
    }

    QSize minimumSizeHint() const override
    {
        const int n = fixedCells > 0 ? qMin(fixedCells, minCells) : qMin(int(m_cells.size()), minCells);
        return QSize(widthFor(qMax(n, 1)), kCell + 4);
    }

    int cellAt(const QPoint &p) const
    {
        if (p.x() < 0 || p.y() < 0 || p.y() >= height()) return -1;
        const int i = p.x() / (kCell + kGap);
        if (i >= shown() || p.x() - i * (kCell + kGap) >= kCell) return -1;
        return i;
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const qreal y = (height() - kCell) / 2.0;
        const int slots = slotCount();
        const QColor outline = palette().color(QPalette::Mid);
        for (int i = 0; i < slots; ++i) {
            const QRectF r(i * (kCell + kGap) + 0.5, y + 0.5, kCell - 1, kCell - 1);
            if (i >= m_cells.size()) {
                // Empty slot of the recent colors row.
                QColor faint = outline;
                faint.setAlpha(110);
                painter.setPen(QPen(faint, 1, Qt::DotLine));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(r, 3, 3);
                if (fillWithEmpty && i == m_hover) {
                    // Hovered empty palette slot: a "+" says a click adds here.
                    painter.setPen(QPen(palette().color(QPalette::Highlight), 1.5));
                    painter.drawRoundedRect(r.adjusted(-1, -1, 1, 1), 3.5, 3.5);
                    const QPointF c = r.center();
                    painter.drawLine(QPointF(c.x() - 4, c.y()), QPointF(c.x() + 4, c.y()));
                    painter.drawLine(QPointF(c.x(), c.y() - 4), QPointF(c.x(), c.y() + 4));
                }
                continue;
            }
            const QColor c = m_cells[i].color;
            if (c.alpha() < 255) {
                // Checkerboard under see-through swatches.
                painter.save();
                QPainterPath clip;
                clip.addRoundedRect(r, 3, 3);
                painter.setClipPath(clip);
                painter.fillRect(r, Qt::white);
                const int half = kCell / 2;
                painter.fillRect(QRectF(r.x(), r.y(), half, half), QColor(200, 200, 200));
                painter.fillRect(QRectF(r.x() + half, r.y() + half, half, half), QColor(200, 200, 200));
                painter.restore();
            }
            painter.setPen(QPen(QColor(0, 0, 0, 150), 1));
            painter.setBrush(c);
            painter.drawRoundedRect(r, 3, 3);
            if (m_current.isValid() && c.rgb() == m_current.rgb()) {
                // The current foreground color: white ring inside a dark one.
                painter.setBrush(Qt::NoBrush);
                painter.setPen(QPen(QColor(255, 255, 255, 230), 1.5));
                painter.drawRoundedRect(r.adjusted(2, 2, -2, -2), 2, 2);
            }
            if (i == m_hover) {
                painter.setBrush(Qt::NoBrush);
                painter.setPen(QPen(palette().color(QPalette::Highlight), 1.5));
                painter.drawRoundedRect(r.adjusted(-1, -1, 1, 1), 3.5, 3.5);
            }
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(event);
            return;
        }
        const int i = slotAt(event->pos());
        if (i >= 0 && i < m_cells.size()) {
            if (onClick) onClick(i, event->modifiers());
        } else if (i >= 0 && fillWithEmpty && onEmptyClick) {
            onEmptyClick();
        }
        event->accept();
    }

    void contextMenuEvent(QContextMenuEvent *event) override
    {
        if (onMenu) {
            onMenu(cellAt(event->pos()), event->globalPos());
            event->accept();
        } else {
            QWidget::contextMenuEvent(event);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const int i = fillWithEmpty ? slotAt(event->pos()) : cellAt(event->pos());
        if (i != m_hover) {
            m_hover = i;
            update();
        }
    }

    void leaveEvent(QEvent *) override
    {
        m_hover = -1;
        update();
    }

    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::ToolTip) {
            QHelpEvent *help = static_cast<QHelpEvent *>(event);
            const int i = cellAt(help->pos());
            const int slot = slotAt(help->pos());
            if (i >= 0 && !m_cells[i].tip.isEmpty()) {
                QToolTip::showText(help->globalPos(), m_cells[i].tip, this);
            } else if (i < 0 && slot >= 0 && fillWithEmpty && !emptyTip.isEmpty()) {
                QToolTip::showText(help->globalPos(), emptyTip, this);
            } else {
                QToolTip::hideText();
            }
            return true;
        }
        return QWidget::event(event);
    }

private:
    QVector<Cell> m_cells;
    QColor m_current;
    int m_hover {-1};
};

namespace {
QWidget *makeSeparator(QWidget *parent)
{
    QFrame *line = new QFrame(parent);
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Plain);
    line->setFixedSize(1, kCell);
    line->setStyleSheet(QStringLiteral("color: palette(mid);"));
    return line;
}

bool isGlobalPalette(KoColorSetSP palette)
{
    // Same test as the Palette panel: palettes stored in a document live in a
    // "memory" storage and are saved with the document instead.
    KisResourceModel model(ResourceType::Palettes);
    const QModelIndex index = model.indexForResource(palette);
    if (!index.isValid()) return false;
    bool ok = false;
    const int storageId = model.data(index, Qt::UserRole + KisAllResourcesModel::StorageId).toInt(&ok);
    if (!ok) return false;
    KisStorageModel storageModel;
    KisResourceStorageSP storage = storageModel.storageForId(storageId);
    return storage && storage->type() != KisResourceStorage::StorageType::Memory;
}
} // namespace

GigaQuickBar::GigaQuickBar(KisViewManager *viewManager, KisCanvasResourceProvider *resourceProvider, QWidget *parent)
    : QWidget(parent)
    , m_viewManager(viewManager)
    , m_resourceProvider(resourceProvider)
{
    setObjectName(QStringLiteral("GigaQuickBar"));
    // Expanding: the toolbar gives it the free space next to the spacer, and the
    // palette strip shows as many swatches as fit in it.
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    const int sections = KisConfig(true).readEntry<int>(kSectionsKey, 7);
    for (int i = 0; i < 3; ++i) m_visible[i] = sections & (1 << i);
    if (!(sections & 7)) m_visible[Palette] = true;

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(8, 0, 6, 0);
    m_layout->setSpacing(6);
    // Keeps the sections right-aligned when the palette row is hidden; when it
    // shows, its empty slots take the space instead (stretch 0 < palette's 100).
    m_layout->addStretch(0);

    // Recent brushes.
    m_brushRow = new QWidget(this);
    m_brushLayout = new QHBoxLayout(m_brushRow);
    m_brushLayout->setContentsMargins(0, 0, 0, 0);
    m_brushLayout->setSpacing(1);
    m_layout->addWidget(m_brushRow);
    m_brushSeparator = makeSeparator(this);
    m_layout->addWidget(m_brushSeparator);

    // Recent colors.
    m_recentStrip = new GigaSwatchStrip(this);
    m_recentStrip->fixedCells = kRecentColors;
    m_recentStrip->minCells = 4; // fewer when the window is narrow
    m_recentStrip->setMaximumWidth(GigaSwatchStrip::widthFor(kRecentColors));
    m_recentStrip->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_recentStrip->setToolTip(i18n("Recent colors"));
    m_recentStrip->onClick = [this](int i, Qt::KeyboardModifiers mods) {
        pickRecentColor(i, mods & Qt::ShiftModifier);
    };
    m_recentStrip->onMenu = [this](int, const QPoint &pos) {
        QMenu menu(this);
        buildMenu(&menu, -1, false);
        menu.exec(pos);
    };
    m_layout->addWidget(m_recentStrip);
    m_colorSeparator = makeSeparator(this);
    m_layout->addWidget(m_colorSeparator);

    // Palette swatches.
    m_model = new KisPaletteModel(this);
    m_paletteSection = new QWidget(this);
    QHBoxLayout *paletteLayout = new QHBoxLayout(m_paletteSection);
    paletteLayout->setContentsMargins(0, 0, 0, 0);
    paletteLayout->setSpacing(4);

    m_paletteChooser = new KisPaletteChooser(this);
    m_paletteButton = new KisPopupButton(m_paletteSection);
    m_paletteButton->setAutoRaise(true);
    m_paletteButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_paletteButton->setArrowVisible(false);
    m_paletteButton->setPopupWidget(m_paletteChooser);
    paletteLayout->addWidget(m_paletteButton);

    m_paletteStrip = new GigaSwatchStrip(m_paletteSection);
    m_paletteStrip->minCells = 3;
    m_paletteStrip->fillWithEmpty = true;
    m_paletteStrip->preferredCells = 16; // asks the toolbar for room; more show if there is space
    m_paletteStrip->emptyTip = i18n("Click to add the current color to this palette");
    m_paletteStrip->onEmptyClick = [this]() { addCurrentColor(); };
    m_paletteStrip->onClick = [this](int i, Qt::KeyboardModifiers mods) {
        pickPaletteSwatch(i, mods & Qt::ShiftModifier);
    };
    m_paletteStrip->onMenu = [this](int i, const QPoint &pos) { showPaletteMenu(i, pos); };
    // Giga Sketch: drag a swatch onto the canvas to fill there (GigaColorDrop).
    GigaColorDrop::watch(m_paletteStrip, [this](const QPoint &p) -> std::optional<KoColor> {
        const int i = m_paletteStrip->cellAt(p);
        if (i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return std::nullopt;
        return m_model->getSwatch(m_swatches[i]).color();
    });
    GigaColorDrop::watch(m_recentStrip, [this](const QPoint &p) -> std::optional<KoColor> {
        const int i = m_recentStrip->cellAt(p);
        if (i < 0 || i >= m_recentColors.size()) return std::nullopt;
        return m_recentColors[i];
    });
    paletteLayout->addWidget(m_paletteStrip, 1);

    m_addButton = new QToolButton(m_paletteSection);
    m_addButton->setAutoRaise(true);
    m_addButton->setIcon(KisIconUtils::loadIcon(QStringLiteral("list-add")));
    m_addButton->setIconSize(QSize(18, 18));
    m_addButton->setToolTip(i18n("Add the current color to this palette"));
    connect(m_addButton, &QToolButton::clicked, this, &GigaQuickBar::addCurrentColor);
    paletteLayout->addWidget(m_addButton);

    m_paletteView = new KisPaletteView();
    m_paletteView->setPaletteModel(m_model);
    m_paletteView->setAllowModification(false);
    m_paletteView->setFixedSize(QSize(330, 260));
    connect(m_paletteView, &QAbstractItemView::clicked, this, [this](const QModelIndex &index) {
        if (QApplication::mouseButtons() & Qt::RightButton) return;
        const int i = indexOfSwatch(index);
        if (i >= 0) pickPaletteSwatch(i, QApplication::keyboardModifiers() & Qt::ShiftModifier);
    });
    m_paletteView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_paletteView, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        showPaletteMenu(indexOfSwatch(m_paletteView->indexAt(pos)), m_paletteView->viewport()->mapToGlobal(pos));
    });
    m_moreButton = new KisPopupButton(m_paletteSection);
    m_moreButton->setAutoRaise(true);
    m_moreButton->setArrowVisible(false);
    m_moreButton->setText(QStringLiteral("⋯"));
    m_moreButton->setToolTip(i18n("Show the whole palette"));
    m_moreButton->setPopupWidget(m_paletteView);
    paletteLayout->addWidget(m_moreButton);
    m_layout->addWidget(m_paletteSection, 100);

    connect(m_model, &QAbstractItemModel::modelReset, this, &GigaQuickBar::schedulePaletteRefresh);
    connect(m_model, &QAbstractItemModel::layoutChanged, this, &GigaQuickBar::schedulePaletteRefresh);
    connect(m_model, &QAbstractItemModel::dataChanged, this, &GigaQuickBar::schedulePaletteRefresh);
    connect(m_model, &QAbstractItemModel::rowsInserted, this, &GigaQuickBar::schedulePaletteRefresh);
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, &GigaQuickBar::schedulePaletteRefresh);
    connect(m_model, &KisPaletteModel::sigPaletteModified, this, &GigaQuickBar::schedulePaletteRefresh);

    connect(m_paletteChooser, &KisPaletteChooser::sigPaletteSelected, this, &GigaQuickBar::slotPaletteChosen);
    connect(m_paletteChooser, &KisPaletteChooser::sigAddPalette, this, &GigaQuickBar::slotAddPalette);
    connect(m_paletteChooser, &KisPaletteChooser::sigImportPalette, this, &GigaQuickBar::slotImportPalette);
    connect(m_paletteChooser, &KisPaletteChooser::sigRemovePalette, this, &GigaQuickBar::slotRemovePalette);
    connect(m_paletteChooser, &KisPaletteChooser::sigExportPalette, this, &GigaQuickBar::exportPalette);
    connect(KisResourceLocator::instance(), &KisResourceLocator::storageRemoved, this, &GigaQuickBar::slotStorageRemoved);

    if (m_resourceProvider) {
        connect(m_resourceProvider, &KisCanvasResourceProvider::sigFGColorUsed, this, &GigaQuickBar::slotColorUsed);
        connect(m_resourceProvider, &KisCanvasResourceProvider::sigFGColorChanged, this, &GigaQuickBar::slotFGColorChanged);
        connect(m_resourceProvider->resourceManager(), &KoCanvasResourceProvider::canvasResourceChanged,
                this, &GigaQuickBar::slotCanvasResourceChanged);
    }
    if (m_viewManager) {
        connect(m_viewManager, &KisViewManager::viewChanged, this, &GigaQuickBar::slotViewChanged);
    }

    // The palette this bar showed last time; else the Palette panel's.
    KoResourceServer<KoColorSet> *server = KoResourceServerProvider::instance()->paletteServer();
    KisConfig cfg(true);
    QString name = cfg.readEntry<QString>(kPaletteKey, QString());
    KoColorSetSP initial = name.isEmpty() ? KoColorSetSP() : server->resource(QString(), QString(), name);
    if (!initial) initial = server->resource(QString(), QString(), cfg.defaultPalette());
    if (initial) {
        m_model->setColorSet(initial);
        m_paletteChooser->setCurrentItem(initial);
    }

    slotViewChanged();
    rebuildBrushes();
    refreshRecentColors();
    refreshPalette();
    updateVisibility();
}

GigaQuickBar::~GigaQuickBar()
{
    savePaletteIfModified(palette(), nullptr);
    // m_paletteView and m_paletteChooser belong to their buttons' popup frames.
}

void GigaQuickBar::setPaintToolActive(bool paintTool)
{
    if (m_paintTool == paintTool) return;
    m_paintTool = paintTool;
    updateVisibility();
}

// ---- recent brushes ----

void GigaQuickBar::slotCanvasResourceChanged(int key, const QVariant &)
{
    if (key == KoCanvasResource::CurrentPaintOpPreset) {
        // KisPaintopBox records the recent brush in its own handler of this
        // signal; read the list after that has run.
        QTimer::singleShot(0, this, &GigaQuickBar::rebuildBrushes);
    }
}

void GigaQuickBar::rebuildBrushes()
{
    KisPaintOpPresetSP current = m_resourceProvider ? m_resourceProvider->currentPreset() : KisPaintOpPresetSP();
    const QStringList names = GigaBrushPopup::recentPresetNames();
    const QString state = names.join(QLatin1Char('\n')) + QLatin1Char('\t') + (current ? current->name() : QString());
    if (m_brushRow->property("gigaState").toString() == state && m_brushLayout->count() > 0) return;
    m_brushRow->setProperty("gigaState", state);

    // Reuse the buttons that are already there (switching between two brushes
    // only swaps their order and the highlight): no widget churn and no
    // resource-database lookups on every brush switch. Only brushes new to the
    // list are looked up.
    QHash<QString, QToolButton *> existing;
    while (QLayoutItem *item = m_brushLayout->takeAt(0)) {
        if (QToolButton *button = qobject_cast<QToolButton *>(item->widget())) {
            existing.insert(button->property("gigaPresetName").toString(), button);
        }
        delete item; // the layout item only, the button is kept
    }
    KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
    for (const QString &name : names) {
        QToolButton *button = existing.take(name);
        if (!button) {
            KisPaintOpPresetSP preset = server ? server->resource(QString(), QString(), name) : KisPaintOpPresetSP();
            if (!preset) continue;
            button = new QToolButton(m_brushRow);
            button->setAutoRaise(true);
            button->setCheckable(true);
            button->setIconSize(QSize(22, 22));
            button->setIcon(QIcon(QPixmap::fromImage(preset->image())));
            button->setToolTip(name);
            button->setProperty("gigaPresetName", name);
            connect(button, &QToolButton::clicked, this, [this, name, button]() {
                button->setChecked(true); // a click on the current brush keeps it marked
                KisPaintOpPresetResourceServer *server = KisResourceServerProvider::instance()->paintOpPresetServer();
                KisPaintOpPresetSP preset = server ? server->resource(QString(), QString(), name) : KisPaintOpPresetSP();
                if (preset && m_viewManager && m_viewManager->paintOpBox()) m_viewManager->paintOpBox()->resourceSelected(preset);
            });
        }
        const bool isCurrent = current && current->name() == name;
        button->setChecked(isCurrent);
        if (isCurrent) {
            // the brush may have been saved with a new thumbnail (no lookup needed)
            button->setIcon(QIcon(QPixmap::fromImage(current->image())));
        }
        m_brushLayout->addWidget(button);
    }
    qDeleteAll(existing); // brushes that dropped off the list
    updateVisibility();
}

QList<QToolButton *> GigaQuickBar::brushButtons() const
{
    // in the order shown (buttons are reused, so creation order can differ)
    QList<QToolButton *> buttons;
    for (int i = 0; i < m_brushLayout->count(); ++i) {
        if (QToolButton *button = qobject_cast<QToolButton *>(m_brushLayout->itemAt(i)->widget())) {
            buttons.append(button);
        }
    }
    return buttons;
}

// ---- recent colors ----

void GigaQuickBar::slotColorUsed(const KoColor &color)
{
    for (int i = 0; i < m_recentColors.size(); ++i) {
        if (m_recentColors[i] == color) {
            if (i == 0) return;
            m_recentColors.removeAt(i);
            break;
        }
    }
    m_recentColors.prepend(color);
    while (m_recentColors.size() > kRecentColors) m_recentColors.removeLast();
    refreshRecentColors();
}

void GigaQuickBar::slotFGColorChanged(const KoColor &color)
{
    const QColor shown = toDisplay(color);
    m_recentStrip->setCurrent(shown);
    m_paletteStrip->setCurrent(shown);
}

void GigaQuickBar::refreshRecentColors()
{
    QVector<GigaSwatchStrip::Cell> cells;
    for (const KoColor &color : m_recentColors) {
        const QColor q = toDisplay(color);
        cells.append({q, i18n("Recent color %1\nClick: foreground, Shift+click: background", q.name())});
    }
    m_recentStrip->setCells(cells);
    if (m_resourceProvider) m_recentStrip->setCurrent(toDisplay(m_resourceProvider->fgColor()));
}

int GigaQuickBar::recentColorCount() const
{
    return m_recentColors.size();
}

KoColor GigaQuickBar::recentColor(int i) const
{
    return m_recentColors.value(i);
}

void GigaQuickBar::pickRecentColor(int i, bool background)
{
    if (!m_resourceProvider || i < 0 || i >= m_recentColors.size()) return;
    const KoColor color = m_recentColors[i];
    if (background) {
        m_resourceProvider->setBGColor(color);
    } else {
        m_resourceProvider->setFGColor(color);
    }
}

// ---- palette ----

KoColorSetSP GigaQuickBar::palette() const
{
    return m_model->colorSet();
}

void GigaQuickBar::setPalette(KoColorSetSP palette)
{
    KoColorSetSP old = this->palette();
    if (old == palette) return;
    savePaletteIfModified(old, m_viewManager ? m_viewManager->mainWindowAsQWidget() : nullptr);
    m_model->setColorSet(palette);
    if (palette) {
        KisConfig(false).writeEntry<QString>(kPaletteKey, palette->name());
        m_paletteChooser->setCurrentItem(palette);
    }
    refreshPalette();
}

void GigaQuickBar::slotPaletteChosen(KoColorSetSP palette)
{
    if (!palette || palette == this->palette()) return;
    setPalette(palette);
    m_paletteButton->hidePopupWidget();
}

void GigaQuickBar::slotAddPalette()
{
    m_paletteButton->hidePopupWidget();
    KisPaletteEditor editor;
    editor.setView(m_viewManager);
    if (KoColorSetSP palette = editor.addPalette()) setPalette(palette);
}

void GigaQuickBar::slotImportPalette()
{
    m_paletteButton->hidePopupWidget();
    // The importer asks whether to store it in the document and then uses it.
    if (!m_viewManager || !m_viewManager->document()) return;
    KisPaletteEditor editor;
    editor.setView(m_viewManager);
    if (KoColorSetSP palette = editor.importPalette()) setPalette(palette);
}

void GigaQuickBar::slotRemovePalette(KoColorSetSP palette)
{
    if (!palette) return;
    if (palette == this->palette()) {
        m_model->setColorSet(KoColorSetSP());
        refreshPalette();
    }
    KisPaletteEditor editor;
    editor.setView(m_viewManager);
    editor.removePalette(palette);
}

void GigaQuickBar::exportPalette(KoColorSetSP palette)
{
    if (!palette) return;
    m_paletteButton->hidePopupWidget();
    KoFileDialog dialog(this, KoFileDialog::SaveFile, QStringLiteral("Save Palette"));
    dialog.setCaption(i18n("Export Palette"));
    dialog.setDefaultDir(palette->filename());
    dialog.setMimeTypeFilters(QStringList() << QStringLiteral("application/x-krita-palette"));
    const QString path = dialog.filename();
    if (path.isEmpty()) return;
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) palette->saveToDevice(&file);
}

void GigaQuickBar::slotStorageRemoved(const QString &)
{
    // A document with its own palettes was closed: drop the palette if it was one of them.
    QTimer::singleShot(0, this, [this]() {
        KoColorSetSP current = palette();
        if (!current) return;
        KoResourceServer<KoColorSet> *server = KoResourceServerProvider::instance()->paletteServer();
        if (!server->resource(QString(), QString(), current->name())) {
            m_model->setColorSet(server->resource(QString(), QString(), KisConfig(true).defaultPalette()));
            refreshPalette();
        }
    });
}

void GigaQuickBar::schedulePaletteRefresh()
{
    if (m_paletteRefreshQueued) return;
    m_paletteRefreshQueued = true;
    QTimer::singleShot(0, this, &GigaQuickBar::refreshPalette);
}

void GigaQuickBar::refreshPalette()
{
    m_paletteRefreshQueued = false;
    m_swatches.clear();
    QVector<GigaSwatchStrip::Cell> cells;
    if (palette()) {
        const int rows = m_model->rowCount();
        const int columns = m_model->columnCount();
        for (int row = 0; row < rows; ++row) {
            if (m_model->data(m_model->index(row, 0), KisPaletteModel::IsGroupNameRole).toBool()) continue;
            for (int column = 0; column < columns; ++column) {
                const QModelIndex index = m_model->index(row, column);
                if (!m_model->data(index, KisPaletteModel::CheckSlotRole).toBool()) continue;
                m_swatches.append(QPersistentModelIndex(index));
                const QColor color = m_model->data(index, Qt::BackgroundRole).value<QBrush>().color();
                QString tip = m_model->data(index, Qt::DisplayRole).toString();
                cells.append({color, tip + i18n("\nClick: foreground, Shift+click: background, right-click: edit")});
            }
        }
    }
    m_paletteStrip->setCells(cells);
    if (m_resourceProvider) m_paletteStrip->setCurrent(toDisplay(m_resourceProvider->fgColor()));
    m_addButton->setEnabled(canEditPalette());
    m_moreButton->setEnabled(bool(palette()));
    updatePaletteButton();
    updateGeometry();
}

void GigaQuickBar::updatePaletteButton()
{
    KoColorSetSP current = palette();
    const QString name = current ? current->name() : i18n("Palette");
    const QString elided = m_paletteButton->fontMetrics().elidedText(name, Qt::ElideRight, 90);
    m_paletteButton->setText(elided + QStringLiteral(" ▾"));
    m_paletteButton->setToolTip(current
        ? i18n("Palette shown here: %1\nClick to choose another one (the Palette panel keeps its own)", name)
        : i18n("Choose a palette to show here"));
}

QWidget *GigaQuickBar::paletteButton() const
{
    return m_paletteButton;
}

int GigaQuickBar::paletteSwatchCount() const
{
    return m_swatches.size();
}

int GigaQuickBar::paletteSwatchesShown() const
{
    return m_paletteSection->isVisible() ? m_paletteStrip->shown() : 0;
}

int GigaQuickBar::indexOfSwatch(const QModelIndex &index) const
{
    if (!index.isValid()) return -1;
    for (int i = 0; i < m_swatches.size(); ++i) {
        if (m_swatches[i] == index) return i;
    }
    return -1;
}

KoColor GigaQuickBar::paletteSwatchColor(int i) const
{
    if (i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return KoColor();
    return m_model->getSwatch(m_swatches[i]).color();
}

QString GigaQuickBar::swatchName(int i) const
{
    if (i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return QString();
    return m_model->getSwatch(m_swatches[i]).name();
}

void GigaQuickBar::pickPaletteSwatch(int i, bool background)
{
    if (!m_resourceProvider || i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return;
    const KoColor color = m_model->getSwatch(m_swatches[i]).color();
    if (background) {
        m_resourceProvider->setBGColor(color);
    } else {
        m_resourceProvider->setFGColor(color);
    }
}

bool GigaQuickBar::canEditPalette() const
{
    KoColorSetSP current = palette();
    return current && !current->isLocked() && m_resourceProvider;
}

void GigaQuickBar::addCurrentColor()
{
    KoColorSetSP current = palette();
    if (!canEditPalette()) return;
    KisSwatch swatch(m_resourceProvider->fgColor());
    const QString number = QString::number(current->colorCount() + 1);
    swatch.setId(number);
    swatch.setName(i18nc("Default name for a color swatch", "Color %1", number));
    m_model->addSwatch(swatch);
    markPaletteModified();
}

void GigaQuickBar::setSwatchToCurrentColor(int i)
{
    if (!canEditPalette() || i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return;
    const QModelIndex index = m_swatches[i];
    KisSwatch swatch = m_model->getSwatch(index);
    swatch.setColor(m_resourceProvider->fgColor());
    m_model->setSwatch(swatch, index);
    markPaletteModified();
}

void GigaQuickBar::renameSwatch(int i, const QString &name)
{
    if (!canEditPalette() || i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return;
    const QModelIndex index = m_swatches[i];
    KisSwatch swatch = m_model->getSwatch(index);
    if (swatch.name() == name) return;
    swatch.setName(name);
    m_model->setSwatch(swatch, index);
    markPaletteModified();
}

void GigaQuickBar::removeSwatch(int i)
{
    if (!canEditPalette() || i < 0 || i >= m_swatches.size() || !m_swatches[i].isValid()) return;
    m_model->removeSwatch(m_swatches[i], false);
    markPaletteModified();
}

void GigaQuickBar::markPaletteModified()
{
    // Like KisPaletteEditor::slotSetDocumentModified, with null checks: a
    // palette stored in the document marks the document as changed.
    KoColorSetSP current = palette();
    if (!current) return;
    KisDocument *document = m_viewManager ? m_viewManager->document() : nullptr;
    if (document && current->storageLocation() == document->linkedResourcesStorageId()) {
        KisResourceUserOperations::updateResourceWithUserInput(m_viewManager->mainWindowAsQWidget(), current);
        document->setModified(true);
    }
    current->setDirty(true);
    schedulePaletteRefresh();
}

void GigaQuickBar::savePaletteIfModified(KoColorSetSP palette, QWidget *dialogParent)
{
    // Same as the Palette panel: changed palettes are written as a new version
    // when you switch away from them and when the window closes.
    if (!palette || !palette->isDirty() || !isGlobalPalette(palette)) return;
    KisResourceUserOperations::updateResourceWithUserInput(dialogParent, palette);
}

// ---- menus and sections ----

void GigaQuickBar::showPaletteMenu(int swatch, const QPoint &globalPos)
{
    QMenu menu(this);
    buildMenu(&menu, swatch, true);
    menu.exec(globalPos);
}

void GigaQuickBar::buildMenu(QMenu *menu, int swatch, bool paletteItems)
{
    KoColorSetSP current = palette();
    if (paletteItems && current) {
        const bool editable = canEditPalette();
        if (swatch >= 0) {
            QAction *set = menu->addAction(i18n("Set to Current Color"), this, [this, swatch]() { setSwatchToCurrentColor(swatch); });
            set->setEnabled(editable);
            QAction *rename = menu->addAction(i18n("Rename..."), this, [this, swatch]() {
                bool ok = false;
                const QString name = QInputDialog::getText(this, i18n("Rename Swatch"), i18n("Name:"),
                                                           QLineEdit::Normal, swatchName(swatch), &ok);
                if (ok) renameSwatch(swatch, name);
            });
            rename->setEnabled(editable);
            QAction *remove = menu->addAction(i18n("Remove"), this, [this, swatch]() { removeSwatch(swatch); });
            remove->setEnabled(editable);
            menu->addSeparator();
        }
        QAction *add = menu->addAction(KisIconUtils::loadIcon(QStringLiteral("list-add")), i18n("Add Current Color"),
                                       this, &GigaQuickBar::addCurrentColor);
        add->setEnabled(editable);
        KUndo2Stack *undo = current->undoStack();
        QAction *undoAction = menu->addAction(i18n("Undo Palette Change"), this, [this]() {
            if (KoColorSetSP p = palette()) { p->undoStack()->undo(); markPaletteModified(); }
        });
        undoAction->setEnabled(editable && undo && undo->canUndo());
        QAction *redoAction = menu->addAction(i18n("Redo Palette Change"), this, [this]() {
            if (KoColorSetSP p = palette()) { p->undoStack()->redo(); markPaletteModified(); }
        });
        redoAction->setEnabled(editable && undo && undo->canRedo());
        if (current->isLocked()) {
            menu->addAction(i18n("This palette is locked (unlock it in the Palette panel)"))->setEnabled(false);
        }
        menu->addSeparator();
    }

    const QString labels[3] = {i18n("Show Recent Brushes"), i18n("Show Recent Colors"), i18n("Show Palette Swatches")};
    int visibleCount = 0;
    for (bool v : m_visible) visibleCount += v ? 1 : 0;
    for (int i = 0; i < 3; ++i) {
        QAction *toggle = menu->addAction(labels[i]);
        toggle->setCheckable(true);
        toggle->setChecked(m_visible[i]);
        // Keep at least one section, or there is nothing left to right-click.
        toggle->setEnabled(!(m_visible[i] && visibleCount == 1));
        connect(toggle, &QAction::toggled, this, [this, i](bool on) { setSectionVisible(Section(i), on); });
    }
}

void GigaQuickBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    const bool onPalette = m_paletteSection->isVisible()
        && m_paletteSection->geometry().contains(event->pos());
    buildMenu(&menu, -1, onPalette);
    menu.exec(event->globalPos());
    event->accept();
}

bool GigaQuickBar::sectionVisible(Section section) const
{
    return m_visible[section];
}

void GigaQuickBar::setSectionVisible(Section section, bool visible)
{
    if (m_visible[section] == visible) return;
    m_visible[section] = visible;
    int bits = 0;
    for (int i = 0; i < 3; ++i) bits |= m_visible[i] ? (1 << i) : 0;
    KisConfig(false).writeEntry<int>(kSectionsKey, bits);
    updateVisibility();
}

void GigaQuickBar::updateVisibility()
{
    const bool brushes = m_visible[Brushes] && m_paintTool && m_brushLayout->count() > 0;
    const bool colors = m_visible[Colors];
    const bool palette = m_visible[Palette];
    m_brushRow->setVisible(brushes);
    m_brushSeparator->setVisible(brushes && (colors || palette));
    m_recentStrip->setVisible(colors);
    m_colorSeparator->setVisible(colors && palette);
    m_paletteSection->setVisible(palette);
    updateGeometry();
}

// ---- display colors ----

QColor GigaQuickBar::toDisplay(const KoColor &color) const
{
    if (m_displayRenderer) {
        return static_cast<KoColorDisplayRendererInterface *>(m_displayRenderer.data())->toQColor(color);
    }
    return color.toQColor();
}

void GigaQuickBar::slotDisplayChanged()
{
    refreshRecentColors();
}

void GigaQuickBar::slotViewChanged()
{
    KisCanvas2 *canvas = m_viewManager ? m_viewManager->canvasBase() : nullptr;
    const KoColorDisplayRendererInterface *renderer =
        canvas && canvas->displayColorConverter() ? canvas->displayColorConverter()->displayRendererInterface() : nullptr;
    QObject *rendererObject = const_cast<KoColorDisplayRendererInterface *>(renderer);
    if (rendererObject == m_displayRenderer.data()) return;

    if (m_displayRenderer) disconnect(m_displayRenderer, nullptr, this, nullptr);
    m_displayRenderer = rendererObject;
    m_model->setDisplayRenderer(renderer);
    if (rendererObject) {
        connect(rendererObject, SIGNAL(displayConfigurationChanged()), this, SLOT(schedulePaletteRefresh()));
        connect(rendererObject, SIGNAL(displayConfigurationChanged()), this, SLOT(slotDisplayChanged()));
        connect(rendererObject, &QObject::destroyed, this, [this]() {
            // The canvas went away: back to plain colors until the next view.
            m_model->setDisplayRenderer(nullptr);
            schedulePaletteRefresh();
        });
    }
    refreshRecentColors();
    schedulePaletteRefresh();
}
