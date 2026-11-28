/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_QUICK_BAR_H
#define GIGA_QUICK_BAR_H

#include <QPersistentModelIndex>
#include <QPointer>
#include <QVector>
#include <QWidget>

#include <KoColor.h>
#include <KoColorSet.h>
#include <KoResource.h>

#include "kritaui_export.h"

class GigaSwatchStrip;
class KisCanvasResourceProvider;
class KisPaletteChooser;
class KisPaletteModel;
class KisPaletteView;
class KisPopupButton;
class KisViewManager;
class QHBoxLayout;
class QMenu;
class QToolButton;

/**
 * Giga Sketch: the strip on the right of the top options bar (toolbar action
 * "giga_quick_bar", one per main window, made by KisPaintopBox).
 *
 * Three sections, each can be hidden from the right-click menu:
 *  - recent brushes: same list as the right-click brush popup
 *    (GigaBrushPopup::recentPresetNames()); click = switch brush;
 *  - recent colors: the last foreground colors painted with, newest first;
 *  - palette swatches: a palette chosen here (its own choice, saved as
 *    "gigaQuickBarPalette"; independent of the Palette panel). Click = foreground,
 *    Shift+click = background, + adds the current color, right-click edits.
 *    Edits go to the shared KoColorSet, so the Palette panel updates too; they
 *    use the palette's own undo stack, and are saved like the Palette panel
 *    saves them (when switching palette and when the window closes).
 *
 * GUI thread only; nothing here runs during a stroke except a repaint of the
 * recent colors when a stroke starts with a new color.
 */
class KRITAUI_EXPORT GigaQuickBar : public QWidget
{
    Q_OBJECT
public:
    GigaQuickBar(KisViewManager *viewManager, KisCanvasResourceProvider *resourceProvider, QWidget *parent);
    ~GigaQuickBar() override;

    /// Recent brushes only make sense for paint tools (called by KisPaintopBox).
    void setPaintToolActive(bool paintTool);

    // Used by the menu and by the self-test.
    KoColorSetSP palette() const;
    void setPalette(KoColorSetSP palette);
    int paletteSwatchCount() const;     ///< swatches in the palette (all groups)
    int paletteSwatchesShown() const;   ///< swatches that fit in the bar
    KoColor paletteSwatchColor(int i) const;
    void pickPaletteSwatch(int i, bool background);
    void addCurrentColor();
    void setSwatchToCurrentColor(int i);
    void renameSwatch(int i, const QString &name);
    QString swatchName(int i) const;
    void removeSwatch(int i);
    int recentColorCount() const;
    KoColor recentColor(int i) const;
    void pickRecentColor(int i, bool background);
    QList<QToolButton *> brushButtons() const;
    QWidget *paletteButton() const;

    enum Section { Brushes = 0, Colors, Palette };
    bool sectionVisible(Section section) const;
    void setSectionVisible(Section section, bool visible);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private Q_SLOTS:
    void slotCanvasResourceChanged(int key, const QVariant &value);
    void slotColorUsed(const KoColor &color);
    void slotFGColorChanged(const KoColor &color);
    void slotPaletteChosen(KoColorSetSP palette);
    void slotViewChanged();
    void slotDisplayChanged();
    void slotStorageRemoved(const QString &location);
    void slotAddPalette();
    void slotImportPalette();
    void slotRemovePalette(KoColorSetSP palette);
    void rebuildBrushes();
    void schedulePaletteRefresh();
    void refreshPalette();

private:
    void buildMenu(QMenu *menu, int paletteSwatch, bool paletteItems);
    void exportPalette(KoColorSetSP palette);
    void showPaletteMenu(int swatch, const QPoint &globalPos);
    void refreshRecentColors();
    void updateVisibility();
    void updatePaletteButton();
    void markPaletteModified();
    void savePaletteIfModified(KoColorSetSP palette, QWidget *dialogParent);
    bool canEditPalette() const;
    QColor toDisplay(const KoColor &color) const;
    int indexOfSwatch(const QModelIndex &index) const;

    QPointer<KisViewManager> m_viewManager;
    QPointer<KisCanvasResourceProvider> m_resourceProvider;
    bool m_paintTool {true};
    bool m_visible[3] {true, true, true};
    bool m_paletteRefreshQueued {false};

    QHBoxLayout *m_layout {nullptr};
    QWidget *m_brushRow {nullptr};
    QHBoxLayout *m_brushLayout {nullptr};
    QWidget *m_brushSeparator {nullptr};
    GigaSwatchStrip *m_recentStrip {nullptr};
    QWidget *m_colorSeparator {nullptr};
    QWidget *m_paletteSection {nullptr};
    KisPopupButton *m_paletteButton {nullptr};
    KisPaletteChooser *m_paletteChooser {nullptr};
    GigaSwatchStrip *m_paletteStrip {nullptr};
    QToolButton *m_addButton {nullptr};
    KisPopupButton *m_moreButton {nullptr};
    KisPaletteView *m_paletteView {nullptr};

    KisPaletteModel *m_model {nullptr};
    QVector<QPersistentModelIndex> m_swatches;
    QList<KoColor> m_recentColors;
    QPointer<QObject> m_displayRenderer; // the KoColorDisplayRendererInterface in use
};

#endif
