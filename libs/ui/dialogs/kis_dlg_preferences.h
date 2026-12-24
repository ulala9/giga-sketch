/*
 *  preferencesdlg.h - part of KImageShop^WKrita
 *
 *  SPDX-FileCopyrightText: 1999 Michael Koch <koch@kde.org>
 *  SPDX-FileCopyrightText: 2003-2011 Boudewijn Rempt <boud@valdyas.org>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef _KIS_DLG_PREFERENCES_H_
#define _KIS_DLG_PREFERENCES_H_

#include <QSlider>
#include <QWidget>
#include <QButtonGroup>
#include <QMap>
#include <QString>

#include <kpagedialog.h>
#include <kis_config.h>

#include "kis_global.h"
#include <KisSqueezedComboBox.h>

#include "ui_wdggeneralsettings.h"
#include "ui_wdgdisplaysettings.h"
#include "ui_wdgcolorsettings.h"
#include "ui_wdgtabletsettings.h"
#include "ui_wdgperformancesettings.h"
#include "ui_wdgfullscreensettings.h"
#include "ui_WdgPopupPaletteSettings.h"
#include "KisShortcutsDialog.h"
#include "KisCumulativeUndoData.h"

class KoID;
class KisInputConfigurationPage;
class KoConfigAuthorPage;
class KisProofingConfigModel;
class KisFrameRateLimitModel;
class QCheckBox;
class QSpinBox;
class KisColorButton;
class KisDoubleSliderSpinBox;

/**
 *  "General"-tab for preferences dialog
 */

class WdgGeneralSettings : public QWidget, public Ui::WdgGeneralSettings
{
    Q_OBJECT

public:
    WdgGeneralSettings(QWidget *parent, const char *name) : QWidget(parent) {
        setObjectName(name);
        setupUi(this);
        formLayout_13->takeRow(chkShowRootLayer);
        chkShowRootLayer->setVisible(false);
    }
};

class KRITAUI_EXPORT GeneralTab : public WdgGeneralSettings
{
    Q_OBJECT

public:

    GeneralTab(QWidget *parent = 0, const char *name = 0);

    CursorStyle cursorStyle();
    OutlineStyle outlineStyle();
    CursorStyle eraserCursorStyle();
    OutlineStyle eraserOutlineStyle();
    KisConfig::ColorSamplerPreviewStyle colorSamplerPreviewStyle() const;
    int colorSamplerPreviewCircleDiameter() const;
    qreal colorSamplerPreviewCircleThickness() const;
    bool colorSamplerPreviewCircleOutlineEnabled() const;
    bool colorSamplerPreviewCircleExtraCirclesEnabled() const;

    KisConfig::SessionOnStartup sessionOnStartup() const;
    bool saveSessionOnQuit() const;

    bool showRootLayer();
    int autoSaveInterval();
    void setDefault();
    int undoStackSize();
    bool showOutlineWhilePainting();
    bool showEraserOutlineWhilePainting();

    int mdiMode();
    bool showCanvasMessages();
    bool gigaShowBrushSwitchMessage();
    bool gigaInWindowPanels();
    bool compressKra();
    bool trimKra();
    bool trimFramesImport();
    bool useZip64();
    bool toolOptionsInDocker();
    int zoomSteps();
    bool longPressEnabled();
    bool kineticScrollingEnabled();
    int kineticScrollingGesture();
    int kineticScrollingSensitivity();
    bool kineticScrollingHiddenScrollbars();
    int zoomMarginSize();
    bool switchSelectionCtrlAlt();
    bool convertToImageColorspaceOnImport();

    bool autopinLayersToTimeline();
    bool adaptivePlaybackRange();
    bool autoZoomTimelineToPlaybackRange();

    bool renameMergedLayers();
    bool renamePastedLayers();
    bool renameDuplicatedLayers();
    QString exportMimeType();
    // Giga Sketch: line-art tool icons on/off, added in code
    QCheckBox *m_chkGigaToolIcons {nullptr};
    int forcedFontDpi();

    // Giga Sketch: Blender layers refresh when Giga Sketch becomes active, added in code
    QCheckBox *m_chkGigaBlenderRefresh {nullptr};

    // Giga Sketch: interface animations on/off (GigaMotion), added in code
    QCheckBox *m_chkGigaUiAnimations {nullptr};
    // Giga Sketch: zoom/rotation steps glide (GigaViewAnimator), added in code
    QCheckBox *m_chkGigaSmoothView {nullptr};

    // Giga Sketch: what right-click opens for paint tools (brush popup / popup palette), added in code
    QComboBox *m_cmbGigaRightClick {nullptr};

    // Giga Sketch: round brush sizes to whole pixels (GigaBrushSize), added in code
    QCheckBox *m_chkGigaRoundBrushSize {nullptr};

    // Giga Sketch: sticky notes from every tool / fade while painting (GigaNoteInteraction), added in code
    QComboBox *m_cmbGigaNotesAnyTool {nullptr};
    // Giga Sketch: color drop on/off (GigaColorDrop), added in code
    QCheckBox *m_chkGigaColorDrop {nullptr};
    QCheckBox *m_chkGigaNotesFade {nullptr};

    // Giga Sketch: sketch layer look + export (GigaSketchLayer), added in code
    KisColorButton *m_gigaSketchTint {nullptr};
    QSpinBox *m_gigaSketchOpacity {nullptr};
    QCheckBox *m_chkGigaSketchLeaveOut {nullptr};

    // Giga Sketch: Shift+drag brush resize speed multiplier (GigaBrushSize::resizeSpeed), added in code
    KisDoubleSliderSpinBox *m_sldGigaResizeSpeed {nullptr};

    // Giga Sketch: feather with the handle only / also by dragging the edge (GigaSelectionEdge), added in code
    QComboBox *m_cmbGigaSelectionFeather {nullptr};
    // Giga Sketch: Alt+click on a layer = show only it / Krita's isolate (GigaClipping), added in code
    QComboBox *m_cmbGigaAltClickLayer {nullptr};
    // Giga Sketch: smart guides while moving/transforming (GigaSmartGuides), added in code
    QCheckBox *m_chkGigaSmartGuides {nullptr};
    // Giga Sketch: Fill/Erase/... bar under a selection (GigaSelectionBar), added in code
    QCheckBox *m_chkGigaSelectionBar {nullptr};
    // Giga Sketch: "Undo: Brush Stroke" message (GigaUndoToast), added in code
    QCheckBox *m_chkGigaUndoToast {nullptr};

    // Giga Sketch: what the eraser toggle (E) does: erase with the selected
    // brush, or swap to a separate eraser brush (config gigaSeparateEraser), added in code
    QComboBox *m_cmbGigaEraserMode {nullptr};

    static void setColorSamplerPreviewStyleItems(QComboBox *cmb);
    static void setColorSamplerPreviewStyleIndexByValue(QComboBox *cmb, KisConfig::ColorSamplerPreviewStyle style);
    static KisConfig::ColorSamplerPreviewStyle getColorSamplerPreviewStyleValue(const QComboBox *cmb);

    // Giga Sketch: interface accent color ("" = theme default, else "#rrggbb")
    QString gigaAccentColor() const;
private:
    QComboBox *m_cmbGigaAccent {nullptr};
    QColor m_gigaCustomAccent;

private Q_SLOTS:
    void getBackgroundImage();
    void clearBackgroundImage();
    void checkResourcePath();
    void enableSubWindowOptions(int);
    void updateTouchPressureSensitivityEnabled(int);
    void showAdvancedCumulativeUndoSettings();

    void colorSamplePreviewStyleChanged(int index);
    void colorSamplePreviewSizeChanged(int value);
    void colorSamplePreviewThicknessChanged(qreal value);
    void colorSamplePreviewOutlineEnabledChanged(int value);

    static void setButtonGroupEnabled(const QButtonGroup& buttonGroup, bool value);

public:
    QButtonGroup m_pasteFormatGroup;
    KisCumulativeUndoData m_cumulativeUndoData;
    // Giga Sketch: softer slider look (GigaSliderStyle), added in code
    QCheckBox *m_chkGigaSliderStyle {nullptr};
    QSlider *m_sldGigaCorners {nullptr};
    // Giga Sketch: document tab look (GigaDocumentTabs), added in code
    QCheckBox *m_chkGigaDocumentTabs {nullptr};

private:
    // Giga Sketch: added in code (not in the .ui) under "Show on-canvas popup messages"
    QCheckBox *m_chkGigaBrushSwitchMessage {nullptr};
    QCheckBox *m_chkGigaInWindowPanels {nullptr};
public:
    // Giga Sketch: brush outline look, added in code under "Brush Outline Shape"
    QCheckBox *m_chkGigaTwoToneCursor {nullptr};
    QCheckBox *m_chkGigaFadeOutline {nullptr};
    QCheckBox *m_chkGigaSizeReadout {nullptr};
private:
};



/**
 *  "Shortcuts" tab for preferences dialog
 */

class WdgShortcutSettings : public KisShortcutsDialog
{
    Q_OBJECT

public:
    WdgShortcutSettings(QWidget *parent)
        : KisShortcutsDialog(KisShortcutsEditor::AllActions,
                             KisShortcutsEditor::LetterShortcutsAllowed,
                             parent)
    { }
};

class KisActionsSnapshot;

class ShortcutSettingsTab : public QWidget
{
    Q_OBJECT

public:

    ShortcutSettingsTab(QWidget *parent = 0, const char *name = 0);
    ~ShortcutSettingsTab() override;

public:
    void setDefault();
    WdgShortcutSettings  *m_page;
    QScopedPointer<KisActionsSnapshot> m_snapshot;

public Q_SLOTS:
    void saveChanges();
    void cancelChanges();
};



/**
 *  "Color" tab for preferences dialog
 */

class WdgColorSettings : public QWidget, public Ui::WdgColorSettings
{
    Q_OBJECT

public:
    WdgColorSettings(QWidget *parent) : QWidget(parent) {
        setupUi(this);
    }
};

class ColorSettingsTab : public QWidget
{
    Q_OBJECT

public:

    ColorSettingsTab(QWidget *parent = 0, const char  *name = 0);

private Q_SLOTS:

    void refillMonitorProfiles(const KoID & s);
    void installProfile();
    void toggleUseDefaultColorSpace(bool useDefColorSpace);

    void updateProofingDisplayInfo();

public:
    void setDefault();
    WdgColorSettings  *m_page;
    QButtonGroup m_pasteBehaviourGroup;
    QList<QLabel*> m_monitorProfileLabels;
    QList<KisSqueezedComboBox*> m_monitorProfileWidgets;
    QScopedPointer<KisProofingConfigModel> m_proofModel;

    using CanvasSurfaceMode = KisConfig::CanvasSurfaceMode;
    using CanvasSurfaceBitDepthMode = KisConfig::CanvasSurfaceBitDepthMode;

    bool m_colorManagedByOS {false};
    QPointer<QCheckBox> m_chkEnableCanvasColorSpaceManagement;
    QPointer<KisSqueezedComboBox> m_canvasSurfaceColorSpace;
    QPointer<KisSqueezedComboBox> m_canvasSurfaceBitDepth;
};

//=======================

class WdgTabletSettings : public QWidget, public Ui::WdgTabletSettings {

    Q_OBJECT

public:
    WdgTabletSettings(QWidget *parent) : QWidget(parent) {
        setupUi(this);
    }

};

class TabletSettingsTab : public QWidget {
    Q_OBJECT
public:
    TabletSettingsTab(QWidget *parent = 0, const char  *name = 0);

private Q_SLOTS:
    void slotTabletTest();
    void slotResolutionSettings();

public:
    void setDefault();
    WdgTabletSettings  *m_page;


};

//=======================

/**
  * "Performance"-tab for preferences dialog
 */

class SliderAndSpinBoxSync;

class WdgPerformanceSettings : public QWidget, public Ui::WdgPerformanceSettings
{
    Q_OBJECT

public:
    WdgPerformanceSettings(QWidget *parent, const char *name) : QWidget(parent) {
        setObjectName(name); setupUi(this);
    }
};

class PerformanceTab : public WdgPerformanceSettings
{
    Q_OBJECT

public:
    PerformanceTab(QWidget *parent = 0, const char *name = 0);

    ~PerformanceTab() override;

    void load(bool requestDefault);
    void save();

private Q_SLOTS:
    void slotThreadsLimitChanged(int value);
    void slotFrameClonesLimitChanged(int value);

private:
    int realTilesRAM();

private:
    QVector<SliderAndSpinBoxSync*> m_syncs;
    // Giga Sketch: "Free memory in background" (GigaBackgroundMemoryTrimmer)
    QCheckBox *m_gigaBackgroundTrim {nullptr};
    QSpinBox *m_gigaBackgroundTrimDelay {nullptr};
    int m_lastUsedThreadsLimit;
    int m_lastUsedClonesLimit;
    QScopedPointer<KisFrameRateLimitModel> m_frameRateModel;
};

//=======================

class WdgDisplaySettings : public QWidget, public Ui::WdgDisplaySettings
{
    Q_OBJECT

public:
    WdgDisplaySettings(QWidget *parent, const char *name) : QWidget(parent) {
        setObjectName(name); setupUi(this);
    }
};

/**
 *  Display settings tab for preferences dialog
 */


class DisplaySettingsTab : public WdgDisplaySettings
{
    Q_OBJECT

public:
    DisplaySettingsTab(QWidget *parent = 0, const char *name = 0);

public:
    void setDefault();
protected Q_SLOTS:
    void slotUseOpenGLToggled(bool isChecked);
    void slotPreferredSurfaceFormatChanged(int index);

public:
    // Giga Sketch: rounded, filled handles (GigaHandleLook), added in code
    QCheckBox *m_chkGigaHandleLook {nullptr};
    // Giga Sketch: soft shadow around the image (added in code)
    QCheckBox *m_chkGigaCanvasShadow {nullptr};
    // Giga Sketch: canvas state tags (GigaCanvasTags)
    QCheckBox *m_chkGigaCanvasTags {nullptr};
};

//=======================

/**
 *  Full screen settings tab for preferences dialog
 */

class WdgFullscreenSettingsBase : public QWidget, public Ui::WdgFullscreenSettings
{
    Q_OBJECT

public:
    WdgFullscreenSettingsBase(QWidget *parent) : QWidget(parent) {
        setupUi(this);
    }
};

class FullscreenSettingsTab : public WdgFullscreenSettingsBase
{
    Q_OBJECT
public:
    FullscreenSettingsTab(QWidget *parent);
public:
    void setDefault();
};

//=======================

/**
  * "Pop-up Palette"-tab for preferences dialog
 */

class WdgPopupPaletteSettingsBase : public QWidget, public Ui::WdgPopupPaletteSettings
{
    Q_OBJECT

public:
    WdgPopupPaletteSettingsBase(QWidget *parent, const char *name) : QWidget(parent) {
        setObjectName(name); setupUi(this);
    }
};

class PopupPaletteTab : public WdgPopupPaletteSettingsBase
{
    Q_OBJECT

public:
    PopupPaletteTab(QWidget *parent = 0, const char *name = 0);

    void load();
    void save();
    void setDefault();
};

//=======================


/**
 *  Preferences dialog of KImageShop^WKrayon^WKrita
 */
class KisDlgPreferences : public KPageDialog
{
    Q_OBJECT

public:
    enum Page {
        General,
        Shortucts,
        Color,
        Performance,
        Display,
        Tablet,
        Fullscreen,
        Input,
        PopupPalette,
    };
    enum GeneralTabs {
        File,
        Pasting,
        Window,
        Cursor,
        Tools,
        Animation,
        Resources,
        MiscellaneousGeneral
    };
    enum ColorTabs {
        GeneralColor,
        DisplayTab,
        SoftProofing
    };
    enum DisplayTabs {
        CanvasAcceleration,
        HDR,
        CanvasDecoration,
        MiscellaneousDisplay
    };
    enum PerformaceTabs {
        GeneralPerformance,
        Advanced,
        AnimationCache,
        InstantPreview,
    };

    struct PageDesc {
        Page page;
        int tab;
    };

    KisDlgPreferences(QWidget *parent = 0, const char *name = 0);
    ~KisDlgPreferences() override;

    bool editPreferences(std::optional<PageDesc> page);

    void showEvent(QShowEvent *event) override;

private:
    KPageWidgetItem* getPage(Page page_enum);
    void switchTab (PageDesc tab);

    GeneralTab *m_general;
    ShortcutSettingsTab  *m_shortcutSettings;
    ColorSettingsTab *m_colorSettings;
    PerformanceTab *m_performanceSettings;
    DisplaySettingsTab  *m_displaySettings;
    TabletSettingsTab *m_tabletSettings;
    FullscreenSettingsTab *m_fullscreenSettings;
    KisInputConfigurationPage *m_inputConfiguration;
    PopupPaletteTab *m_popupPaletteSettings;
    KoConfigAuthorPage *m_authorPage;

    QList<KPageWidgetItem*> m_pages;

private Q_SLOTS:

    void slotButtonClicked(QAbstractButton *button);
    void slotDefault();

private:

    bool m_cancelClicked {false};
};

#endif
