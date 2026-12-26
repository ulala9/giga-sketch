# Giga Sketch — roadmap and status

Loaded at the start of every session (imported from CLAUDE.md). **Keep it current:** tick items, add
branches, and move things between sections as part of every merge. How the code works lives in
`NOTES.md`; this file is only *what's done, what's next, and what's been decided*.

Last updated: 2026-12-20 (Layer stack view built, waiting for hand test in giga-test)

## Resume here
- **2026-12-26: `fix/slate-theme` built, in giga-test, waiting for the user's test** (user report: Slate forgets the
  theme, panel tops stay dark blue). Slate now keeps its own theme (`gigaModeTheme3`, default Giga Slate) instead of
  forcing Giga Slate at every start; headers, tabs and gaps are shades of the theme's window color. Also: the panel
  strip's icons reload on a theme change (all modes). Self-test `slatemode`. Check: pick a theme in Slate, restart,
  F9 around and back.
- **2026-12-26: app icon + last tool icons built, in giga-test, waiting for the user's look:** `feature/cat-app-icon`
  (user's cat photo; `krita/pics/branding/GigaSketch/logo-photo.png` + `generate.sh`) and `feature/giga-tool-icons-3`
  (24 icons: batches 3 + 4; user liked the mockups). Self-tests `icons`, `boardtoggle`, `panels` pass. Check: taskbar,
  splash and About picture; toolbox groups, panel strip in dark/light themes, F9 modes. **Before pushing the cat
  icon** (public repo): confirm the user may publish the photo. Mockups: `GigaSketch/mockups/icons/`.
- **2026-12-24: Slate mode merged** (`feature/slate-mode`, user: "Looks good merge to main"): fourth F9 mode, Photoshop
  layout in blue-gray (theme "Giga Slate"), rounded buttons/fields, underlined tabs, panels as cards, Preferences >
  General "Slate corner rounding". Also: self-tests make no sound; default layout no longer lands in one tab stack.
  Self-test `slatemode` (printed nothing once right after an install, then passed 9 times: watch it).
  Offered, not yet answered: a "Slate color" choice (Blue-gray, Graphite, Plum, Forest...). Still pending in
  giga-test: `feature/layer-stack-view`.
- **2026-12-24: `feature/panel-collapse-arrows` merged** (user: "good, commit"): header ▾/▸ arrow left of the name;
  collapsing keeps the column's width; tabbed panels collapse together; no dotted handles between stacked panels
  (Photoshop/Procreate look). Self-tests `panelcollapse`, `panelstack`. The four stray dots at the column's bottom in
  the user's screenshot were never reproduced. Still pending in giga-test: `feature/layer-stack-view`.
- **2026-12-02: everything that was waiting in giga-test is merged** (user: "I've tested it all. you can merge it"):
  `fix/gmic-preview-crash`, `fix/recorder-crashes`, `fix/notes-stay-solid`, `feature/eraser-mode-choice`,
  `feature/brush-resize-speed`, `feature/lasso-stabilizer`, `feature/selection-edge-feather`, `feature/blob-brush`,
  the 9 Phase 7 branches, `feature/giga-tool-icons` (batch 2). Nothing is pending; giga-test = giga-main.
- **Phase 8** is done apart from item 6 (infinite canvas, postponed by the user). Items 4 (line cleanup) and 5 (pose
  mannequin) skipped by the user 2026-12-02.
- **2026-12-02 later: Photoshop UX batch built** (user picked 1, 2, 3, 5, 9 from a suggestion list: "implement all
  those"). **All merged 2026-12-02** (user: "it all feels fine merge it all"): `feature/layers-alt-clicks`,
  `feature/background-layer`, `feature/brush-hud`, `feature/selection-bar`, `feature/smart-guides`. Nothing pending;
  giga-test = giga-main. Item 9 (sampler ring) already
  exists in Krita (Color Sampler preview "Circle"), nothing built.
- **2026-12-03: aesthetic/UX batch 2 merged** (user: "They're all good"): `feature/canvas-tags`,
  `feature/hide-side-panels`, `feature/undo-toast`, `feature/popup-sample-strokes`, `feature/handle-look`,
  `feature/document-tabs`, `feature/smooth-view`, `feature/color-drop` (+ `feature/selection-menu-handle` earlier).
  Nothing pending; giga-test = giga-main.
- **2026-12-04: Mochi workspace merged** (user: "Looks fine just merge it all"). Nothing pending; giga-test = giga-main.
- **2026-12-04: bug list done and merged** (user: "get to it and then merge", so merged after the self-tests, without
  a hand test): `fix/refs-over-grid`, `feature/refboard-flip-image`. Worth a look next time the user uses the Board.
- **2026-12-06: `feature/refboard-toggle-button` + `feature/giga-guide` merged** (user: "test the Board button and
  the guide, then merge", so merged after the self-tests `boardtoggle`, `guide`, `quickbar`, `sidepanels`, `refboard`
  passed and the guide pages were checked against the code; no hand test). Merge tree checked identical to giga-test.
  Nothing pending; giga-test = giga-main. Worth a look next time the user clicks the Board button / opens Ctrl+F1.
- **2026-12-06 later: `fix/brush-swap-hitch` + `feature/remember-brush-pair` merged.** User reported a random hitch
  when swapping brushes with Z (previous preset) → fixed, user: "It's nice". Then asked that the brush + eraser pair
  survive a restart; user: "build and merge", so merged after the self-test `brushpair` (no hand test). Worth a look:
  set up brush + eraser, quit, reopen, press Z. Nothing pending; giga-test = giga-main.
- **2026-12-06 evening: hitch still there sometimes** (user: first stroke after Z stutters, case "B"; pair = Basic
  Oval Brush MAIN ↔ deevad Airbrush as eraser, both auto brushes, no texture, instant preview off globally, so not
  LOD resync or texture cache). Built `debug/brush-switch-trace` (**never merge**, in giga-test only): writes
  `~/.local/share/gigasketch/brush-switch-trace.log` (switch time, pen-down handling, queue wait, paint-thread setup,
  first dab, GUI freezes > 50 ms). **Closed 2026-12-14** (user: "Forget about
  the hitching, it's fine"): don't ask about it again; drop the debug branch from giga-test at the next rebuild.
- **2026-12-06 later: Lasso Fill reverse key + Shift+E "erase on all visible layers" merged** (user: "merge it"):
  `feature/lasso-fill-reverse-key`, `feature/lasso-erase-all-layers`. Hand-tested in giga-test (Ctrl+Z with Z as the
  key was reported and fixed). Worth a look next time: Shift+E speed with many layers, a Background group, a
  selection active.
- **2026-12-14: rebuilt for Qt 6.12** (Fedora update 6.11 → 6.12.1 = app didn't start). **Merged 2026-12-14** (user:
  "good! merge it"): `feature/launcher-library-check` (message instead of silence when an update breaks the
  app), `feature/drawing-timer` (self-test passes), `fix/qt-6.12-tests` (one define for the unit tests).
  Nothing pending; giga-test = giga-main.
- **Next:** brush import (top of the 2026-12-14 to-do list in Backlog). Plan proposed 2026-12-14, not yet OK'd:
  3 branches (`feature/brush-import` = shared importer + Procreate, then `-abr`, `-csp`), plugin
  `plugins/extensions/gigabrushimport/`. Needs sample brush files from the user.
  After that: **History Brush** (high priority, user 2026-12-17; see Backlog). Plan not yet proposed.
  Otherwise ask the user. Open options: the not-picked list (perspective guide
  setup, sketchbook gallery home, stroke eraser), text scale (medium priority), the infinite canvas.
- Repo state: everything merged and pushed (2026-12-14: launcher-library-check, drawing-timer, qt-6.12-tests; 2026-12-06: lasso-fill-reverse-key, lasso-erase-all-layers, refboard-toggle-button, giga-guide; 2026-12-04: mochi-workspace, refs-over-grid, refboard-flip-image; 2026-12-03: aesthetic/UX batch 2 (8 branches), selection-menu-handle; 2026-12-02: refboard-focus-key, the 18 branches above; 2026-12-01: timelapse-button, check-views, sketch-layers; 2026-11-30: note-editing, note-ux; 2026-11-27: quick-swatch-bar; 2026-11-21: brush-popup-stabilizer; 2026-11-19: harmony-wheel, refboard-multi-select,
  refboard-scale, american-spelling; 2026-11-18: brush-size-rounding; 2026-11-17: background-memory-trim, brush-popup, tool-context-menus, layers-delete-right; 2026-11-16: annotations, blender-layer-transform, plus earlier
  transform-last-stroke, stroke-points(-proportional), refboard-image-search, refboard-delete-key; all hand-tested).
  Text tools are "okish"; don't push more text work.
- Workflow that works: propose approach + files → wait for OK → branch → build/run → self-test where possible →
  user tests by hand → merge `--no-ff` into `giga-main` → push → update this file and NOTES.md.
- **The installed app is built from `giga-test`** (local only, never pushed or merged): `giga-main` + every branch
  still waiting for the user's hand test. Feature branches still start from `giga-main`. After committing on a
  feature branch: `git switch giga-test && git merge --no-ff <branch>` → `ninja install`, so the user always tests
  everything at once. After a feature merges into `giga-main`: merge `giga-main` into `giga-test`. If `giga-test`
  gets messy, recreate it: `git branch -D giga-test`, start from `giga-main`, re-merge the pending branches.
  Pending in `giga-test` now (2026-12-14): nothing. The old Blob *layer* is kept only as branch `archive/blob-layer`.
  To avoid full rebuilds, merges into `giga-test` can be recorded without touching files (see NOTES.md "giga-test without rebuilds").
- Edit ROADMAP/NOTES on `giga-main` in a side worktree (`git worktree add <scratch> giga-main`) to avoid branch
  switches in the build checkout (they touch file times → long rebuilds).
- UI checks: `giga-tools/selftest.sh all` (headless-ish UI self-tests, see NOTES.md "UI self-tests").
  Never screenshot the desktop; ask the user to look.

## Phase 1 — Isolate from stock Krita, rebrand
- [x] Own config/data/cache folders, app ID, desktop file (`feature/isolate-identity`)
- [x] Title, about screen, original icons/artwork (`feature/branding`)
- [x] Autosaves of untitled documents named `gigasketch-*`, startup recovery ignores Krita's (`fix/autosave-name`)
- [ ] (Windows only, ignore for now) `kritacrash.log`

## Phase 2 — Procreate-style brush feel
- [x] "Smooth Curve" smoothing mode: 1€ filter + centripetal Catmull-Rom, corner keeping (`feature/curve-smoothing`)
- [x] Catch-up easing on pen lift (animated tail), Catch-Up Time, Show Lag Line
- [x] Controls: amount, speed influence, pressure influence
- [x] Ctrl+Z during the catch-up tail (`fix/undo-during-catch-up`)
- [x] QuickShape (hold at stroke end → line/ellipse/…) and editing (`feature/quickshape`, `feature/quickshape-edit`)
- [x] Separate eraser brush (`feature/separate-eraser`)
- [x] **Hand-tested by the user vs Procreate — done.** Don't propose more tuning unless they report an issue.

## Phase 3 — Photoshop-style text tool
- [x] Audit of Krita 6.0 text tool (table in NOTES.md)
- [x] One layer per text, auto-named from its first line (`feature/text-ps-workflow`)
- [x] Paragraph space before/after, left/right indents (`feature/text-paragraph-spacing`)
- [x] Text options bar on top + easy moving (`feature/text-options-bar`, `feature/text-easy-move`)
- [x] Photoshop-style box text with resize handles, point ↔ paragraph conversion (`feature/text-boxes`)
- [x] Font picker: search, favorites, recent, previews, live preview (`feature/font-picker`)
- [x] Character and Paragraph panels (`feature/character-panel`)
- [ ] Horizontal / vertical text scale — **medium priority** (user, 2026-12-14; was low). Approach already
  scoped (2026-11-13): non-uniform FT_Set_Char_Size per face (scale in KoCSSFontInfo + font cache key),
  `-giga-horizontal-scale`/`-giga-vertical-scale` style props, Character panel spin boxes.
- [ ] Hyphenation — **super low priority** (user decision); don't suggest it
- Already in Krita, no work needed: OpenType features, variable fonts, kerning/tracking/leading, baseline shift,
  case, faux bold/italic, underline/strike, text on a path, on-canvas editing.

## Phase 4 — Photoshop-style UI
- [x] Giga Dark theme, Photoshop shortcut scheme + input profile defaults (`feature/ui-*`)
- [x] Photoshop-like layout, left toolbox with tool groups, top options bar, right panel icon strip
- [x] Layers panel: lock row, PS button order, New/Delete on the left (`feature/ui-layers-panel`, `feature/layers-buttons-left`)
- [x] Layers panel: Duplicate button between New and Delete (`feature/layers-duplicate-button`, merged 2026-11-14)
- [x] Layers panel: Delete button at the far right, after Group (`feature/layers-delete-right`, merged 2026-11-17).
  Self-test `layerbuttons`.
- [x] Right-click like Photoshop (merged 2026-11-17, user OK'd):
  - Paint tools: brush popup at the pointer (Size, Hardness, recent brushes, preset list with tags/search) instead of
    the popup palette (`feature/brush-popup`). Preferences > General > Tools > "Right-click on canvas" switches back to
    the palette; action "Show Popup Palette" (no default key) opens it anyway. Self-test `brushpopup`.
  - Move = layer picker (layers with paint under the pointer), Hand/Zoom = fit/100%/zoom, Color Sampler = sample
    size/source + copy hex, selection menu + Fill/Stroke (`feature/tool-context-menus`). Self-test `rightclick`.
  - [x] Stabilizer section in the brush popup (`feature/brush-popup-stabilizer`, merged 2026-11-21, user OK'd):
    mode dropdown + only that mode's settings; Freehand Brush/Multibrush only.
    Self-test `brushpopup` (brushpopup-stab-*).
  - Not done (ask first): Gradient tool gradient picker on right-click; Fill/Gradient/shape tools still get the brush
    popup (they are paint tools in Krita).
- [x] Whole-pixel brush sizes: "90.90 px" → "91 px" (≥ 10 px whole, below one decimal), slider/popup/Shift+drag;
  Preferences > General > Tools > "Brush size" switches back to Krita's 2 decimals (`feature/brush-size-rounding`,
  merged 2026-11-18, user OK'd). Self-test `brushpopup` (brushsize-* checks).
- [x] Color panel, menus wording, New Document dialog (`feature/ui-color-panel`, `feature/ui-menus-wording`, …)
- [x] Space-saving mode, panel flyouts (`feature/ui-space-saving`)
- [x] Quick bar on the right of the options bar: recent brushes, 10 recent colors, editable palette swatches; the
  palette row fills the free space with empty "add" slots (`feature/quick-swatch-bar`, merged 2026-11-27, user
  OK'd). Photoshop/Procreate modes only. Self-test `quickbar`.
- [x] Interface modes Studio / Photoshop / Procreate, F9 (`feature/interface-modes`, `feature/procreate-*`, `feature/studio-*`)
- [x] Panels float inside the window: tear-off by tab/title/strip, drag back to dock, per-mode memory (`feature/in-window-panels`)
- [x] Floating panels stay on top on tab changes; header buttons instead of ≡ menu (`fix/floating-panel-tabs`)
- [x] Mode switch: no stale layout restore, each mode keeps its floating panels (`fix/mode-switch-double-restore`)
- [x] Smooth panel dragging (no self-snap), snapping only to adjacent panels, Ctrl = free move (`fix/panel-snap`)
- [x] Save Dated JPG, Ctrl+Space zoom toward pointer, no brush-switch popup
- [x] Lasso Fill tool (one-stroke loop fill, in the Fill group) + E erases with Lasso Fill / Enclose and Fill,
  also with custom blending (`feature/lasso-fill-erase`, merged 2026-11-15, hand-tested). Self-test `lassofill`.
- [x] Lasso Fill reverse key + erase on all layers (merged 2026-12-06, hand-tested):
  - `feature/lasso-fill-reverse-key`: hold the reverse key (default Alt, any plain key e.g. Z) while the loop
    starts/closes = reversed. Tool Options > Reverse key: key button + "Flips fill and erase" / "Always erases".
    Eraser cursor while the key will erase. Alt: Lasso Fill's Alt+click no longer samples (other key: it does).
    A plain key is the tool's while it's active (its shortcut held back; Ctrl/Shift/Alt+key still shortcuts).
  - `feature/lasso-erase-all-layers`: Shift+E (Lasso Fill only, rebindable) / Tool Options checkbox toggles "Erase
    on all visible layers": every Lasso Fill erase clears the loop on all visible paint layers except
    Background/hidden/locked/alpha-locked, one undo step "Lasso Erase (All Layers)".
- [x] Tool extras (merged 2026-12-02, hand-tested):
  - Lasso stabilizer (`feature/lasso-stabilizer`): Freehand Selection and Lasso Fill Tool Options > Stabilizer
    (None/Basic/Weighted/Stabilizer/Smooth Curve), shared by both tools, separate from the brush. Self-test
    `lassostab`, unit test `GigaLassoSmootherTest`.
  - Brush resize speed (`feature/brush-resize-speed`): Preferences > General > Tools "Brush resize speed"
    (0.25×–5×, default 1×); brush tools, Enclose and Fill brush subtools, Liquify. Self-test `resizespeed`.
  - Selection edge feather (`feature/selection-edge-feather`): feather handle left of the move handle near the
    selection's bottom-right corner (right = softer), vector selections too; Preferences > General > Tools "Feather a
    selection". Self-test `selectfeather`.
  - E erases with the selected brush by default (`feature/eraser-mode-choice`). Self-test `eraser`.
- [x] Brush switching (2026-12-06, merged):
  - `fix/brush-swap-hitch`: switching brushes no longer saves gigasketchrc (whole-file rewrite + fsync on btrfs =
    random 10–200 ms hitch); recent-brushes list and E eraser swap write in memory only. Quick bar reuses its
    recent-brush buttons; the scratchpad repeat waits while the brush editor is closed. Self-tests `quickbar`,
    `testpad`, `eraser`, `brushpopup`.
  - `feature/remember-brush-pair`: the brush Z swaps to + erase mode/size/opacity of both brushes come back after a
    restart (config `gigaZPair*`). Self-test `brushpair`. Check: brush + eraser set up, quit, reopen, Z.
- [x] **Photoshop UX batch** (built and merged 2026-12-02, hand-tested by the user):
  - [x] `feature/layers-alt-clicks` (merged 2026-12-02): Layers panel Alt+hover/click on the line between two layers = clipping mask
    (groups base+clipped layers when other layers lie below, so it clips to just that layer), again = release;
    Alt+click eye or layer row = solo (Krita's Shift+click; Alt+click on a row was Krita's Isolate Layer, now a
    preference: General > Tools "Alt+click a layer"). Also fixes two stock solo bugs (eye click hid the clicked layer
    too; a second click never restored). Self-test `clipping`. Check: hover line + cursor with Alt, clip over a
    background, clip a second layer onto the same base (joins the group), release, undo/redo, groups, locked layers.
  - [x] `feature/brush-hud`: Alt+right-drag on the canvas: sideways = size (like Shift+drag), up/down = hardness (red
    disc preview, up = harder); Alt+Shift+right-drag = color square + hue strip at the pointer, release keeps,
    release outside = old color back. Giga Sketch input profile; old saved profiles get it automatically.
    Self-test `brushhud`. Check: pen + mouse, KWin doesn't grab Alt+right (Plasma 6 uses Meta by default), hardness
    on a picture brush (says it has none), color picker near canvas edges, right-click popup still works.
  - [x] `feature/selection-bar`: bar under the selection: Fill, Erase, Copy to Layer, Feather..., Invert, Transform,
    Deselect, close; hides while drawing / with Transform. Preferences > General > Tools "Selection bar".
    Self-test `selectionbar`. Check: position with small/large/off-screen selections, rotated canvas, lag while
    painting inside a big selection, local selection masks (bar follows only the global selection).
  - [x] `feature/smart-guides`: Move tool + Transform (move) snap edges/centers to the canvas and other visible layers
    (magenta line), Ctrl = free; readouts: X/Y moved, W/H % while scaling, angle while rotating. Preferences >
    General > Tools "Smart guides". Self-test `smartguides` (math only: tool drags don't run headless). Check: snap
    feel at several zooms, many layers (pause at drag start?), moving a selection's pixels, groups, Shift axis lock,
    Ctrl, readouts.
  - [x] `feature/background-layer` (user follow-up, merged 2026-12-02): Layer > Background Layer (+ Layers panel right-click), row icon;
    "show only this layer" (Alt/Shift+click eye) leaves flagged layers (and group contents) as they are. New
    documents mark their bottom "Background" layer (not with "canvas color"). Saved in .kra. Self-test
    `backgroundlayer` (real Layers panel clicks; **merge layers-alt-clicks first**, this branch contains it). 2026-12-02
    user report: Alt+click on a row still hid Background (it was Krita's isolate mode) → fixed. Check: solo another layer
    → Background stays; solo again → everything back; hidden background stays hidden; flagged group; old files.
- [x] **Aesthetic/UX batch 2** (built 2026-12-02, user: "Implement all that"; hand-tested, all merged 2026-12-03):
  - [x] `feature/canvas-tags`: small tags in the canvas corner for states you can forget (Grayscale, Mirrored,
    Rotated N°, Soft Proofing); click a tag = turn that state off. Preferences > Display "Show tags for a mirrored, rotated or soft-proofed view"
    (Grayscale tag shows even when off). Self-test `canvastags`. Check: tags with rotate/mirror/gray/soft proof,
    click each, two views, all three interface modes.
  - [x] `feature/hide-side-panels`: View > Hide Panels, Keep Toolbox (Shift+Tab, Photoshop scheme only): hides every panel but the
    toolbox, floating panels and the panel strip too; again = back. Tab (Krita's full canvas) unchanged. Self-test
    `sidepanels`. Check: Shift+Tab in each mode, with floating panels, switching modes/closing while hidden.
  - [x] `feature/undo-toast`: "Undo: Brush Stroke" / "Redo: …" / "Nothing to undo" pill at the top of the canvas
    (0.9 s, fades). Preferences > General "Show what Undo and Redo did". Self-test `undotoast`. Check: rapid Ctrl+Z,
    undo during a stroke, Undo History panel clicks (no toast there, by design).
  - [x] `feature/popup-sample-strokes`: brush popup (right-click) list can show sample strokes (popup's own ≡ menu
    "Sample Strokes", default), separate from the Brush Presets panel setting. Self-test `popupstrokes`. Check:
    scrolling speed in a big brush list, first open (strokes render in the background).
  - [x] `feature/handle-look`: rounded handles with a dark rim and accent edge, accent frame (Transform, Crop,
    selection/shape handles via KisHandlePainterHelper). Preferences > Display "Rounded, filled handles with a colored frame". Self-test
    `handlelook`. Check: Transform (free/perspective/warp/cage), Crop, gradient tool, vector shapes, assistants, at
    several zooms and on light/dark images.
  - [x] `feature/document-tabs`: dot on tabs with unsaved changes (becomes × on hover), × only on the current/hovered
    tab, hover a tab ≈ 0.45 s = small picture + name + size. Preferences > General "Document tabs: dot for unsaved changes, picture on hover". Self-test
    `doctabs`. Check: several documents in tabbed mode, close via dot/×, drag tabs, preview speed on big files.
  - [x] `feature/smooth-view`: Fit/100%/Zoom In/Out (menu, keys) and Rotate 15°/Reset Rotation/Reset Display glide
    (~0.17–0.22 s) around the point that stays put; wheel, pinch, drag zoom/rotate stay immediate. Preferences >
    General "Smooth zoom and rotation steps" (also off with Interface animations off). Self-test `smoothview`.
    Check: feel on big documents (LOD switches mid-glide?), repeated + / - presses, zoom to cursor keys, rotation
    + mirror, painting right after a glide.
  - [x] `feature/color-drop`: drag a swatch (quick bar recent/palette, Color panel FG/BG square, history/common
    patches) onto the canvas: flood-fills there with the Fill tool's settings and makes it the foreground color;
    keep still 0.45 s, then left/right = threshold live; Esc/right button cancels. Preferences > General > Tools
    "Color drop: Drag a color onto the canvas to fill". Self-test `colordrop`. Check: on a sketch with line art (gaps, close-gap setting), selections,
    big canvas refill speed, a floating Color panel (Wayland: may not reach the canvas from a separate window),
    clicks on swatches still pick colors, the Color panel's drag-to-scrub patches.
  - [x] `feature/selection-menu-handle` (user idea 2026-12-02, merged 2026-12-03, hand-tested): a third "⋯" handle with the move/feather handles,
    order left to right menu, feather, move (user's choice); click = the selection right-click menu below it.
    Selection tools only. Self-test `selectmenu`. Check: click vs. tiny drag, menu position near view edges,
    the handles near the left edge of the view (menu goes to the right then), feather/move still work.
- [x] **Mochi workspace** (`feature/mochi-workspace`, merged 2026-12-04, user OK'd the look; user asked 2026-12-03 for "the most aesthetic workspace" with a cute
  name; it's only a panel arrangement, no theme): Window > Workspace > Mochi = toolbox alone on the left, one 270 px
  right column: Color (Wide Gamut, ~240 px) over Layers with Brushes + History as tabs behind it; nothing else open.
  Generated file (see NOTES "Workspaces"); existing resource folders get it on the next start. Self-test `workspace`.
  Check: pick it in each interface mode, window sizes (small laptop / big monitor), switching back to your own layout.
- [x] Canvas look: dark surround, finer checkerboard, blue grid, Grid "Draw on" (`feature/procreate-canvas-look`, merged 2026-11-15)
- [x] User shortcut on Alt+<letter> beats a menu's Alt+letter (`fix/shortcut-beats-menu-letter`, merged 2026-11-15)
- [x] Taskbar icon: WM_CLASS `gigasketch` set before the app starts (`fix/taskbar-icon`)
- [x] No stray "No text" menu: Window menu is named `settings` in gigasketch.xmlgui so Toolbars Shown merges into it (`fix/no-text-menu`)
- Aesthetic polish (approved 2026-11-15, one branch each), merged 2026-11-15 after the user's look test:
  - [x] Brush cursor: two-tone outline, fade while painting, size readout (`feature/brush-cursor-look`). Self-test `cursorlook`.
    The fade only runs when Preferences > Cursor > While painting > "Show outline" is off (user has it on).
  - [x] Accent color choice in Preferences > General (`feature/accent-color`). Self-test `accent`.
  - [x] Softer slider look, Preferences > General "Softer sliders" (`feature/slider-look`)
  - [x] Soft shadow around the canvas, Preferences > Display (`feature/canvas-shadow`)
  - [x] Interface motion: panel/flyout/tool-menu fades, mode-switch cross-fade, "Interface animations" (`feature/ui-motion`). Self-test `motion`.
  - [ ] Original line-art tool icons (`feature/giga-tool-icons`): **batch 1 (paint/fill) merged, style OK'd**; batch 2 (8 selection tools, move, transform, crop, sampler, measure) merged 2026-12-02; batches 3 (vector/text/shapes/hand/zoom/assistants/references) and 4 (panel strip) built 2026-12-26 (`feature/giga-tool-icons-3`), waiting for the user's look. Self-test `icons`.

## Phase 5 — Feature blueprints (doc "Giga Sketch Feature Blueprints")
- [x] Reference Board (`feature/reference-board`, merged 2026-11-14, hand-tested): Normalize, Arrange (5 styles,
  order, shape, spacing), Board panel with own camera, Send to Board / Canvas, click-to-focus, ←/→, Ctrl+click color,
  drop/paste, look options, Resample to Current Size + shrink-on-save. Self-test `refboard`.
- [x] Board rotate/zoom/flip with the canvas (`feature/refboard-rotate-zoom`, `feature/refboard-flip`, merged 2026-11-15)
- [x] Board image search: small browser panel, Google Images / Bing / Pinterest (`feature/refboard-image-search`,
  merged 2026-11-16, hand-tested). Self-test `refsearch`.
- [x] G'MIC filters: Krita's G'MIC-Qt fork built as a plugin by `giga-tools/build-gmic.sh` (no source changes;
  2026-11-16). Hand-tested by the user 2026-11-16.
- [x] Board: Delete / Backspace / the Clear shortcut (Ctrl+Q for the user) delete the focused or outlined image
  (`fix/refboard-delete-key`, merged 2026-11-16).
- [x] **Annotations** (sticky notes, `feature/annotations`, merged 2026-11-16, hand-tested). A note is a
  special kind of reference image (GigaNote). Reference Images tool: Add Note (click to place), right-click menu,
  double-click to type, paste text; Edit > Add Note (no shortcut); View > Show Annotations; colors, 3 text sizes,
  collapse, Keep readable, 4 styles (Sticky, Card, Speech Bubble, Outline); Board + .kra/.krf. Self-test `notes`.
  2026-11-16: user reported a freeze on Edit > Add Note → fixed (no undoStack()->undo() from the editor; outside-click
  watcher starts after the opening click); re-tested OK.
- [x] **Harmony Wheel** in the Color panel (`feature/harmony-wheel`, merged 2026-11-19, user OK'd): complementary,
  split, analogous, triadic, square, monochrome; swatches (Shift+click = background), drag dots to change base/spread.
  Color panel settings "Show harmony wheel". Self-test `harmony`, unit test `TestWGHarmony`.
- [x] Board multi-select (`feature/refboard-multi-select`, merged 2026-11-19): left-drag on empty space = selection
  rectangle (pan = middle-drag/Space+drag), Shift adds/removes, Ctrl+A, move/delete/Send to Canvas/Resample/
  Arrange Selected act on the selection.
- [x] Board scale (`feature/refboard-scale`, merged 2026-11-19): corner handles scale the selection around the
  opposite corner (Alt: center), one undo step; notes keep their size.
- [x] Board F = focus the selection (`feature/refboard-focus-key`, merged 2026-12-02, user: "works"): one image →
  focus it, several → frame them (selection kept), none → whole board; right-click Focus / Focus Selected. No F toggle
  back out (user zooms out with the wheel). Self-test `refboard` (board-f-*).
- [x] **Blob Brush** (`feature/blob-brush`, rebuilt 2026-11-21 as a brush option, merged 2026-12-02, hand-tested): on pen lift the stroke becomes one even-toned shape and fuses with nearby paint on the same layer
  (Merge distance, Edge softness, Blob amount, Color blend). Brush popup (right-click) "Blob" section; presets
  Blob Clean / Gooey / Textured; stored in the preset. Self-test `blobbrush`, unit test `TestGigaBlobRenderer`.
  Later if wanted: live blob preview while the pen is down.
  - Dropped (user, 2026-11-21): the Blob *layer* (Layer > New > Blob Layer) — it looked like "a layer without
    alpha" at its default Merge distance 0. Code kept on branch `archive/blob-layer`.
- [x] **Annotations follow-up** (user 2026-11-30: caret missing after double-click, text changes size, wants resizing;
  then "Do all that" for the UX list). Merged 2026-11-30 after the user's test ("better, merge"):
  - `fix/note-editing`: the note draws the editor's text (no size jump at any zoom), caret right away, click = caret,
    drag = select, right edge/bottom/corner grip resize while typing, height kept taller (saved), double-click grip =
    fit text, accent ring while editing. Self-test `notefit`.
  - `feature/note-ux`: notes work with every tool (hover outline + grip, click = type, drag = move, grips, double-click
    strip = collapse), fade to 30% while painting, click into the selected note (Reference Images tool), Add Note keeps
    the tool, Ctrl+Alt+N / Ctrl+Shift+H, new notes keep readable + offset + next color + grow-in, "+N" on collapsed
    notes. Preferences > General > Tools "Sticky notes" / "Fade notes while painting". Self-test `noteux`.
  - Check: double-click a note at several zooms (no jump, caret blinks), typing/IME, drag-select, resize while typing,
    with the brush: hover/click/drag/resize near and over notes, start a stroke right next to a note, fade feel, pen
    and mouse, rotated canvas, undo of move/resize.
- [x] **Reference Board toggle button** (`feature/refboard-toggle-button`, built 2026-12-06, merged 2026-12-06
  after the self-tests): top-bar button left of the timelapse button (Photoshop/Procreate layouts) + View > Reference Board (all
  modes, no default key). Click: closed → opens where it was last; on screen → closes; behind another tab → brought to
  the front; floating in the window → raise/close. Lit while open (`!dock->isHidden()`). GIGA_XMLGUI_VERSION 3 → 4.
  Self-test `boardtoggle`. Check: click in each mode/layout, with the Board docked/tabbed/floating, Send to Board
  lights it, Hide Panels (Shift+Tab) unlights it.
- [x] **In-app guide** (`feature/giga-guide`, built 2026-12-06, merged 2026-12-06 after the self-tests; user asked because they
  couldn't remember how to use Points mode): Help > Giga Sketch Guide… (Ctrl+F1, first Help item in every mode),
  non-modal, one window. Searchable topic list (all words must match, hits highlighted) + 14 pages in
  `libs/ui/gigaguide/*.html` (order in topics.txt, compiled in via gigaguide.qrc). **Keep pages current:** when a
  feature's keys/menus change, update its page (or add one: file + topics.txt + qrc). Self-test `guide`. Later if
  wanted: "?" buttons in tool bars opening the matching page (`GigaGuideDialog::showGuide(parent, "page.html")`).
  Check: read the pages for anything wrong, search, dark/light theme look.
- [ ] Bubble Guess: blueprinted only.
- [x] **Blender Viewport Layer** (`feature/blender-bridge`, merged 2026-11-16, hand-tested). Self-test `blender`;
  add-on `giga-tools/blender/giga_viewport_send.py`.
  A basic capture of Blender's viewport onto a GigaSketch layer, instead of importing models.
  - Scope (user): **on demand** (a "Send" in Blender / "Refresh" in GigaSketch, no live streaming);
    **Solid/EEVEE viewport look** (no Cycles); **one plain image** (no passes).
  - Blender side: small add-on (Python) renders the active camera view offscreen
    (`gpu.types.GPUOffScreen` + `draw_view3d`), reads the pixels back, sends them with the colors as Blender
    displays them (view transform AgX/Filmic applied, else it looks washed out).
  - Transport: shared-memory file in `/dev/shm` for pixels + local socket for small messages
    ("frame ready, W×H", "canvas is W×H", "refresh"); version number in the first message.
    Linux has no Spout/Syphon equivalent, so CPU copy.
  - GigaSketch side: new layer type modelled on the File Layer (`libs/ui/kis_file_layer.*`): shows the last
    capture, updates go through the normal async update path (never block the paint thread), no undo entries
    for refreshes, last capture saved in the .kra (opens fine without Blender), "Freeze to Paint Layer".
    Canvas size → Blender render size.
  - Step 0 (try before any C++): Blender script saves a PNG on "Send"; add it in GigaSketch as a File Layer
    (already auto-reloads, `kis_safe_document_loader.cpp`, 500 ms debounce). Tells whether the workflow fits.
  - Not in scope unless asked: live updates, Cycles, render passes (line art, color IDs, AO, depth, normals),
    camera control from GigaSketch.
  - Branch: `feature/blender-bridge` (merged). **Step 0 done 2026-11-16**; user wanted less setup, so **step 1 done
    2026-11-16**: local socket bridge (`GigaBlenderBridge`), Send adds the layer above the active one (or a new
    document), later sends update it, switching to Giga Sketch asks Blender for a fresh picture (skipped if nothing
    changed; pref in General > File Handling), Blender matches the canvas size. Still a File Layer pointing at the
    PNG. Self-tests: `blender` + Blender-side scripts (NOTES).
    **Step 2 done 2026-11-16**: Blender layers = flagged File Layers whose picture is saved in the .kra
    (`giga-blender="1"`), no missing-file dialog/error, Layer > Refresh Blender Layers; Freeze = existing Convert to
    Paint Layer. Krita's kra loader/saver tests pass.
    **Step 3 done 2026-11-16** (speed): raw pixels via shared memory, decoded off the GUI thread, Blender layers no
    longer watch their PNG (no double load), canvas progress bar, Blender "Resolution: Full / Half". Hand-tested,
    merged 2026-11-16.
  - [x] **Scale/move a Blender layer** (user request 2026-11-16, `feature/blender-layer-transform`, merged 2026-11-16,
    hand-tested): Ctrl+T on a Blender layer works through a transform mask under it (added on first use, reused
    after), so every refresh keeps the transform. Self-test `blendertransform`.

## Phase 6 — Edit what you just drew (user request 2026-11-15)
- [x] Transform Last Stroke (`feature/transform-last-stroke`, merged 2026-11-16, hand-tested). Self-test `laststroke`.
- [x] Points mode: bend the stroke by dots, brush repaints it (`feature/stroke-points`, merged 2026-11-16).
- [x] Proportional editing in Points mode + smooth dragging (`feature/stroke-points-proportional`, merged 2026-11-16).
  Self-test `strokepoints`.
- Later, if wanted: Alt+drag a dot = thicker/thinner there (per-dot pressure, like Grease Pencil thickness);
  a top-bar button right after a stroke; editing strokes other than the last one (would need a vector stroke layer —
  much bigger, out of scope so far).

## Phase 7 — Brush editor (user request 2026-11-28)
All built 2026-11-28 from the plan the user OK'd, one branch each; **all merged 2026-12-02** (hand-tested). Each
has a self-test; all branches syntax-checked alone on giga-main. Merge order doesn't matter (conflicts are only in
GigaSelfTest.cpp / CMakeLists.txt / kis_paintop_settings_widget.cpp, all additive).
- [x] **Start/end taper** (`feature/brush-taper`): brush editor page "Taper" (every engine using the shared
  Size/Opacity options): Start, End (× brush size), Tip size, Tip opacity, "Firm pressure keeps the tips full".
  End taper only with the Smooth Curve stabilizer (user decision): the last End length of the line waits (thin
  line) until the pen lifts. Check: fast flicks, slow curves, lifting mid-curve, short strokes, multibrush/mirror,
  Transform Last Stroke on a tapered stroke. Self-test `brushtaper`.
- [x] **Stabilizer saved with the brush** (`feature/brush-stabilizer-per-preset`): brush popup > Stabilizer > "Save
  with this brush". Check: switch between a saved brush and others (tool's own setting comes back), edit while a
  saved brush is current (brush shows modified), save the brush, restart. Self-test `brushstab`.
- [x] **Grain that moves** (`feature/brush-moving-grain`): Pattern page "Grain: Fixed to canvas / Moves with
  stroke" + Movement 0..1. Check the look (Movement 0 = streaky, 1 = rolls) and that painting doesn't get slower.
  Self-test `movinggrain`.
- [x] **Undo in the brush editor** (`feature/brush-editor-undo`): Undo/Redo buttons next to Reload, Ctrl+Z /
  Ctrl+Shift+Z while the editor has focus (canvas Ctrl+Z untouched). Self-test `editorundo`.
- [x] **Clearer saving** (`feature/brush-save-clarity`): "Unsaved changes" badge, hold "Compare" to see the saved
  brush, option list right-click "Reset this section to the saved brush", Save on a bundled brush asks (Save as New
  is the default). Self-test `brushsave`.
- [x] **Live pressure dot** (`feature/brush-pressure-feedback`): Pressure curve pages show a dot at the pen's
  pressure while drawing + the global tablet curve dashed. Check with the tablet. Self-test `pressuredot`.
- [x] **Scratchpad repeats the last stroke** (`feature/brush-test-pad`): after a brush change the pad repaints your
  last test stroke at its original pace; toggle in the pad's top-right corner. The pad was already resizable
  (editor splitter), size unchanged. Self-test `testpad`.
- [x] **Find things** (`feature/brush-editor-findability`): "Find option..." search, one-line page description,
  sample strokes in the brush list's detail view (background, cached), "Size Range" page (size sliders follow it).
  Self-test `brushfind`.
- [x] **Brush editor as a panel** (`feature/brush-editor-panel`): Window > Dockers > Brush Editor; while open, the
  editor lives in it (dock/float/tab), toolbar button raises it; closing puts it back in the popup. Check in all
  three interface modes and with in-window floating. Self-test `brusheditorpanel`.

## Phase 8 — Sketching features (user picked 2026-11-30, in this order)
Propose approach + files before each one; one branch each.
1. [x] **Sketch layers** (`feature/sketch-layers`, merged 2026-12-01, user: "works, merge"): Layer >
   Sketch Layer (also the layer right-click menu; Layers panel row icon while on, click it = off). The layer shows
   tinted (screen blend, default light blue) at 50% opacity; its pixels never change. Fill / Enclose and Fill /
   Lasso Fill / Magic Wand / Select Similar ignore it ("All layers" and "Color-labeled"); PNG/JPG/Save Dated
   JPG/PSD exports leave it out (PSD: hidden layer); .kra keeps it. Preferences > General > Tools "Sketch layers"
   (tint, opacity, leave out of exports). Paint layers only. Self-test `sketchlayer`, unit test
   `TestGigaSketchLayer`. Check: paint on a sketch layer (lag? live stroke tinted?), toggle + Ctrl+Z, fill/lasso
   fill an area outlined by sketch lines (fill must leak through them) and by normal lines, export PNG/JPG +
   Save Dated JPG, save/reopen .kra, Merge Down a sketch layer (real colors, no blue), Preferences tint/opacity.
   Known limits: New Layer from Visible copies the tinted look; a group *containing* a sketch layer bakes the
   tint when merged; Color Sampler samples the tinted look.
2. [x] **Check views** (`feature/check-views`, merged 2026-12-01, user: "works well"): View >
   Grayscale View (Ctrl+Y in the Photoshop scheme; Soft Proofing lost Ctrl+Y there, user OK'd) grays only the canvas
   display, per view, "Grayscale" tag in the corner. Window > Dockers > Check View: whole image, mirrored by default,
   buttons Flip ↔ / Flip ↕ / Gray, click/drag = move the main view there; updates ~200 ms after you stop painting.
   Self-test `checkview`. Check: Ctrl+Y while painting (lag?), cursor/outline/selection still in color, Color Sampler
   picks real colors, two views of one document, the panel docked/floating in all three modes, gray matches between
   canvas and panel, big documents (panel refresh speed).
3. [x] **Timelapse** (`feature/timelapse-button` merged 2026-12-01, user: "It's fine"). User asked for "both" (2026-12-01):
   - `feature/timelapse-button`: own recorder (not Krita's Recorder): top-bar record button (Photoshop/Procreate
     layouts, left of the quick bar) + File > Timelapse. One frame per settled change (idle-task thumbnail, no
     paint-thread work), piped into ffmpeg (.mkv parts, writer thread per part) in
     `~/.local/share/gigasketch/timelapse/<doc id>/`; id + on/off saved in the .kra so it resumes on reopen.
     Export full length / 30 s (+3 s hold) as MP4 next to the document (Videos if unsaved), progress on the button.
     Right-click: export, play/show last export, video size (1280–3840, default 1920), record new documents
     automatically, open/delete recording. Self-test `timelapse`.
     Playback Speed Slow/Normal/Fast (Normal default) and Detail "Show Lines Being Drawn" (default: snapshots every
     0.25 s during strokes, like Krita's recorder; user preferred that look) / "Whole Strokes". Always .mp4.
   - [x] `fix/recorder-crashes` (merged 2026-12-02): Krita's Recorder panel: frame copy taken in the GUI thread (COW, < 1 ms) instead of
     writer threads locking the image; no QThread::terminate (busy writers finish in the background); no canvas
     access from worker threads; thread double ownership fixed; stop waits 300 ms max. Self-test `recorder`.
   - Check: record a real sketch (strokes, undo, layer changes, canvas resize, switching documents), the button's
     dot/length, export full + 30 s and play them, save/close/reopen (resumes, same recording), close a document
     while recording, quit while recording, lag while painting big canvases. Krita's Recorder panel: record,
     stop/start quickly, close a document while recording.
4. [ ] **Line cleanup filter** — **skipped** (user, 2026-12-02). Proposed plan, if it comes back: own filter
   Filters > Adjust > Line Cleanup (paper removal radius, smoothing, paper/line levels → alpha, remove specks,
   line color Black/Foreground/Keep), new plugin `plugins/filters/gigalinecleanup/`, not threaded (speck removal).
5. [ ] **3D pose mannequin** — **skipped** (user, 2026-12-02: "redundant"). Proposed plan was: Add Mannequin + pose
   presets in the Blender add-on, guide-look send, Blender layer at low opacity/locked/ignored by fills.
6. [ ] **Infinite / auto-growing canvas** — **postponed** (user, 2026-12-01: "sounds nice, keep it for later").
   Plan proposed 2026-12-01 (not yet OK'd; confirm before building), branch `feature/infinite-canvas`:
   - Reuse Krita: paint devices are unbounded (paint past the edge is kept), the RASTER_LAYER background uses a
     default pixel (grows white for free), `KisImage::resizeImage()` shifts layers/frames/selections and keeps the
     view still. Krita's manual version exists: `libs/ui/canvas/kis_infinity_manager.cpp` (arrow strips when
     scrolled past the edge).
   - Per-document Image > Infinite Canvas (saved in .kra, default off). Grow on pen lift when the stroke ends within
     a margin (256 px) of an edge, by a chunk (half a screen); not mid-stroke (resize is a barrier stroke). Ctrl+Z
     should undo stroke + growth together (check feasibility first; stroke commands don't merge — tell the user if
     it must be two steps). Image > Trim Canvas to Content (+ margin). Max size (20000 px/side). Preferences >
     General > Tools "Infinite canvas" (margin, chunk, max).
   - Risks: short pause on lift when it grows (full redraw), check guides/assistants/reference images/notes shift,
     animation docs, Fill tools filling to the canvas edge.
   - Files: new `libs/ui/canvas/GigaCanvasGrower.{h,cpp}`, `kis_canvas2.cpp`, `kis_image_manager.{h,cc}`,
     xmlgui files, libkra saver/loader (flag), `kis_config`, `kis_dlg_preferences.cc`, GigaSelfTest (`infinitecanvas`).
   - Open question: also pre-grow on scrolling near an edge (proposed to leave out of v1).
Not picked (offered 2026-11-30): perspective guide setup, sketchbook gallery home, stroke eraser. Touch gestures: not important (user, 2026-12-14), don't suggest.

## Performance
- [x] **Background memory trim** (user request 2026-11-17, `feature/background-memory-trim`, merged 2026-11-17,
  hand-tested): after 30 s unfocused (Preferences > Performance > "In background", 5–3600 s) tiles go to the swap
  file, the tile pools are released + `malloc_trim`, the hidden image-search browser is discarded. Reload starts when
  the pointer enters the window, visible area first; re-trims if the user doesn't come back. User's big sketch:
  1.37 GB → ~0.55 GB, reload 1.8 s. Upstream `releaseInternalPools()` made thread-safe (pool lock + chunk count).
  Self-test `memtrim`.

## Known issues / watch list
- If dragging a floating panel ever looks choppy again: run with `GIGA_PANEL_TRACE=1` and read the summary lines.
- App closes at once after a Fedora update = new Qt version: full rebuild (NOTES.md "Local setup").
- After a Fedora update, link errors like `undefined reference to OpenColorIO_v2_4::…` / `Imf_3_2::…` = stale
  objects built against the old system library. Delete the `.o` files that mention the old namespace and rebuild
  (seen 2026-11-14: OCIO 2.4→2.5, OpenEXR 3.2→3.4).
- `selftest.sh all`: 4 Reference Board checks (board-shift-space-rotate, board-focus-keeps-rotation,
  board-reset-keeps-canvas-angle, arrange-canvas) fail in the full run but pass alone (seen 2026-11-16).
- `panelsnap` self-test segfaults in a small test window (test dereferences a panel frame its drag docked).
- After a crash/power loss: a 0-byte `build/libs/ui/kritaui_autogen/include/moc_*.cpp` causes link errors
  (`undefined reference to vtable/staticMetaObject`). Delete it and `touch` its header, then rebuild (2026-11-15).
- Pre-existing upstream test failures (not ours): TestSvgParser/Cloned/RoundTrip, SvgTextCursorTest RTL/vertical.
- Self-tests can click the real Layers panel: call `KisApplication::processPostponedSynchronizationEvents()` while
  waiting for rows (see `backgroundlayer`). Older notes saying "the Layers list is empty headless" predate this.
- Flaky self-tests (2026-12-02): `timelapse` frames-after-canvas-resize fails ~1 run in 3; `brushstab`
  brushstab-written-to-brush fails in the full run only (wait(700) timing), passes alone.

## Bugs to fix later
- [x] **Reference images drew under the canvas grid** (user report 2026-12-03; `fix/refs-over-grid`, merged
  2026-12-04). Not specific to scaled/flipped images: the grid decoration shared the references' priority (0) and was
  added later. Grid is now -1. Self-test `refboard` (refs-over-grid).
- [x] **Reference Board: flip a single image** (user request 2026-12-03; `feature/refboard-flip-image`, merged
  2026-12-04). Board right-click Flip Horizontal / Flip Vertical, Shift+H / Shift+V over the Board; selection or the
  focused image; in place, one undo step, card-flip animation. Self-test `refboard` (board-flip-*). Check: flip feel,
  Ctrl+click color on a flipped image, Send to Canvas (stays flipped), canvas Mirror shows on the Board.

## Backlog / ideas (not scheduled)
- **To-do list added 2026-12-14** (user picked from a suggestion list; propose approach + files before each):
  - [ ] **TOP PRIORITY — Brush import from other apps** (user 2026-12-14: Photoshop, Procreate, Clip Studio = top priority). One
    importer (File > Import Brushes…, drop on Brush Presets), one reader per format → common brush description →
    one preset builder; preview list with sample strokes + "approximated/skipped" notes; tag per set. Readers:
    Procreate .brushset/.brush (zip + binary plist), Photoshop .abr *settings* (Krita already reads only the tips),
    Clip Studio .sut (SQLite). File formats only, nothing copied from the apps. Needs real sample files from the user.
    Others (Sketchbook, ArtRage, Rebelle, Fresco) only if asked. MyPaint/GIMP already work in Krita.
  - [ ] **HIGH PRIORITY — History Brush + snapshots in the History panel** (user 2026-12-17, right after brush
    import). Krita already has the Undo History panel (`plugins/dockers/historydocker`, click a step = jump back) and
    a separate Snapshot panel (`plugins/dockers/snapshotdocker`), so no new History panel. Missing: painting parts of
    the image back from an earlier state. Idea (not yet proposed in detail): the brush paints from a frozen
    copy-on-write copy of a snapshot (reuse the Clone/Duplicate brush engine's paint-from-source, offset 0);
    snapshots + a "History Brush source" marker shown at the top of the History panel; an automatic "as opened"
    snapshot. Undo stores steps, not pictures, so sources are snapshots, not any undo step. Maybe "New Document
    from This State". Not wanted: non-linear history. Branch idea `feature/history-brush`.
  - [x] **Layer stack view + hover to find** (user idea 2026-12-20 from a screenshot of another app's "3D View",
    imitating the workflow only; user: "let's just add it now"). **Built 2026-12-20, branch
    `feature/layer-stack-view`, in giga-test, waiting for the user's hand test.** Self-test `layerstack`, `guide`,
    `layerbuttons` pass.
    - Layer Stack panel (Window > Dockers > Layer Stack, or "3D" at the right end of the Layers panel's lock row): layers as
      tilted planes, drag = turn, wheel = zoom, Spacing slider, Reset View, click plane/name = select layer,
      double-click group = open/close, hidden layers faded, top 40 planes only, follows the Layers panel selection.
    - Hover to find: rest the pointer on a Layers panel row or a stack plane → canvas dims except that layer + accent
      frame; leave = back. No preference yet (add one if it annoys).
    - Check: pointer sweep over the Layers list (dim flicker? 250 ms delay feel), big documents (picture arrives
      late?), stack with 30+ layers and nested groups, painting while the panel is open (lag?), tabbed/floating panel in
      all three modes, selection sync both ways, Alt+click a row still solos (hover must not interfere).
    - Not built: contact-sheet grid, row highlight in Layers panel when hovering a plane (the plane's label highlights).
  - [ ] Palette from a picture: Board image right-click "Make Palette" → 5–12 main colors into the quick bar palette.
  - [ ] Value check view: canvas shows 2/3/5 value steps (notan), extra step in the Grayscale View shader.
  - [ ] Silhouette check view: non-transparent pixels of the current layer/group as solid black.
  - [ ] Adjustment layer button in the Layers panel: menu (Levels, Curves, Hue/Saturation, Gradient Map…) adds a
    filter layer; Alt = clipped to the active layer.
  - [ ] Layer filter/search row in the Layers panel (name, kind, color label, visible).
  - [ ] Version timeline panel: thumbnails of earlier saves/autosaves; open side by side, bring a layer back.
  - [ ] Pen pressure setup by drawing: draw light→heavy strokes, builds the global tablet pressure curve
    (**low on the list**, user 2026-12-14;
    open questions: what feels off, guided 3 steps vs. free scribble, Plasma's own tablet curve).
  - Not picked: reference layer for fills, Export As dialog.
- [x] **Drawing timer panel** (user request 2026-12-03, redesigned by the user 2026-12-14; **merged
  2026-12-14**, user OK'd). Branch `feature/drawing-timer`. Self-test `drawtimer`. Check: Start, draw, stop (pauses after
  5 s), switch apps, Details listing, Reset, restart, docked/floating/tabbed in each mode, pen tablet.
  - User's spec: a normal panel (dock / float / tab), Start/Stop, stops counting a few seconds after drawing stops
    and when the app loses focus. Plus details about the drawing time (brush, layer, other useful things), not
    gaudy: behind a button that opens a listing.
  - Dropped from the 2026-12-03 plan: top-bar readout, choice of Today/Session/All time/Stopwatch.
  - GUI thread only, no paint-thread work. Krita's own `editing-time` left alone.

## Decisions log
- 2026-12-26: App icon = the user's cat photo (chosen over six drawn ideas). Panel strip icons have their own names
  (`giga_panel_*`, `giga_tool_reference_images`): Krita reuses the old names for Undo and pin buttons.
- 2026-12-17: Photoshop-style History: no new History panel (Krita's Undo History + Snapshot panels cover it); build
  a History Brush + snapshots in the History panel instead. High priority, after brush import.
- 2026-12-14: The desktop icon starts a small script that checks the libraries first and explains a broken start (Qt
  updates), instead of calling krita directly.
- 2026-12-14: Drawing timer = a panel with Start/Stop and a details listing behind a button, not a top-bar readout.
  Text scale low → medium priority. Touch gestures not important. Brush-switch hitch closed.
- 2026-12-06: Lasso Fill reverse key: the key is the user's choice (Alt default), a mode choice Flip/Always erase.
  Erasing on all visible layers is a separate on/off toggle (Shift+E, user picked the key idea; "pick a good key"),
  not a reverse-key mode (tried first, user: "not exactly what I had in mind"). Shift+E was free in every scheme.
  All-layers erase cuts the plain loop (fill threshold/regions don't apply) and respects the global selection.
- 2026-12-06: Settings written on every brush switch go to the in-memory config only (KisConfig(true).writeEntry),
  never KisConfig(false): its destructor rewrites the whole rc file with fsync. Rule for new code on hot GUI paths.
  Brush pair: names + erase mode + size + opacity (user OK'd incl. size/opacity), saved on view close, restored once
  at startup; brushes come back "modified", brush files untouched.
- 2026-12-04: Board flip = the image's canvas transform (Krita's Mirror), not a separate Board flag: canvas, Board and
  stock Krita agree, nothing new in the .kra. The Board shows the mirroring with the rotation taken out, rounded to
  half turns (a 180° turned image now shows upside down on the Board; 90° turns still show upright). Keys Shift+H/V
  (plain H/V left to the window). Notes are never flipped.
- 2026-12-03: Batch 2 merged after the hand test. Union-merge of GigaSelfTest.cpp / KisMainWindow.cpp /
  kis_dlg_preferences.cc dropped closing braces (identical `}` lines collapse); took giga-test's files instead.
- 2026-12-02: Aesthetic/UX batch 2 (user: "Implement all that"). Smooth view = Krita's step runs once, then the
  view glides from the old to the new state (log-zoom + shortest rotation around the shared fixed point; last frame
  exact); only discrete steps glide, never wheel/pinch/drag. Color drop = own mouse tracking on the source widgets
  (not Qt drag-and-drop) and the Fill tool's saved settings; the live threshold refill undoes and refills only while
  the image is idle (one undo step). Shift+Tab = hide panels only in the Photoshop scheme (Krita's Tab unchanged).
  Document tabs: tab order = QMdiArea creation order.
- 2026-12-02: Photoshop UX batch (user: "implement all those" for 1, 2, 3, 5, 9). Clipping = Inherit Alpha plus an
  automatic group when other layers lie below the base (Krita's Inherit Alpha alone clips to the whole group).
  Brush HUD: the drag picks one axis (size or hardness) for its whole length instead of changing both like
  Photoshop; up = harder. Color HUD: release outside the panel = cancel. Selection bar follows the global selection
  only. Smart guides snap to canvas + other layers' bounds (not guides/grid, which Krita's own snapping covers),
  Ctrl = off, magenta lines; on by default.
- 2026-12-02: Background layer = only an exception to soloing (user's request), not Photoshop's locked/bottom-only
  Background. New documents mark their background automatically (user picked "a").
- 2026-12-02: All giga-test branches merged at once after the user's test. Merged in the side worktree with
  additive conflict resolution, then the code was checked identical to giga-test (the build the user tested).
- 2026-12-01: Timelapse records lines being drawn by default (user: Krita's recording "didn't just slap down the
  lines"): COW projection copy every 0.25 s while a stroke runs, shrunk off the GUI thread; per-stroke mode kept as
  "Whole Strokes". Playback speed default Normal (user: "why does it play it so fast").
- 2026-12-01: Timelapse = own recorder behind a top-bar button (user: "both" = new recorder + fix Krita's Recorder
  panel). Frame per settled change (idle task, like Procreate's per-stroke), encoded live into ffmpeg .mkv parts
  (a crash can't corrupt them), fixed size per part with bars on canvas resize, recording kept per document via an
  id in the .kra (KoDocumentInfo tags), export re-encodes (concat + scale/pad + 3 s hold). Export goes next to the
  document, not to Krita's recorder export folder. Krita's Recorder kept and fixed, not replaced.
- 2026-12-01: Sticky notes stay solid: "Fade notes while painting" is off by default (user disliked the opacity
  changing on navigation and modifier-key actions). Option kept, not removed.
- 2026-12-01: Check views (user OK'd, option a): grayscale = an extra last step in the canvas display shader (not a
  display filter: color selectors stay in color, works together with OCIO), OpenGL only. Ctrl+Y = Grayscale View in
  the Photoshop scheme, Soft Proofing has no key there ("I don't use soft proofing"). Check View = its own panel (not
  Overview changes), thumbnail via idle task, not live during strokes.
- 2026-11-30: Sketch layers (user OK'd the plan): tint applied while blending (KisLayerProjectionPlane, on a temporary
  copy), not in the layer's projection, so no extra memory per layer and Merge Down keeps real colors (merges run in
  a RealColorsScope). "All layers" fill references build a merged copy without sketch layers only when a visible
  sketch layer exists (otherwise Krita's fast path). Export hides them in the background-save copy for non-.kra
  formats; `exportDocumentSync` (scripts) is unchanged. Paint layers only (groups/vector later if wanted).
- 2026-11-30: Notes are edited in place: the QTextEdit stays (typing/undo/IME) but never draws; the note draws its
  document (one renderer, so no size jump). Notes react to every tool through an input-manager priority filter
  (preference to turn off); click on a note = type, drag = move; presses with modifiers stay the tool's. Add Note no
  longer switches to the Reference Images tool. New notes keep readable by default and take the next preset color.
  Shortcuts Ctrl+Alt+N / Ctrl+Shift+H (free in every scheme here; Ctrl+Alt+N is "New with last settings" in
  Photoshop but not mapped in our Photoshop scheme).
- 2026-11-28: Brush editor plan (9 branches) OK'd by the user ("Ok"), incl. end taper only in Smooth Curve mode.
  Implementation choices: taper lengths are in brush sizes; taper factors ride on KisPaintInformation and the shared
  Size/Opacity options multiply them (KisSizeOption is now a small subclass instead of a typedef); the end taper
  holds back the line's end in Smooth Curve and precomputes the catch-up tail so the taper is exact. Stabilizer per
  brush: a brush without one brings the tool's own setting back (not "leave alone"), the config always keeps the
  tool's own. Compare never changes the preset (pages + preview only). Brush editor panel = a normal dock that the
  editor moves into while it's open (no preference needed).
- 2026-11-27: Quick bar fills the free space (user): 22 px swatches, palette row ends in empty dotted slots
  (click = add current color) instead of new controls (view/layer controls were offered, not built).
- 2026-11-27: Quick bar palette = its own choice (user picked "a"), not tied to the Palette panel; edits go to the
  shared palette (both update). Only in the Photoshop/Procreate menu layout (gigasketch.xmlgui); Studio keeps
  krita5.xmlgui untouched. Recent colors = last 8 painted with (KisCanvasResourceProvider::sigFGColorUsed), newest
  first, not saved between sessions (8, then 10 after the user asked to fill the space). "+" adds without a dialog. Palette edits use the palette's own undo, not Ctrl+Z.
- 2026-11-27: Brush resize speed = a plain multiplier on Krita's linear Shift+drag math (default 1× keeps Krita's
  feel), shared by all brush-like tools incl. Liquify; no proportional mode unless the user asks.
- 2026-11-27: Lasso stabilizer settings are shared by Freehand Selection and Lasso Fill and separate from the brush's
  (user). Enclose and Fill's own Lasso method is left unsmoothed. Default mode None. No animated tail on release
  (the lasso closes right away), Pixel mode not offered.
- 2026-11-21: Blob = a brush option, not a layer type (user: "remove this blob layer thing and just make a blob
  brush"). Reshapes only the new stroke on pen lift (old paint never changes), inside the stroke's undo step, through
  Krita's normal indirect merge. Replaces the 2026-11-19 decision below.
- 2026-11-21: Brush popup Stabilizer section = mode dropdown + only the current mode's settings (user asked for both);
  edits the tool's own smoothing options, Tool Options refreshed from it; only for KisToolBrush tools.
- 2026-11-19: Blob Brush = its own layer type (user chose it over a brush-only "merge on lift"), so settings stay
  editable and erasing pinches. Joins use a morphological closing (distance transforms), not blur + threshold:
  metaballs thin small dabs until they never join. Brush and layer share one paint device; only the projection is
  computed (the blueprint's "fallback" shape, safer for tools).
- 2026-11-19: American spelling in all Giga Sketch text (`fix/american-spelling`, merged); the font picker's
  config key "favourites" stays so saved favorites keep working.
- 2026-11-18: Brush size rounding is a preference (default on), not a replacement; rounds only when the size is
  changed (presets keep their stored value until then); 1 decimal below 10 px.
- 2026-11-17: Background memory trim = Krita's own swap file + pool release (not a separate "hibernate" format);
  on by default, 30 s delay; reload starts on pointer enter (Wayland delivers Enter to unfocused windows), visible
  area first. More reload threads don't help (swap-in is serialized by the store's iteration lock).
- 2026-11-17: Right-click = Photoshop-style per-tool popups/menus; Krita's popup palette kept as a preference
  (default: brush popup) + "Show Popup Palette" action. Brush popup: click picks and stays open, double-click/Enter/
  Esc/click outside closes (like Photoshop's brush picker).
- 2026-11-17: Layers panel Delete button at the far right of the bottom row (no gap before it); New + Duplicate stay left.
- 2026-11-16: Blender layer scaling = a transform mask added automatically by Ctrl+T (not a transform stored on the
  layer): reuses Krita's mask (undo, .kra, sharp redraw of each refresh); the mask shows in the Layers panel.
- 2026-11-16: Annotations: a note is a subclass of KisReferenceImage (not a separate object), saved as `<giga-note>`;
  created from the Reference Images tool + Edit > Add Note (right-click from any tool would clash with the popup
  palette). Editor finishes on a click outside, not on focus loss. An empty new note disappears on finish.
- 2026-11-16: Blender bridge transport = raw RGBA in /dev/shm + PNG written afterwards in the background
  (the PNG stays the File Layer's file); progress shown as a small bar on the canvas.
- 2026-11-16: Blender bridge: Send creates the layer itself (above the active layer), refresh when switching
  to Giga Sketch (on by default) instead of live streaming; one layer per camera.
- 2026-11-16: new tool icons (batches 3–4) → extreme low priority; don't suggest them.
- 2026-11-16: Board image search = small browser panel split inside the Board panel (not a separate panel, not
  APIs/scraping, not "use Firefox and drag"). Browser made on first Search click; WebEngine linked directly
  (~0.08 s startup), split into a lazy module only if needed.
- 2026-11-16: 3D = bridge to Blender (capture its viewport onto a layer), not model import. On demand,
  Solid/EEVEE, one plain image.
- 2026-11-15: Points drag = bend the last repaint on screen while dragging, real repaint on release (user chose
  option A over "repaint only the moving part"). Measured: user's stroke 3423 calls, ~100 ms per repaint.
- 2026-11-15: Proportional editing falloff acts on the whole line inside the radius (not only on the dots), radius
  measured along the line (Blender "connected only"); no O key (O = increase opacity).
- 2026-11-15: Transform Last Stroke "Points" mode = repaint the recorded dabs along a bent path (not pixel warp);
  last stroke only; refuses the same brushes as Pixels mode. Toggle = same shortcut again + top-bar buttons.
- 2026-11-15: Transform Last Stroke = pixel transform of the isolated stroke (reuses Krita's Transform tool, user's
  lasso+Ctrl+T habit) rather than path-redraw first. Refuses smudge/deform/filter/clone brushes, erasers and
  non-Normal blending instead of "taking the pixels as-is". Shortcut Ctrl+Shift+Alt+T (Ctrl+Alt+T = Konsole in KDE).
- 2026-11-15: Lasso Fill is its own tool (own settings, lasso only, contour regions on); erase mode has no
  special cursor yet (only the top-bar eraser button shows it) — add a cue only if the user asks.
- 2026-11-13: brush feel tuning considered done (user tested).
- 2026-11-13: hyphenation → super low priority.
- 2026-11-13: text scale → low priority; text tools are "okish" for now.
- 2026-11-13: panel headers show Float/Dock and Close as buttons, not a dropdown (fewer clicks).
- 2026-11-14: Reference Board settings (layout, look, shrink-on-save) are global preferences; the arrangement itself
  is per document (saved in the .kra).
- 2026-11-13: autosaves of saved files keep Krita's `<file>.kra-autosave.kra` name (only untitled ones renamed).
