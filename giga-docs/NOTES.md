# Giga Sketch — code notes

Running notes on how the Krita codebase works, kept so they carry over between sessions.

## App identity and user paths (goal 1)
- `krita/main.cc` sets up the app's identity:
  - `KAboutData aboutData("krita", "Krita", ...)` (~line 718). The first argument is the *component name*. It becomes
    `QCoreApplication::applicationName()`, and **almost every user path comes from it**:
    - `KSharedConfig::openConfig()` with no argument → `~/.config/<appname>rc` (kritarc)
    - `QStandardPaths::AppDataLocation` → `~/.local/share/<appname>` (resources, bundles, resource DB, workspaces). Used ~38 times.
    - `CacheLocation` → `~/.cache/<appname>`
    - user-customized kxmlgui toolbars/menus → `~/.local/share/kxmlgui5/<appname>/`
  - Organization name is deliberately left empty (otherwise you get paths like `krita/krita`).
  - `app.setDesktopFileName("org.kde.krita")` (~line 805): Wayland app ID, used for taskbar grouping and the window icon.
  - Single-instance key: `"Krita5" + home path` (~line 246). If a second Krita uses the same key, it hands files to the first instance.
  - Translation domain is set separately with `KLocalizedString::setApplicationDomain("krita")`.
- Config files opened **by explicit name** (they don't follow appname). NOTE: Krita uses both .cpp and .cc — always grep both!
  - `kritadisplayrc` (QSettings, read early for OpenGL probing): `krita/main.cc`, `libs/ui/kis_config.cc`, `libs/ui/dialogs/kis_dlg_preferences.cc`, `libs/ui/opengl/kis_opengl.cpp`, `libs/ui/dialogs/KisDlgCustomTabletResolution.cpp`, `plugins/extensions/buginfo/dlg_buginfo.cpp`
  - `kritashortcutsrc`: `libs/widgetutils/kis_action_registry.cpp`, `libs/widgetutils/xmlgui/KisShortcutsEditor.cpp`
  - `kritarc`: `libs/ui/KoDocumentInfo.cpp`
- Usage log: `~/.local/share/krita.log` and `krita-sysinfo.log` (GenericDataLocation, hardcoded) — `libs/global/KisUsageLogger.cpp`.
- **Installed (read-only) data** goes to `<prefix>/share/krita/...` (about 113 CMake install rules hardcode `.../krita`).
  `libs/resources/KoResourcePaths.cpp` also looks in `getInstallationPrefix() + "share/krita/"` explicitly.
- Code that checks the app name as a string: `KisResourceStorage.cpp:414` (`== "krita"`),
  `kis_tool_options_popup.cpp:89` (`contains("krita")`), `KoToolBox.cpp:164`.
- The resource folder can be overridden by the `ResourceDirectory` key in kritarc (`KoResourcePaths::getAppDataLocation`).

## Branding
- CMake option `BRANDING` (top-level `CMakeLists.txt` ~line 384) picks a folder under `krita/pics/branding/<name>/`
  (default, Beta, Plus, Next). Qt6 builds pick "Beta" by default.
  Each folder holds `NN-apps-krita.png` icons, `sc-apps-krita.svgz` (splash logo, `:/krita-branding.svgz`), `krita.ico`, `branding.qrc`.
- Splash: `libs/ui/kis_splash_screen.cpp`; images in `krita/data/splash/` (banner.svg, artwork png). Links point to krita.org.
- About dialog: `libs/ui/dialogs/kis_about_application.cpp` (reads `KAboutData::applicationData()`).
- Desktop file: `krita/org.kde.krita.desktop` (Name, Exec=krita, Icon=krita, StartupWMClass=krita). AppStream: `krita/org.kde.krita.appdata.xml`.

## Giga identity changes (branch feature/isolate-identity)
- All Giga names live in `libs/global/GigaBranding.h` (header-only, inline functions — include it anywhere).
- App name `gigasketch` → user paths: `~/.config/gigasketchrc`, `~/.config/gigasketchdisplayrc`,
  `~/.config/gigasketchshortcutsrc`, `~/.local/share/gigasketch/`, `~/.cache/gigasketch/`,
  `~/.local/share/gigasketch.log`. Wayland app ID / desktop file: `io.github.ulala9.gigasketch`.
- Binary is still called `krita`, and installed data still lives in `install/share/krita/` (upstream CMake untouched).
- Gotcha: `KoResourcePaths::saveLocationInternal` appends an app folder to standard save locations
  that don't already end in the app name. Upstream hardcoded "/krita"; we use `GigaBranding::appName()`.
- `KoToolBox.cpp:164` compares the tool section with the app name, but sections look like "0 Krita/Shape"
  (capital K), so it never matched even upstream. Left alone.
- Autosaves (fix/autosave-name): never-saved documents autosave to `$HOME/gigasketch-<pid>-<doc>-autosave.kra`
  (`KisDocument::generateAutoSaveFileName`, uses GigaBranding::appName()); the startup recovery scan
  (`KisApplication::checkAutosaveFiles`) only matches `gigasketch-*` / `.gigasketch-*`. Matters because stock Krita's
  scan DELETES autosaves you decline in its recovery dialog. Saved documents still autosave next to the file as
  `<name>.kra-autosave.kra` (same as Krita, on purpose). Old `krita-*` Giga autosaves are no longer offered (File > Open).
  Self-test `autosave` (put a file in the scratch home first to check the scan; it reports whether the dialog opened).
- Not yet isolated: `kritacrash.log` (Windows only).

## Build dependencies (Fedora 44)
- Immer, Zug and Lager (header-only, by arximboldi) aren't packaged in Fedora. Build them into
  `GigaSketch/deps/prefix` and pass `-DCMAKE_PREFIX_PATH=.../deps/prefix` to cmake.

## Local setup
- Launcher: `~/.local/share/applications/io.github.ulala9.gigasketch.desktop` is a symlink to the one in
  `install/share/applications/`, so it updates on every `ninja install`. Run `kbuildsycoca6` if Plasma doesn't pick up a change.
- The desktop file runs `install/bin/gigasketch-launcher` (`krita/gigasketch-launcher.sh.in`, branch
  `feature/launcher-library-check`), not `krita` directly: it runs `ldd` (~10 ms) and shows a dialog when a library is
  missing or has the wrong version (Qt updates: Krita uses Qt's private API, tied to one Qt 6.x), else `exec`s krita.
  Checks the program's own libraries, not the plugins'. Try the dialog: `GIGA_LAUNCHER_APP=<broken program>`.
- **"Rebuild for new Qt"** (app ends at once, `version Qt_6.NN_PRIVATE_API not found`): configure + `ninja -j4 install`,
  full rebuild, ~45 min. Use low parallelism: the PC went down during a full-speed build with Unity open (2026-12-14,
  cause unproven). What was used: `systemd-run --user --scope -p MemoryMax=9G nice -n 15 ninja -j4 install`.

## Branding (branch feature/branding)
- Default `BRANDING` is now `GigaSketch` (top-level CMakeLists.txt). Folder `krita/pics/branding/GigaSketch/`:
  SVG sources (`logo.svg`, `splash-background.svg`, `splash-banner.svg`) + `generate.sh` (ImageMagick) → PNG/JPG/SVGZ.
  `branding.qrc` maps `krita-branding.svgz` (app logo used everywhere) + `giga-splash/background.jpg` + `giga-splash/banner.svg`.
- `kis_splash_screen.cpp` uses the giga-splash images if they exist in the qrc, else falls back to Krita's.
- Welcome page (`KisWelcomePageWidget.cpp`): support/donation, krita.org link and the whole right column
  (`widgetRight`: news, updater, supporter badge) are hidden in code; `m_networkIsAllowed` forced false.
- Launcher icon uses a full path (install prefix isn't on the icon search path).
- Gotcha: some `#include` blocks in Krita files sit inside `#ifdef Q_OS_ANDROID` — put new includes right after the file's own header.

## Stroke pipeline (brush feel, goal 2)
- Tool → `KisToolFreehand` (libs/ui/tool/kis_tool_freehand.cc) → `KisToolFreehandHelper` (kis_tool_freehand_helper.cpp).
- **Threads:** the helper runs on the GUI thread, once per pointer event (`paintEvent` → `paint(info)`). It never paints
  pixels itself; it queues jobs with `m_d->strokesFacade->addJob(strokeId, new FreehandStrokeStrategy::Data(...))`.
  `FreehandStrokeStrategy` (libs/ui/tool/strokes/freehand_stroke.cpp) runs those jobs on worker threads and stamps dabs.
  Job types: a single dab (`paintAt`), a line (`paintLine`), or a cubic Bézier (`paintBezierCurve`: pi1, control1, control2, pi2).
  ⇒ Smoothing math happens on the GUI thread; keep it O(1)/O(small window) per event. Once a job is queued it's committed — no undo mid-stroke.
- Smoothing types: `KisSmoothingOptions::SmoothingType` (libs/ui/tool/kis_smoothing_options.h):
  NO_SMOOTHING=0, SIMPLE_SMOOTHING=1 ("Basic"), WEIGHTED_SMOOTHING=2, STABILIZER=3, PIXEL_PERFECT=4.
  Stored as an int in the main rc (`LineSmoothingType`); the combobox index == enum value (kis_tool_brush.cc).
  - Basic/Weighted: Gaussian-weighted average over recent points (Weighted only), then Bézier between points with tangents
    from neighbors (`paintBezierSegment`). Painting runs one segment behind the pen; `finishStroke()` paints the last segment.
    A 100 ms `strokeTimeoutTimer` also calls `finishStroke()` when the pen pauses.
  - Stabilizer: timer-driven (`stabilizerPollTimer`, interval = `stabilizerSampleSize` ms). Keeps a queue of N samples and
    paints their uniform average → lags behind the pen. `delayDistance` = "dead zone" radius. On pen-up, "Finish line"
    (`finishStabilizedCurve`) replays the last event N times so the line reaches the pen — all at once, no easing.
    `KisStabilizerDelayedPaintHelper` optionally spreads painting over time (20 ms timer).
  - Pixel: snaps to pixel centers and drops L-shaped jags.
- Smoothing UI: `plugins/tools/basictools/kis_tool_brush.cc` (`createOptionWidget`, `slotSetSmoothingType` shows/hides
  widgets per type). Shortcut actions via `addSmoothingAction(type, "action_id")`.

## Smooth Curve mode (branch feature/curve-smoothing)
- `KisSmoothingOptions::CURVE_SMOOTHING` = 5 (appended; combobox item "Smooth Curve"). Settings in the main rc:
  `GigaCurveSmoothingAmount`, `...SpeedInfluence`, `...PressureInfluence` (0..1), `GigaCurveSmoothingCatchUp` (bool).
- Math in `libs/ui/tool/KisCurveSmoother.{h,cpp}` (no Qt widgets/timers, unit-tested in `libs/ui/tests/KisCurveSmootherTest.cpp`,
  run: `ctest -R KisCurveSmoother` in build/):
  1. 1€ filter (Casiez 2012) on position. cutoff = minCutoff(amount) + beta(speedInfluence) * screenSpeed, times a pressure factor.
     minCutoff: 30 Hz (amount 0) → 0.5 Hz (amount 1), exponential. beta max 0.015 per screen px/s. Pressure/tilt are NOT smoothed.
  2. Spline points thinned to ≥1.5 screen px apart; centripetal Catmull-Rom → one cubic Bézier per segment
     (window of 4 points; phantom duplicate at start/end). Turns sharper than ~110° keep straight tangents (corners).
  3. Catch-up = keep feeding the last raw pen sample through the filter (exponential ease-out), then land exactly on it.
     Pen-up: done instantly in `end()` (geometry only). Pen resting: `curveRestTimer` (16 ms, GUI thread) calls `catchUpStep()`.
- Helper integration (`kis_tool_freehand_helper.cpp`): `curveStart/curveEnd/curvePaintSegments/curveRestTimeout`.
  In this mode `previousPaintInformation` = the smoothed line head (used for tap dab + outline); airbrushing feeds the raw pen pos.
- Tuning constants are at the top of KisCurveSmoother.cpp.

### Smooth Curve v2 (same branch)
- Filter fix: pen speed = movement of the *raw* pen ((raw - previousRaw)/dt), as in the original 1€ paper.
  v1 used (raw - filtered)/dt, i.e. the line's own lag, which raised the cutoff as lag grew and kept the
  line only ~8 px behind at 73% → felt like stock Krita. Max smoothing cutoff lowered to 0.3 Hz.
- Catch-up has a floor cutoff of 4 Hz (`CATCH_UP_MIN_CUTOFF`) so heavy Amount doesn't make it crawl.
- Animated tail on pen-up: `KisCurveSmoother::startTail/tailStep` (ease-out cubic over Catch-Up Time, default 120 ms).
  Brush outline during the tail: `paintOpOutline` uses the hover branch when `curveTailPending` (outline at the pen,
  not the tail); before this the cursor looked stuck for the whole Catch-Up Time after a lift.
  Helper keeps the stroke open: `endPaint()` → starts `curveTailTimer` (8 ms) → `curveTailTimeout()` → `endPaintImpl()`
  (the old endPaint body) when it lands.
  Safety: `isRunning()` is false while the tail runs (beginPrimaryAction asserts !isRunning); `finishPendingTail()` is
  called from initPaint/initPaintImpl, cancelPaint, slotSmoothingTypeChanged, the helper destructor, and
  KisToolFreehand::deactivate/requestStrokeEnd/requestStrokeCancellation/requestUndoDuringStroke (undo is otherwise
  refused while a stroke is open). Only animates when strokesFacade == resources->image() (canvas), never on the scratch pad.
- "Show Lag Line": `paintOpOutline()` adds `KisCurveSmoother::pendingPath()` (painted end → pending points → pen)
  to the brush outline. Needs "show outline while painting" on.
- New config keys: `GigaCurveSmoothingCatchUpTime` (ms), `GigaCurveSmoothingShowLagLine`.
- Undo during the tail (fix/undo-during-catch-up): KisDocument's UndoStack::undoImpl calls image->requestUndoDuringStroke(),
  then tryUndoUnfinishedLod0Stroke() (only works with instant preview/LOD), then tryBarrierLock() — and SILENTLY DROPS the
  undo if the image is still busy. finishPendingTail() closes the stroke but its dabs are still painting → Ctrl+Z lost.
  Fix in KisToolFreehand: "owed undo". requestUndoDuringStroke() with a pending tail records the document, connects
  (queued) to undoStack indexChanged (fires on push AND cumulative-undo merge; push happens on a worker thread), and a
  10 ms GUI timer waits for image()->isIdle(), allows one settle tick, then calls doc->undoStack()->undo() only if the
  stroke landed (LOD path pushes nothing → no double undo). Extra Ctrl+Z presses while busy are counted. Gives up after 3 s.

## Text tool audit (goal 3) — Krita 6.0.4.1
Code: tool `plugins/tools/svgtexttool/` (SvgTextTool, SvgTextCursor = on-canvas editing, Svg*Strategy = drag
interactions, Svg*Command = undoable edits, QML tool options `SvgTextToolOptions.qml`); engine `libs/flake/text/`
(KoSvgTextShape + `_p_layout`, `_p_glyphs`, `LayoutFunc_lines`, `LayoutFunc_inShape`; KoFontRegistry = fontconfig+FreeType;
KoOpenTypeFeatureInfoFactory); docker `plugins/dockers/textproperties/` (QML, **already has Paragraph + Character tabs**,
configurable visibility per property via TextPropertyConfigModel, CSS style presets = saved char/para styles).
Layout stack: HarfBuzz shaping, FreeType glyphs, Fontconfig lookup, libunibreak line breaks, bundled libraqm (bidi). Not Qt text layout.
Storage: text is an SVG <text> shape inside a vector layer (KisShapeLayer); `KraTextVersionId` handles old-file upgrades.

| Photoshop feature | Krita 6.0 | Notes |
|---|---|---|
| Font family / style / size | ✅ | FontFamily/FontStyle/FontSize.qml |
| Variable fonts | ✅ | FontAxesModel, FontVariationSettingsId, optical sizing |
| OpenType features | ✅ | ligatures, caps, numeric, position, East Asian, raw feature settings |
| Kerning | ✅ auto/none; manual = type-setting mode (drag glyphs, dx/dy) | no numeric per-pair kerning field |
| Tracking | ✅ letter-spacing | also word-spacing |
| Leading | ✅ line-height | |
| Baseline shift | ✅ | |
| Case / small caps / super-sub | ✅ text-transform, font-variant-caps/position, font-synthesis | |
| Faux bold / italic | ✅ FontSynthesisBold/Italic | |
| Underline / strike | ✅ text-decoration (style, color, position) | |
| Horizontal / vertical scale | ❌ | only font-stretch (needs a wide-axis font) |
| Alignment / justify | ✅ text-align-all + text-align-last | |
| First-line indent | ✅ text-indent | |
| Left / right paragraph indents | ❌ | only shape-padding for text-in-shape |
| Space before / after paragraph | ❌ | SVG text has no paragraph boxes |
| Hyphenation | ❌ | no `hyphens` property |
| Point text | ✅ preformatted | |
| Box (area) text | ✅ inline-size wrap + text in shape | drag a rect when creating |
| Text on path | ✅ | click a path with the tool |
| On-canvas editing | ✅ SvgTextCursor (bidi, vertical, IME) | |
| Editable text layer | ⚠️ text lives in a vector layer; several texts share one layer | `createParentForShapes(shapes, forceNewLayer, …)` already has a flag |
| Separate Character / Paragraph panels | ✅ as tabs in the Text Properties docker | |
Baseline tests (stock 6.0.4.1 on Fedora 44): TestSvgTextShape passes; 4 fail before any Giga change —
TestSvgParser / Cloned / RoundTrip (mesh gradient + ICC refs) and SvgTextCursorTest (RTL/vertical word moves, font dependent).
Judge text work by "no new failures": `ctest -R "[Tt]ext|[Ff]ont|[Ss]vg"`.

## Text work done (branches feature/text-ps-workflow → feature/text-paragraph-spacing)
- **One layer per text** (tool option `gigaNewLayerPerText`, default on): `SvgCreateTextStrategy::createCommand` calls
  `createParentForShapes(..., forceNewLayer=true)` and stores the generated name in node property `gigaTextAutoName`.
  `SvgTextTool::updateAutoLayerName()` renames the layer to the text's first line when editing ends (cursor leaves the
  shape / tool deactivates) — only if the name still equals the stored auto name (user didn't rename) and the layer has
  one shape. Not an undo step. Gotcha: `KisShapeLayer` has two `name()`s (KisBaseNode + KoShape) → use `KisBaseNode::name()`.
- **Docker defaults:** `TextPropertyConfigModel::addProperty` makes PS core props AlwaysVisible while FollowDefault.
- **Paragraph spacing / indents:** PropertyIds `GigaSpaceBeforeId/AfterId/IndentStartId/IndentEndId` (qreal pt, block-only).
  Saved as `-giga-space-before` etc. in the `style` attribute (non-XML-attribute props go to style; see
  KoSvgTextContentElement ~line 351). **Stock Krita safety:** SvgStyleParser only keeps style names on its known lists
  (`styleAttributes/fontAttributes/textAttributes`), so unknown `-giga-*` are dropped silently. Do NOT route unknown names
  into `KoSvgTextProperties::parseSvgTextAttribute` — its final `else` is `qFatal` (crash).
  Layout: `breakLines()` shifts startPos/inlineSize for indents (anchor-aware) and adds `gigaParagraphGap()` to lineOffset
  after HardBreak; `flowTextInShapes()` adds the gap after HardBreak. Docker: `qml/ParagraphSpacing.qml` +
  model cursors `gigaSpaceBefore...` in `KoSvgTextPropertiesModel`. Tests: `libs/flake/tests/TestGigaParagraphSpacing.cpp`.
- Box text = drag a rect with the text tool → sets `inline-size` (wrapped text via breakLines), not shape-inside.

## Text options bar + moving (branches feature/text-options-bar → feature/text-easy-move)
- `plugins/tools/svgtexttool/GigaTextOptionsBar.{h,cpp}`: QToolBar on its own row (addToolBarBreak), one per main window
  (found by objectName "GigaTextOptionsBar"), shown in SvgTextTool::activate, hidden in deactivate.
  Reads/writes `KisCanvasResourceProvider::textPropertyData()` / `characterTextPropertyData()` — same data as the docker;
  KisTextPropertiesManager turns changes into undoable edits on the selection. Range selected → character data; otherwise
  paragraph data (whole text, or next-new-text defaults when nothing is selected). Color = canvas foreground color
  (SvgTextCursor::canvasResourceChanged applies FG color to the selected text). Fonts from ResourceType::FontFamilies.
- Text tool click logic: `SvgTextTool::mousePressEvent` picks a strategy from `m_highlightItem`, computed on hover in
  `mouseMoveEvent`. Move zone was a thin ring (2x grab sensitivity) outside `outlineRect()`; now max(that, 24 screen px).
  Ctrl+drag → SvgMoveTextStrategy from anywhere when a text is selected.
- Move tool (`kis_tool_move.cc`) already moves vector/text layers via node offset (MoveSelectedLayer / MoveFirstLayer modes).

## Photoshop-style UI (branches feature/ui-* → merged into giga-main)
- Theme: `krita/data/themes/GigaDark.colors` (generated from KritaDarker, neutral grays). Defaults in `GigaBranding.h`:
  `defaultTheme()`, `defaultShortcutScheme()` = "photoshop_compatible" (file basename), `defaultInputProfile()` =
  "Photoshop Compatible". Used in KisApplication.cpp / thememanager.cpp / kis_action_registry.cpp /
  kshortcutschemeseditor.cpp / kis_input_profile_manager.cpp.
- Layout: `KisMainWindow::applyGigaLayout()` (Window > Workspace > Giga Sketch Layout; auto on first start = no
  "State" in [MainWindow]). Docker IDs: ToolBox, ColorSelectorNg, PaletteDocker, sharedtooldocker (only when tool options
  are in a docker), PresetDocker, TextProperties, KisLayerBox, ChannelDocker, History.
- Options bar: `KisConfig::toolOptionsInDocker` default now false (Tool Settings popup button in the BrushesAndStuff
  toolbar). `KisPaintopBox::gigaUpdateBarForTool()` hides brush-only toolbar actions for non-paint tools
  (paint tool = KisTool flag FLAG_USES_CUSTOM_PRESET).
- Toolbox groups: table `gigaToolGroups()` in `libs/ui/toolbox/KoToolBox.cpp` (tool IDs → group/section). One visible
  button per group (last used, config KoToolBox/gigaGroupLast_<key>), DelayedPopup menu + right-click event filter,
  corner triangle in `KoToolBoxButton::paintEvent`. Toggle: KoToolBox/gigaGroupedTools (toolbox context menu).
  `setButtonsVisible()` records Krita's visibility in `codeVisible` then `gigaApplyGroups()` hides non-current members.
- Panel strip: `KisMainWindow::createGigaPanelStrip()` vertical QToolBar "GigaPanelStrip" (RightToolBarArea); toggles
  docks docked (Wayland can't position floating windows). Collapse-all list in [MainWindow] gigaCollapsedPanels.
- Tab tear-off: `KisMainWindow::eventFilter` on the MDI tab bar; >40 px off the bar → `gigaDetachActiveView()`
  (new KisMainWindow + addViewAndNotifyLoadingCompleted, then close old subwindow).
- Already in Krita (no change): scrubby sliders (KisSliderSpinBox drag), layer docker button row, docker tear-off by
  dragging title bar/tab.
- NEVER screenshot the desktop to verify UI (captured a private window once). Ask the user to look.

## Photoshop-style panels, menus, New Document (feature/ui-layers-panel … feature/ui-new-document → giga-main)
- Layers docker (`plugins/dockers/layerdocker`): `NodeDelegate::Private::rightmostProperties()` filters to "on"
  properties + warnings when config `gigaCleanLayerRows` (default true). `LayerBox::gigaSetupPanel()` adds the Lock row
  (toggle_layer_alpha_lock / toggle_layer_inherit_alpha / toggle_layer_lock actions) into `verticalLayout` index 2 and
  rebuilds `hbox1`: new + duplicate (Krita's own bnDuplicate, `feature/layers-duplicate-button`) inserted at the front (left, before the .ui spacer), fx/mask/fill-adjust/group + delete appended (right; delete far right since `feature/layers-delete-right`). Eye column was already on the left (VISIBILITY_COL → 0).
- Color: `WGConfig::defaultColorSelectorConfiguration` = Square + Slider (SV + H); commonColors off. Layout color group
  = WideGamutColorSelector + SpecificColorSelector + PaletteDocker.
- Menus: `krita/gigasketch.xmlgui` (generated from krita5.xmlgui; version `GIGA_XMLGUI_VERSION` in krita/CMakeLists.txt,
  added to krita.qrc). Loaded in KisMainWindow ctor instead of krita5.xmlgui. Keep `<Menu name="tools">` (Python uses
  tools/scripts). The Window menu must stay `<Menu name="settings">`: KToolBarHandler (ktoolbarhandler.cpp) always
  merges "Toolbars Shown" into a menu named "settings" and creates an unlabeled "No text" menu if none exists.
  Taskbar icon: main.cc sets app name + RESOURCE_NAME before KisApplication → WM_CLASS gigasketch. Labels renamed in `KisMainWindow::gigaApplyWording()` (action name → text).
- New Document: `libs/ui/dialogs/GigaNewDocumentDialog.{h,cpp}`; slotFileNew uses it unless `gigaPsNewDocument=false`.
  Creates via `KisDocument::newImage(..., RASTER_LAYER, ...)` + `KisPart::startCustomDocument`.

## Space-saving + Procreate mode (feature/ui-space-saving, feature/procreate-mode → giga-main)
- Panel flyouts: `KisMainWindow::gigaShowPanelFlyout(id, anchor)` borrows `dock->widget()` into a Qt::Popup frame
  (GigaPanelFlyout) and gives it back on hide. Strip click = flyout, Shift+click = dock. Sizes in [MainWindow][GigaFlyoutSizes].
- `gigaMakePanelsNarrowFriendly()` wraps listed docks' content in a QScrollArea (min width 120). `gigaApplyCompactMode()`
  (View > Compact Interface, `gigaCompactUi`). Keys F5 Brushes / F7 Layers / F8 Color. Canvas-only (Tab) defaults keep
  menu/title/status bars.
- Input profile `krita/data/input/gigasketch.profile` ("Giga Sketch", default): Shift+drag = brush size, hold S = line.
- Separate eraser: `KisPaintopBox::gigaSwapEraserBrush()`, config keys gigaBrushPaint*/gigaBrushEraser* (+ Smudge in
  Procreate mode). `gigaSeparateEraser=false` = Krita's global toggle.
- Procreate mode: `libs/ui/GigaProcreateMode.{h,cpp}` (F9 — user has F12 = canvas only, `gigaProcreateMode`, Studio state in `gigaStudioState`).
- Testing tip: a second Giga instance hands off to a running one (single-instance key uses $HOME); for smoke tests use a
  temp HOME + XDG_* dirs. TERM-killed runs don't flush config.

## QuickShape (feature/quickshape → giga-main)
- `libs/ui/tool/KisQuickShapeRecognizer.{h,cpp}`: line → closed (polygon/rectangle via RDP corners, else PCA ellipse) →
  open (polyline via corners, else Kasa circle-fit arc). Thresholds at top of the .cpp. Tests: KisQuickShapeRecognizerTest.
- Helper: `initPaint` records args + starts recording; `paint()` appends raw points and restarts `quickShapeTimer` when
  the pen moves > 3 screen px; `quickShapeTimeout()` recognizes, stops smoothing timers, `cancelStroke` (rolls back paint),
  `initPaintImpl` (with `quickShapeRepainting` so smoothing doesn't restart) and paints the QPainterPath elements via
  paintLine / paintBezierCurve at the median pressure. After a snap, `paint()` ignores input until endPaint.
- Config: `gigaQuickShape` (bool), `gigaQuickShapeDelay` (ms). Shift at snap time = perfect.
- No automated test drives the helper's cancel/repaint path; verify by hand (incl. multibrush, LoD on large canvases).

## Interface modes (feature/interface-modes → giga-main)
- `libs/ui/GigaInterfaceModes.{h,cpp}`: F9 cycles Studio(0) → Photoshop(1) → Procreate(2); View > Interface Mode.
  Per-mode window state in `gigaModeState<n>`; current mode `gigaInterfaceMode` (migrates old `gigaProcreateMode`).
  Created in KisMainWindow::createGigaPanelStrip(); `restoreSavedMode()` runs in the post-construction singleShot.
- Photoshop mode = `setPhotoshopPanels(true)`: tabs North, dockOptions incl. GroupedDragging, CSS on `QMainWindow > QTabBar`,
  and `GigaPanelTitleBar` (libs/ui/GigaPanelTitleBar.*) as each dock's title bar (originals kept in a QHash and restored).
  Collapse = hide dock->widget() + maxHeight = header.
- GigaProcreateMode now only shows/hides bars (`setActive`, `hideBars`); takes the "Next Interface Mode" action for its Actions menu.
- Studio = "classic Krita" (feature/studio-krita-mode): `KisMainWindow::gigaSetClassicInterface(bool)`.
  - Menu file per mode: Studio loads `krita5.xmlgui` (user's local copy in `~/.local/share/gigasketch/` wins, version 543),
    others `gigasketch.xmlgui`. Chosen in the ctor from `GigaInterfaceModes::savedMode()`; switched at runtime by
    `gigaLoadMenuFile` = removeClient → setXMLGUIBuildDocument(empty) → setLocalXMLFile/setXMLFile → addClient (same as
    Configure Toolbars). Afterwards re-add View menu items (`gigaAddViewMenuItems`), `synchronizeDynamicActions()` (Python
    menu actions), `applyToolBarLayout()`. Never keep QMenu pointers from xmlgui containers (Procreate's Adjustments looks
    the Filter menu up on aboutToShow).
  - Studio also: Krita wording (originals saved in `gigaKritaWording`), panel strip hidden, compact margins restored.
  - Theme per mode: `gigaModeTheme<n>` (Studio default "Krita blender", others "Giga Dark").
  - Startup bug fixed: restoreSavedMode used to run setMode from Studio, saving the just-restored (other mode's) layout
    into gigaModeState0. Now `switchTo(mode, atStartup=true)` skips save/restore (Krita already restored the right State).
  - User's Studio layout seeded from the flatpak Krita kritarc `[MainWindow] State` (backup: gigasketchrc.before-studio-krita).
- Bars fix + polish (feature/mode-bars-messages):
  - KMainWindow::applyMainWindowSettings (run on every document open via setAutoSaveSettings, and in finalizeGUI after
    a menu rebuild) re-applies [MainWindow] State/MenuBar/StatusBar from config. Procreate's hidden bars got saved there.
    Fix: `syncSavedWindowSettings()` writes current State/MenuBar/StatusBar after every mode switch;
    `showStandardBars()` in Studio/Photoshop; Procreate remembers and re-shows the toolbars it hid.
  - Mode switch shows a canvas floating message ("Photoshop mode") via KisViewManager::showFloatingMessage (needs a doc).
  - Photoshop mode drop indicator: Qt's dock gap indicator is a QRubberBand child of the main window
    (QMainWindowLayout::gapIndicator); caught on ChildAdded, painted blue in an eventFilter.
  - Upstream bug guarded: KisShadeSelectorLine::resizeEvent divided by old width 0 (SIGFPE) when a layout floats the
    Advanced Color Selector.
  - Status bar per mode: `gigaModeStatusBar<n>` (Studio off, Photoshop on), also sets KisConfig showStatusBar + the showStatusBar action (Krita re-applies that on document open).
  - Welcome page (no document): Krita hides all panels and never saves the layout there (`saveWindowState`,
    `adjustLayoutForWelcomePage`). `KisMainWindow::gigaShowingWelcomePage()`; on the Welcome page switchTo() works with
    the SAVED layouts (leaving mode <- [MainWindow] State; entering mode -> written to [MainWindow] State, applied when a
    document opens) and only records MenuBar/StatusBar. Before this fix the startup sync saved the hidden-panel layout
    over the user's real one ("layout resets after restart").
  - Mode switch speed (measured with temporary timers): never setStyleSheet on the QMainWindow (repolishes every widget,
    ~400 ms each way). Photoshop styling = style sheet on the panel QTabBars only (direct children of the window, found
    again on ChildPolished); headers created only for visible docks (others on first visibilityChanged) and kept/reused.
    Use ChildPolished, not ChildAdded: at ChildAdded the child isn't constructed, so qobject_cast fails (this had broken
    the blue drop indicator). Remaining cost: theme swap (Krita's updateTheme reloads all icons, ~0.5-0.8 s) and the
    Studio menu rebuild (~0.1 s). setUpdatesEnabled(false) around the switch avoids partial redraws.
  - "Same Theme in All Modes" (View > Interface Mode, `gigaOneTheme`, default on): applyModeTheme() does nothing and
    leaving a mode doesn't overwrite its `gigaModeTheme<n>`; unticking re-applies the current mode's own theme.
  - Smoke-test gotcha: config's ResourceDirectory is absolute; point it at the temp HOME or the test waits on the running app's lock.

## Text boxes (feature/text-boxes → giga-main)
- Drag with the text tool = Photoshop box: text flows inside an invisible KoPathShape rectangle added as SVG 2
  `shape-inside` (KoSvgTextAddShapeCommand). Click = point text. Tool option "Drag Creates a Text Box"
  (`gigaBoxText`, SvgTextToolOptionsData/Model/QML); off = Krita's inline-size (width-only) text.
- `plugins/tools/svgtexttool/GigaTextBoxResizeStrategy.{h,cpp}`: `GigaTextBox::boxOf()` (one inside shape, a KoPathShape,
  translate-only transform, ≤6 path elements), handle math, `createBoxShape()`, resize strategy (Shift = keep ratio,
  Alt = from center, min size ≈ font size), ResizeCommand (undo), RemoveBoxCommand (Convert to Point Text; owns the box).
- SvgTextTool: HighlightItem::BoxHandle / DragMode::BoxResize; handles painted after the selected-shape block (separate
  KisHandlePainterHelper scope); red ⊞ overflow marker at the bottom-right handle; decorationsRect grown for both.
  Right-click (`popupActionsMenu`) = Convert to Point Text / Convert to Paragraph Text (not for text on a path).
- Flake additions: `CharacterResult::gigaOverflow` (set where LayoutFunc_inShape hides words that don't fit),
  `KoSvgTextShape::gigaTextOverflows()`, `gigaContourChanged(shape)`.
- GOTCHA: `KoPathShape::setSize()` notifies dependees BEFORE mapping its points, so the text relayouts with the old box.
  Always call `text->gigaContourChanged(box)` after resizing a contour with setSize.
- Tests: libs/flake/tests/TestGigaTextBox (7). SvgTextCursorTest has 8 pre-existing failures (RTL/vertical word moves).
- Known small leak: a box from an undone "create box text" with no redo stays parentless until exit.

## Font picker (feature/font-picker → giga-main)
- `plugins/tools/svgtexttool/GigaFontPicker.{h,cpp}`: `GigaFontComboBox` (QComboBox whose showPopup() emits
  pickerRequested) + `GigaFontPicker` popup (Qt::Popup QFrame): search field (contains, case-insensitive; top match
  pre-selected and previewed), sections Favorites / Recent / All Fonts, rows = ☆/★ + name + preview.
- Previews = the KoFontFamily resource image (black "AaBbGg"-style sample on white 256x256), cropped and tinted to the
  palette text color (`tintPreview`), cached per family.
- Settings: KConfig group `GigaFontPicker`, keys `recent` (max 8, newest first) and `favorites`.
- Live preview: GigaTextOptionsBar applies the hovered family through the provider; consecutive edits merge into one
  undo step (SvgTextMergePropertiesRangeCommand::mergeWith). Disabled when the selection mixes fonts. Cancel (Esc /
  click away) re-applies the original family list → may leave one no-op undo entry.
- Test: plugins/tools/svgtexttool/tests/GigaFontPickerTest (6).

## Character / Paragraph panels (feature/character-panel → giga-main)
- `plugins/tools/svgtexttool/GigaTextPropertyAccess.{h,cpp}`: shared read/apply of text properties via the canvas
  resource provider (textPropertyData / characterTextPropertyData), font live preview, font lists/styles, and unit
  conversions: tracking (1/1000 em) <-> LetterSpacingId (AutoLengthPercentage, em), leading (pt, <0 = Auto) <->
  LineHeightId (LineHeightInfo), baseline shift (pt) <-> BaselineShiftMode/Value. GigaTextOptionsBar now delegates to it.
- `GigaCharacterPanel`: family (GigaFontComboBox + picker), style, size, leading, kerning (Metrics=AutoValue auto,
  0=AutoValue(0)), tracking, baseline, color, toggles (weight 700, italic, TextTransform uppercase, FontVariantCaps
  small, FontVariantPosition super/sub, TextDecorationLine underline/line-through), anti-aliasing.
- `GigaParagraphPanel`: 7 align buttons (justify variants = TextAlignAll justify + TextAlignLast), Giga indents/spaces,
  first line = TextIndentId (eachLine=true).
- `GigaTextPanelDock` + factories ("GigaCharacter", "GigaParagraph", DockMinimized) registered in the tool plugin's
  Plugin ctor (tool plugins load before the main window creates docks). Options bar Panels button tabs+shows them;
  applyGigaLayout puts them in the Tool Options/Presets group.
- Not supported by the engine (no property): character scale, hyphenation.
- Tests: tests/GigaTextPanelsTest (9) uses KisCanvasResourceProvider(nullptr) + a bare KoCanvasResourceProvider.

## Save Dated JPG (feature/save-dated-jpg → giga-main)
- Built-in replacement for the user's PyQt5 "Save Dated JPG" Python docker (PyQt5 isn't available in this Qt6 build).
- `libs/ui/GigaSaveDated.{h,cpp}`: `nextDatedPath()` (yyyy-MM-dd.jpg, then _v2, _v3...) and `saveDatedJpg()`: folder =
  the .kra's folder; never-saved image asks once (`gigaSaveDatedFolder`). Export via KisDocument::exportDocument (async,
  like File > Export) with the last-used image/jpeg config at quality 90.
- GOTCHA: KisImportExportManager::askUserAboutExportConfiguration opens the JPEG options dialog unless the document is
  in file batch mode. Set `setFileBatchMode(true)` only around the exportDocument() call (read synchronously at start).
- Action `giga_save_dated_jpg` is defined in `krita/gigasketch.action` (installed with Krita's .action files) so it
  appears in Configure Shortcuts and keeps custom shortcuts; created via actionManager->createAction();
  `KisMainWindow::gigaAddFileMenuItems()` inserts it after file_save_as (also after menu rebuilds).
- Test: libs/ui/tests/TestGigaSaveDated.

## Ctrl+Space zoom toward pointer (feature/zoom-toward-pointer → giga-main)
- KisZoomAction modes: ZoomModeShortcut(0) zooms around the canvas center; RelativeZoomModeShortcut(7) zooms toward the
  press point (like the wheel); Discrete(1) / RelativeDiscrete(8) the same for stepped zoom.
- Default gigasketch.profile now uses 7 for Ctrl+Space drag and 8 for Ctrl+Alt+Space drag (Krita default did too).
- `libs/ui/GigaZoomOption.{h,cpp}`: View > "Ctrl+Space Zooms Toward Pointer" flips the Space-key zoom bindings of the
  current profile (`modeFor()`, tested) and calls KisInputProfileManager::saveProfiles() (writes the user's copy in
  data/input/, emits currentProfileChanged so the canvas reloads bindings). The checkbox follows currentProfileChanged.
- KisInputProfile / KisShortcutConfiguration aren't exported from kritaui, so tests only cover modeFor().

## Brush-switch popup (fix/no-brush-switch-popup)
- The "<preset>\nselected" floating message (with preset thumbnail) comes only from KisPaintopBox::slotPreviousFavoritePreset,
  slotNextFavoritePreset and slotSwitchToPreviousPreset (shortcut switching). Now guarded by
  KisConfig::gigaShowBrushSwitchMessage() (key `gigaShowBrushSwitchMessage`, default false).
- Preferences > General > Window: checkbox added in code under "Show on-canvas popup messages" (QFormLayout::insertRow
  after m_chkCanvasMessages; enabled only while that one is on), so the .ui file stays untouched.
- KisFloatingMessage is a top-level window positioned in global coordinates (top-right of the canvas); on Wayland it can
  land elsewhere (user saw it top-left).

## In-window floating panels (feature/in-window-panels) — spike results (2026-11-13)
- Spike (env-gated, removed): removeDockWidget(dock) + dock->setParent(QFrame child of KisMainWindow) + layout->addWidget.
  Result: dock stays visible, content visible (LayerBox's isVisible() gate keeps working), isWindow()=false (no Wayland
  top-level), dockWidgetArea = NoDockWidgetArea.
- QMainWindow::saveState() simply omits a dock that lives in such a frame. restoreState() of the current state AND of an
  older state where that dock was docked both LEAVE it in the frame (Qt doesn't pull it back). So re-docking after a
  layout/mode restore is our job (manager), and restoring is not destructive.
- Running a second instance for tests: the single-instance key uses $HOME, so use HOME=<scratch>/home and
  XDG_CONFIG_HOME=<scratch>/cfg. Krita's message handler hides qWarning output here; print with fprintf(stderr).
- Each SPIKE line printed twice at startup: check whether two KisMainWindows are constructed (manager must be per window).
- Not yet verified: painting lag with a panel over the OpenGL canvas (needs the user's hand test).
- Step 2+3 built (same branch). `libs/ui/GigaFloatingPanel.{h,cpp}`: QFrame child of KisMainWindow holding the whole
  QDockWidget; the dock's own title bar is the drag handle (frame's eventFilter on the dock eats title-area presses so
  QDockWidget never starts its own drag; Movable+Floatable removed while inside), 5 px border resizes, double-click
  title / Photoshop header collapse → frame collapse, LayoutRequest → ensureTitleBar() (Krita hides title bars).
  `beginInteractiveMove()` grabs the mouse for tear-offs.
- `GigaFloatingPanelManager` (one per window, `KisMainWindow::gigaFloatingPanels()`): strips DockWidgetFloatable from
  every dock while enabled (so Qt never makes desktop windows); float/dock/dockAll/toggleFloat/raisePanel; keepInside +
  snap (window area, central widget, other panels, 10 px); qApp filter raises a panel on press; follows dock
  ShowToParent/HideToParent; setAllHidden (toggleDockersVisibility + leaving Welcome page in
  setMainWindowLayoutForCurrentMainWidget); begin/endRestore around restoreWorkspaceState (it hides every dock);
  JSON per mode in kritarc `gigaModeFloatingPanels<mode>` (GigaInterfaceModes::switchTo: save+dockAll when leaving,
  setStorageKey+restoreSaved when entering/at startup). Setting `gigaInWindowPanels` (Preferences > General > Window).
- Snapping (fix/panel-snap, 2026-11-14): `snap(r, self)` must skip the dragged panel by identity -- mid-drag its
  geometry is last frame's, so a geometry compare let it snap to itself (~11 px steps, "moves on a grid"). Other
  panels' x-edges only count if the panels overlap vertically (±SNAP_DISTANCE), y-edges if they overlap horizontally.
  Ctrl held = no snap (QGuiApplication::keyboardModifiers). Self-test `panelsnap` (Ctrl not testable there).
- KoDockWidgetTitleBar::setFloatRequestHandler (libs/widgets, additive): float button visible when a handler exists,
  click → handler first. Photoshop header's Float/Dock menu item goes through the manager.
- Flyout: drag title row (GigaPanelFlyout::onTearOff) or pin button → floating panel; strip buttons have property
  gigaPanelId + KisMainWindow::eventFilter → drag out = float + beginInteractiveMove. Strip click on a floating panel =
  raise, Shift+click = dock.
- Self-test (temporary, removed) passed: float/collapse/hide-all/workspace restore/close/raise/dock/disable/re-enable,
  restart restores position. Only one KisMainWindow at startup (step-1 double print was a test artefact).
- Tear-off by title bar / tab (user report: dragging a docked panel's title "snaps back" — Qt can't drop a non-floatable
  dock on the canvas). Manager filters each watched dock (title-area press) and every QTabBar child of the window
  (dock via tabData = QDockWidget address, checked against m_watched; fallback by title text). Qt keeps its own docking
  drag; when a move lands >30 px inside centralWidget(), tearOff(): send a synthetic MouseButtonRelease to the source
  (Qt ends its drag and restores the dock), release any grabber, floatPanel() under the pointer, beginInteractiveMove().
  Fallback: a release seen over the canvas without moves → float there after Qt finishes (singleShot 0).
- Raise-on-press is a separate tiny app-wide filter (GigaRaiseOnPressFilter, presses only); the manager itself only
  filters objects it watches (avoid running drag logic twice / per-event casts while painting).
- Synthetic-event self-test (removed) passed: live tear-off follows the pointer, fallback floats, short drag near the
  docks still re-docks via Qt (Qt put it in the top area in that synthetic case — Qt's own hover logic).

### In-window panels, step 4: drag a floating panel back into the docks
- `GigaFloatingPanel::setMoveObserver()` reports every move step and the release point; the manager's `onPanelMoved()` turns the pointer position into a `DropTarget` (`dropTargetAt()`):
  1. pointer over a docked panel (or its group's tab row) → `tabifyDockWidget` with it (ToolBox is excluded: too slim to share a group);
  2. pointer within 24 px of the canvas's left edge (or anywhere left of it) → own column right of the ToolBox (`splitDockWidget(toolBox, dock, Horizontal)`) so the toolbox stays slim;
  3. within 24 px of the right edge (or right of it) → `addDockWidget(Right, dock, Vertical)`, stacked under the right-side panels.
- A `GigaDropHighlight` child widget (mouse-transparent, palette highlight at 60 alpha) shows the target while dragging; the dragged panel is raised above it.
- Hold **Ctrl** while dragging to move without docking.
- The actual docking is queued (`QTimer::singleShot(0)`) because the observer runs inside the panel's own mouse handler. `dockPanel()` (button/menu) and drops share `dockInto()`.
- 24 px side zone is deliberately < the 30 px tear-off zone so a just-torn-off panel doesn't immediately re-dock.
- Only runs during panel drags (not painting); cost per move is a loop over ~30 docks.
- Gotcha: Qt can report a docked panel as `isVisible()` while it sits parked outside the window at a stale position (seen with Photoshop-mode groups). `dropTargetAt()` only counts docks whose rect is inside the window and doesn't touch the canvas, and only trusts a tab bar that sits directly on its panel. Before that, the right-side column union grew to almost the whole window, giving a huge highlight.

### In-window panels: buried by tab changes (fix/floating-panel-tabs)
- Bug: clicking a tab in a docked panel group hid every floating panel (they came back when painting created a child
  widget → m_raiseTimer). Cause is in Qt: `QMainWindowLayout::tabChanged()` calls `centralWidget()->raise()`.
  The panels were still "visible", just under the canvas — tests must check `childAt(panel center)`, not isVisible().
- Fix: the manager watches the central widget (installed on first float) and on `QEvent::ZOrderChange` calls
  raiseAllFrames() synchronously. Raising siblings doesn't send ZOrderChange to the canvas, so no loop.
- Photoshop header (`GigaPanelTitleBar`): the ≡ menu is gone; Float/Dock (docker_float icon) and Close (docker_close,
  Shift+click = close tab group) are direct buttons. The old menu is on right-click of the header.
- "Crash after Photoshop → Studio + tab drag" was a SELF-TEST ARTEFACT (fix/mode-switch-tab-crash): Qt retires old
  panel-group tab bars with deleteLater(); inside the self-test's timer callback processEvents() doesn't run deferred
  deletes, so the test dragged an already-retired bar → segfault in QDockAreaLayoutInfo::tabIndexToListIndex.
  `pump()` now also calls sendPostedEvents(nullptr, QEvent::DeferredDelete). Test `modecrash` covers mode switches +
  reorder + tear-off in both modes.
- Learned on the way: a mode switch restores the layout TWICE. gigaLoadMenuFile → guiFactory()->addClient →
  KXmlGuiWindow::finalizeGUI → applyMainWindowSettings → restoreState([MainWindow] State = the mode being left), then
  switchTo restores the new mode's state. Harmless (old tab bars are retired) but wasted work; a candidate if mode
  switching ever needs to be faster (hide the State entry during addClient — note setAutoSaveSettings() itself
  re-applies the settings, so don't use reset/setAutoSaveSettings for that).
  FIXED (fix/mode-switch-double-restore): `KisMainWindow::applyMainWindowSettings` override; while
  `gigaLoadMenuFile` runs `addClient()` (flag `gigaSkipSavedLayout`) it passes an in-memory copy of the group
  (`KConfig(QString(), SimpleConfig)` + `copyTo`, which also copies the Toolbar subgroups) without "State". Measured:
  the stale State was actually applied TWICE per Studio switch. Speed gain not measurable in the self-test config
  (~50 ms per Studio switch before and after); the win is no stale intermediate layout. Self-test `modeswitch`
  (all mode pairs: no extra restore, same layout signature on re-entry, Procreate hides bars).
- Floating panels lost after cycling modes (user report, same branch): leaving a mode ran saveNow() then
  dockAll(false); dockPanel() schedules a save (400 ms timer), and the next mode's setStorageKey() flushes pending
  saves under the OLD key first -> wrote `[]` over the list just saved. Fix: `GigaFloatingPanelManager::saveAndPark()`
  (save, dock hidden, stop the timer), used by GigaInterfaceModes::switchTo. Self-test `modefloat`.
- Qt 6.11 internals: QMainWindowLayout::applyState retires tab bars not in the new state (unuseTabBar = deleteLater);
  restoreState ends with showTabBars() (shows every used bar). tabChanged() raises the central widget.

## Reference Board (feature/reference-board)
- Blueprint: Claude doc "Giga Sketch Feature Blueprints" → Reference Board (claude.ai/artifact/KkhoZFGHU3vzMt7tmZ8NTK).
- Krita side: each reference = `KisReferenceImage` (a KoShape) in one hidden per-document `KisReferenceImagesLayer`;
  `KisReferenceImagesDecoration` paints the layer's shape manager over the canvas; the tool is
  `plugins/tools/defaulttool/referenceimagestool/`. Saved by `kis_kra_savexml_visitor` (saveXml) + `kis_kra_save_visitor`
  (saveImage); `.krf` sets use the same saveXml/fromXml.
- "On the Board" = `KisReferenceImage::setOnBoard(true)` = `setVisible(false)`: hidden shapes are skipped by canvas paint,
  `shapeAt`/`shapesAt` and `KoSelection::select`, so nothing else needed changing (plus `selectAll` skips hidden ones).
  The canvas transform is never touched while on the Board, so Send to Canvas is exact.
- New per-image fields: `boardRect` (document points, Board coordinates). XML: optional `giga-onBoard`, `giga-boardRect`
  ("x y w h"); stock Krita ignores them (images show at their canvas spot). Loading only puts an image on the Board if
  it has a valid boardRect.
- `libs/ui/GigaReferenceLayout.{h,cpp}`: pure maths (normalize modes, Justified rows / Masonry / Packed (skyline) /
  Grid / Auto, score = fill × aspect fit, readingOrder). Scaling styles re-run once or twice so total image area
  stays the same (otherwise a lone image in a row gets stretched). Unit test `TestGigaReferenceLayout` (38 cases).
- `libs/ui/GigaReferenceBoard.{h,cpp}`: `GeometryCommand` (before/after {transform, onBoard, boardRect} per image —
  one class for normalize/arrange/send/move), `ResampleCommand` (keeps old QImage for undo), `Notifier` (changed() on
  every apply, settingsChanged()), helpers, `Settings` (KisConfig keys `gigaRefBoard*`, global not per document),
  `animateOnCanvas` (200 ms lerp of transforms after the command is pushed; stops if any other Board command applies
  or someone else moves the shape; snaps survivors to the final state).
- Resample rule: target width = max(canvas width at 100 % in image px, Board focus width) × 1.5; only shrinks, and only
  if < 90 % of current. Board size comes from `setBoardViewportSize()` (atomics, read while saving).
  "Shrink oversized references when saving" (Board ▸ Look) scales only the saved PNG in `saveImage()`.
- Panel: `plugins/dockers/gigareferenceboard/` (docker id `GigaReferenceBoard`, DockMinimized, in GIGA_PANELS strip).
  `GigaReferenceBoardView`: camera widget = board × zoom + pan; auto-fit until the user moves the camera; focus fly-to
  300 ms (zoom geometric, center linear); board rects animate 200 ms on change; draws with
  `KisReferenceImage::paintInRect` (same mipmaps as the canvas). Takes keyboard focus on hover (gives it back on leave,
  never from text fields); ShortcutOverride for Esc/Home/←/→/Space/Ctrl+V/delete keys. Touch: 1 finger = mouse, 2 = pinch/pan;
  touchpad: NativeGesture zoom, pixelDelta scroll pans.
- Delete keys (`fix/refboard-delete-key`): Delete/Backspace (no modifiers) or any shortcut of the `clear` action
  (`matchesActionShortcut`, read fresh like `reset_canvas_rotation`) → `deleteCurrent()` = focused, else `m_current`
  (outlined), else nothing. Claimed in ShortcutOverride so Ctrl+Q over the Board never clears the paint layer.
  Auto-repeat ignored. Deleting the focused image → `fitAll()`. Self-test checks `board-delete-key`/`-undo`/
  `board-clear-shortcut-deletes` (live in `libs/ui/GigaSelfTest.cpp`, like all self-tests).
- Hand-dropped image: drawn at `m_dropRect` until its move command lands and excluded from the change animation
  (else it glided from the old spot = "rubber-banding", user report). Pressing on the Board stops camera fly-tos.
- Tool's Send to Board shows the Board dock if hidden.
- Self-test `refboard` (14 checks, incl. `board-drop-no-rubberband`). Q_PROPERTY imageCount/focusedIndex + Q_INVOKABLE imageWidgetCenter exist for it.
- Navigation like the canvas (`feature/refboard-rotate-zoom`): `m_rotation` (degrees) is applied by the painter
  around the widget center on top of the camera: view = board × zoom + pan, widget = c + R(view − c). So camera
  fly-tos/fit code stays in view space; `toView()`/`viewDelta()` undo the rotation for hit tests, pans, image drags,
  touch. `cameraFitting` uses the rotated outline size. Rotation is not saved and fly-tos/Esc keep it.
  Bindings come from `libs/ui/GigaCanvasInputKeys` (exported reader of the current input profile: key+drag Zoom /
  Rotate modes and the RotateReset key; button-only drags like middle-drag stay the Board's pan). Read fresh on every
  press. Exact key-set match like the canvas; the Board tracks only non-modifier keys that a binding uses (Space),
  cleared on leave/focus-out (a stale Esc once blocked every match). Reset = the `reset_canvas_rotation` action's
  shortcut (F1 for the user) or the profile reset key (5), 200 ms animation. Zoom drag = canvas maths
  (`zoomDragSteps`: 100 px per doubling, stepped = ×√2 per 50 px, honors zoomHorizontal/InvertMiddleClickZoom).
  Test `TestGigaCanvasInputKeys`.
- Flip with canvas (`feature/refboard-flip`): listens to `KoCanvasControllerProxyObject::documentMirrorStatusChanged`
  (initial state from `coordinatesConverter()->xAxisMirrored()`); `rotationTransform()` = c + M·R(view − c), M on screen
  axes like the canvas. Rotate drag sweep is negated when exactly one axis is flipped. Captions are counter-flipped.
  Setting `flipWithCanvas` (KisConfig `gigaRefBoardFlipWithCanvas`, default true), Look menu.
- Rotate with canvas: `documentRotationChanged` (live during drags) → `m_canvasRotation`; shown angle
  `effectiveRotation()` = canvas (if `rotateWithCanvas`, `gigaRefBoardRotateWithCanvas`) + own `m_rotation`. Reset key
  animates only the own part. Composition matches KisCoordinatesConverter: its widget transform is R(angle)·M (mirror,
  then screen rotation; Krita negates the stored angle when the flip toggles), so the Board uses c + R·M(view − c)
  and the rotate drag needs no sign flip. Stepped rotate snaps the shown angle.
- Known: the old `panelsnap` self-test segfaults in a small test window (948×512) even without this feature — its
  History frame gets docked by the drag and the test dereferences the deleted frame (test bug, not app).

- Per-image flip (`feature/refboard-flip-image`, 2026-12-04): `GigaReferenceBoard::flipImages()` = GeometryCommand
  with `mirror * transform` (mirror in the image's own coordinates around its center, so it stays in place).
  `boardFlips(image)` reads the flip back from `absoluteTransformation()`: det < 0 = mirrored, the angle of the image's
  x axis (negated when mirrored) rounded to half turns, range (-90°, 90°] = upright, else a half turn = both flips.
  The view draws it with a scale around the rect center inside `paintEvent`; `pickColor` flips uv. Flip changes ride
  the rect animation (`m_flipFrom`, scale goes through 0). Q_INVOKABLE `imageFlips(index)` for the self-test.
- Canvas decoration order (`fix/refs-over-grid`): `KisCanvasWidgetBase` stable-sorts decorations by priority; equal
  priorities keep the order they were added. Grid -1 (was 0, Giga change), references 0 (added first in KisView),
  then mirror axes/infinity arrows 0, guides 90, assistants 95, notes/selection 100, selection edge handles 110.

## Reference Board image search (feature/refboard-image-search, 2026-11-16)
- Board header **Search** button (only when built with Qt WebEngine: `find_package(Qt6WebEngineWidgets)` in the
  plugin's CMakeLists, define `GIGA_HAVE_WEBENGINE`; Fedora needs `qt6-qtwebengine-devel`). Splits the panel in a
  `QSplitter`: browser + Board, side by side if the dock is wider than tall ×1.1, else browser on top. Share saved
  per orientation (KConfig group `GigaImageSearch`, `splitH`/`splitV`; also `site`). Dock keeps the browser as
  `QPointer<QWidget>` so builds without WebEngine compile.
- Browser made on the first click (starts Chromium, ~0.6 s in the test); closing the split only hides it. Look ▸
  Close Browser deletes it, Clear Browsing Data… wipes cookies/cache. Linking WebEngine costs ~0.08 s at app start
  (warm cache, ctypes load time of libQt6WebEngineWidgets vs libQt6Widgets); split into a lazily loaded module if
  that ever matters. Krita already sets `AA_ShareOpenGLContexts` (krita/main.cc), which WebEngine needs.
- `GigaImageSearchView` (plugin): site combo (Google `udm=2`, Bing, Pinterest search URLs), query box, back/forward/
  reload, Pick toggle, "Add selected (N)". Own persistent `QWebEngineProfile` "gigasketch-image-search" in
  AppDataLocation/image-search (Giga's folder), user agent with "QtWebEngine/x.y" removed (sites serve basic pages
  to unknown browsers). `createWindow` returns the same page. Under `GIGA_SELFTEST` no home page is loaded.
- `GigaImageSearchScript.js` (qrc `:/gigaimagesearch/`), injected at DocumentReady in the **ApplicationWorld**
  (isolated from page scripts, same DOM). `gigaCandidates(img)` = addresses best first: Bing tile `m` JSON `murl`,
  link params `imgurl`/`mediaurl`/image-looking `url`, biggest `srcset`, Pinterest `/236x/` → `/originals/` (+ .png)
  → `/736x/`, `data-src`…, finally the shown `currentSrc`. Pick mode swallows pointer/mouse/click in capture phase,
  outlines picked images in the accent color. dragstart puts the best address in text/uri-list with the rest in
  `#giga-alt=<json>` (fragment never reaches servers). Messages to C++ via `console.log("giga:pick-count:N")` →
  `javaScriptConsoleMessage` (no QWebChannel). Pick state is re-sent after every loadFinished (new page = new script).
- Right-click: own `contextMenuEvent` → `createStandardContextMenu()` + "Add to Board" first; widget pos / zoomFactor
  = CSS px for `elementsFromPoint`; the request's `mediaUrl()` is appended as last resort.
- Downloads in `GigaReferenceBoardView` (works without WebEngine too, also for drops/pastes of web links from Firefox):
  `addWebImages(QList<QStringList>, referrer)`; a batch = all images of one request, added with ONE
  `addReferenceImages` command when the last one finishes; dropped if the document changed meanwhile.
  QNetworkAccessManager (lazy, NoLessSafeRedirectPolicy, 20 s transfer timeout, 150 MB cap, generic Chrome UA,
  Referer = page), `data:` decoded directly, `file:` via QNAM. Decoding in `QtConcurrent::run` (never the
  interface/paint thread). Failure → next address → drag's own picture (fallback) → counted as failed.
  Header label `GigaReferenceBoardStatus`: "Adding N images…", then "X added, Y couldn't be downloaded" for 5 s.
- Self-test `refsearch` (13 checks, local files only): fallback, batch = one undo, failure note, data: drop,
  browser opens, local results page loads, Pinterest rule, srcset full size, Pick count/add/clear/one undo, toggle
  keeps the browser. Gotcha: a synthetic QDropEvent is only delivered after a QDragEnterEvent to the same widget.
- Gotcha: adding a new Q_OBJECT .cpp (with `#include "X.moc"`) to an existing target behind an `if()` didn't
  re-run automoc → "X.moc: No such file". Deleting `build/plugins/dockers/gigareferenceboard/*_autogen` fixed it.

## Lasso Fill tool + lasso erase (feature/lasso-fill-erase)
- `GigaToolLassoFill` = `KisToolEncloseAndFill(canvas, lassoFill=true)` (factory `GigaToolLassoFillFactory.h` in
  `plugins/tools/tool_enclose_and_fill/`). Own tool id → own config group, so its settings don't touch Enclose and
  Fill's. Lasso forced, Enclosing-method row hidden, "Include contour regions" defaults to on (also on Reset).
  Icon `giga_tool_lasso_fill` (original SVGs in `krita/pics/tools/SVG/16`). In the toolbox "fill" group after
  Enclose and Fill; recorder blacklists it like Enclose and Fill.
- Enclose and Fill gotcha: with "Include contour regions" off (upstream default), regions touching the loop's edge
  are subtracted (`KisEncloseAndFillPainter::Private::selectAllRegions`) — on a blank/flat layer that is the whole
  loop, so nothing fills.
- Eraser mode (E): fills already follow the brush's *effective* blend mode (`KisResourcesSnapshot` →
  `CurrentEffectiveCompositeOp` → `effectivePaintOpCompositeOp()` = Erase in eraser mode). Only custom blending
  options overrode it; `slot_delegateTool_enclosingMaskProduced` now forces `COMPOSITE_ERASE` there when
  `EraserMode` is on (read once on the GUI thread before the fill job). Undo names "Lasso Fill" / "Lasso Erase".
- Self-test `lassofill`. Headless tricks it needed: set the current node by hand (view + `CurrentKritaNode`
  resource), call `tool->optionWidgets()` (the tool builds its subtool there), drive the tool's primary actions
  directly, and mark events spontaneous (`QSpontaneKeyEvent` impersonation) — `KisToolOutlineBase` cancels a stroke
  whose release isn't spontaneous.

## Lasso Fill reverse key + erase on all layers (2026-12-06)
- `plugins/tools/tool_enclose_and_fill/GigaLassoFillReverseKey.{h,cpp}`: key state + `GigaKeyCaptureButton`.
  Alt can't be hidden from Krita's input manager (the shortcut matcher re-syncs modifiers from event modifiers,
  `sanityCheckModifiersCorrectness`), so Alt is caught in the tool: `activate/beginAlternateAction` for the
  sampling actions with Alt held → routed to the primary (lasso) path (`m_gigaAltIntercepted`,
  `m_gigaAltLassoRunning`). Any other key: a qApp event filter while the tool is active eats the bare key's
  ShortcutOverride (accepting it = no QAction fires) and KeyPress/Release in the canvas window, so the input
  manager never sees it held (a held plain key would otherwise stop a click from matching Tool Invocation).
  Text inputs keep the key; presses with Ctrl/Alt/Shift/Meta pass (Ctrl+Z bug).
- Reverse = key held at lasso start (`m_gigaReverseAtStart`) or when the mask is produced. Decision in
  `slot_delegateTool_enclosingMaskProduced` via `gigaWillErase()`. Erasing without eraser mode / filling in eraser
  mode must force custom blending (Erase / Normal at the brush opacity): without custom options the fill uses the
  brush's effective blend mode. Cursor cue: `KisLassoEnclosingProducer::gigaSetEraseCursor(-1/0/1)`.
- Erase on all layers: action `giga_lasso_erase_all_layers` (KisToolEncloseAndFill.action, default Shift+E), made
  by `GigaToolLassoFillFactory::createActionsImpl` (tool actions are enabled only while their tool is active).
  `GigaLassoEraseLayers::collect/run`: visible paint layers (recursing into visible groups, skipping
  GigaBackgroundLayer-flagged nodes and their contents), locked/alpha-locked counted and skipped; one
  `KisStrokeStrategyUndoCommandBased` stroke, one CONCURRENT `LambdaCommand` per layer (KisTransaction +
  `clearSelection` + setDirty); the strategy's command list is mutex-guarded.
- Self-test `lassofill` covers both (alternate actions driven directly, key events via QApplication::sendEvent).

## UI self-tests (dev hook)
- `giga-tools/selftest.sh <name|all>` runs Giga Sketch in a throw-away HOME/XDG_CONFIG_HOME with `GIGA_SELFTEST=<name>`, prints only `GIGA_SELFTEST PASS/FAIL/INFO/DONE` lines, exit code = failures.
- Code: `libs/ui/GigaSelfTest.cpp` (called from the KisMainWindow ctor via `GigaSelfTest::maybeRun`; no-op without the env var). Helpers: `report()`, `info()`, `pump()`, `drag(widget, localStart, globalEnd, steps, beforeRelease)`. Add a test function and a row in `runNamed()`'s table. `GIGA_SELFTEST_DELAY` (ms, default 5000) delays the start.
- Ends with `_Exit(failures)` to skip Krita's shutdown prompts.
- Existing tests: `lassofill` (Lasso Fill fills, E erases, custom blending + E erases); `panels` (float/dock, drop onto Layers, left/right edge, middle, title-bar tear-off);
  `tabswitch` (opens a document — the Welcome page hides all panels — floats History by API / tab drag / title drag in
  Studio then Photoshop, clicks every group tab, checks the panel is on top). `GIGA_MODE=<0|1>`, `GIGA_HOW=<0|1|2>` pin it.
- The `drag()` helper sends events to `QWidget::mouseGrabber()` when there is one (like Qt does).
- `pump()` flushes deferred deletes too (see the modecrash note) — keep it that way or tests see dead widgets.
- `panelmove` times panel drags; `GIGA_PANEL_TRACE=1` (any run) prints a summary line per real panel drag.
- Gotcha: a non-front tab in a dock group keeps a stale position; `raise()` it before aiming at it.

## Aesthetic polish (2026-11-15; branches feature/brush-cursor-look … feature/giga-tool-icons)
- **Brush cursor** (`feature/brush-cursor-look`): `KisOpenGLCanvasRenderer::gigaPaintTwoToneOutline()` draws each outline
  polygon as a mitered GL_TRIANGLE_STRIP in widget coordinates (points mapped with flakeToWidget, projection only),
  alpha-blended: black 3 px α0.55, then white (eraser: eraser cursor color) 1 px. `KisTool::paintToolOutline(painter,
  path, opacity)` is the new entry; the old one forwards to it when `gigaTwoToneCursor`. Fade: `KisToolPaint::Private`
  holds `gigaOutlineOpacity` + a QVariantAnimation (GUI thread); `gigaUpdateOutlineFade()` is called from
  `requestUpdateOutline()` and keeps a hidden-by-painting outline visible while it fades. Size readout:
  `gigaPaintSizeReadout()` in `KisToolPaint::paint()` when mode == GESTURE_MODE; the update rect grows 60 view px.
  Keys gigaTwoToneCursor / gigaFadeOutlineWhilePainting / gigaShowBrushSizeReadout (KisConfig getters).
- **Accent** (`feature/accent-color`): `libs/ui/GigaAccent.h` (presets, textOn, mix). `ThemeManager::slotChangePalette()`
  overrides Highlight/HighlightedText/Link after the theme loop; re-runs on configChanged when the key changed.
  Key gigaAccentColor ("" = theme). Preferences combo is built in code in the General form.
- **Sliders** (`feature/slider-look`): `libs/widgetutils/GigaSliderStyle.{h,cpp}` (static switch, key gigaSliderStyle);
  `gigaPaintSlider()` in `kis_slider_spin_box_p.h` (only included by kis_slider_spin_box.cpp, so cheap to rebuild).
- **Canvas shadow** (`feature/canvas-shadow`): `libs/ui/canvas/GigaCanvasShadow.h` ring geometry; OpenGL
  `gigaDrawCanvasShadow()` between drawBackground and drawCheckers (re-binds quadVAO afterwards); QPainter canvas paints
  ring paths minus the image. Key gigaCanvasShadow (Display tab).
- **Motion** (`feature/ui-motion`): `libs/ui/GigaMotion.{h,cpp}`: a cover child widget (mouse-transparent) that fades
  out. reveal() = fill with palette window color (GigaFloatingPanel::showEvent, panel flyout, toolbox group QMenu
  aboutToShow); snapshot()+crossFade() in `GigaInterfaceModes::switchTo`. QWidget::grab() of the main window does
  include the OpenGL canvas (checked via GIGA_MOTION_DUMP). Key gigaUiAnimations.
- **Tool icons** (`feature/giga-tool-icons`): edit `giga-tools/make_tool_icons.py` (ICONS dict: icon name → SVG parts on
  a 16 px grid, `{c}` = color) and run it; it writes `krita/pics/giga-icons/{light,dark}_<name>.svg` + qrc.
  Before adding a name, `git grep` it: Krita shares icon names between buttons (edit-undo = Undo and History), so
  panel icons use `giga_panel_*` with Krita's as fallback (`gigaPanelIcon()` in KisMainWindow.cpp).
  `KisIconUtils::loadIcon()` tries `:/giga-icons/<variant>_<name>.svg` first (key gigaToolIcons, read once → restart).
  Preview: `magick -background '#2b2b2b' -density 600 x.svg -resize 64x64 x.png` + `montage`.
- Preferences rows for all of these are added in code; each branch uses a different anchor line so they merge cleanly.

## giga-test without rebuilds
- Branch switches/checkouts rewrite files → ninja rebuilds (kis_config.h ≈ 900 steps). Instead, develop in the build
  checkout (on giga-test, uncommitted), build/test there, then `git diff` → `git apply -3` in a worktree of the feature
  branch (based on giga-main) → commit there. Record the merge into giga-test without touching files:
  `git add -A; T=$(git write-tree); C=$(git commit-tree $T -p HEAD -p <branch> -m "Merge branch '<branch>' into giga-test");
  git update-ref refs/heads/giga-test $C` (several `-p` = one octopus merge). The tree is exactly what was built.

## Transform Last Stroke (feature/transform-last-stroke, 2026-11-15)
- Recording: `libs/ui/tool/GigaLastStroke.{h,cpp}` (static holder, GUI thread only). `KisToolFreehandHelper::initPaintImpl`
  starts a record (image, node, resources snapshot, activeSelection, each stroke info's start KisDistanceInformation,
  `FreehandStrokeStrategy::gigaRandomSourceCopy()`, transaction text, start time); the low-level
  `paintAt/paintLine/paintBezierCurve(int strokeInfoId, ...)` append jobs (catches mirror/multihand, stabilizer,
  Smooth Curve tail, QuickShape repaint, line tool); `endPaintImpl` → finish(), `cancelPaint` → abort().
  Cap 300k jobs. Records hold the image strongly (snapshot has KisImageSP): controller clears on sigDocumentRemoved.
- Random numbers: `KisStrokeRandomSource`'s copy ctor *shares* generators (for LoD). `gigaDeepCopy()` clones them;
  taken before the stroke starts, it makes a repaint identical (jitter/scatter).
- Controller `libs/ui/GigaLastStrokeTransform.{h,cpp}` (made in KisMainWindow::createActions, action
  `giga_transform_last_stroke` in gigasketch.action; Edit menu item added in code by `gigaAddEditMenuItems()`):
  1. checks: top undo entry has the stroke's text and start/end time (KisSavedCommand forwards time()/endTime()),
     or is the remembered replacement entry; KisPaintLayer, editable, visible, not alpha-locked, no keyframes;
     compositeOp == COMPOSITE_OVER; paintop not colorsmudge/deformbrush/filter/duplicate.
  2. repaint: `FreehandStrokeStrategy` (gigaSetNoLod, gigaSetRandomSource) on a KisPaintLayer that is never added
     to the image; snapshot `setCurrentNode(hidden)`, `gigaSetNoUndo(true)` (postExecutionUndoAdapter() → null →
     painter strategy uses its FakeUndoData), `setSelectionOverride(recorded)`. Ends with UpdateData(true).
  3. COW copy of the layer device (`new KisPaintDevice(*dev)`), select only that layer (the transform tool pastes
     onto every *selected* node), `undoStack()->undo()`.
  4. `KisTool::newActivationWithExternalSource(strokeOnly)` (= Paste and Transform). Mode via
     `gigaSetNextActivationMode` (invokeMethod, config `gigaLastStrokeTransformMode`, default 1 = Warp).
  5. `KisToolTransform::gigaExternalSourceStrokeFinished(applied, mode)` (queued; emitted from endStroke /
     cancelStroke, and by a guard on startStroke's early returns). Applied: COW copy of result, undo the tool's
     entry, push `GigaCopyPixelsCommand` "stroke as drawn" + "Transform Last Stroke" via runSingleCommandStroke,
     rects from `differingRect()` (64-px tile memcmp; shared tiles skipped). No change → only the stroke entry,
     remembered as replacement (can reopen). Cancelled → push the stroke back from the copy, remembered.
- Gotchas found:
  - Never `KisImage::waitForDone()` while any stroke may be open (it waits forever; the test hung on its own open
    stroke). Use the bounded `waitIdle()` (isIdle + processEvents, timeout); `m_preparing` blocks re-entry.
  - Starting any stroke purges redo (`clearsRedoOnStart`). Do NOT keep redo across another transaction on the same
    device: the memento manager frees the redo tiles → "double free" on redo (tried, crashed, removed).
  - `KisTransaction::endAndTake()` data ignores its first redo(); call redo() once right after taking it, or the
    entry's later redo does nothing.
  - Undo during a running stroke: KisDocument's UndoStack only undoes when `tryBarrierLock()` succeeds.
- Self-test `laststroke`: blue + red crossing lines, cancel, move +60 px (free mode via translateX property +
  requestImageRecalculation slot), history/undo/redo, Warp + tool switch, reopen, refuse after New Layer.

## Canvas look (feature/procreate-canvas-look, 2026-11-14)
- Same in all interface modes. Colors live in `namespace GigaCanvasLook` at the top of `libs/ui/kis_config.cc`:
  surround 30,30,30 (`canvasBorderColor`), checker 235/white at 16 px, grid main 110,200,255 α150 solid,
  subdivisions + iso vertical same blue α64, solid (style 0). Krita's old values noted in comments.
- `KisConfig::gigaMigrateCanvasLook()` (static, called at top of `KisApplication::start`): once (flag `gigaCanvasLook=1`)
  rewrites those keys only if they still equal Krita's old default, because the Preferences dialog writes every value.
- Grid colors of existing .kra files are stored in the document, so only new documents get the blue grid.
- Backup of the user's config before this: `~/.config/gigasketchrc.before-canvas-look`.
- **Grid "Draw on"** (Grid panel dropdown + Size box; global `KisConfig::gigaGridArea` 0 Canvas / 1 Canvas +
  background / 2 Background only, `gigaBackgroundGridSize` 8–600 screen px, default 48). Both panel controls just
  repaint every canvas (`gigaRepaintAllCanvases`), not `notifyConfigChanged` (that resets canvases: too heavy for a spin box).
  - Canvas + background: `KisGridDecoration::drawDecoration` uses the visible area instead of the image rect; isometric
    (new + legacy) lines go through `gigaDrawLineFamily()` (same line family/phase as Krita's loops, caps at 4000 lines).
  - Background only: `gigaDrawBackgroundGrid()` draws screen-fixed squares in widget coords, anchored to the image
    origin (pans, doesn't zoom/rotate), clipped to visible area minus the image polygon. Uses the grid colors and
    subdivision; snapping still uses the (hidden) image grid.
  - The OpenGL canvas (`KisOpenGLCanvas2::paintGL`) only gave decorations the image rect; it passes the whole widget when
    either background mode is on.
- Grid panel limits raised to 10000 px (rect spacing starts at 500 in the .ui; iso cells were 1000).
- Two upstream grid bugs fixed: `KisGridConfig::loadStaticData()` didn't refresh the pens (new docs drew the grid
  black until edited in the panel); the constructor didn't fill the isometric trig cache (uninitialized → possible
  endless loop).
- Self-test `canvaslook` paints the grid decoration into a QImage (grabbing the OpenGL widget doesn't include
  decorations). `GIGA_CANVASLOOK_DUMP=/path/prefix` saves the renders as PNGs.

## Transform Last Stroke, Points mode (feature/stroke-points, 2026-11-15; built on feature/transform-last-stroke)
- Same command; `gigaLastStrokeEditMode` (0 Pixels default, 1 Points) picks the mode; pressing the shortcut while
  open switches (Points → Pixels hands the *bent* stroke to the Transform tool, same session; Pixels → Points cancels
  the transform via `requestStrokeCancellation()` then reopens with dots, `m_reopenInPoints`).
- `libs/ui/tool/GigaStrokePath.{h,cpp}`: recording → pieces ≤ 2 px (Line/Curve split with `KisPaintInformation::mix`;
  splitting a line paints the same dabs, spacing carries over), arc length `s` per piece end, dots (`Vertex{s, offset}`)
  placed ~1.33×spacing on straights, sooner when the direction turns (30° = one gap). Bend = monotone cubic
  (Fritsch–Butland) per x/y through the dots' offsets → no overshoot. Multi-hand copies: jobs matched by index per
  strokeInfoId, affine fit (least squares, residual ≤ 2 px, refuses straight multi-hand lines); canvas mirror needs
  nothing (the painter mirrors dabs itself).
- Controller (`GigaLastStrokeTransform`): `startPoints()` lifts the stroke (undo), keeps `m_lifted` + `m_withStroke`
  (COW copies) and immediately writes the stroke back **without undo** (`runNoUndo()` = a `KisRunnableBasedStrokeStrategy`
  with one EXCLUSIVE lambda job). Each edit: `FreehandStrokeStrategy` repaint on a hidden layer (as renderStrokeOnly,
  not waited for) then a runNoUndo job: copy lifted over the last preview rect, bitBlt the new stroke, setDirty, post
  `previewRendered()` to the GUI thread. One in flight (`m_renderBusy`), later edits set `m_renderDirty` → one more.
  Apply: wait for the newest repaint, copy result, restore lifted (no undo), push <stroke as drawn> + "Edit Stroke
  Points" (GigaCopyPixelsCommand). Cancel / unchanged: push the stroke back, `rememberReplacement()`.
- Tool `plugins/tools/basictools/giga_tool_stroke_points.{h,cpp}` (id `GigaToolStrokePoints`, section `giga-hidden`
  → `KoToolBox::addButton` skips it). Shift+click arrives as alternate action ChangeSize(/Snap). Deactivate = apply.
- Ctrl+Z while editing: `KisDocument` UndoStack `undo()/redo()` first ask `GigaLastStrokeTransform::interceptUndo()`;
  it steps a dot-shape stack; with nothing left, Ctrl+Z cancels (stroke as drawn).
- Gotcha: **`KisImage::startStroke()` of a strategy that requestsOtherStrokesToEnd (FreehandStrokeStrategy does) calls
  the active tool's `requestStrokeEnd()` synchronously** — the points tool took it as "Apply" mid-repaint (segfault).
  `startingRepaint()` guard around startStroke. `setRequestsOtherStrokesToEnd` is protected, so no way to turn it off
  from outside.
- Self-test `strokepoints` (15 checks). `selftest.sh all` takes ~2 min now (timeout raised to 180 s).
- **Proportional editing** (`feature/stroke-points-proportional`, built on `feature/stroke-points`): `GigaStrokePath::Move`
  {centers s, radius (image px along the line), falloff, delta} is added on top of the dots' spline
  (`OffsetEvaluator` = spline + Σ weight·delta, weight = Blender-style falloff of the distance to the nearest center).
  A proportional drag adds one Move and only changes its delta (the dots' own offsets stay); `insertVertex` uses the
  spline only (else moves count twice); `placeVertices` folds moves into the new dots. Undo stack = `Shape` (dots + moves).
  Tool: wheel during a drag is caught by an **application** event filter (installed only during the drag; Krita's
  input manager filters on the canvas widget, app filters run first) → radius ×1.15 per notch, no zoom.
  Keys gigaStrokePointsProportional / gigaStrokePointsRadius (screen px, default 120) / gigaStrokePointsFalloff.
- Self-test gotcha: in `selftest.sh all`, Krita sometimes drops a Ctrl+Z/redo (image busy with an idle task that
  started right after the test's wait). laststroke/strokepoints retry undo/redo until the index moves (max 5).
- Live drag: the tool calls `pointsChanged()` on every drag move / wheel radius change; the one-in-flight +
  `m_renderDirty` coalescing turns that into back-to-back repaints at the brush's own speed (no queue growth).
- **Bent preview while dragging** (replaces the live repaint for most strokes): `pointsDragStarted()` queues a no-undo
  job that restores the lifted pixels (the shared `m_liveRect` QSharedPointer<QRect> is only touched by the image's
  sequential exclusive jobs, so no GUI wait); `pointsWarping()` → the tool draws `pointsWarpDevice()` (last repaint,
  converted once to a QImage at ~1.25× screen resolution) bent from `pointsWarpShape()` to the current shape:
  cross-sections every ~8 screen px (+ caps of brush half-width past both ends), two triangles per piece with affine maps (`triangleMap`),
  clip = source quad (aliased → shared edges, no seams), unchanged pieces in one clipped draw. Release →
  `pointsDragFinished()` = one repaint; warping ends 80 ms after it lands. `checkWarpable()`: single copy and render
  bounds inside the line's bounds + 1.6× half-width (else mirror/multi-brush pixels would vanish) → live repaint.
  Half-width = paintOpSize × 0.625 + 3. Measured: preview ~0.1 ms/frame on the GL canvas.
- Self-test trick: paint a tool's overlay into a QImage with `p.setTransform(conv->flakeToWidgetTransform())` and
  `tool->paint(p, *canvas->viewConverter())` (grabbing the GL widget doesn't include tool overlays).
- Gotcha: **don't use `QTransform::quadToQuad` (perspective) for mesh warps.** An over-stretched quad (small
  proportional radius + long drag) puts its vanishing line through the piece and the image smears to infinity
  (user saw a huge black "fan"). Two affine triangles per quad can only stretch. Self-test
  `strokepoints-no-fan-on-small-radius`.


## G'MIC filters (2026-11-16)
- Two halves. The **host** is in our tree (`plugins/extensions/qmic`): `kritaqmic.so` adds Filters > Start G'MIC-Qt;
  `libkritaqmicinterface.so` hands layers to the filter window and takes results back (one undo step).
  The **filter window** (G'MIC-Qt) is a separate project: Krita builds it from its own fork (`vanyossi/gmic`, version in
  `3rdparty_plugins/ext_gmic/CMakeLists.txt`) as `lib64/kritaplugins/krita_gmic_qt.so`.
- The host finds it by plugin metadata: ServiceType `Krita/GMic` and `X-Krita-Version` 28 must match `kritaqmic.json`.
  If upstream bumps X-Krita-Version, rebuild G'MIC too.
- Build/install: `giga-tools/build-gmic.sh` (download + sha check, Qt6, `GMIC_QT_HOST=krita-plugin`, bundled G'MIC lib,
  installs into `install/`). No Giga Sketch source changes needed. Fedora's `gmic`/`gmic-gimp` packages don't help (GIMP host).
- Gotcha: gmic-qt's translation Makefiles call `lrelease`; Fedora only has `lrelease-qt6` on PATH → script prepends
  `/usr/lib64/qt6/bin`. Without it ninja fails with "translations/filters/it.qm … missing".
- Its settings are G'MIC's own, shared with any other G'MIC (GIMP etc.): `~/.config/GREYC/gmic_qt.conf` and filter
  updates in `~/.config/gmic/`. Not Krita's config, so left alone. Some dialog titles still say "Krita" (`QMic.cpp`).

## Blender bridge (feature/blender-bridge, 2026-11-16)
- Blender add-on `giga-tools/blender/giga_viewport_send.py` (legacy add-on with bl_info; Blender 5.2.2 at
  /usr/bin/blender; user's installed copy: ~/.config/blender/5.2/scripts/addons/). "Send to GigaSketch" is in the
  viewport right-click menus (object/edit mesh/pose), View menu, and sidebar (N) > GigaSketch (options).
- Capture: `GPUOffScreen(w,h,'RGBA8')` + `draw_view3d(..., do_color_management=True, draw_background=not transparent)`
  from the active camera (`calc_matrix_camera` with the output size), else the current view (`rv3d.window_matrix`,
  region aspect). Overlays off during the draw, restored after. `texture_color.read()` = uint8, bottom-up rows;
  `np.frombuffer` works on gpu.types.Buffer. Transparent output is premultiplied → un-premultiplied.
  Own tiny PNG writer (no bpy image color conversions), `<file>.tmp` + `os.replace`. One PNG per .blend+camera:
  `~/Pictures/GigaSketch/blender/<blend>-<camera>.png`. Max 8192 on the long side. Cycles Rendered is refused.
  Measured: Solid ~7-12 ms at 800x600, first Material Preview ~0.9 s (shader compile).
- Link: Unix socket `$XDG_RUNTIME_DIR/gigasketch-blender.sock` (override: env `GIGA_BLENDER_SOCKET`, used by
  selftest.sh; AF_UNIX paths max ~107 chars, so the scratchpad is too deep for test sockets). JSON lines, version 1.
  Blender→Giga: hello{folder}, frame{path,width,height,name,reason:"send"|"refresh"}.
  Giga→Blender: canvas{width,height} (on hello / active view change), refresh{width,height}, ack{result,layer}.
  Blender side polls with a persistent `bpy.app.timers` timer every 0.25 s (reconnect every 2 s), non-blocking.
  Refresh renders the largest 3D viewport under `temp_override`; skipped when nothing changed (signature =
  depsgraph_update_post counter + matrices + shading + size; taken *after* drawing, drawing may bump the counter).
- Giga side `libs/ui/GigaBlenderBridge.{h,cpp}`: started from the KisMainWindow ctor (`ensureStarted`), one
  QLocalServer per process (UserAccessOption; if another Giga Sketch answers on the path it stays out).
  frame → File Layers of the active document whose path == frame path get `resetCache()` (= instant reload); else
  on "send" a `KisFileLayer(ToImageSize, absolute path)` is added via KisNodeCommandsAdapter::addNode above the
  active layer (on top if none), active layer re-selected; no document → new one at the frame size + "Paint" layer.
  Refresh on `QGuiApplication::applicationStateChanged(Active)` (1 s debounce), only if a File Layer path lies in a
  folder a connected Blender announced. Pref `gigaBlenderRefreshOnFocus` (General > File Handling, last row).
- Blender layers (step 2): `KisFileLayer::gigaIsBlenderLayer()` flag (set by the bridge, copied by the copy ctor).
  .kra: savexml writes `giga-blender="1"` on the FILE_LAYER element; KisKraSaveVisitor saves `original()` with
  savePaintDevice + saveIccProfile (same location as a paint layer's pixels). KisKraLoader skips the "locate the
  file" dialog for flagged layers; KisKraLoadVisitor::visit(KisExternalLayer*) loads the saved pixels **only if the
  PNG is missing** (if it exists the File Layer is already loading it async into the same device — no race).
  `gigaSetHasSavedPicture` → FileNotFound state, but no error icon/tooltip for flagged layers.
  When the PNG was missing at open, the File Layer isn't watching it: the bridge updates with `setFileName()`
  (re-arms the loader + reload) instead of `resetCache()`. Freeze = Krita's Convert to Paint Layer (works as-is).
  Layer > Refresh Blender Layers: action `giga_refresh_blender_layers` (gigasketch.action), put above the Convert
  submenu in `gigaAddEditMenuItems()`; `GigaBlenderBridge::refreshFromMenu()` says what happened.
  Stock Krita opens such a .kra as a plain File Layer (ignores the attribute and the extra pixel file).
- Speed (2026-11-16, user: 1.5-2 s per tab-back at 7020x3120). Measured before: Blender draw 0.1-0.2 s, PNG zlib
  0.07-0.24 s, Giga PNG load ~0.12 s **on the GUI thread** (KisSafeDocumentLoader::delayedLoadStart → openPath is
  synchronous), and every Send loaded **twice** (bridge reload + file watcher). Now:
  - Blender writes raw RGBA8 (top row first, straight alpha) to `/dev/shm/gigasketch-blender-<uid>-<pid>-<n>.rgba`
    (0600, new name each time; stale ones >10 s removed by Blender), frame message gets `"raw"`. PNG written after on
    one background thread (latest job per path wins). No connection → PNG written directly, as before.
  - Bridge: `QtConcurrent::run(decodeRaw)` reads + deletes the file, `convertFromQImage(RGBA8888)` into an rgb8
    device; GUI thread only calls `KisFileLayer::gigaSetPicture` (= slotLoadingFinished, scales if size differs).
    Per-path generation counter drops stale results. Raw failure → PNG fallback (`setFileName`).
  - Blender layers never arm KisSafeDocumentLoader: bridge builds them with an empty path + `gigaSetBlenderSource`,
    KisKraLoader does the same and the load visitor always loads the saved pixels; copy ctor skips setPath.
    (Layers made by older builds in an open session still watch the PNG until the document is reopened.)
  - Blender: messages `rendering` (before drawing), `unchanged` (refresh skipped), `failed`; poll 0.1 s;
    "Resolution: Full / Half (faster)" option. One fewer 88 MB copy (frombuffer without .copy()).
  - Result at 7020x3120: Send → ack 0.43-0.56 s (Blender op ~0.3 s), Giga raw decode+apply off the GUI thread.
  - Progress bar `GigaBlenderProgress` (+ `GigaBlenderProgressWidget`, objectName "GigaBlenderProgress"): child of
    the canvas widget, top center, mouse-transparent. "checking for changes…" (after 300 ms, so "unchanged" never
    flashes), "rendering…" (busy slider), "updating layer…", "“name” updated" then fades (GigaMotion setting).
- Self-test `blender` (fake client over the socket). Headless: `vm->activeNode()` stays null unless the view is set
  on the view manager and `setCurrentNode` + CurrentKritaNode resource are set by hand (same as lassofill).
- Blender-side tests: `blender --factory-startup --python test.py` with a `bpy.app.timers` callback calling the
  operator under `context.temp_override(window, area, region, space_data)`, then `wm.quit_blender()` (opens a
  window; `-b` has no viewport). A fake Giga server in Python on a short socket path covers refresh/ack.

- Scaling/moving a Blender layer (`feature/blender-layer-transform`, 2026-11-16): Krita's Transform tool refuses File
  Layers, so `KisToolTransform::startStroke` swaps a single selected Blender layer for its first transform mask
  (`gigaBlenderLayerTransformMask`; adds one via KisNodeCommandsAdapter = undoable "Add Layer" if none, layer stays
  active). The mask redraws every new picture with the same transform; saved as a normal mask in the .kra (stock
  Krita too). All transform modes work (masks take warp/cage/liquify/mesh). Selection is ignored (stock message for
  masks). Esc in a continued transform = Krita's Reset (back to before the first transform, committed when leaving
  the tool), same as on any layer. Self-test `blendertransform` (also .kra round trip).

## Sticky notes / Annotations (feature/annotations, 2026-11-16)
- A note is a **subclass of KisReferenceImage**: `libs/ui/GigaNote.{h,cpp}`. It lives in the reference layer, so
  select/move/stack/undo/Board/Send to Board all work unchanged. `KisReferenceImage` got virtual `saveXml`,
  `saveImage`, `loadImage`, `paintInRect` and `isNote()` / `hiddenOnCanvas()` (additions only).
- Saved as `<giga-note>` inside the reference layer's XML (stock Krita reads only `referenceimage`, so it skips
  notes); no picture file. Loaders: `kis_kra_loader.cpp` (loadReferenceImagesLayer), `KisReferenceImageCollection`
  (.krf). Tests: `kis_kra_saver_test` testRoundTripGigaNotes, `TestGigaNoteCollection` (plugins/tools/defaulttool/tests).
- Units: text laid out in "note units" (≈ 1 screen px at the zoom the note was made); `contentScale()` = document
  points per unit. Width is the user's (setSize keeps it, min 80 units); height always follows the text (relayout()).
  `State::width` is in **note units** so undo survives Keep readable rescaling.
- Drawing: `paint()` draws a rounded box, darker top strip (`stripRect()`), QTextDocument text (font = app font,
  no hinting, design metrics, list indent 18 units). Text color auto (luminance). `normalizeFonts()` strips explicit
  sizes/families/colors from html (pasted text, editor's toHtml).
- Shared actions: `libs/ui/GigaNoteActions.{h,cpp}` (addNote, changeNotes = one StateCommand, right-click items,
  duplicate, Edit > Add Note, Keep readable follow-zoom, Show Annotations). `pointsPerScreenPixel()` = 1/√|det|
  of documentToWidget.
- Editor: `libs/ui/GigaNoteEditor.{h,cpp}`. Since fix/note-editing (2026-11-30) it is a QTextEdit that **never draws**:
  1x1, transparent, WA_TransparentForMouseEvents, kept at the caret (IME). Its document is laid out in **note units**
  (`GigaNote::setupDocument`, same font/indent, whole-unit wrap width = `textWidthUnits()`, because QTextEdit wraps
  at whole pixels via setPageSize(int)); the note draws it through `GigaNote::EditView` (doc + cursor + caret blink),
  with selection (accent α0.35) and a cosmetic 1.5 px caret. Why: the old overlay used a screen-sized font and Qt
  rounds font pixel sizes (6.7 → 7 px) → text jumped ~5% and rewrapped when editing started (user report).
  Widget font must equal the doc font (QTextEdit resets the doc font on FontChange).
  Caret bug: Krita's input manager (`kis_input_manager_p.cpp` focusSwitchThreshold.forceDone()) calls
  canvas->setFocus() on **every** canvas press/release/wheel, e.g. the release of the opening double-click →
  `focusOutEvent` takes the keyboard back (queued) when the canvas got it and we aren't finishing.
  Pointer on the note while editing (same qApp filter): text = caret/drag-select/double = word/triple = paragraph
  (own click counting: Qt sends DblClick instead of the 2nd press, a pen sends none), right-click = menu, edges/grip =
  `GigaNoteActions::NoteResize`; tablet events are accepted when eaten (no synthesized mouse).
  Takes every ShortcutOverride except Save/SaveAs (B/E type letters). Live: each change → note->setHtml (box grows).
  Finish = Esc / Ctrl+Enter / **app-wide mouse/tablet press outside** (event filter on qApp; middle button ignored
  for panning). Not on focus-out: menus and window activation move focus (made the editor close at once in tests).
  The outside-click filter is installed one event-loop turn after opening, plus 250 ms grace: the placing click
  still travels up to the canvas's parents (Viewport, KisView…) and would close the box at once (seen 2026-11-16).
  Commit = StateCommand "Edit Note" with setSkipFirstRedo. New note left empty → a normal remove command, unless
  the closing click was on the note itself or within 14 screen px of it (handles): that is "move/resize it", the note
  stays (user report 2026-11-16: Edit > Add Note, then move/scale → note vanished).
  Edit > Add Note only switches tool if needed: re-requesting the active tool restarts it (deactivate → editor closes).
  Self-test gotcha: a ShortcutOverride the editor doesn't take goes on to the canvas → KisShortcutMatcher thinks the
  key is held (S+click = temporary tool in gigasketch.profile → tool restart). Send the KeyRelease.
  **Never call `undoStack()->undo()` from here:** KisDocument's undo loops processEvents (ignoring input) until the
  image is idle; the user's app froze on Edit > Add Note in a big file (first note creates the reference layer).
- Diagnostic self-test `notesfreeze` (by name only): big 8-layer document, timings; `GIGA_NOTES_FILE=<kra>`,
  `GIGA_NOTES_NO_TYPING=1`, `GIGA_NOTE_TRACE=1` (editor close reasons). Synthetic clicks need an Enter event first,
  else KisInputManager drops them.
- Tool (`ToolReferenceImages`): Add Note button (placement mode, crosshair, Esc cancels), double-click note = edit,
  double-click strip = collapse, right-click menu (Add Note at the click, Note Color/Text Size/Collapse/Keep
  Readable/Duplicate/Delete), paste text (no image/urls on the clipboard) = new note, copy note = html + text.
  Options: Notes section (color swatches, text size, keep readable); picture-only options hide when only notes are
  selected. Right-click in this tool shows the tool menu, not the popup palette (KisPopupWidgetAction asks the tool).
- Edit > Add Note (`giga_add_note`, no shortcut), View > Show Annotations (`giga_show_annotations`, KisConfig
  `gigaShowAnnotations`), both in gigasketch.action, menu items added in code (`gigaAddEditMenuItems`/`gigaAddViewMenuItems`).
  Adding a note while hidden turns notes back on.
- Drawing order (2026-11-16, user: "it's behind the grid"): notes are drawn by `GigaNotesDecoration` (priority 100,
  above grid 0, guides 90, assistants 95; added in KisView ctor), in widget coords, z-order sorted. Once it exists
  `GigaNote::paint()` is a no-op (`setDrawnOnTop`), so the reference layer's own pass (under the grid) skips notes;
  pictures stay where Krita draws them. Use `paintOnTop()` to draw a note directly (Board uses paintInRect).
- Keep readable: per note, `applyKeepReadable(canvas)` sets contentScale to the view's zoom on sigCanvasStateChanged
  (not an undo step). Hooked per canvas on the first paint of KisReferenceImagesDecoration (deferred, singleShot).
- Board: Normalize skips notes (`withoutNotes()`), Arrange skips them when Settings::keepNotesInPlace (default on,
  key `gigaRefBoardKeepNotes`, checkbox in the tool options). Resample skips them (no pixels). Ctrl+click color
  on a note does nothing (pixelAtNormalized invalid).
- Styles (2026-11-16): `GigaNote::Style` Sticky / Card / Bubble / Outline, per note in State (undo) and saved as
  `style="n"` (missing = Sticky). All square, no shadow (user, 2026-11-16). `insets()` gives text margins (Sticky: strip,
  Card: left bar, Bubble: tail under the body); `fillColor()`/`textColor()` are style-aware (Outline = dark glass
  α≈0.45 with the color lightened for text and border). `stripRect()` = Sticky strip or the top inset (double-click
  collapse). New notes take `defaultStyle()` (KisConfig `gigaNoteStyle`, set by `GigaNoteActions::applyStyle`).
  Self-test renders all four to `GIGA_NOTES_RENDER=<png>` if set.
- Self-test `notes` (41 checks), `notefit` (editing: same layout at 3 zooms, focus, caret/selection, grip resize,
  minHeight save, fit height), `noteux` (any tool, fade, click into selected note, new-note offset/color/appear,
  shortcuts, preferences).
- Size (fix/note-editing): width = user's; height = max(text, `minHeight` units) (State::minHeight, saved as
  `minHeight` attribute when > 0; collapsed ignores it). `partAt()` = strip/body/right edge/bottom edge/corner grip
  (zones 5/12 screen px). NoteResize: live setSize/setMinHeightUnits, one "Resize Note" StateCommand; dragged below
  the text = auto again; double-click bottom/grip = "Fit Note to Text".
- Any tool (feature/note-ux): `libs/ui/GigaNoteInteraction.{h,cpp}`, a child of KisView, attached as input-manager
  **priority filter 50** (after canvasController 0, before guides 100) in `KisView::notifyCurrentStateChanged`.
  Priority filters only run when the matcher has **no running shortcut**, so strokes, Space-pan etc. never reach it,
  and a stroke's release isn't seen there → the fade watches presses/releases with a separate qApp filter
  (GigaNoteFadeObserver, never eats). Hover eats moves over a note and hides the brush outline via
  `KisToolPaint::gigaSetOutlineSuppressed`. Inactive in ToolReferenceImages (its own selection/handles), with
  modifiers, or when prefs `gigaNotesAnyTool` is off. Press on body → click opens the editor on release, drag moves
  (`KoShapeMoveCommand` with KoFlake::Center, "Move Note"). The editor's own qApp filter runs first for its note.
  Fade: `GigaNotesDecoration::setNotesOpacity` (0.3 while painting, hovered/edited note stays solid), animated with
  `updateCanvasDecorations(notesRect)`, GUI thread only. Appear: `GigaNote::startAppear()` (addNote only) 170 ms,
  decoration re-queues itself at 16 ms while one runs.
- Add Note (Ctrl+Alt+N) keeps the tool when notes work with every tool; new notes: keepReadable on, step 16 px
  down-right while within 6 px of another note, color = next preset after the topmost note's.
- ToolReferenceImages: press on the text of the only selected note + release within 3 screen px → edit there.
- Self-test flake (seen once each 2026-11-30): `noteux-drag-moves` / `notefit` zoomout — most likely real desktop
  input reaching the test window; reruns pass (10/10).
- Known limits: resizing several shapes at once uses post-scaling (text scales with it); notes can't be edited on
  the Board panel; rotated canvas → editor upright at the note's text corner.

## Right-click popups and menus (feature/brush-popup, feature/tool-context-menus, 2026-11-17)
- How right-click works: input profile action "Show Popup Widget" → `KisPopupWidgetAction::end()` asks the active tool
  for `popupActionsMenu()` (a QMenu, exec'd then `clear()`ed) and, if null, `popupWidget()` (a
  KisPopupWidgetInterface: popup/dismiss/onScreen + finished signal). `KisInputManager::registerPopupWidget` closes a
  popup widget on the next canvas press and eats that press. Tools without either show nothing.
- **Brush popup**: `libs/ui/GigaBrushPopup.{h,cpp}`, returned by `KisToolPaint::popupWidget()` unless KisConfig
  `gigaRightClickMode` = 1 (palette). Child QFrame of the canvas widget, found again by object name (no KisCanvas2
  member → no big rebuild). Size/Hardness write canvas resources `KoCanvasResource::Size` / `Fade` (derived resources,
  Fade 1.0 = hard edge); Hardness only for presets whose `brush_definition` is an `auto_brush`. Preset list = a
  second `KisPaintOpPresetsChooserPopup`; picks go to `KisPaintopBox::resourceSelected`. Recent row: names in KisConfig
  `gigaRecentBrushes` (newest first, max 8), fed from `KisPaintopBox` preset-change handler
  (`GigaBrushPopup::noteRecentPreset`). `WA_NoMousePropagation` + accepting keys keeps events off the canvas; a qApp
  event filter closes it on presses elsewhere in the window (not on the canvas, not in other windows/menus).
  `GigaBrushPopup::showPopupPalette()` = action `giga_show_popup_palette`. Preferences combo added in code after
  `m_chkSwitchSelectionCtrlAlt` (Tools tab).
- **Brush popup Stabilizer section** (feature/brush-popup-stabilizer, 2026-11-21): mode combo (index == SmoothingType)
  + rows per mode (Smooth Curve: amount/speed/pressure/catch-up time; Stabilizer: samples slow/fast + delay; Weighted:
  distance slow/fast + stroke ending). `KisToolPaint::popupWidget()` calls `popup->setTool(this)`. The popup edits the
  tool's KisSmoothingOptions via slot `KisToolBrush::gigaSmoothingOptions()` (KisToolFreehand::smoothingOptions() is
  protected, header too widely included to change) and refreshes Tool Options via `gigaSyncSmoothingWidgets()`
  (= updateSettingsViews() + the Smooth Curve widgets). Both found by QMetaObject name, so no link to the plugin; tools
  without them get no section. "Slow" = smoothnessDistanceMax ("at min speed"). When the Tool Options chain button
  locks the two distances, the popup keeps their ratio (else KisAspectRatioLocker would undo it on refresh).
  Popup height = 470 + section sizeHint, re-fit on mode switch.
- **Tool menus**: `KisToolMove::popupActionsMenu()` uses `KisToolUtils::findNodes(root, m_lastCursorPos)` (bottom→top,
  reversed for the menu), picks via `nodeManager()->slotNonUiActivatedNode` after `requestStrokeEnd()`.
  Hand (`KisToolPan`) and Zoom (`KoZoomTool`, flake) share header-only `libs/flake/tools/GigaZoomMenu.h` (actions by
  name via `KoToolBase::action`). Color Sampler menu edits `m_config` (radius r ≈ (2r−1) px disc) + `save()` +
  `updateOptionWidget()`. Selection menu: Fill FG/BG + Stroke added in `KisSelectionToolHelper::getSelectionContextMenu`.
- Self-tests `brushpopup`, `rightclick`. Headless gotcha: the node manager has no image view in test runs, so
  activating a layer can't be checked there (the test says so in an INFO line).

## Background memory trim (feature/background-memory-trim, 2026-11-17)
- Measured first (user's 7020×3120, 9-layer sketch): 1.37 GB resident, of which 625 MB are image tiles (40k tiles).
  Swapping alone frees nothing: tile memory sits in boost `singleton_pool`s (`kis_tile_data.cc`) that keep freed
  chunks. Only `KisTileData::releaseInternalPools()` (purge + copy back, only when <100 tiles in memory) + `malloc_trim`
  hands it back. Swap file compresses ~13:1 (625 MB → 47 MB). Result: 1.35 GB → ~0.56 GB in the background.
- `libs/ui/GigaBackgroundMemoryTrimmer.{h,cpp}` (singleton, made in KisMainWindow ctor): `applicationStateChanged`
  ≠ Active → wait `gigaBackgroundMemoryTrimDelay` s (default 30) → if no doc is saving/autosaving and every image
  `isIdle()` → `GigaTileMemoryTrim::requestSwapOut()` → polls 250 ms → `releaseMemory()` → `sigTrimmed`. Active again
  → `cancel()` + prewarm in its own 1-thread QThreadPool (active layer, projections, then every node's devices; read-only
  random accessor per tile = swap-in, never creates tiles). Prefs: Performance tab row "In background:" (keys
  `gigaBackgroundMemoryTrim`, `gigaBackgroundMemoryTrimDelay`, via KisConfig readEntry — no kis_config.h change).
  `GIGA_MEMTRIM_TRACE=1` prints one stderr line per trim/prewarm. Auto-trim is off when `GIGA_SELFTEST` is set.
- `libs/image/tiles3/swap/GigaTileMemoryTrim.{h,cpp}`: state flag read by `KisTileDataSwapper::doJob()`, which runs
  `pass<AggressiveSwapStrategy>` in 16 MiB steps until cancelled or no tile is left (woken via `kickPooler()`).
- **Safety change in Krita code** (`kis_tile_data.cc`): upstream's purge frees every pool chunk, so a tile being
  created at that moment (chunk allocated, not yet registered) would be freed under it. Now allocateData/freeData take
  a read lock + count pooled chunks in use; releaseInternalPools deletes clones first, then takes the write lock and
  purges only if the chunks it copied == chunks in use (else logs and keeps the pools). Lock order: store iteration
  lock → pool lock (same as swap-in, which allocates under the iteration lock). 16-bpp tiles (malloc) are no longer
  copied around (they were leaked by upstream's copy-back).
- Empty-map crash: when every tile is swapped out, `KisTileDataStoreClockIterator`'s ctor dereferenced a null item.
  Guarded there and in `pass()` (`if (!item) break`).
- Board image search: on `sigTrimmed`, a browser that is not visible gets `LifecycleState::Discarded` (Qt reloads it
  when shown).
- Coming back (user: "choppy for a split second"): the first stroke recomposes *every* layer under it, so those tiles
  were loaded synchronously while the prewarm was elsewhere. Now (a) prewarm starts on `QEvent::Enter` of a main
  window while the app is still inactive (`watchWindow()`, event filter on each KisMainWindow; Wayland delivers it
  unfocused), and if the user does not click in, `prewarmFinished()` schedules the next trim; (b) jobs are
  `GigaTileMemoryTrim::PrewarmJob{device, rect}`: first each view's `widgetRectInImagePixels()` + 256 px for every
  device (active layer, projection, all nodes), then whole devices. Big sketch: 40k tiles back in 1.8 s (swap-in is
  serialized by the store's iteration lock, so more threads would not help).
- Measuring with a copy of the user's gigasketchrc: **drop `ResourceDirectory`**, it points at the real resource
  folder (the test run then blocks on the sqlite lock of the user's running app, or writes their real database).
- `selftest.sh` deletes the `KRITA_SWAP_FILE_*` the run left behind (tests end with `_Exit`).
- Self-test `memtrim`: 4 patterned layers, trim (3851 → 0 tiles), restore (≈23k tiles/s), md5 of pixels unchanged,
  paint after, second round, hover prewarm. Krita's tiles3 + datamanager + paint device tests pass.

## Brush size rounding (feature/brush-size-rounding, 2026-11-18)
- Why Krita shows "90.90 px": the size is a qreal, the top-bar slider is `setRange(0.01, max, 2)` (2 decimals) with an
  exponent ratio of 3, and Shift+drag adds a scaled float offset — nothing rounds.
- `libs/ui/GigaBrushSize.{h,cpp}`: preference `gigaRoundBrushSize` (default on, cached in an atomic, read via KisConfig;
  kept out of kis_config.h to avoid a ~900-step rebuild), `rounded()` (≥ 9.95 → whole px, below → 1 decimal),
  `GigaBrushSizeSpinBox` (overrides `textFromValue`; `setSuffix(suffix())` refreshes the text on toggle).
- Rounded where the user changes the size: `KisSizeResourceConverter::toSource` (top-bar slider, brush popup, anything
  setting KoCanvasResource::Size), Shift+drag in `KisToolFreehand` and `KisToolBasicBrushBase` (drag keeps counting
  from the exact size so slow drags still move). `[`/`]` already use whole standard sizes. Preset values are untouched
  until changed. Pref: General > Tools > "Brush size". Self-test: `brushpopup` (brushsize-* checks).

## Brush resize speed (feature/brush-resize-speed, 2026-11-27)
- Shift+drag size math is linear: `sizeDiff = scaleCoeff * dx`, `scaleCoeff = min(maxBrushSize, halfScreenW / zoom) /
  halfScreenW` (≈ 1 px of size per px dragged at 100 % zoom on a 1920 px screen, so the outline edge moves at half the
  pen's speed). Three copies of it: `KisToolFreehand::continueAlternateAction` (brush, multibrush, …),
  `KisToolBasicBrushBase` (Enclose and Fill brush subtools), `KisLiquifyTransformStrategy` (own formula).
- `GigaBrushSize::resizeSpeed()` (config `gigaBrushResizeSpeed`, 0.25–5, default 1.0, cached in an atomic) multiplies
  all three. Preferences > General > Tools "Brush resize speed" (KisDoubleSliderSpinBox, under "Brush size").
- Self-test `resizespeed` drives begin/continue/endAlternateAction(ChangeSize) directly.

## Harmony Wheel (feature/harmony-wheel, 2026-11-17, merged 2026-11-19)
- Lives in Krita's wide-gamut color selector docker: `plugins/dockers/widegamutcolorselector/WGHarmonyWheel.{h,cpp}`
  (widget under the selector, added in `WGColorSelectorDock`), math in `WGHarmony.h` (header-only, unit test
  `tests/TestWGHarmony.cpp`). Works on the selector's own HSX channel values, so wide-gamut colors survive.
- Setting "Show harmony wheel" in `WGColorSelectorSettings`; mode + spread remembered in the config. Self-test `harmony`.

## Board multi-select + scale (feature/refboard-multi-select, feature/refboard-scale, merged 2026-11-19)
- `plugins/dockers/gigareferenceboard/GigaReferenceBoardView.{h,cpp}`: rubber-band selection on empty space, selection
  set kept in the view; group move/scale each one undo command (helpers in `libs/ui/GigaReferenceBoard.{h,cpp}`).
- Scale handles: four corners of the selection frame; anchor = opposite corner (Alt = center); GigaNote items only move.
- F key (`feature/refboard-focus-key`): `focusSelection()` — 1 selected → `focusImage`, several → camera fits the union
  of boardRects (FIT_MARGIN, m_focused stays null so outlines/handles stay), none → `fitAll`. `isFocusKey` = plain F
  (keypad flag ignored), claimed in ShortcutOverride; auto-repeat ignored. Context menu shows F as a hint only.

## Blob Brush (feature/blob-brush, 2026-11-21; replaces the Blob *layer* of `archive/blob-layer`, user decision)
- A brush setting, not a layer: preset properties `GigaBlob/Enabled|MergeDistance|EdgeSoftness|Amount|ColorBlend`
  (saved in .kpp, stock Krita ignores them). Read/write + the pass: `libs/image/GigaBlobStroke.{h,cpp}`; maths:
  `libs/image/GigaBlobRenderer.{h,cpp}` (unchanged from the layer: threshold + morphological closing via distance
  transforms + color blurs; see its header).
- Hook (`libs/ui/tool/strokes/kis_painter_based_stroke_strategy.cpp`, marked "Giga Sketch"): `gigaBlobWanted()`
  (Blob on, not erasing, no channel/alpha lock, paintop without interstroke data) forces indirect painting. In
  `finishStrokeCallback()` the merge is a lambda `scheduleMerge`; with Blob: concurrent tile jobs (256 px, 64-aligned,
  only tiles near the stroke's region) compute a new stroke device from the temporary target + the layer's old paint,
  then a barrier swaps it in as the temporary target (under the indirect write lock, never held past the job;
  `m_targetDevice` updated for suspend/resume; handles a suspended LoD stroke), setDirty, and queues Krita's normal
  merge from inside the job (`addRunnableJobs` = mutated jobs, inserted next). So opacity, blending mode, selection,
  alpha lock and the single undo step are Krita's own. All these jobs are non-cancellable (like the merge).
- New stroke per pixel: the stroke's own shape (`render(stroke)`: even tone, its own parts joined, its own color),
  plus necks: `render(stroke over old)` coverage above (stroke over old) within `nearRadius` (≈ Merge distance) of
  stroke pixels, alpha chosen so neck-over-old = joined coverage, color = blended neighbors. Old paint is never
  changed or copied; far-away old blobs are not joined.
- LoD (Instant Preview): settings scaled with `scaledForLevelOfDetail`, lod read from the layer device.
- Live preview while the pen is down is the normal stroke; the blob shape appears on lift (no catch-up of the shape).
- UI: brush popup (right-click) "Blob" section under Stabilizer (same tools): checkbox + Merge Distance, Edge Softness,
  Blob Amount, Color Blend; writes the current preset's settings (preset shows as modified, like size changes).
  Presets `Blob_Clean/Gooey/Textured.kpp` = the layer-era presets + GigaBlob params (8/30/12 px), made by rewriting
  the zTXt "preset" chunk.
- Tests: unit `TestGigaBlobRenderer` (maths + `GigaBlobStroke` join/keep-old/even-tone/options), self-test `blobbrush`
  (popup → preset, neck on lift, one undo step, Blob off = no neck, presets). Upstream `FreehandStrokeTest` has 4
  image-compare failures with or without this change (pre-existing).
- Headless self-test gotcha: the test document's background is the layer's *default pixel* (clear() keeps it white;
  set a transparent default pixel), and no node is active until `slotNonUiActivatedNode`/`setCurrentNode`.

## Lasso stabilizer (feature/lasso-stabilizer, 2026-11-27)
- Freehand Selection (`KisToolSelectOutline`) and Lasso Fill (`KisLassoEnclosingProducer` when created by
  `KisToolEncloseAndFill` with `m_gigaLassoFill`) call `KisToolOutlineBase::setGigaSmoothingEnabled(true)`.
  Enclose and Fill's own Lasso method stays unsmoothed.
- `libs/ui/tool/GigaLassoSmoother.{h,cpp}`: `GigaLassoSmoothingSettings` (app-wide singleton, GUI thread, config keys
  `GigaLassoSmoothing*`, emits `changed()`; Mode values = KisSmoothingOptions::SmoothingType, no Pixel) and
  `GigaLassoSmoother` (math only: begin/addSample/restStep/end, pendingPath, head, pen). Basic = KisCurveSmoother
  with amount 0.05; Smooth Curve = KisCurveSmoother with the lasso's amount/speed, Béziers flattened every ~2 screen px.
  Weighted: Gaussian over distance back from the *newest* point (the brush counts the newest point's own step,
  which gives ~no smoothing when samples are far apart). Stabilizer: average of the last N samples, dead zone,
  "finish" = feed the pen-up point N times. Output points thinned to ≥0.75 screen px.
- `KisToolOutlineBase`: private `GigaSmoothing` struct (smoother per dragged segment, 15 ms rest QTimer, clock,
  last preview rect). Each drag (incl. Ctrl continued-mode drags) is a segment; Ctrl+click points are exact.
  `endPrimaryAction`/`endStroke` flush (`gigaEndSegment`), `cancelStroke` drops (`gigaReset`). Preview = m_points +
  pendingPath, plus a dashed gray lag line head→pen. Updates cover new points + live part + last live rect.
  Zoom = length of pixelToView of a 1-px vector (screen px per image px).
- UI: `GigaLassoStabilizerSection` (KisOptionCollectionWidgetWithHeader "Stabilizer", mode combo as primary widget,
  rows shown per mode). Inserted after "sectionAdjustments" in KisSelectionOptions (KisToolSelectOutline::
  createOptionWidget) and before "buttonReset" in Lasso Fill. All copies re-sync on `changed()`.
- Tests: `GigaLassoSmootherTest` (ctest -R GigaLassoSmoother), self-test `lassostab` (zigzag circle lasso → outline
  length per mode; Lasso Fill with Smooth Curve fills). Self-test gotchas: activate a tool before its
  optionWidgets() (Enclose and Fill reads its config group on activation, else crash); the Deselect *action* doesn't
  work in the test window, call `selectionManager()->deselect()`; a lasso starting inside a selection drags it.

## Quick bar (feature/quick-swatch-bar, 2026-11-27)
- `libs/ui/GigaQuickBar.{h,cpp}`: QWidgetAction `giga_quick_bar` made in the KisPaintopBox ctor (after
  mirror_actions), defined in `krita/gigasketch.action`, placed after `expanding_spacer_1` in
  `krita/gigasketch.xmlgui` (GIGA_XMLGUI_VERSION 2). Not in krita5.xmlgui → no bar in Studio mode.
  `KisPaintopBox::gigaUpdateBarForTool()` finds it through the action's defaultWidget → `setPaintToolActive()`.
- Sizing: QToolBarLayout moves an item into the » extension when its *minimum* doesn't fit. The bar is Expanding
  (shares free space with the spacer; a leading stretch keeps contents right-aligned); the palette strip asks for 12
  cells in sizeHint, minimum 3, maximum = all swatches; recent colors 8 → min 4. A sizeHint of all 120 swatches
  pushed the whole bar into » at first.
  Later (same day): cells 22 px, 10 recent colors, palette strip `fillWithEmpty` (no maximum width, empty dotted
  slots after the swatches, click = addCurrentColor), sizeHint 16 cells, leading stretch factor 0 so the palette
  row takes the room. The bar's sizeHint also sets the toolbar's own width when it shares a row (hint 6 cells →
  narrower bar), and a smaller hint did not keep the bar out of » at 1700 px. Self-test prints the spacer width
  (`quickbar-fills-space`: spacer ≈ 0 at 2000 px).
- Recent brushes: `GigaBrushPopup::recentPresetNames()`, rebuilt one event-loop turn after CurrentPaintOpPreset
  changes (KisPaintopBox records the brush in its own handler). Click → `KisPaintopBox::resourceSelected`.
- Recent colors: own list from `sigFGColorUsed` (emitted on the first paint after a FG change). The popup palette's
  KisFavoriteResourceManager history is hue-sorted, so not used.
- Palette: own KisPaletteModel on the shared KoColorSet (from the palette server by name, key gigaQuickBarPalette,
  fallback KisConfig::defaultPalette()). Edits through the model (addSwatch/setSwatch/removeSwatch → KoColorSet
  undo commands). KisPaletteEditor is only used for add/import/remove palette (no model attached): its
  `slotSetDocumentModified` dereferences view->document() without checks, so the bar does that part itself
  (`markPaletteModified`). Saving = `KisResourceUserOperations::updateResourceWithUserInput` for non-memory storages,
  on palette switch and in the destructor (same as PaletteDockerDock).
- Display colors: model + strips use the canvas `displayRendererInterface()` (QPointer, reset on destroy, re-read
  on KisViewManager::viewChanged).
- KisPopupButton frames are parented to `window()` at setPopupWidget time and own the popup widget (the button's
  dtor deletes the frame) → never delete the chooser/palette view yourself.
- Self-test `quickbar` (switches to Photoshop mode, widens the window to 2000 px). Gotcha: the palette undo stack
  can stay canUndo() forever → never loop `while (canUndo()) undo()`.

## Brush editor (Phase 7, 9 branches, 2026-11-28)
- **Taper** (`feature/brush-taper`): settings `GigaTaperSettings` (`libs/image/brushengine/GigaTaper.{h,cpp}`, preset
  keys `GigaTaper/StartLength|EndLength` (× brush diameter), `Size`, `Opacity`, `UsePressure`; written only once used).
  `KisPaintInformation` has `gigaTaperSize()/gigaTaperOpacity()` (default 1, mixed in `mixOtherImpl` like pressure;
  Private is rebuilt there, so they are set after). `KisSizeOption` is now `class KisSizeOption : KisStandardOption<…>`
  whose `apply()` multiplies by it (even when Size is unchecked); `KisOpacityOption::apply` (both) and
  `KisFlowOpacityOption2::apply` multiply by the opacity factor. Helper (`kis_tool_freehand_helper.cpp`, GUI thread):
  `taperBegin()` in initPaintImpl reads the preset; the low-level `paintAt/paintLine/paintBezierCurve(int id, …)` call
  `taperApply()` (arc length per stroke info id, so mirror/multibrush hands work; a single dab at distance 0 = tap is
  never tapered). End taper: `taperHoldsEnd` in Smooth Curve keeps `taperEndPx` of segments in `taperHeld`
  (`curvePaintSegments`); pen-up: `taperStartTail()` runs the tail on a *copy* of KisCurveSmoother (8 ms steps) so
  every remaining segment and its distance to the end are known, then `taperTailStep()` plays them back on the tail
  timer; without a tail `curveEnd()` → `taperFlushEnd()`. The held part is drawn with the lag line (even with Show Lag
  Line off). Editor page `libs/ui/GigaTaperOption.{h,cpp}`, added once by `KisPaintOpSettingsWidget::setConfiguration`
  for the engine ids in `GigaTaperOption::supportsPaintOp` (not MyPaint/grid/particle/...).
- **Stabilizer per brush** (`feature/brush-stabilizer-per-preset`): `KisSmoothingOptions::gigaSetCurrentPreset()`
  (called by `KisToolBrush` on activate and `canvasResourceChanged(CurrentPaintOpPreset)`); keys
  `GigaStabilizer/Saved` + every smoothing value. Bound → `slotWriteConfig()` writes into the preset instead of the
  config; the tool's own values are kept in `gigaOwn` and come back for brushes without one. Pending compressed writes
  are flushed before switching target. Popup checkbox `smoothingSavedCheck()`.
  **Gotcha (fixed here for all Giga keys):** `KisPaintopBox::slotGuiChangedCurrentPreset()` calls
  `preset->settings()->resetSettings()` before the editor pages write back → every key no page owns was wiped on any
  editor edit (stabilizer, Blob). It now passes all `Giga*` keys as preserved.
- **Moving grain** (`feature/brush-moving-grain`): `KisTextureOptionData::gigaGrainMode` (0 fixed, 1 moving) +
  `gigaGrainMovement`, keys `Texture/Pattern/GigaGrainMode|GigaGrainMovement` (written only when moving), lager
  cursors in KisTextureOptionModel, controls made in code at the bottom of `gridLayout_2` in KisTextureChooser.
  `KisTextureOption::gigaPatternOrigin()` replaces the dab's canvas offset by (Movement × totalStrokeLength, 0) in the
  three apply paths (paint threads; info only). Pixel brush applies texture in `KisDabCacheUtils::postProcessDab`.
  Self-test compares two taps (identical pixels when moving); the bundled textured presets are bad test subjects
  (wet edges/fades), so the test copies the `Texture/` keys onto "b) Basic-5".
- **Editor undo** (`feature/brush-editor-undo`): `libs/ui/widgets/GigaPresetEditorUndo.{h,cpp}`, created in the
  editor ctor next to `reloadPresetButton` (finds its box layout). Snapshots = `settings->getProperties()` on
  `updateProxy()->sigSettingsChanged`, 400 ms compression, 100 steps, reset on `sigPaintOpPresetChanged`. Apply =
  `resetSettings()` + setProperty each key inside `KisPaintOpPreset::UpdatedPostponer`, same settings object (never
  `setSettings()`: others hold the settings SP), then `notifyUniformPropertiesChanged()`. Undo to the start restores
  the dirty flag. Ctrl+Z via a qApp event filter (ShortcutOverride accepted) only inside the visible editor.
- **Clearer saving** (`feature/brush-save-clarity`): `libs/ui/GigaSavedPresets` (in-memory saved look per resource id,
  first clean look + after save; `isBundled()` = storageLocation ends with `.bundle`; `testAnswer()` for tests).
  Badge = Krita's `dirtyPresetIndicatorButton` with text (KAcceleratorManager::setNoAccel, else KDE adds "&").
  `KisPaintOpPresetsEditor::gigaShowSaved(bool)` (Compare) reads the saved config into the pages with the settings
  widget's signals blocked + a clone into the live preview. "Reset this section": new action in
  KisCategorizedListView's right-click menu → `KisPaintOpSettingsWidget::gigaResetSection()` →
  `option->startReadOptionSetting(saved)` + `sigConfigurationItemChanged`. Gotcha: two pages are labeled
  "Brush Tip" (the second is Masked Brush's).
- **Pressure dot** (`feature/brush-pressure-feedback`): `libs/ui/GigaPenPressure` gets every painting event from
  `KisPaintingInformationBuilder::createPaintingInformation` (raw + after the global curve), emits ≤ 30/s only while
  connected (`connectNotify` count). `KisCurveWidget::setGigaShowPenInput()` (members in kis_curve_widget_p.h) draws the
  dot/guide (fades 1–1.5 s) and the global tablet curve (dashed); `KisCurveOptionWidget` turns it on for sensor id
  `pressure` (and once at creation; lager `bind` only fires on change).
- **Scratchpad replay** (`feature/brush-test-pad`): `libs/ui/widgets/GigaScratchReplay` (friend of KisScratchPad).
  Records pad stroke events (doc point, pressure, tilt, rotation, ms, tablet?) and a COW copy of the pad device at the
  press; replays 150 ms after `sigSettingsChanged` / preset change: `KisScratchPad::gigaRestoreDevice()` (needs the
  pad's file-local scheduler lock adapter), then synthetic QTabletEvent (own static QPointingDevice "Giga Sketch
  scratchpad replay") or QMouseEvent → the pad's private begin/do/endStroke at the recorded pace (4 ms ticker). Config
  `gigaScratchpadReplay`.
  **Gotcha (user hit it 2026-11-28):** never take `KisUpdateSchedulerLockWithFeedback` (or any barrier lock with
  the "Waiting for the action to complete" dialog) from something timer-driven: the dialog's event loop runs our
  timers, a nested replay started a stroke inside the wait → endless wait. Replay restore uses `tryBarrierLock()` +
  40 ms retry; the pad's fills call `gigaStopReplay()` before their waiting lock.
- **Findability** (`feature/brush-editor-findability`): search box + description label built in
  `KisPaintOpSettingsWidget`'s ctor (list column / page column); help texts and keywords keyed by the options' i18n
  labels in `gigaOptionHelp()`; filtering by each option's own category (`model->categoryName(option->category())`;
  injected pages sit at the end of the rows, not under their header). Stroke previews:
  `libs/ui/widgets/GigaPresetStrokeThumbnails` (one private 320×72 KisImage, FreehandStrokeStrategy like the live
  preview, polls `isIdle()`, 3 s timeout, cache `<cache>/brush-strokes/<md5>-<textcolor>.png`; skips
  duplicate/filter/deform); drawn by `KisPresetDelegate` in detail rows wider than 260 px. "Size Range" page
  `libs/ui/GigaSizeRangeOption` (`GigaSizeRange/Min|Max`), applied by `KisPaintopBox::gigaApplySizeRange()` (per
  preset, signals blocked) and `GigaBrushPopup::syncFromCanvas`. The options-bar size sliders aren't children of the
  paintop box: find them by class `GigaBrushSizeSpinBox` in allWidgets.
- **Editor panel** (`feature/brush-editor-panel`): `libs/ui/GigaBrushEditorDock` (+ factory, created in KisMainWindow
  right after the toolbox, `DockMinimized` = hidden). Shown → `KisPaintopBox::gigaSetEditorHost(container)` reparents
  the editor; the box's event filter on the toolbar button and `togglePresetEditor()` raise the dock instead of the
  (empty) popup; closed (isHidden, not just tabbed away) → `setPopupWidget(editor)` makes a new popup frame.
- Feature branches were made from `git diff` of the build checkout; `resolve_drop`-style automatic conflict
  resolution once left half a block of another branch behind → syntax-check each branch alone: compile its changed
  .cpp files with build/compile_commands.json, source root swapped to the worktree, `-fsyntax-only`.

## Sketch layers (feature/sketch-layers, merged 2026-12-01)
- Flag = node property `giga-sketch` (bool) on paint layers; `.kra`: attribute `giga-sketch="1"` on the layer
  element (savexml generic layer attributes; loader sets it after loading). Helpers: `libs/image/GigaSketchLayer.{h,cpp}`
  (isSketch/canBeSketch/property/applyTint/settings; settings cached in atomics because the tint runs on update
  workers; kritarc keys gigaSketchLayerTint / gigaSketchLayerOpacity / gigaSketchLayerLeaveOutOfExports).
- Layers panel toggle: `KisPaintLayer::sectionModelProperties()` adds `GigaSketchLayer::property()` (id `giga-sketch`,
  icons `:/giga-icons/{dark,light}_gigaSketch{On,Off}.svg` loaded by path, not KisIconUtils' tool-icon override);
  the clean-rows mode shows it only while on. Changes go through KisNodePropertyListCommand → undo + setDirty.
- Look: `KisLayerProjectionPlane::applyImpl` clones the needed rect into its cached device, screen-blends the tint
  (channel flags without alpha = alpha kept, tint source = a tile-less device with the tint as default pixel), and
  multiplies the blend opacity. GOTCHA: `KisGroupLayer::tryObligeChild()` lets a lone opaque child's projection be the
  group's original (no blend step at all) — sketch layers are excluded there. GOTCHA: merges call
  `projectionPlane()->apply()` too (`KisLayer::fillMergedLayerTemplate`, `MergeLayersMultiple`): they hold a
  `GigaSketchLayer::RealColorsScope` (thread_local) so the tint isn't baked in. Not covered: New Layer from Visible
  (copies the image projection), groups containing a sketch layer (group projection already tinted).
- Fills: `KisMergeLabeledLayersCommand::gigaAllLayersLabels()` (label -1000) = all visible layers, sketch skipped,
  groups with a sketch inside are descended, other groups taken whole, blend modes kept; a marker entry in the node
  info list keeps its cache apart from the color-labeled mode. Sketch layers are skipped in color-labeled mode too.
  Tools switch to it only when `gigaAllLayersNeedsMerge(image)`.
- Export: `KisDocument::initiateSavingInBackground` hides sketch layers in the cloned document when the mime type
  isn't `application/x-krita*`, then refreshes and waits. `exportDocumentSync` doesn't pass there (scripts/tests).
- Action `giga_toggle_sketch_layer` (gigasketch.action, checkable), created in KisMainWindow::createActions, inserted
  in the Layer menu above Convert in code (both menu layouts), state synced on node activation and Layer menu
  aboutToShow (`libs/ui/GigaSketchLayerActions`); LayerBox right-click menu adds it after Toggle Locks.
- Self-test `sketchlayer`: headless runs don't refresh action enabled states — the test calls syncAction first.


## Check views (feature/check-views, 2026-12-01)
- Grayscale view: `libs/ui/GigaGrayscaleView.{h,cpp}` (action `giga_grayscale_view` in gigasketch.action, made in
  `KisMainWindow::createActions`, View menu item added in `gigaAddViewMenuItems()`; Ctrl+Y only in
  `photoshop_compatible.shortcuts`, where `softProof=none`). State lives in the renderer:
  `KisOpenGLCanvas2::gigaSetGrayscale()` → `KisOpenGLCanvasRenderer::gigaSetGrayscale()` sets a flag; the next
  `renderCanvasGL()` sees flag ≠ `displayShaderCompiledWithGigaGrayscale` and rebuilds the display shader (same path
  as a display-filter change, GL context current there). `loadDisplayShader(..., gigaGrayscale)` adds
  `#define GIGA_GRAYSCALE`; `highq_downscale.frag` / `simple_texture_legacy.frag` gray the final color after OCIO:
  pow 2.2 → Rec.709 weights → pow 1/2.2 (pure red → #7e7e7e). Only the image quad uses the display shader, so
  checkers, outlines, decorations stay as they are. The display color converter is untouched (color selectors and
  sampler unaffected). QPainter canvas: not supported (floating message). Corner tag = QLabel child
  `gigaGrayscaleTag` of the GL canvas widget, transparent for mouse. Action check state synced on
  `KisViewManager::viewChanged`.
- Check View panel: `plugins/dockers/gigacheckview/` (dock id `GigaCheckView`, DockMinimized). Widget is a
  `KisWidgetWithIdleTask<QWidget>` like the Overview: idle task → `KisImageThumbnailStrokeStrategy` (background) →
  `slotThumbnailUpdated`. Mirroring = painter transform (image center → scale ±s → panel center); gray =
  `GigaGrayscaleView::toGray()` (LUT, same formula) on the small thumbnail. Click/drag: panel → image
  (inverse transform) → `imageToWidget` → `canvasController()->pan(pt − canvas center)`. Settings in config group
  `GigaCheckView` (flipH default on, flipV, gray). Not live during a stroke (idle task waits ~200 ms of quiet).
- Self-test `checkview` (grabs the GL framebuffer to check real screen pixels; panel via `grab()`).

## Timelapse (feature/timelapse-button + fix/recorder-crashes, 2026-12-01)
- **Own recorder** `libs/ui/GigaTimelapse.{h,cpp}` (app singleton, GUI thread) + `GigaTimelapseButton.{h,cpp}` (QToolButton
  in QWidgetAction `giga_timelapse_button`, made in KisMainWindow::createActions, placed after expanding_spacer_1 in
  gigasketch.xmlgui → GIGA_XMLGUI_VERSION 3). Actions giga_timelapse_record / _export / _export_30s (File > Timelapse).
- Capture: an idle task (KisIdleTasksManager, registered per KisViewManager only while its current document records;
  a factory must always return a strategy) → KisImageThumbnailStrokeStrategy at the video size, sRGB → addFrame()
  composes white-under-transparency + letterbox (#2b2b2b) into the part's fixed size, skips identical frames (hash).
  The idle watcher reacts to `sigImageModified` (undo steps), not to bare setDirty: tests call setModifiedWithoutUndo().
- Encoding: one `GigaTimelapseEncoder` per part = QThread + context QObject + QProcess living in that thread; GUI
  queues QImage frames (shared), the thread does blocking writes (`waitForBytesWritten`). Feeding QProcess from the GUI
  thread was far too slow (64 KB per event-loop turn vs 8–11 MB frames). finish() closes stdin, waits in the thread;
  `closingParts()` keeps parts alive until ffmpeg exited; `waitForClosingParts()` before export/quit/delete.
- ffmpeg creates its output file only after x264's lookahead outputs something → part numbers come from info.ini's
  list **and** the folder (was overwriting part-0001 once), and parts use `-n` (never overwrite).
- Files: `~/.local/share/gigasketch/timelapse/<uuid>/part-NNNN.mkv` + `info.ini` (segments: file, frames, size).
  The uuid and on/off are KoDocumentInfo about-tags `giga-timelapse-id` / `giga-timelapse-recording` (added to
  m_aboutTags; unknown tags are ignored by stock Krita). Resume on first view of a document (maybeAutoRecord).
- Export: `-filter_complex` scale+pad each part to the newest part's size, concat, optional setpts squeeze to 30 s,
  tpad 3 s, libx264 CRF 20 (fallbacks openh264 / vp9 webm / mpeg4), `-progress pipe:1` for the button's percent.
  Checked: N recorded frames → N+90 frames in the MP4. ffmpeg: KisConfig::ffmpegLocation() first, else PATH.
- Playback speed (KisConfig `gigaTimelapseSpeed`, strokes per second: Slow 5 / Normal 12 default / Fast 30): export
  adds `setpts=PTS*30/speed,fps=30` after concat (frames repeated, video stays 30 fps). 30 s export = fit into 30 s
  but never slower than Slow. Export is always .mp4 (also the vp9/mpeg4 fallbacks). Button shows recording time
  (not video length: one stroke = 1/30 s made it sit at 0:00), dot blinks, start/pause floating message.
- **Detail "Show lines being drawn"** (KisConfig `gigaTimelapseDetail`, default; "Whole strokes" = idle task only):
  `m_snapshotTimer` (250 ms, runs while any document records) → if the image changed (`sigImageUpdated`, Direct
  connection that only sets a shared atomic flag) and is **not** idle (stroke running; idle → the idle task takes the
  settled frame), clone the projection with makeCloneFromRough in the GUI thread (~0.7 ms on 3000×1500) and shrink it
  in `m_snapshotPool` (1 thread) with `shrinkDevice()`: bands of 64 output rows, convertToQImage per band + Qt smooth
  scale (9 ms; Krita's createThumbnailUncached reads pixel by pixel: 213 ms). One snapshot in flight per document.
  Frames carry their capture time (`m_clock`); addFrame drops one older than the newest added (a late snapshot after
  the settled frame). Each part stores `drawing=` in info.ini; changing Detail closes the current parts. Export times
  each part with its own rate: `framesPerSecond(speed, drawing)` = strokes 5/12/30, drawing 12/24/48 (≈3×/6×/12×
  drawing speed at 4 snapshots/s), via per-part `setpts=PTS*30/rate,fps=30` before concat; 30 s export scales all
  parts by max(slowLength/30, 1).
- **Krita Recorder fixes** (`plugins/dockers/recorder/recorder_writer.*`): onTimer (GUI) clones the projection
  (makeCloneFromRough = COW tiles, ~0.6 ms) and hands it to the writer (setPendingFrame); writers own copies of the
  settings, never touch canvas/image locks; clearWriterPool waits 300 ms, then adopts busy threads (released on
  QThread::finished, waited on aboutToQuit) instead of terminate(); onImageModified (image worker threads) no longer
  touches the canvas; thread no longer has the manager as QObject parent. The active-window check is skipped when
  GIGA_SELFTEST is set (test window is unfocused on Wayland). Old code passed the stress test too: races are timing
  dependent, the fixes are from reading the code.
- Self-tests `timelapse`, `recorder`. Closing a *second* view in a self-test can segfault in
  KisShortcutMatcher::forceDeactivateAllActions (tool proxy null) — Krita, test-only path; the test leaves it open.

## Photoshop UX batch (2026-12-02, pending hand test)
Picked by the user from a suggestion list (1 smart guides, 2 selection bar, 3 brush HUD, 5 layers panel, 9 sampler
ring). Item 9 already exists in Krita 6: Color Sampler preview style "Circle" (default) = new color top half, old
bottom half (`libs/ui/tool/KisAsyncColorSamplerHelper.cpp`, Preferences > Cursor). Item 5's Ctrl+click thumbnail
(select opaque), Shift+click eye (solo, Krita "stasis") and the thumbnail size slider (layer panel menu) also exist.
- **Clipping** (`feature/layers-alt-clicks`): `libs/ui/GigaClipping.{h,cpp}`. Krita's Inherit Alpha
  (`KisLayer::alphaChannelDisabled`) clips to everything below *in the group*, so over a background nothing happens.
  Clip: base = first unclipped layer at/below the lower row; if something lies below the base, base..upper go into a
  new group "<base> clip"; if the lower row is a clip group (unclipped bottom child, all others clipped) the upper
  layer joins it. One KisProcessingApplicator (one undo step). Move commands record prev parent/above at
  construction, so they're applied top layer first to index 0 (undo puts the base back first).
  NodeView: `gigaClipTargetAt` (±max(3, row/6) px around a row edge, column 0, siblings only),
  hover line in `paintEvent` (palette Highlight), cursor drawn in code. NodeDelegate: Alt+click eye → Shift
  (both the eye column and a row's visibility icon). Headless the Layers list stays empty (no canvas observer), so
  the self-test `clipping` calls GigaClipping directly.
- **Brush HUD** (`feature/brush-hud`): `libs/ui/input/GigaCanvasHud.{h,cpp}`: input actions "Giga Brush Size and
  Hardness" (Alt+right) and "Giga Color Picker HUD" (Alt+Shift+right), priority 2 (below Alternate Invocation's 9,
  so Alt alone keeps the sampler cursor). Size axis forwards KisTool::AlternateChangeSize to the tool (same path
  as Shift+drag: outline pinned, resize speed, rounding), y pinned to the start. Hardness = KoCanvasResource::Fade
  (round auto tips only: `GigaBrushPopup::presetHasHardness`), 250 px of travel = 0..100%. `GigaHudOverlay` = a
  transparent, input-less child of the canvas widget. Input profiles: user profiles in
  `~/.local/share/gigasketch/input/` override the shipped ones; `loadProfiles` now fills in actions whose id starts
  with "Giga" from the shipped copy when the local file lacks the group (side effect: removing all shortcuts of a
  Giga action in Preferences doesn't stick — the default comes back). Self-test `brushhud` drives the actions
  directly (synthetic events don't reach the input manager).
- **Selection bar** (`feature/selection-bar`): `libs/ui/GigaSelectionBar.{h,cpp}`, made in KisView's constructor,
  child of the KisView (survives canvas widget swaps), event filter on the canvas widget (press hides, release
  shows after 200 ms). Updates: `undoAdapter()->selectionChanged`, `KisCanvas2::sigCanvasStateChanged`,
  `KoToolManager::changedTool` (hidden with KisToolTransform). Bounds = `globalSelection()->selectedExactRect()`
  read only when `image->isIdle(true)`; **don't use tryBarrierLock for reads like this**: lock/unlock is seen as
  image activity by idle tasks (suspected timelapse interference). Buttons trigger actions by name
  (`fill_selection_foreground_color`, `clear`, `copy_selection_to_new_layer`, `featherselection`,
  `invert_selection`, `deselect`) or switch to the Transform tool. Config `gigaSelectionBar`. Self-test `selectionbar`.
- **Smart guides** (`feature/smart-guides`): `libs/ui/tool/GigaSmartGuides.{h,cpp}` (collect / snap / paint).
  Move tool: targets collected lazily on the first drag event once the moved layers are known — without a selection
  the MoveStrokeStrategy picks layers itself and reports them via `sigLayersPicked` (slotStrokePickedLayers);
  collecting earlier made a layer snap to its own old bounds. Snapping applied to `pos` after applyModifiers (Shift
  axis lock: only the moving axis snaps), lines + "X/Y moved" label in `paint()`. Free transform: targets in
  beginPrimaryAction (MOVE only, `transaction.transformedNodes()` excluded), snap the transformed bounds
  (finalTransform of the convex hull/original rect) after setTransformedCenter; readouts for move / scale (W/H and
  %) / rotate (degrees). Ctrl held (queryKeyboardModifiers) = no snap. Threshold 6 screen px. Config
  `gigaSmartGuides`. Headless, a Move tool drag never moves the layer (even with guides off), so self-test
  `smartguides` checks the math and preference only.
- **Background layers** (`feature/background-layer`): `libs/image/GigaBackgroundLayer.{h,cpp}` = node property
  "giga-background" (like the sketch flag), offered by `KisLayer::sectionModelProperties` (all layer types),
  .kra attribute `giga-background="1"` (kis_kra_savexml_visitor / kis_kra_loader), set on the bottom layer in
  `KisDocument::newImage` unless the background style is CANVAS_COLOR. Solo = Krita's visibility "stasis" in
  `NodeDelegate::Private::togglePropertyRecursive`: rows whose properties have the flag (and aren't already in
  stasis) are skipped without recursing, so they're never recorded and restore leaves them too. Action
  `giga_toggle_background_layer` (`GigaBackgroundLayerActions`), Layer menu next to Sketch Layer (added in code),
  LayerBox right-click menu.
- **Solo / Alt+click fixes** (`feature/layers-alt-clicks`, 2026-12-02): Alt+click on a layer row ran Krita's
  Isolate Layer (`KisNodeModel::AlternateActiveRole` → `KisImage::startIsolatedMode`: the projection becomes that
  node's projection, visibility untouched, so background flags can't apply). Now it runs the visibility solo
  (`NodeDelegate` → `toggleProperty(..., ShiftModifier)`); `GigaClipping::altClickSolo()` (config
  `gigaAltClickSolo`) brings isolate back. Stock bugs fixed in NodeDelegate: (1) the eye column passed its column-1
  index, but `togglePropertyRecursive` compares column-0 indexes → the clicked layer was hidden too (now
  `index.siblingAtColumn(0)`); (2) `KisNodePropertyListCommand::redo` returns early when the property *states* are
  unchanged, so layers whose visibility doesn't change (the soloed one) never store `isInStasis` → a second click
  re-recorded instead of restoring. Now `anyInStasisRecursive`: same layer again → `restorePropertyInStasisRecursive`
  (only rows really in stasis), another layer → Review (moves the solo, keeps saved states).
- **Headless Layers panel**: the list was empty in self-tests because `KisDummiesFacadeBase` adds rows through
  `KisSynchronizedConnection` events, which `KisApplication::notify` postpones while event recursion > 1 (tests run
  inside a timer). `KisApplication::processPostponedSynchronizationEvents()` delivers them; then real clicks on
  `listLayers` work (header moves the eye column to x = 0: use `visualRect(index(row, 1))`).

## Aesthetic/UX batch 2 (2026-12-02, pending hand test)
- **Canvas tags** (`feature/canvas-tags`): `libs/ui/GigaCanvasTags.{h,cpp}`, a child QWidget of KisView (like
  GigaSelectionBar), row of QToolButtons; refresh on `sigCanvasStateChanged`, `sigCanvasEngineChanged`, the soft
  proof / grayscale actions, `KisConfigNotifier::configChanged`. `GigaGrayscaleView::setOn` calls
  `GigaCanvasTags::of(view)->refresh()` (falls back to its old corner label). Config `gigaCanvasTags`.
- **Hide side panels** (`feature/hide-side-panels`): `KisMainWindow::gigaSetSidePanelsHidden` saves the state,
  hides every dock but "ToolBox" (several passes: hiding can show tabbed siblings), `GigaFloatingPanelManager::
  setAllHiddenExcept`, hides the panel strip; showing = setAllHidden(false) + restoreState. Restored before mode
  switches and on close. Action `giga_toggle_side_panels`.
- **Undo toast** (`feature/undo-toast`): `libs/ui/GigaUndoToast.{h,cpp}`; `KisMainWindow::undo()/redo()` call
  `request()` before the stack call; the toast waits for `KUndo2QStack::indexChanged` in the expected direction
  (undo of a running stroke lands later), 4 s expiry. Config `gigaUndoToast`.
- **Popup sample strokes** (`feature/popup-sample-strokes`): `KisPresetDelegate` flag `m_gigaStrokeRows` (name on a
  small top line, `GigaPresetStrokeThumbnails` stroke below); `KisPaintOpPresetsChooserPopup::gigaUseOwnDisplay(key)`
  gives the brush popup its own view mode (config `gigaBrushPopupDisplay`, 2 = strokes).
- **Handle look** (`feature/handle-look`): `libs/global/GigaHandleLook.{h,cpp}` (atomic flag, accent = palette
  Highlight unless gray). `KisHandlePainterHelper` draw functions use it when on ("active" = style fill not white,
  angle from the handle transform); free transform `paint()` and Crop `paintOutlineWithHandles` have their own Giga
  branches (frame + 8 handles + center). Config `gigaHandleLook`, read in the KisMainWindow ctor.
- **Document tabs** (`feature/document-tabs`): `libs/ui/GigaDocumentTabs.{h,cpp}`, owned by KisMainWindow; finds
  the QMdiArea's QTabBar child, replaces each tab's right button with `CloseButton` (keeps Qt's, hidden, to restore).
  Tab i = `subWindowList(CreationOrder)[i]` (QMdiArea keeps that list in tab order). Preview = `Qt::ToolTip` QFrame
  with `doc->generatePreview`. KisView title skips "[*]" while on. Config `gigaDocumentTabs`.
- **Smooth view** (`feature/smooth-view`): `libs/ui/canvas/GigaViewAnimator.{h,cpp}` + additive
  `KisCanvasController::gigaSetViewState(mode, zoom, rotation, stillPoint)` (rotate around the still point, then
  setZoom with it, emitSignals once). animate(): record documentToWidgetTransform T0, run the step, record T1;
  fixed doc point x solves (A0−A1)x = b1−b0 (near-singular → pure pan: interpolate the doc point under the widget
  center); restore frame 0, QVariantAnimation OutCubic; last frame = (mode1, zoom1, rotation1, doc center1 at widget
  center). Hooked in KisZoomManager slots, KisViewManager rotate/reset actions + slotResetDisplay, and the input
  actions' key shortcuts (zoom keys only for KeyPress/ShortcutOverride events; wheel stays direct). A mirror flip
  aborts the glide (jump). Config `gigaSmoothView` + GigaMotion.
- **Color drop** (`feature/color-drop`): `libs/ui/GigaColorDrop.{h,cpp}` singleton. `watch(widget, colorAt)` =
  event filter on the source (never consumes; the implicit mouse grab keeps moves coming after the pointer leaves
  the widget); drag starts once the pointer is 8 px outside the source. During a drag: qApp filter for Esc, badge =
  child widget of the main window (no extra top-level: Wayland), override cursor. Target = the KisView whose canvas
  widget contains the point (mapFromGlobal, so it only works within one top-level window on Wayland), node =
  `view->currentNode()` (must be an editable KisPaintLayer). `fillAt` = the Fill tool's flood fill rebuilt from its
  config group `KritaFill/KisToolFill` (FillProcessingVisitor in a KisStrokeStrategyUndoCommandBased stroke named
  "Color Drop"; "All layers" with sketch layers / color labels → KisMergeLabeledLayersCommand job). Threshold
  session: 30 ms tick acting only when `image->isIdle()`: undo our fill (if it's on top), next idle tick fill again;
  cancel = undo. Sources: GigaQuickBar strips, WG Color panel `KisColorSourceToggle` (upper-left half = FG) and
  `WGColorPatches::gigaColorAt` (history/common). Config `gigaColorDrop`.
- **Branch tooling lesson**: when several features are developed together in the build checkout, anchor each one's
  insertions (CMake source lists, includes, self-test table rows, test function placement, preference rows) on
  giga-main lines that no other pending feature inserts next to; otherwise `git apply -3` on giga-main conflicts.
  The scratch `tobranch.sh` + `resolve.py` (keep only this patch's added-line runs in a conflict) handle the rest.
- **Selection menu handle** (`feature/selection-menu-handle`, merged 2026-12-03): `GigaSelectionEdge` Hit `HitMenuHandle`,
  `menuHandleCenter()` = two gaps left of the move handle (or further right when there's no room), drawn as kind 2
  ("⋯") in `renderHandleImage`; `KisToolSelectBase` remembers a press on it (`m_gigaMenuPressed`) and calls
  `GigaSelectionEdge::openMenu()` on release (popup of `KisSelectionToolHelper::getSelectionContextMenu`, a new
  parentless menu → WA_DeleteOnClose).

## Workspaces (feature/mochi-workspace, 2026-12-03)
- Window > Workspace entries are `.kws` resources: `<state>` = base64 `QMainWindow::saveState()` (binary, can't be
  hand-written; includes toolbars), `<settings>` (palettes/mixer colors added by notifySavingWorkspace; ours is
  empty), `<image>` = `layoutThumbnail()`. Bundled ones: `krita/data/workspaces/` + its CMakeLists.
- Mochi.kws is generated: `GIGA_WORKSPACE_OUT=<path> giga-tools/selftest.sh makeworkspace` (GigaSelfTest
  `makeMochiWorkspace`, not part of "all") arranges docks with addDockWidget/splitDockWidget/tabifyDockWidget/
  resizeDocks in a 1600×1000 window and saves. Self-test `workspace` restores it and checks the panels.
- Krita copies bundled resources into ~/.local/share/gigasketch only on first run / version update
  (KisResourceLocator::firstTimeInstallation). `KisResourceLocator::initialize` now copies a list of Giga-shipped
  files (`gigaShipped`) when missing — add new shipped resources there.
- Self-test gotcha: tabs behind the front one are still `isVisible()`; use `!visibleRegion().isEmpty()`.

## In-app guide (feature/giga-guide, 2026-12-06)
- `libs/ui/dialogs/GigaGuideDialog.{h,cpp}`: static `showGuide(parent, page)` keeps one non-modal window
  (QPointer, WA_DeleteOnClose). Left QLineEdit + QListWidget, right QTextBrowser (openLinks off; page links by file
  name go through `openPage`). Pages = `:/gigaguide/*.html` from `libs/ui/gigaguide/gigaguide.qrc`
  (`qt_add_resources` in libs/ui/CMakeLists.txt), order and list in `topics.txt`; title = `<title>`.
  Key chips: `<span class="k">Ctrl+Z</span>` (padded with &nbsp; at load; Qt rich text has no inline padding).
  Colors from the palette via the document's default style sheet. Search = every word in title/plain text; matches
  marked with ExtraSelections.
- Action `giga_show_guide` (Ctrl+F1) in gigasketch.action; Help menu item inserted in `gigaAddEditMenuItems()` (runs
  after every menu rebuild, so all interface modes).
- Board toggle (`feature/refboard-toggle-button`): `giga_toggle_reference_board` in createActions; state from
  `!dock->isHidden()` (false-hidden behind a tab is still "open"), synced on toggleViewAction toggled +
  visibilityChanged. Click: on screen (`visibleRegion` non-empty) → hide; floating in-window → `raisePanel`; else
  show + raise (raise picks the tab).

## Brush switching (Z = previous_preset, 2026-12-06)
- Z → `KisPaintopBox::slotSwitchToPreviousPreset` → `setCurrentPaintop` (stock: reads all options into the hidden
  editor, sets the preset resource). Listeners on CurrentPaintOpPreset: `slotCanvasResourceChanged` (recent list via
  `GigaBrushPopup::noteRecentPreset`), GigaQuickBar (`rebuildBrushes`, reuses buttons by name), GigaBrushPopup
  (only when visible), GigaScratchReplay (waits while the pad is hidden, `m_replayOnShow`), GigaPresetEditorUndo.
- `KisConfig(false)` syncs the whole gigasketchrc in its destructor (fsync, slow on btrfs). On hot paths write with
  `KisConfig(true).writeEntry` (same KConfigGroup, no sync); it reaches disk with the next sync or on quit.
- Erase mode is stored in the preset settings ("EraserMode", via the EraserMode resource converter), so it lives and
  dies with the preset's unsaved changes. Previous preset = canvas resource PreviousPaintOpPreset (memory only).
- Brush pair (`gigaSaveBrushPair`/`gigaRestoreBrushPair`): config `gigaZPairCurrent*`/`gigaZPairPrevious*`
  (Preset, Eraser, Size, Opacity). Saved from `updatePresetConfig` (connected to KisPart::sigViewRemoved, so on
  quit), not from ~KisPaintopBox (m_resourceProvider belongs to KisViewManager, deleted first). Restored once in
  `slotInputDeviceChanged` when the last brush is loaded from config: previous brush first, then current.

## Drawing Timer (feature/drawing-timer, 2026-12-14)
- `libs/ui/GigaDrawingTimer.{h,cpp}`: app singleton, GUI thread only, counts with the panel closed. States Stopped /
  Paused (armed) / Counting. Hooks: `KisToolInvocationAction::begin/end` → penDown/penUp (any tool used on the canvas),
  `KisMainWindow::undo` → undoUsed, `applicationStateChanged` → pause. The 200 ms tick only runs while counting.
- Brush, tool and layer are noted once at pen down; time up to the next pen down goes to them. Time after the last
  stroke counts until the auto-pause (default 5 s, key `pauseSeconds` in group GigaDrawingTimer).
- File: `drawing-timer.json` in the app data folder (session, today, total, per day, last 50 sessions); written by a
  one-thread pool, never while the pen is down; a damaged file is renamed, not overwritten.
- Panel: `plugins/dockers/gigadrawingtimer/` (clock page + listing page). Self-test `drawtimer`.

## Layer Stack view + hover to find (feature/layer-stack-view, built 2026-12-20)
- Panel: `plugins/dockers/gigalayerstack/` (dock id `GigaLayerStack`, DockMinimized, Window > Dockers > Layer Stack).
  Modeled on Check View. Planes = top-level layers (closed group = one plane, double-click opens it into its children,
  double-click a child closes the group). Masks are not planes. At most 40 planes (top ones). 3D is plain math in
  `layoutPlanes()` (yaw/pitch rotation, one perspective divide, fitted into the widget); each plane's picture is drawn
  with `QTransform::quadToQuad`. Labels in a right column, pushed apart so they never overlap.
- Pictures: refresh 200 ms after the image is quiet (image signals restart a timer; only while the panel is visible).
  `tryBarrierLock(true)` (never waits) → copy-on-write `KisPaintDevice` copies → `QtConcurrent::run` makes 320 px
  pictures with `createThumbnailUncached(w, h, image->bounds())` (keeps image-space mapping). Cache per layer uuid
  keyed by `device->sequenceNumber()`. Read-only, nothing on the paint thread.
- Hover to find: `libs/ui/GigaLayerFind.{h,cpp}` = a KisCanvasDecoration (`GigaLayerFind::of(canvas)`), 250 ms before
  the dim appears (sliding to the next row switches at once), 100 ms before a picture is made (up to 2000 px, worker
  thread, same COW copy under `tryBarrierLock`). Used by the Layer Stack panel and by LayerBox (`entered` signal of
  the NodeView, viewport Leave via event filter). No preference yet.
- "3D" button: right end of the Layers panel lock row (`gigaLayerStackButton`), toggles the dock.
- Self-test `layerstack` (headless the node manager does not activate nodes, so the click is checked by the widget's
  `lastClicked` property). Flaky on its own: `checkview` gray-canvas-back-to-color (framebuffer timing, fails ~1 in 3).
