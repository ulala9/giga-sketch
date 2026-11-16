#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""
Giga Sketch: generate the line-art tool icons.

Every icon is drawn once here on a 16x16 grid and written twice:
  krita/pics/giga-icons/light_<name>.svg  (light lines, for dark themes)
  krita/pics/giga-icons/dark_<name>.svg   (dark lines, for light themes)
plus giga-icons.qrc. <name> is the icon name Krita asks for (the tool's
iconName), so KisIconUtils::loadIcon() can pick ours first when
"Giga Sketch tool icons" is on.

Style: 1.25 px round strokes, no fills except a soft tint (opacity 0.35) or
small solid accents. Run: python3 giga-tools/make_tool_icons.py
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'krita', 'pics', 'giga-icons')

COLORS = {'light': '#d2d2d2', 'dark': '#373737'}

# Shorthands used inside the icon bodies:
#   {s}  stroke style   {t}  soft tint fill   {f}  solid fill
S = 'fill:none;stroke:{c};stroke-width:1.25;stroke-linecap:round;stroke-linejoin:round'
T = 'fill:{c};fill-opacity:0.35;stroke:none'
F = 'fill:{c};stroke:none'
D = S + ';stroke-dasharray:1.6 1.6'   # dashed line (selections)

def p(d, style=S):
    return '<path style="%s" d="%s"/>' % (style, d)

ICONS = {
    # ---------- batch 1: paint, retouch, fill ----------
    # Brush: handle, ferrule, solid tip
    'krita_tool_freehand': [
        p('M14 2 9.4 6.6'),
        p('M10.2 5.8l-2.4 2.4', S.replace('1.25', '2.4').replace('round;stroke-linejoin', 'butt;stroke-linejoin')),
        p('M7.2 8.6c-1.7.2-2.6 1.4-2.8 2.8-.2 1.3-1.1 2.2-2.4 2.5 2.4.5 4.6-.3 5.4-1.9.6-1.1.6-2.5-.2-3.4z', F),
    ],
    # Multibrush: mirror axis and two mirrored strokes
    'krita_tool_multihand': [
        p('M8 1.5v13', D),
        p('M5.6 2.6C2.6 4 6 7.4 3 11'),
        p('M10.4 2.6c3 1.4-.4 4.8 2.6 8.4'),
        '<circle style="%s" cx="3" cy="12" r="1.5"/>' % F,
        '<circle style="%s" cx="13" cy="12" r="1.5"/>' % F,
    ],
    # Dynamic brush: brush tip with motion lines
    'krita_tool_dyna': [
        p('M14.5 1.5 10.3 5.7'),
        p('M11 5l-2.1 2.1', S.replace('1.25', '2.2').replace('round;stroke-linejoin', 'butt;stroke-linejoin')),
        p('M8.4 7.6c-1.6.2-2.4 1.2-2.6 2.5-.2 1.2-1 2-2.2 2.3 2.2.4 4.2-.3 5-1.7.5-1 .5-2.3-.2-3.1z', F),
        p('M1.5 5h3.5M1 7.5h2.5M2 10h1.2'),
    ],
    # Calligraphy: pen nib with slit and breather hole
    'calligraphy': [
        p('M5.5 1.5h5l1.3 5.2L8 14.5 4.2 6.7z'),
        p('M8 8.6v5.4'),
        p('M8 7.6a.9.9 0 1 0 0-.01z', F),
    ],
    # Smart patch: bandage
    'krita_tool_smart_patch': [
        '<g transform="rotate(-45 8 8)">' +
        '<rect style="%s" x="1.2" y="5.2" width="13.6" height="5.6" rx="2.8"/>' % S +
        '<rect style="%s" x="5.6" y="5.2" width="4.8" height="5.6"/>' % T +
        '<path style="%s" d="M5.6 5.2v5.6M10.4 5.2v5.6"/>' % S +
        '</g>',
    ],
    # Gradient: frame with fading bars
    'krita_tool_gradient': [
        '<rect style="%s" x="2" y="2" width="12" height="12" rx="1.6"/>' % S,
        '<rect style="fill:{c};fill-opacity:0.9" x="3.4" y="3.4" width="2.4" height="9.2"/>',
        '<rect style="fill:{c};fill-opacity:0.55" x="5.8" y="3.4" width="2.4" height="9.2"/>',
        '<rect style="fill:{c};fill-opacity:0.25" x="8.2" y="3.4" width="2.4" height="9.2"/>',
    ],
    # Fill: tipped bucket, paint inside, a drop
    'krita_tool_color_fill': [
        p('M2.6 7.4 7.4 2.6l5 5-4.8 4.8z'),
        p('M3.6 8.4h7.8l-3.8 3.8z', T),
        p('M5 5C3.8 3.6 5.2 1.6 6.8 2.4'),
        p('M13.6 9.6s-1.6 2-1.6 3.1a1.6 1.6 0 0 0 3.2 0c0-1.1-1.6-3.1-1.6-3.1z', F),
    ],
    # Enclose and fill: dashed region with a drop inside
    'krita_tool_enclose_and_fill': [
        '<rect style="%s" x="1.6" y="1.6" width="12.8" height="12.8" rx="2.4"/>' % D,
        p('M8 4.8s-2.4 3-2.4 4.6a2.4 2.4 0 0 0 4.8 0c0-1.6-2.4-4.6-2.4-4.6z', T),
        p('M8 4.8s-2.4 3-2.4 4.6a2.4 2.4 0 0 0 4.8 0c0-1.6-2.4-4.6-2.4-4.6z'),
    ],
    # Lasso fill (Giga's own tool): tinted lasso loop with its rope
    'giga_tool_lasso_fill': [
        p('M8.6 1.6c3.2 0 5.8 1.7 5.8 4.5 0 2.8-2.8 4.7-6.1 4.7-1.1 0-2.1-.2-3-.6C3.3 9.5 1.6 8 1.6 6.1 1.6 3.5 4.9 1.6 8.6 1.6z', T),
        p('M8.6 1.6c3.2 0 5.8 1.7 5.8 4.5 0 2.8-2.8 4.7-6.1 4.7-1.1 0-2.1-.2-3-.6C3.3 9.5 1.6 8 1.6 6.1 1.6 3.5 4.9 1.6 8.6 1.6z'),
        p('M5.3 10.2c-.5.9-.4 1.8.4 2.2.9.4 1.5-.3 1.1-1-.4-.6-1.6-.3-2 .6-.4.9-.2 1.9.4 2.6'),
    ],
    # Colourize mask (lazy brush): two tinted regions with scribbles
    'krita_tool_lazybrush': [
        '<circle style="%s" cx="5.4" cy="10.6" r="3.6"/>' % T,
        '<circle style="%s" cx="5.4" cy="10.6" r="3.6"/>' % S,
        '<circle style="%s" cx="10.6" cy="5.4" r="3.6"/>' % S,
        p('M3.6 10.8c.8-.9 1.6.7 2.4-.2.5-.5 1-.3 1.2.2'),
        p('M8.8 5.6c.8-.9 1.6.7 2.4-.2.5-.5 1-.3 1.2.2'),
    ],
    # ---------- batch 2: select, move, transform, crop, sample ----------
    # Rectangular selection: dashed frame with solid corners
    'tool_rect_selection': [
        '<rect style="%s" x="2.2" y="3.2" width="11.6" height="9.6" rx=".8"/>' % D,
        p('M2.2 5.2v-2h2M11.8 3.2h2v2M13.8 10.8v2h-2M4.2 12.8h-2v-2'),
    ],
    # Elliptical selection: dashed ellipse, soft inside
    'tool_elliptical_selection': [
        '<ellipse style="%s" cx="8" cy="8" rx="6.2" ry="4.8"/>' % T.replace('0.35', '0.15'),
        '<ellipse style="%s" cx="8" cy="8" rx="6.2" ry="4.8"/>' % D,
    ],
    # Polygonal selection: dashed polygon with corner dots
    'tool_polygonal_selection': [
        p('M2.6 12.6 4.2 3l9.2 2.6-2.8 7.8z', D),
        '<circle style="%s" cx="2.6" cy="12.6" r="1.2"/>' % F,
        '<circle style="%s" cx="4.2" cy="3" r="1.2"/>' % F,
        '<circle style="%s" cx="13.4" cy="5.6" r="1.2"/>' % F,
        '<circle style="%s" cx="10.6" cy="13.4" r="1.2"/>' % F,
    ],
    # Freehand (lasso) selection: dashed loop with its rope
    'tool_outline_selection': [
        p('M8.6 1.6c3.2 0 5.8 1.7 5.8 4.5 0 2.8-2.8 4.7-6.1 4.7-1.1 0-2.1-.2-3-.6C3.3 9.5 1.6 8 1.6 6.1 1.6 3.5 4.9 1.6 8.6 1.6z', D),
        p('M5.3 10.2c-.5.9-.4 1.8.4 2.2.9.4 1.5-.3 1.1-1-.4-.6-1.6-.3-2 .6-.4.9-.2 1.9.4 2.6'),
    ],
    # Bezier (path) selection: dashed curved region, one node with its handle
    'tool_path_selection': [
        p('M2 11C2 5 6 2 10 3.5s4 6.5 1 8.5-9 3-9-1z', D),
        p('M5.5 2.2 12.5 6.2'),
        '<rect style="%s" x="7.6" y="2.8" width="2.8" height="2.8" rx=".4"/>' % F,
        '<circle style="%s" cx="5.5" cy="2.2" r="1"/>' % F,
        '<circle style="%s" cx="12.5" cy="6.2" r="1"/>' % F,
    ],
    # Contiguous selection (magic wand): stick and a four-point sparkle
    'tool_contiguous_selection': [
        p('M2 14 9.2 6.8'),
        p('M2 14l2.6-2.6', S.replace('1.25', '2.2')),
        p('M11.4 1.2l.75 2.25 2.25.75-2.25.75-.75 2.25-.75-2.25-2.25-.75 2.25-.75z', F),
        p('M14.6 8.2v1.6M13.8 9h1.6M6.4 2v1.6M5.6 2.8h1.6'),
    ],
    # Similar colour selection: four swatches, the two alike ones picked
    'tool_similar_selection': [
        '<rect style="%s" x="2" y="2" width="5" height="5" rx="1"/>' % F,
        '<rect style="%s" x="9" y="9" width="5" height="5" rx="1"/>' % F,
        '<rect style="%s" x="9" y="2" width="5" height="5" rx="1"/>' % S,
        '<rect style="%s" x="2" y="9" width="5" height="5" rx="1"/>' % S,
    ],
    # Magnetic selection: horseshoe magnet over a dashed edge
    'tool_magnetic_selection': [
        p('M3.6 1.8v4.4a4.4 4.4 0 0 0 8.8 0V1.8', S.replace('1.25', '2.4').replace('round;stroke-linejoin', 'butt;stroke-linejoin')),
        p('M2.4 1.4h2.4v1.6H2.4zM11.2 1.4h2.4v1.6h-2.4z', F),
        p('M1.5 14.2h13', D),
    ],
    # Move: four-way arrow
    'krita_tool_move': [
        p('M8 1.5v13M1.5 8h13'),
        p('M5.8 3.7 8 1.5l2.2 2.2M5.8 12.3 8 14.5l2.2-2.2M3.7 5.8 1.5 8l2.2 2.2M12.3 5.8 14.5 8l-2.2 2.2'),
    ],
    # Transform: tilted tinted shape inside a box with handles
    'krita_tool_transform': [
        '<rect style="%s" x="2.4" y="2.4" width="11.2" height="11.2"/>' % S.replace('1.25', '.9'),
        p('M5 10.8 6.4 4.6l5 .6-1.6 6.2z', T),
        p('M5 10.8 6.4 4.6l5 .6-1.6 6.2z'),
        p('M1.2 1.2h2.4v2.4H1.2zM12.4 1.2h2.4v2.4h-2.4zM12.4 12.4h2.4v2.4h-2.4zM1.2 12.4h2.4v2.4H1.2z', F),
    ],
    # Crop: two crossing corner brackets
    'tool_crop': [
        p('M4.4 1.2v10.4h10.4'),
        p('M1.2 4.4h10.4v10.4'),
        p('M4.4 4.4h7.2v7.2H4.4z', T.replace('0.35', '0.2')),
    ],
    # Colour sampler (eyedropper): bulb, collar, glass tube, a sampled drop
    'krita_tool_color_sampler': [
        p('M10.4 2.4a2.1 2.1 0 0 1 3.2 3.2l-1.6 1.6-3.2-3.2z', F),
        p('M7.6 3.8l4.6 4.6'),
        p('M9.1 6.9 3.6 12.4l-.4 1.4-.9.9M3.2 13.8l1.4-.4 5.5-5.5'),
        p('M3.6 12.4l1 1 3.8-3.8-1-1z', T),
    ],
    # Measure: two arms from a point and the angle arc
    'krita_tool_measure': [
        p('M2 13.5h12.5M2 13.5 11.6 2.6'),
        p('M7.2 13.5a5.2 5.2 0 0 0-1.7-3.9', D.replace('1.25', '1')),
        '<circle style="%s" cx="2" cy="13.5" r="1.3"/>' % F,
        '<circle style="%s" cx="14.5" cy="13.5" r="1.1"/>' % F,
        '<circle style="%s" cx="11.6" cy="2.6" r="1.1"/>' % F,
    ],
}

HEADER = ('<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" version="1.1" viewBox="0 0 16 16">\n'
          '  <!-- Giga Sketch tool icon "%s" (generated by giga-tools/make_tool_icons.py). '
          'SPDX-FileCopyrightText: 2026 The Giga Sketch contributors. SPDX-License-Identifier: GPL-3.0-or-later -->\n')

def main():
    os.makedirs(OUT, exist_ok=True)
    files = []
    for name, parts in sorted(ICONS.items()):
        for variant, color in COLORS.items():
            body = '\n'.join('  ' + part.replace('{c}', color) for part in parts)
            fname = '%s_%s.svg' % (variant, name)
            with open(os.path.join(OUT, fname), 'w') as fh:
                fh.write(HEADER % name + body + '\n</svg>\n')
            files.append(fname)
    with open(os.path.join(OUT, 'giga-icons.qrc'), 'w') as fh:
        fh.write('<!--\n  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors\n'
                 '  SPDX-License-Identifier: GPL-3.0-or-later\n-->\n<RCC>\n    <qresource prefix="/giga-icons">\n')
        for f in files:
            fh.write('        <file>%s</file>\n' % f)
        fh.write('    </qresource>\n</RCC>\n')
    print('wrote %d icons (%d files) to %s' % (len(ICONS), len(files), os.path.normpath(OUT)))

if __name__ == '__main__':
    main()
