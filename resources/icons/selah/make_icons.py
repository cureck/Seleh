#!/usr/bin/env python3
"""
Selah icon set generator.

Builds the monochrome line icons that replace the QLC+ icon artwork in the
QML user interface, and the resource file (selahicons.qrc) that maps every
icon alias used by the QML code either to a Selah icon or, when none has been
drawn yet, to the original QLC+ file in ../svg.

Most glyphs come from Tabler Icons (MIT licence, https://tabler.io/icons);
the lighting-specific ones are drawn here on the same 24 px grid with the same
2 px round stroke.

Usage:
    npm pack @tabler/icons && tar xzf tabler-icons-*.tgz
    python3 make_icons.py /path/to/package/icons/outline
"""
import os, re, sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
ORIG = os.path.join(HERE, "..", "svg")

FG = "#D5DBE4"      # neutral glyph colour
GO = "#6FE3A1"      # add / create
STOP = "#FF6B6B"    # stop / destructive
WARM = "#FFB27A"    # the Selah accent: live, current, favourite
COOL = "#6E9BFF"    # markers on top of content

# alias -> (tabler icon name, colour)
TABLER = {
    "2dview": ("artboard", FG), "3dpoint": ("focus-centered", FG), "3dview": ("cube", FG),
    "add": ("plus", GO),
    "algo-flat": ("minus", FG), "algo-linear": ("trending-up", FG), "algo-saw": ("wave-saw-tool", FG),
    "algo-sine": ("wave-sine", FG), "algo-square": ("wave-square", FG),
    "align-bottom": ("layout-align-bottom", FG), "align-left": ("layout-align-left", FG),
    "align-right": ("layout-align-right", FG), "align-top": ("layout-align-top", FG),
    "animation": ("keyframes", FG),
    "artnetplugin": ("network", FG), "e131plugin": ("network", FG), "oscplugin": ("network", FG),
    "dmxusbplugin": ("usb", FG), "hidplugin": ("device-gamepad", FG), "midiplugin": ("piano", FG),
    "olaplugin": ("plug", FG),
    "audio": ("music", FG), "audiocard": ("device-speaker", FG), "audiotriggers": ("chart-bar", FG),
    "autostart": ("power", WARM),
    "back": ("arrow-left", FG), "forward": ("arrow-right", FG),
    "blackout": ("bulb-off", FG),
    "button": ("square-rounded", FG), "buttonmatrix": ("layout-grid", FG),
    "chaser": ("arrow-iteration", FG), "clock": ("clock", FG), "collection": ("stack-2", FG),
    "color": ("palette", FG), "palette": ("color-swatch", FG),
    "configure": ("settings", FG), "cuelist": ("list-numbers", FG),
    "dimmer": ("brightness-half", FG), "diptool": ("toggle-right", FG),
    "distribute-x": ("layout-distribute-vertical", FG), "distribute-y": ("layout-distribute-horizontal", FG),
    "dmxdump": ("capture", FG), "dmxview": ("table", FG),
    "edit": ("pencil", FG),
    "virtualconsole": ("layout-dashboard", FG), "simpledesk": ("adjustments", FG),
    "showmanager": ("timeline", FG), "inputoutput": ("transfer", FG),
    "effect": ("sparkles", FG), "efx": ("infinity", FG),
    "fan": ("propeller", FG), "fanning": ("stairs", FG),
    "filenew": ("file-plus", FG), "fileopen": ("folder-open", FG), "filesave": ("device-floppy", FG),
    "filesaveas": ("file-pencil", FG), "fixture-editor": ("tools", FG),
    "flash": ("bolt", FG), "flower": ("flower", FG), "folder": ("folder", FG),
    "frame": ("container", FG), "functions": ("function", FG),
    "grid": ("grid-4x4", FG), "group": ("box-multiple", FG),
    "hazer": ("mist", FG), "smoke": ("cloud-fog", FG),
    "import": ("file-import", FG), "intensity": ("sun", FG),
    "keybinding": ("keyboard", FG), "label": ("typography", FG),
    "layout-ltr": ("arrow-right", FG), "layout-rtl": ("arrow-left", FG),
    "layout-ttb": ("arrow-down", FG), "layout-btt": ("arrow-up", FG),
    "layout-ftb": ("arrow-down-left", FG), "layout-btf": ("arrow-up-right", FG),
    "layout-xcenter": ("arrows-horizontal", FG), "layout-ycenter": ("arrows-vertical", FG),
    "layout-zcenter": ("arrows-diagonal", FG),
    "lock": ("lock", FG), "unlock": ("lock-open", FG), "loop": ("repeat", FG),
    "multiple": ("squares", FG), "network": ("topology-star-3", FG),
    "other": ("dots-circle-horizontal", FG),
    "pan": ("arrows-horizontal", FG), "tilt": ("arrows-vertical", FG), "position": ("arrows-move", FG),
    "prism": ("prism", FG),
    "redo": ("arrow-forward-up", FG), "undo": ("arrow-back-up", FG),
    "remap": ("replace", FG), "rename": ("cursor-text", FG), "resize": ("arrows-maximize", FG),
    "rgbmatrix": ("grid-dots", FG), "scene": ("bulb", FG), "script": ("code", FG),
    "search": ("search", FG), "selectall": ("select-all", FG), "uncheck": ("deselect", FG),
    "sequence": ("list-details", FG), "shutter": ("aperture", FG), "sliders": ("adjustments", FG),
    "soloframe": ("square-number-1", FG), "speed": ("gauge", FG), "star": ("star", WARM),
    "uniview": ("layout-grid", FG), "video": ("video", FG),
}

def el(tag, **kw):
    return "<%s %s/>" % (tag, " ".join('%s="%s"' % (k.replace("_", "-"), v) for k, v in kw.items()))

# alias -> (colour, [svg elements]) drawn for Selah on the 24 px grid
CUSTOM = {
    # a par can pointing down, three beams
    "fixture": (FG, [el("path", d="M8 4h8v7a4 4 0 0 1 -8 0z"), el("path", d="M5 7h3M16 7h3"),
                     el("path", d="M7.5 17.5l-1.5 3M12 18.5v3M16.5 17.5l1.5 3")]),
    "editor": (FG, [el("path", d="M8 4h8v7a4 4 0 0 1 -8 0z"), el("path", d="M5 7h3M16 7h3"),
                    el("path", d="M7.5 17.5l-1.5 3M12 18.5v3M16.5 17.5l1.5 3")]),
    # base, yoke and head
    "movinghead": (FG, [el("path", d="M8 21h8M10 21v-3h4v3"),
                        el("path", d="M5.5 8v8a2 2 0 0 0 2 2h9a2 2 0 0 0 2 -2v-8"),
                        el("circle", cx=12, cy=9, r=4)]),
    "scanner": (FG, [el("rect", x=3, y=9, width=11, height=7, rx=1.5), el("path", d="M14 12.5h2.5"),
                     el("path", d="M17 6l4 5"), el("path", d="M19.5 12v7.5")]),
    "laser": (FG, [el("rect", x=3, y=15, width=6, height=5, rx=1),
                   el("path", d="M9 18l12 -2M9 16.5l11 -7M8 15l8 -11")]),
    "strobe": (FG, [el("rect", x=4, y=10, width=16, height=9, rx=1.5), el("path", d="M8 14.5h8"),
                    el("path", d="M7 5.5l1 1.5M12 4v2.5M17 5.5l-1 1.5")]),
    "ledbar_pixels": (FG, [el("rect", x=2.5, y=9, width=19, height=6, rx=1.5),
                           el("path", d="M7 12h.01M12 12h.01M17 12h.01")]),
    "ledbar_beams": (FG, [el("rect", x=2.5, y=5, width=19, height=5, rx=1.5),
                          el("path", d="M6 13.5l-1 5.5M12 13.5v5.5M18 13.5l1 5.5")]),
    "gobo": (FG, [el("circle", cx=12, cy=12, r=9), el("path", d="M12 7.5l4 7h-8z")]),
    "beam": (FG, [el("path", d="M12 4l-7 13.5M12 4l7 13.5"), el("path", d="M5 17.5a7 2.5 0 0 0 14 0")]),
    "knob": (FG, [el("circle", cx=12, cy=11.5, r=7.5), el("circle", cx=8.6, cy=8.6, r=1.2, fill=FG),
                  el("path", d="M5 21h.01M19 21h.01")]),
    "slider": (FG, [el("path", d="M12 3v5M12 14v7"), el("rect", x=8, y=8, width=8, height=6, rx=1.5)]),
    "xypad": (FG, [el("rect", x=3, y=3, width=18, height=18, rx=2), el("path", d="M3 15h18M9 3v18"),
                   el("circle", cx=9, cy=15, r=2, fill=FG)]),
    "stopall": (STOP, [el("path", d="M8.5 3h7l5.5 5.5v7l-5.5 5.5h-7l-5.5 -5.5v-7z"),
                       el("rect", x=9, y=9, width=6, height=6, rx=1, fill=STOP)]),
    "colorwheel": (FG, [el("path", d="M12 4a8 8 0 0 1 6.93 12", stroke="#FF6B6B", stroke_width=3, stroke_linecap="butt"),
                        el("path", d="M18.93 16a8 8 0 0 1 -13.86 0", stroke="#6FE3A1", stroke_width=3, stroke_linecap="butt"),
                        el("path", d="M5.07 16a8 8 0 0 1 6.93 -12", stroke="#6E9BFF", stroke_width=3, stroke_linecap="butt")]),
}

# plain colour chips: the channel colours must stay literal
CHIPS = {"amber": "#FF7E00", "blue": "#0000FF", "cyan": "#00FFFF", "green": "#00FF00", "indigo": "#4B0082",
         "lime": "#ADFF2F", "magenta": "#FF00FF", "red": "#FF0000", "uv": "#9400D3", "white": "#FFFFFF",
         "yellow": "#FFFF00"}

# the application mark: the QML code asks for "qlcplus.svg"
LOGO = {"qlcplus": "selah.svg"}

HEAD = ('<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" '
        'stroke="%s" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">')

def write(name, body):
    with open(os.path.join(HERE, name + ".svg"), "w") as f:
        f.write(body + "\n")

def from_tabler(src_dir, icon, colour):
    root = ET.parse(os.path.join(src_dir, icon + ".svg")).getroot()
    parts = []
    for child in root:
        tag = child.tag.split("}")[1]
        attrs = dict(child.attrib)
        if attrs.get("stroke") == "none":
            continue
        parts.append("<%s %s/>" % (tag, " ".join('%s="%s"' % kv for kv in attrs.items())))
    return (HEAD % colour) + "".join(parts) + "</svg>"

def main():
    made = set()
    if len(sys.argv) > 1:
        src = sys.argv[1]
        for alias, (icon, colour) in sorted(TABLER.items()):
            write(alias, from_tabler(src, icon, colour)); made.add(alias)
    else:
        made |= {a for a in TABLER if os.path.exists(os.path.join(HERE, a + ".svg"))}
    for alias, (colour, parts) in CUSTOM.items():
        write(alias, (HEAD % colour) + "".join(parts) + "</svg>"); made.add(alias)
    for alias, colour in CHIPS.items():
        write(alias, '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24">'
                     '<rect x="2" y="2" width="20" height="20" rx="5" fill="%s"/></svg>' % colour); made.add(alias)
    # the number field arrow is drawn twice as wide as high
    write("arrow-up", '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="12" viewBox="0 0 24 12" fill="none" '
                      'stroke="%s" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">'
                      '<path d="M7 9l5 -5l5 5"/></svg>' % FG); made.add("arrow-up")
    # corner marker on Virtual Console widgets
    write("arrow-corner", '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24">'
                          '<path d="M24 3v21h-21z" fill="%s"/></svg>' % COOL); made.add("arrow-corner")
    made |= {f[:-4] for f in os.listdir(HERE) if f.endswith(".svg")}   # hand-made files (logo, ...)

    # resource file: every alias of the original set, pointing at the Selah icon when there is one
    aliases = re.findall(r'alias="([^"]+)"', open(os.path.join(ORIG, "svgicons.qrc")).read())
    lines = ["<RCC>", '  <qresource prefix="/">']
    for a in aliases:
        stem = a[:-4]
        if stem in LOGO:
            path = LOGO[stem]
        else:
            path = (stem + ".svg") if stem in made else ("../svg/" + stem + ".svg")
        lines.append('    <file alias="%s">%s</file>' % (a, path))
    extra = sorted(m for m in made if (m + ".svg") not in aliases)
    for m in extra:
        lines.append('    <file alias="%s.svg">%s.svg</file>' % (m, m))
    lines += ["  </qresource>", "</RCC>"]
    with open(os.path.join(HERE, "selahicons.qrc"), "w") as f:
        f.write("\n".join(lines) + "\n")
    kept = [a[:-4] for a in aliases if a[:-4] not in made and a[:-4] not in LOGO]
    print("selah icons: %d, original icons kept: %d (%s)" % (len(made), len(kept), ", ".join(kept)))

if __name__ == "__main__":
    main()
