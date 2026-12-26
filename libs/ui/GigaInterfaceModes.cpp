/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaInterfaceModes.h"
#include "GigaMotion.h"

#include "GigaFloatingPanelManager.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QDockWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QProxyStyle>
#include <QStyleFactory>
#include <QStyleOption>
#include <QRubberBand>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QToolBar>
#include <QTabBar>
#include <QTabWidget>

#include <KConfigGroup>
#include <KSharedConfig>
#include <klocalizedstring.h>

#include "GigaPanelTitleBar.h"
#include "GigaProcreateMode.h"
#include "GigaSlateStyle.h"
#include "GigaSlateCards.h"
#include "KisMainWindow.h"
#include "KisViewManager.h"
#include "kis_floating_message.h"
#include "kis_action.h"
#include "kis_action_manager.h"
#include "kis_config.h"

namespace {
// Main window only: no dotted resize handle between panels stacked in a column.
// Between collapsed panels it can't resize anything and reads as stray dots.
// Dragging the gap still resizes open panels (the cursor shows where).
class GigaStackHandleStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget) const override
    {
        // Slate: every separator is a plain gap between cards.
        if (element == PE_IndicatorDockWidgetResizeHandle && option && widget
            && widget->property("gigaSlate").toBool()) {
            painter->fillRect(option->rect, GigaSlateCards::gapColor());
            return;
        }
        if (element == PE_IndicatorDockWidgetResizeHandle && option
            && option->rect.width() > option->rect.height()) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
    {
        if (metric == PM_DockWidgetSeparatorExtent && widget && widget->property("gigaSlate").toBool()) {
            return GigaSlateCards::GAP;
        }
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
};

QString stateKey(int mode) { return QStringLiteral("gigaModeState%1").arg(mode); }
QString themeKey(int mode) { return QStringLiteral("gigaModeTheme%1").arg(mode); }
/// Giga Sketch: panels floating inside the window, per mode.
QString floatingKey(int mode) { return QStringLiteral("gigaModeFloatingPanels%1").arg(mode); }
QString statusBarKey(int mode) { return QStringLiteral("gigaModeStatusBar%1").arg(mode); }

// Photoshop-style panel chrome: compact dark tabs on top of each group,
// the active tab lighter, thin dark splitters between panels.
const char *PHOTOSHOP_TAB_CSS =
    "QTabBar{background:#232325;}"
    "QTabBar::tab{background:#2b2b2d;color:#a9a9a9;padding:3px 10px;margin:0;"
    "border:0;border-right:1px solid #1b1b1d;}"
    "QTabBar::tab:selected{background:#3a3a3d;color:#f0f0f0;}"
    "QTabBar::tab:hover{color:#e0e0e0;}";

// The same chrome for Slate, in the current theme's colors.
QString slateTabCss()
{
    const QPalette palette = QApplication::palette();
    const QColor window = palette.color(QPalette::Window);
    const QColor text = palette.color(QPalette::WindowText);
    auto faded = [&](qreal amount) { // the text color, part of the way to the background
        return QColor::fromRgbF(text.redF() + (window.redF() - text.redF()) * amount,
                                text.greenF() + (window.greenF() - text.greenF()) * amount,
                                text.blueF() + (window.blueF() - text.blueF()) * amount).name();
    };
    return QStringLiteral(
        "QTabBar{background:%1;}"
        "QTabBar::tab{background:transparent;color:%2;padding:5px 10px 4px 10px;margin:0;"
        "border:0;border-bottom:2px solid transparent;}"
        "QTabBar::tab:selected{color:%3;border-bottom:2px solid %4;}"
        "QTabBar::tab:hover{color:%5;}")
        .arg(window.name(), faded(0.35), text.name(), palette.color(QPalette::Highlight).name(), faded(0.12));
}

} // namespace

GigaInterfaceModes::GigaInterfaceModes(KisMainWindow *mainWindow)
    : QObject(mainWindow)
    , m_mainWindow(mainWindow)
{
    // F9 cycles Studio -> Photoshop -> Procreate -> Slate. On the window itself so it
    // also works in Procreate mode, where the menu bar is hidden.
    m_next = new QAction(i18nc("@action:inmenu", "Next Interface Mode"), this);
    m_next->setShortcut(QKeySequence(Qt::Key_F9));
    m_next->setShortcutContext(Qt::WindowShortcut);
    connect(m_next, &QAction::triggered, this, &GigaInterfaceModes::nextMode);
    m_mainWindow->addAction(m_next);

    m_menu = new QMenu(i18nc("@title:menu", "Interface Mode"), m_mainWindow);
    m_group = new QActionGroup(this);
    m_group->setExclusive(true);
    m_names[Studio] = i18nc("interface mode", "Studio");
    m_names[Photoshop] = i18nc("interface mode", "Photoshop");
    m_names[Procreate] = i18nc("interface mode", "Procreate");
    m_names[Slate] = i18nc("interface mode", "Slate");
    for (int mode = 0; mode < ModeCount; mode++) {
        QAction *action = m_menu->addAction(m_names[mode]);
        action->setCheckable(true);
        action->setChecked(mode == Studio);
        m_group->addAction(action);
        connect(action, &QAction::triggered, this, [this, mode]() { setMode(mode); });
        m_modeActions[mode] = action;
    }
    m_menu->addSeparator();
    m_oneTheme = m_menu->addAction(i18nc("@action:inmenu", "Same Theme in All Modes"));
    m_oneTheme->setCheckable(true);
    m_oneTheme->setToolTip(i18nc("@info:tooltip", "Keep the current theme when switching modes. Switching is faster, "
                                                  "because changing the theme reloads every icon."));
    m_oneTheme->setChecked(KisConfig(true).readEntry<bool>("gigaOneTheme", true));
    connect(m_oneTheme, &QAction::toggled, this, [this](bool on) {
        KisConfig(false).writeEntry<bool>("gigaOneTheme", on);
        if (!on && m_mode >= 0) applyModeTheme(m_mode); // back to this mode's own theme
    });
    m_menu->addSeparator();
    m_menu->addAction(m_next);

    m_procreate = new GigaProcreateMode(m_mainWindow, m_next);

    // Qt creates its docking drop indicator as a child of the main window
    // the first time a panel is dragged; catch it then (see eventFilter).
    m_mainWindow->installEventFilter(this);
}

bool GigaInterfaceModes::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_mainWindow && event->type() == QEvent::ChildPolished) {
        // A new child of the window is ready (fully built, about to show).
        // (ChildAdded comes too early: the child isn't constructed yet.)
        QObject *child = static_cast<QChildEvent *>(event)->child();
        if (QRubberBand *band = qobject_cast<QRubberBand *>(child)) {
            band->removeEventFilter(this);
            band->installEventFilter(this); // Qt's docking drop indicator
        } else if (m_photoshopPanelsOn && qobject_cast<QTabBar *>(child)) {
            styleTabBars(); // a new panel group got its tabs
        }
    } else if (watched == m_mainWindow && event->type() == QEvent::PaletteChange) {
        restyleSlatePanels(); // another theme or accent color
    } else if (event->type() == QEvent::Paint && usesPanels(m_mode)) {
        // Photoshop mode: while dragging a panel, the spot where it will
        // land is drawn as a clear blue box instead of Qt's faint outline.
        QRubberBand *band = qobject_cast<QRubberBand *>(watched);
        if (band) {
            QPainter p(band);
            const QRect r = band->rect().adjusted(1, 1, -2, -2);
            p.fillRect(r, QColor(49, 140, 231, 70));
            p.setPen(QPen(QColor(49, 140, 231), 2));
            p.drawRect(r);
            return true; // we painted it; skip Qt's own drawing
        }
    }
    return QObject::eventFilter(watched, event);
}

void GigaInterfaceModes::showStandardBars(int mode)
{
    m_mainWindow->menuBar()->show();

    // Status bar: each mode remembers View > Show Status Bar; off in Studio
    // by default. Krita keeps this in its own setting too (it re-applies it
    // when a document opens), so set that and the menu check mark as well.
    const bool statusBarOn = KisConfig(true).readEntry<bool>(statusBarKey(mode), usesPanels(mode));
    KisConfig(false).setShowStatusBar(statusBarOn);
    // (The Welcome page keeps its bars hidden; they come back with a document.)
    const bool welcome = m_mainWindow->gigaShowingWelcomePage();
    if (!welcome) m_mainWindow->statusBar()->setVisible(statusBarOn);
    if (KisViewManager *viewManager = m_mainWindow->viewManager()) {
        if (QAction *toggle = viewManager->actionManager()->actionByName(QStringLiteral("showStatusBar"))) {
            // On the Welcome page only update the check mark (toggling would show the bar).
            QSignalBlocker blocker(welcome ? toggle : nullptr);
            toggle->setChecked(statusBarOn);
        }
    }
    // The options bar is the toolbar that holds the brush/tool controls.
    if (welcome) return;
    Q_FOREACH (QToolBar *bar, m_mainWindow->findChildren<QToolBar *>()) {
        if (bar->objectName() == QLatin1String("BrushesAndStuff")) bar->show();
    }
}

void GigaInterfaceModes::syncSavedWindowSettings()
{
    // Same group and keys KMainWindow uses (see kmainwindow.cpp).
    KConfigGroup cg = KSharedConfig::openConfig()->group(QStringLiteral("MainWindow"));
    cg.writeEntry("State", m_mainWindow->saveState().toBase64());
    cg.writeEntry("MenuBar", m_mainWindow->menuBar()->isHidden() ? "Disabled" : "Enabled");
    cg.writeEntry("StatusBar", m_mainWindow->statusBar()->isHidden() ? "Disabled" : "Enabled");
}

void GigaInterfaceModes::showModeMessage(int mode)
{
    // Same floating message as zooming. Needs an open document (the
    // message is drawn over the canvas).
    KisViewManager *viewManager = m_mainWindow->viewManager();
    if (!viewManager) return;
    viewManager->showFloatingMessage(i18nc("floating message after switching interface mode", "%1 mode", m_names[mode]),
                                     QIcon(), 1500, KisFloatingMessage::Medium);
}

int GigaInterfaceModes::savedMode()
{
    KisConfig cfg(true);
    int saved = cfg.readEntry<int>("gigaInterfaceMode", -1);
    if (saved < 0) {
        // Older setting from when there was only an on/off Procreate mode.
        saved = cfg.readEntry<bool>("gigaProcreateMode", false) ? Procreate : Studio;
    }
    return (saved >= 0 && saved < ModeCount) ? saved : Studio;
}

void GigaInterfaceModes::restoreSavedMode()
{
    // m_mode starts as Studio, but the window was built for the saved mode
    // (menus) and Krita has already restored the layout used last time,
    // which belongs to the saved mode. So only the chrome is switched here.
    m_mode = -1;
    switchTo(savedMode(), true);
}

void GigaInterfaceModes::nextMode()
{
    setMode((m_mode + 1) % ModeCount);
}

void GigaInterfaceModes::setMode(int mode)
{
    switchTo(mode, false);
}

void GigaInterfaceModes::switchTo(int mode, bool atStartup)
{
    if (mode < 0 || mode >= ModeCount) return;
    if (mode == m_mode) {
        m_modeActions[mode]->setChecked(true);
        return;
    }
    // Shift+Tab's hidden panels must not be saved as this mode's layout.
    if (!atStartup && m_mainWindow->gigaSidePanelsHidden()) m_mainWindow->gigaSetSidePanelsHidden(false);
    // Giga Sketch: picture of the old layout, faded out over the new one at the end.
    const QPixmap before = atStartup ? QPixmap() : GigaMotion::snapshot(m_mainWindow);
    // One clean change instead of several partial redraws.
    m_mainWindow->setUpdatesEnabled(false);
    KisConfig cfg(false);
    // On the Welcome page Krita hides every panel, so what's on screen is not
    // the real layout. Then work with the saved layouts instead: the one in
    // [MainWindow] State is applied when a document opens.
    const bool welcome = m_mainWindow->gigaShowingWelcomePage();
    KConfigGroup windowConfig = KSharedConfig::openConfig()->group(QStringLiteral("MainWindow"));

    // 1. Remember the layout and theme of the mode we're leaving.
    if (!atStartup && m_mode >= 0) {
        const QByteArray leaving = welcome
            ? QByteArray::fromBase64(windowConfig.readEntry("State", QByteArray()))
            : m_mainWindow->saveState();
        if (!leaving.isEmpty()) {
            cfg.writeEntry<QByteArray>(stateKey(m_mode), leaving.toBase64());
        }
        if (!oneTheme() || m_mode == Slate) {
            // (With one theme for all, keep each mode's own choice for later.
            // Slate always has its own.)
            cfg.writeEntry<QString>(themeKey(m_mode), m_mainWindow->gigaCurrentThemeName());
        }
        if (m_mode != Procreate) {
            cfg.writeEntry<bool>(statusBarKey(m_mode), cfg.showStatusBar());
        }
        // Floating panels aren't part of Qt's layout: remember them for this
        // mode, then dock them (hidden) so the next layout starts clean.
        if (GigaFloatingPanelManager *floating = m_mainWindow->gigaFloatingPanels()) {
            floating->saveAndPark();
        }
    }

    // 2. Leave it.
    if (m_mode == Procreate) m_procreate->setActive(false);
    if (usesPanels(m_mode)) setPhotoshopPanels(false);
    if (mode != Slate) GigaSlateStyle::apply(false);
    // Panel headers and tabs pick their colors from this.
    m_mainWindow->setProperty("gigaSlate", mode == Slate);

    // 3. Enter the new one. Menus and toolbars first (Studio uses Krita's,
    //    which rebuilds them), so the layout below can place the toolbars.
    m_mainWindow->gigaSetClassicInterface(mode == Studio);
    const QByteArray saved = atStartup ? QByteArray()
        : QByteArray::fromBase64(cfg.readEntry<QByteArray>(stateKey(mode), QByteArray()));
    if (mode == Procreate) {
        m_procreate->setActive(true);
    } else {
        if (usesPanels(mode)) setPhotoshopPanels(true);
        if (welcome) {
            // Don't bring panels onto the Welcome page; hand the layout to
            // Krita to apply when a document opens.
            if (!saved.isEmpty()) windowConfig.writeEntry("State", saved.toBase64());
        } else if (!saved.isEmpty()) {
            m_mainWindow->restoreState(saved);
        } else if (mode == Photoshop && !atStartup) {
            m_mainWindow->applyGigaLayout(); // first visit: start from the Photoshop-like arrangement
        } else if (mode == Slate && !atStartup) {
            m_mainWindow->applyGigaLayout(true); // first visit: Color, Layers, Brush Presets
        }
        m_procreate->hideBars(); // a restored layout may not know about them
        showStandardBars(mode);
    }
    if (welcome && mode == Procreate && !saved.isEmpty()) {
        windowConfig.writeEntry("State", saved.toBase64()); // Procreate's own (panel-free) layout
    }
    applyModeTheme(mode);
    if (mode == Slate) GigaSlateStyle::apply(true);
    if (!welcome) {
        syncSavedWindowSettings();
    } else {
        // Never save the Welcome page's hidden panels, but do record which
        // bars this mode shows, for when a document opens.
        const bool barsOn = mode != Procreate;
        windowConfig.writeEntry("MenuBar", barsOn ? "Enabled" : "Disabled");
        windowConfig.writeEntry("StatusBar", (barsOn && cfg.showStatusBar()) ? "Enabled" : "Disabled");
    }
    if (!atStartup) showModeMessage(mode);

    // This mode's floating panels (at startup: the ones from last time).
    if (GigaFloatingPanelManager *floating = m_mainWindow->gigaFloatingPanels()) {
        floating->setStorageKey(floatingKey(mode));
        floating->restoreSaved();
    }

    m_mode = mode;
    m_modeActions[mode]->setChecked(true);
    cfg.writeEntry<int>("gigaInterfaceMode", mode);
    m_mainWindow->setUpdatesEnabled(true);
    GigaMotion::crossFade(m_mainWindow, before);
}

bool GigaInterfaceModes::oneTheme() const
{
    return m_oneTheme && m_oneTheme->isChecked();
}

void GigaInterfaceModes::applyModeTheme(int mode)
{
    // Slate always has a theme of its own, Giga Slate until another one is
    // picked there. With one theme for all modes, note what the others were
    // using so leaving Slate puts it back.
    const QString current = m_mainWindow->gigaCurrentThemeName();
    if (mode == Slate) {
        // Already in Slate, or started in it: the theme on screen is Slate's own.
        if (m_mode < 0 || m_mode == Slate) return;
        KisConfig cfg(false);
        cfg.writeEntry<QString>("gigaThemeBeforeSlate", current);
        const QString own = cfg.readEntry<QString>(themeKey(Slate), QStringLiteral("Giga Slate"));
        if (!own.isEmpty() && own != current) m_mainWindow->gigaSetTheme(own);
        return;
    }
    if (oneTheme()) { // the theme stays as the user set it
        const QString before = KisConfig(true).readEntry<QString>("gigaThemeBeforeSlate", QString());
        if (m_mode == Slate && !before.isEmpty() && before != current) m_mainWindow->gigaSetTheme(before);
        return;
    }
    // Studio keeps the classic Krita theme; the others use Giga Dark. Pick
    // another theme while in a mode and that mode remembers it.
    KisConfig cfg(true);
    const QString fallback = mode == Studio ? QStringLiteral("Krita blender") : QStringLiteral("Giga Dark");
    const QString theme = cfg.readEntry<QString>(themeKey(mode), fallback);
    if (!theme.isEmpty() && theme != m_mainWindow->gigaCurrentThemeName()) {
        m_mainWindow->gigaSetTheme(theme);
    }
}

void GigaInterfaceModes::setPhotoshopPanels(bool on)
{
    if (on == m_photoshopPanelsOn) return;
    m_photoshopPanelsOn = on;

    if (on) {
        m_originalDockOptions = int(m_mainWindow->dockOptions());

        // Tabs on top of each group, like Photoshop; dragging a group's header
        // moves the whole group.
        if (!m_handleStyle) {
            m_handleStyle = new GigaStackHandleStyle(QStyleFactory::create(m_mainWindow->style()->name()));
            m_handleStyle->setParent(this);
        }
        m_mainWindow->setStyle(m_handleStyle);
        m_mainWindow->setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::North);
        m_mainWindow->setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowTabbedDocks
                                     | QMainWindow::AllowNestedDocks | QMainWindow::GroupedDragging);
        styleTabBars();

        const bool cards = m_mainWindow->property("gigaSlate").toBool();
        Q_FOREACH (QDockWidget *dock, m_mainWindow->dockWidgets()) {
            if (cards) GigaSlateCards::attach(dock, m_mainWindow);
            if (dock->objectName() == QLatin1String("ToolBox")) continue; // keep the toolbox slim
            m_originalTitleBars.insert(dock, dock->titleBarWidget());
            if (dock->isVisible()) {
                attachHeader(dock);
            } else {
                // Most panels are hidden: give them a header when first shown.
                m_pendingHeaders.insert(dock, connect(dock, &QDockWidget::visibilityChanged, this, [this, dock](bool visible) {
                    if (visible && m_photoshopPanelsOn) attachHeader(dock);
                }));
            }
        }
    } else {
        for (auto it = m_pendingHeaders.begin(); it != m_pendingHeaders.end(); ++it) disconnect(it.value());
        m_pendingHeaders.clear();

        // Put Krita's own title bars back exactly as they were; keep ours
        // (hidden) for next time.
        for (auto it = m_originalTitleBars.begin(); it != m_originalTitleBars.end(); ++it) {
            QDockWidget *dock = it.key();
            if (!dock) continue;
            QWidget *ours = m_ourTitleBars.value(dock);
            if (ours && dock->titleBarWidget() == ours) {
                static_cast<GigaPanelTitleBar *>(ours)->setCollapsed(false);
                dock->setTitleBarWidget(it.value());
                if (it.value()) it.value()->show();
                ours->hide();
            }
        }
        m_originalTitleBars.clear();

        for (const auto &styled : m_styledTabBars) {
            if (styled.first) styled.first->setStyleSheet(styled.second);
        }
        m_styledTabBars.clear();

        GigaSlateCards::detachAll(m_mainWindow);
        m_mainWindow->setStyle(nullptr); // back to the application's style
        m_mainWindow->setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::South);
        m_mainWindow->setDockOptions(QMainWindow::DockOptions(m_originalDockOptions));
    }
}

void GigaInterfaceModes::attachHeader(QDockWidget *dock)
{
    if (!dock || !m_photoshopPanelsOn) return;
    QWidget *header = m_ourTitleBars.value(dock);
    if (!header) {
        header = new GigaPanelTitleBar(dock, m_mainWindow);
        m_ourTitleBars.insert(dock, header);
    }
    if (dock->titleBarWidget() != header) {
        dock->setTitleBarWidget(header);
        header->show();
    }
    if (m_pendingHeaders.contains(dock)) disconnect(m_pendingHeaders.take(dock));
}

void GigaInterfaceModes::styleTabBars()
{
    // The panel group tab bars are direct children of the main window (the
    // document tabs live inside the canvas area and aren't touched).
    Q_FOREACH (QTabBar *bar, m_mainWindow->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (m_mainWindow->property("gigaSlate").toBool()) GigaSlateCards::attach(bar, m_mainWindow);
        bool done = false;
        for (const auto &styled : m_styledTabBars) done = done || styled.first == bar;
        if (done) continue;
        m_styledTabBars.append({QPointer<QWidget>(bar), bar->styleSheet()});
        bar->setStyleSheet(m_mainWindow->property("gigaSlate").toBool() ? slateTabCss()
                                                                        : QString::fromLatin1(PHOTOSHOP_TAB_CSS));
    }
}

void GigaInterfaceModes::restyleSlatePanels()
{
    if (!m_photoshopPanelsOn || !m_mainWindow->property("gigaSlate").toBool()) return;
    const QString css = slateTabCss();
    for (const auto &styled : m_styledTabBars) {
        if (styled.first && styled.first->styleSheet() != css) styled.first->setStyleSheet(css);
    }
    // (A header has colors of its own, so Qt doesn't tell it about the theme's.)
    Q_FOREACH (const QPointer<QWidget> &header, m_ourTitleBars) {
        if (header) static_cast<GigaPanelTitleBar *>(header.data())->updateTextColors();
    }
}
