# Selah

Selah is a lighting control application built on
[Q Light Controller Plus](https://www.qlcplus.org) (QLC+) 5. It keeps the QLC+
engine, plugins, fixture library and project format, and changes the name and
the look of the QML user interface.

QLC+ is Copyright (c) Massimo Callegari, Heikki Junnila and contributors, and is
licensed under the Apache License 2.0 (see `COPYING`). Selah is distributed under
the same licence. Files changed for Selah carry a "Modified for Selah" or
"Selah:" note.

## What is different from QLC+ 5

| Area | Change | Where |
| --- | --- | --- |
| Name | The application is called Selah (window title, About box, Mac bundle) | `variables.cmake`, `platforms/macos/Info.plist.qmlui` |
| Palette and shape | New default colours, flat toolbars, rounded controls | `qmlui/qml/UISettings.qml` |
| Typeface | Selah Sans (a modified Instrument Sans, tabular figures) for the interface | `resources/fonts/` |
| Icons | Line icon set that replaces the QLC+ artwork | `resources/icons/selah/` |
| Shared controls | Navigation, buttons, menus, fields, dialogs restyled | `qmlui/qml/*.qml`, `qmlui/qml/popup/CustomPopupDialog.qml` |
| Theme file | User theme is saved as `selahUiStyle.json`, so a QLC+ 5 theme on the same computer is not picked up | `qmlui/uimanager.cpp` |
| Builds | Mac build pipeline for this repository; the upstream matrix is skipped here | `.github/workflows/selah.yml`, `build.yml` |

Not changed: the project format (`.qxw` files open in both applications), fixture
definitions, input/output plugins, the user data folder (shared with QLC+ 5, so
custom fixtures are found by both) and the QLC+ 4 interface in `ui/`.

Roboto Condensed stays bundled because Virtual Console widgets saved in projects
refer to it by name.

## Colour roles

- Cool blue (`highlight`): hover, focus, selected rows, primary buttons.
- Warm amber (`accent`, `selection`, toolbar marks): what is current or live.
  The colour is a nod to the bastard amber gel.
- Surfaces are neutral graphite so fixture and channel colours read true.

## Icons

`resources/icons/selah/make_icons.py` generates the icon files and
`selahicons.qrc`. The resource file lists every alias of the original
`svgicons.qrc`; an alias points at a Selah icon when one exists and at the
original QLC+ file otherwise. Most glyphs come from Tabler Icons (MIT licence);
lighting-specific ones are drawn in the script. To change the set:

    npm pack @tabler/icons && tar xzf tabler-icons-*.tgz
    python3 resources/icons/selah/make_icons.py package/icons/outline

Run the script again after QLC+ adds icons to `svgicons.qrc`.

## Building

Selah builds exactly like QLC+ 5:

    cmake -S . -B build -Dqmlui=ON
    cmake --build build

On every push to a `selah/*` branch, GitHub builds a Mac disk image
(`Selah_macOS.dmg`) and attaches it to the workflow run as an artifact. Without
Apple Developer ID secrets the app is ad-hoc signed, and macOS asks for a
one-time approval before it opens.

## Keeping up with QLC+

    git remote add upstream https://github.com/mcallegari/qlcplus.git
    git fetch upstream
    git merge upstream/master

Conflicts are most likely in `qmlui/qml/UISettings.qml` and the restyled shared
controls.

## Licences of added material

- Selah Sans: SIL Open Font License 1.1 (`resources/fonts/OFL-SelahSans.txt`).
- Tabler Icons: MIT (`resources/icons/selah/LICENSE-tabler-icons.txt`).
