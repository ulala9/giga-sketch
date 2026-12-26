/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_INTERFACE_MODES_H
#define GIGA_INTERFACE_MODES_H

#include <QHash>
#include <QObject>
#include <QPointer>

class QAction;
class QActionGroup;
class QDockWidget;
class QStyle;
class QMenu;
class QWidget;
class KisMainWindow;
class GigaProcreateMode;

/**
 * Giga Sketch: four interface modes, cycled with F9 or picked from
 * View > Interface Mode.
 *  - Studio: classic Krita look: Krita's own menus and toolbars (with the
 *    user's customizations), Krita wording, its own theme and layout.
 *  - Photoshop: Photoshop-style panels (tabs on top, panel headers with
 *    collapse and a panel menu, whole tab groups drag together).
 *  - Procreate: the minimal Procreate-style layout (GigaProcreateMode).
 *  - Slate: the Photoshop layout in a blue-gray look of its own.
 * Each mode remembers its own window layout; the current mode is
 * remembered across restarts.
 */
class GigaInterfaceModes : public QObject
{
    Q_OBJECT
public:
    enum Mode { Studio = 0, Photoshop = 1, Procreate = 2, Slate = 3, ModeCount = 4 };
    /// Modes that use our Photoshop-style panels and headers.
    static bool usesPanels(int mode) { return mode == Photoshop || mode == Slate; }

    explicit GigaInterfaceModes(KisMainWindow *mainWindow);

    /// View > Interface Mode submenu.
    QMenu *menu() const { return m_menu; }

    /// Switch to the mode saved last time (call once the window is set up).
    void restoreSavedMode();

    /// The mode saved last time (read before the window builds its menus).
    static int savedMode();

public Q_SLOTS:
    void setMode(int mode);
    void nextMode();

protected:
    /// Watches the main window for Qt's docking drop indicator, so Photoshop
    /// mode can draw it as a clear blue highlight.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setPhotoshopPanels(bool on);
    /// Photoshop mode: give @p dock our header (creating it the first time).
    void attachHeader(QDockWidget *dock);
    /// Photoshop mode: style the panel group tab bars (not the whole window,
    /// which would make Qt restyle every widget).
    void styleTabBars();
    /// Slate's tab bars and headers again, after the theme's colors changed.
    void restyleSlatePanels();
    /// Switch modes. @p atStartup: the window already shows this mode's
    /// layout (Krita restored it), so don't save or restore layouts.
    void switchTo(int mode, bool atStartup);
    void applyModeTheme(int mode);
    /// Menu bar, status bar and options bar back on (Procreate mode hides
    /// them, and that hidden state can get saved).
    void showStandardBars(int mode);
    /// Write the window's current layout and bar visibility to the saved
    /// window settings. Krita re-applies those whenever a document opens or
    /// the menus are rebuilt, which would otherwise undo the mode switch.
    void syncSavedWindowSettings();
    /// "Photoshop mode" message on the canvas, like the zoom message.
    void showModeMessage(int mode);

    KisMainWindow *m_mainWindow {nullptr};
    GigaProcreateMode *m_procreate {nullptr};
    QMenu *m_menu {nullptr};
    QString m_names[ModeCount];
    QActionGroup *m_group {nullptr};
    QAction *m_modeActions[ModeCount] {};
    QAction *m_next {nullptr};
    /// "Same Theme in All Modes": mode switches leave the theme alone
    /// (switching is then much faster: no icon reload).
    QAction *m_oneTheme {nullptr};
    bool oneTheme() const;
    int m_mode {Studio};

    // Photoshop panels: Krita's own title bars, to put back afterwards.
    QHash<QDockWidget *, QPointer<QWidget>> m_originalTitleBars;
    /// Our headers, kept and reused across switches (building them is slow).
    QHash<QDockWidget *, QPointer<QWidget>> m_ourTitleBars;
    QHash<QDockWidget *, QMetaObject::Connection> m_pendingHeaders;
    /// Panel tab bars we styled, with their previous style sheets.
    QList<QPair<QPointer<QWidget>, QString>> m_styledTabBars;
    int m_originalDockOptions {0};
    bool m_photoshopPanelsOn {false};
    QStyle *m_handleStyle {nullptr}; // hides the dots between stacked panels
};

#endif // GIGA_INTERFACE_MODES_H
