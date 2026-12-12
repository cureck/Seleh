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
| Virtual Console | Widgets redrawn for touch: flat keys with a lit ring, wider faders, calmer frames, larger cue rows and a wide GO key; widgets without a colour of their own take Selah defaults | `qmlui/qml/virtualconsole/`, `qmlui/qml/QLCPlusFader.qml`, `qmlui/qml/ChaserWidget.qml`, `qmlui/virtualconsole/vcwidget.*` |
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

## Virtual Console on a touch screen

- A key shows a warm ring while its function runs (dimmer when something else
  started the function, red for a flash that overrides). The ring has a dark gap
  so it reads on a key of any colour.
- Keys darken and shrink slightly while held, and flash briefly when tapped.
- Text on a widget without a foreground colour of its own is picked light or
  dark to suit the widget colour.
- Frames: the expand/collapse button shows only while editing or on a collapsed
  frame, so a frame cannot be folded away by a stray touch. A solo frame is
  marked with a radio-button glyph in its header.
- Cue list: rows are taller, the running cue has a warm tint and marker, the
  transport grows with the widget height and "next cue" is a wide GO key.
- Widget defaults (used only when the project sets no colour or font): frames
  and cue lists `bgStrong`, keys and sliders `bgControl`, labels transparent,
  font Selah Sans.
- macOS has no built-in touch screen support: a touch monitor needs a driver
  such as Touch-Base UPDD and then acts as a one-finger mouse, which is what
  these widgets are sized for.
- Multi page frames show their pages as a row of tabs when there is room (arrows and the list otherwise)

## Cue lists: jump to a cue, and record the look on stage

A tap on a cue in a Virtual Console cue list arms it. The armed cue is marked
"Next" in the cool colour, and GO (or the Next Cue key or input) fires it, so
an operator can skip around a service. Without an armed cue the mark shows the
cue GO fires by default. Tap the armed cue again to let it go.

`<TapAction>` in the widget picks the behaviour: `0` (default) a tap arms the
cue and GO fires it; `1` a tap fires the cue at once; `2` a tap arms it and a
double tap fires it at once.

`<Record>1</Record>` adds three keys under the transport:

- **Update cue** stores the look on stage in the running cue. Only the channels
  the cue's scene already holds are written, from the values before the grand
  master.
- **New cue** copies the running cue's scene (its list of channels and its
  folder), fills it from the stage, and adds it after the running cue with the
  same timings. It becomes the next cue.
- **Clear** stops every lit toggle key and releases every fader override on the
  same console page. Cue lists keep running.

Both are refused while the cue plays below full intensity, so a dimmed cue is
not stored dimmed. A Label whose caption has `<br>` line breaks is set as a
note from the top left, for steps beside the keys.

## Group masters, the Store key and the position pad

**Group master.** A fader with `<SliderMode>GroupMaster</SliderMode>` scales the
channels listed under `<Level>` on their way out (`Universe::setChannelMaster`).
100% leaves them alone. It gives a master intensity to fixtures that have no
dimmer channel (RGB pars, cell battens). The scaling sits before the Grand
Master and is not part of the recorded look, and the fader's value is saved
with the project, so it also works as a standing limit.

**Store key.** A key with `<Action>Store</Action>` arms the store mode. The
next tap on a key that plays a scene asks for confirmation and then saves the
look on stage in that scene. Only the channels the scene already holds are
written, so a position key (pan and tilt only) stores positions and nothing
else.

**Position pad.**
- A pad shows where it was left but moves nothing until it is touched.
- Picking fixtures with a fixture preset does not move them; the next touch does.
- A touch puts the pad on top of functions started since, so it always answers.
- The pad holds what it moved until the X in its corner gives it back to the
  functions underneath (position keys, the base look).

**Keys and parents.** A solo frame no longer stops a function that was started
by its parent (the start-up collection, a cue list). A "home" scene in the
start-up collection therefore stays underneath the other keys of its frame.

## OSC address map (first piece of the hub)

The OSC output can send each channel of a universe to its own OSC address, as a float
in a range of your choice. This is how Selah drives Resolume directly: Resolume listens
on its own address space (for example `/composition/layers/3/video/effects/transform/positionx`,
values 0 to 1 over the parameter's range), so nothing has to be mapped on the Resolume side.

The map lives in the show file, as plugin parameters of the universe's OSC output:

    <Universe Name="U11 Wall link (OSC to Resolume)" ID="10">
     <Output Plugin="OSC" UID="127.0.0.1" Name="127.0.0.1" Line="0">
      <PluginParameters outputIP="127.0.0.1" outputPort="7000"
                        map5="/composition/layers/8/video/effects/transform/scale;0;0.2;16cz"
                        map9="/composition/layers/7/video/effects/huerotate/effect/huerotate;0;1"/>
     </Output>
    </Universe>

- `map<channel>` (channels count from 1) = `address;low;high;flags`. Only the address is required;
  low and high default to 0 and 1
- Flags: `16` this channel is the coarse byte and the next one the fine byte; `c` the middle of the
  channel range (128, or 32768) lands exactly halfway between low and high; `z` a channel at zero
  rests at the middle value, so a universe that is all zeros sends the neutral value of every
  centred control
- A universe with at least one `map` entry sends only its mapped channels. Each is sent once when
  the output opens and then only when it changes
- Code: `plugins/osc` (`OSCController::setAddressMapEntry`, `mapValue`, `sendAddressMap`)
- Re-patching the output in the Input/Output panel drops the map: open the show file again

## Self-tests, the status line and the rig check

- Self-tests: `--selftest <script.json>` makes Selah play a script of touches and
  checks against the show it opened and exit with a pass or fail. The scripts and
  the test show are in `selah-tests/` (see its README). The build workflow runs
  them on Linux first; the macOS disk image is only built when they pass.
- Page PINs are safe to use: a wrong PIN leaves the page in view where it was, a
  cancelled PIN gives the highlight back to that page, and a locked page does not
  open in a window of its own. In a console-only start (`-k`) a right-click on a
  tab does nothing, and every page has its tab.
- Status line: the right end of the Virtual Console tab row says where the lights
  go ("Lights: ArtNet on 10.0.0.5, 10 universes", or "no output is set"), whether
  an OSC output is patched ("Wall link") and whether the show is saved.
- Rig check (Actions menu): Selah lights or moves something, asks one yes or no
  question about it, and saves the answers as "<show> rig check <date>.txt" next
  to the show. Levels fall back by themselves when a question is answered; every
  channel that would keep its last value (pan, tilt, shutters, colours set to
  "latest takes precedence") is put back where it stood.
  - With no questions of its own, a show is checked fixture group by fixture group.
  - A show brings its own questions in "<show name>.rigcheck.json" next to the
    show file: `{ "name": ..., "steps": [ ... ] }`. A step has `id`, `title`,
    `question`, `hint`, the report lines `yes` / `no` / `skip`, and optionally
    `if` (`{ "step": id, "answer": "no" }`), `endOn` (an answer that ends the
    check) and `do`:
    - `light`: one description or a list. `fixtures` (ids) and/or `group` (a
      fixture group's name); `intensity`, `colour` [r, g, b]; `pan`, `tilt`
      (values) or `panBy`, `tiltBy` (steps from where the light stands now);
      `alt` (values for the other end of a swing) with `period` in ms.
    - `functions`: ids of functions to run while the question is up.
    - `artnetOffset`: try another Art-Net universe numbering; `onNo` /
      `onYes` take the same key to undo or keep it.

## The safety net

- Tray: a strip at the bottom of every console page lists what has been taken over
  from the cue: faders that were moved (the ones that follow the stage until they
  are touched), pads that hold a position, and latched keys. A touch on a chip gives
  that one back; **Release all** gives everything back (pads and faders first, keys a
  moment later, so the stage settles on the looks underneath). A master that was
  turned down since the show was opened is shown as well, but is not released.
  The strip is always there, so nothing moves when it fills.
- **Undo** (in the tray) steps back the last touch: a key, a fader, a pad, GO or
  Release all. Touches less than 0.8 s apart count as one. Twenty steps are kept.
- Faders on the console move with the finger: a drag moves the fader by the length
  of the drag from where it stands, and a tap away from the handle does nothing.
- A page that is a little too large for the room it has (down to 85%) is drawn
  smaller, so that it sits above the tray without scrolling. Only the drawing is
  scaled; the layout in the show is not touched, and edit mode shows the true size.
- Saved at once: Update cue, New cue and Store write the changed looks into the show
  file the moment they are made, when the console was opened from the normal start
  or the page is locked with a PIN. Only those functions are written: layout, zoom
  and anything else that changed since the show was opened stay as they are in the
  file. The show from before goes to "Selah copies" ("... before save.qxw", the last
  20 are kept). The take-overs whose channels the stored look now holds are given
  back, a key filled by Store is switched on, and the tray shows "Saved" with an
  **Undo** for ten seconds. That Undo puts the file back byte for byte and the
  console where it was. No question is asked first. In a console-only start on a
  page without a PIN the keys work as before (a question, nothing written).
- A session that did not end properly leaves "<show>.autosave.qxw" next to the show.
  When the show is opened again the copy is moved to "Selah copies" ("... recovered.qxw").
  If it is newer than the show, the normal start offers to use it; the saved show is
  copied first ("... before recovery.qxw"). A console-only start asks nothing.

## The service screen

A console-only start (`-k`, the "Selah Console" icon) of a show in which pages
carry a PIN is the service screen: the screen for the people who run a service.

- Pages with a PIN are the keeper's pages. Their tabs are hidden; a **lock key**
  at the right of the tab row asks for the PIN on a number pad and brings them up.
  One PIN opens every page that carries it. The lock key locks again with one
  touch, and the console locks itself after fifteen minutes without a touch.
  Three wrong tries close the pad. The PIN guards against a slip of the finger;
  it is not a safe.
- Setup, for the keeper: **Actions > Service screen**. Choose the pages that stay
  open and type a PIN of four digits. The PINs are written into the show file at
  once and nothing else is (a copy goes to "Selah copies", "... before PIN.qxw").
  "Take the lock off" removes them again.
- The page PIN dialog of QLC+ uses the same number pad. Four digits are enough,
  no OK is needed, and a keyboard still works.
- Fit to the screen: a console-only start scales the part of a page that is in
  use to the window (up to double), so a page laid out for a smaller screen fills
  a larger one. The zoom keys are shown in the keeper's start only.
- Keys of dialogs are sized for a finger everywhere.
- A cue list can be given a service look. These are elements of the `CueList`
  in the show file (a show update can add them):
  - `<Cards>1</Cards>`: two cards above the list, **Now** (the cue on stage) and
    **Next** (the cue GO brings, also after a cue was touched to skip to it),
    with the cue's number, name and note.
  - `<Swatch Name="Key" Kind="Level">0,1,2</Swatch>` (any number of them): a
    swatch on each card, read from the cue itself for the fixtures with these
    ids. `Level` shows how bright, `Colour` shows the colour and how bright.
    A cue that does not hold these fixtures shows a dash.
  - `<FitRows>1</FitRows>`: the rows are sized so that every cue is on screen at
    once (within limits; a very long list scrolls as before).
  - `<HoldToStop>1</HoldToStop>`: the stop key has to be held for a second. A
    short touch says so and does nothing. The keyboard key for stop is unchanged.
- A label can sit behind a key: `<KeyText>Help</KeyText>` in a `Label` draws a
  key with that text, and the label's caption opens in a dialog when it is
  touched. Line breaks in the caption are kept.

## The stage map

The **Stage map** key in the tab row of the console lays the rig, seen from above,
over the page. It is for the moments a cue does not cover: bring one light up,
turn the band lights blue, aim the altar lights at the drums.

- Marks: one for each light, or for a few lights that belong together (the mark
  shows how many). A touch picks a mark, a second touch lets go of it. Where two
  marks lie under one finger, Selah asks which one is meant.
- Group keys above the map pick a whole group and nothing else; the same key
  again picks nothing.
- The panel on the right shows only what the picked lights can do:
  - **Level**: a bar that is dragged from where it stands (a touch never makes a
    light jump), and keys for off, 25, 50, 75 and full. A light without a dimmer
    of its own is dimmed through its colours. A closed shutter is opened.
  - **Colour** for lights that mix colours; **Warm / Neutral / Cool** for lights
    with a warm and a cool white.
  - **Beam**: narrower and wider, for lights with a zoom.
  - **Aim**: four keys that move a little from where the light points, and a key
    for each place stored in the show that the picked lights have a position for.
- Everything set here is a take-over. It sits on top of the running cue, is
  listed in the tray ("Stage map: Altar 1") and is given back by **Give back** in
  the panel, by a touch on its entry in the tray, or by **Release all**. The key in
  the tab row shows how many marks the map holds. Nothing is stored in the show,
  and Undo in the tray does not step back what the map did.
- In the service screen the map is behind the lock, unless the map of the show
  says `"open": true`.
- The map of a show is the file "<show name>.stagemap.json" next to it (a show
  update can bring it as a sidecar). A show without one gets a plain map: a row
  for each fixture group.

      { "open": false,
        "marks":    [ { "id": "a1", "label": "Altar 1", "fixtures": [21],
                        "x": 0.25, "y": 0.9, "shape": "mover" } ],
        "groups":   [ { "name": "Altar", "fixtures": [21, 22, 23, 24] } ],
        "targets":  [ { "function": 401, "name": "Drums" } ],
        "captions": [ { "text": "Audience", "x": 0.5, "y": 1.0 } ] }

  `x` and `y` run from 0 to 1 (left to right, back of the stage to the front).
  `shape` is `mover` (round), `bar` or `light`. A target is a scene of the show;
  its pan and tilt are used for the picked lights it holds. Lights, groups and
  scenes the show does not have are left off.

## Ask the console, and Practice

The **?** key in the tab row of the console opens four things. None of them
changes the show.

- **What does this do?** The next touches are questions: a key, a fader, a pad
  or a cue list is not operated but described, from what it is attached to in
  the show ("A touch switches "Altar wash" on (a look)", "It follows the cue
  until you move it", "15 cues, run from the top"). **Done asking** in the band
  at the top ends it.
- **Why is that light on?** The stage map opens to look, not to change: a touch
  on a mark says how bright the light is and what gives it that: the stage map,
  a fader that holds it, a key (by name and page), a cue of a cue list (by number
  and name), the look that comes up with the show, a colour effect; and whether
  blackout or the grand master are turning everything down. This works on the
  locked service screen too.
- **Show me how**: short guides in steps, made for the show at hand (they name
  its cue list, and appear only for what the show has: a lock, a stage map). A
  guide stays at the side while the console is used. A show can bring guides of
  its own in "<show name>.guides.json":
  `{ "guides": [ { "title": "...", "steps": ["...", "..."] } ] }`.
- **Practice**: after a question, every output of the show (the lights and the
  wall link) keeps sending the picture it had at that moment. Keys, faders, cues
  and the stage map can be tried; the screen shows what they would do, nothing
  reaches the stage, and nothing is stored (Update cue, New cue, Store and
  Save project say so, and no autosave copy is written). The key that starts
  it has to be held for a second. A band across the top says that Practice is on.
  - **End practice** puts the console back first: keys, faders, pads, cue lists
    and what the stage map held are as they were. Channels that keep the last
    value written to them (colours and beams a cue left behind, the aim of a
    mover) are written back. The outputs are let go when the signal is the held
    picture again, so the stage does not move. If that picture is never met
    again (Practice began in the middle of a fade), they are let go once the
    signal stands still, and after twenty seconds at the latest.
  - Left without a touch for ten minutes, Practice ends by itself in the same way.
  - Opening a show ends Practice.
  - It is not for a service: while it is on, cues do not reach the stage either.
    The question before it starts says so.

## Show updates and the "new build" notice

- Show updates: a change to a show can travel as a small script instead of a whole
  new show file. A script is a JSON file next to the show, named
  "<show name>.update<anything>.json" or "<any name>.showupdate.json". When the
  show is opened from the normal start, Selah says an update is ready; it is
  applied only when asked (also under Actions > Show update ready). A console-only
  start says nothing.
  - Before anything is written, the show is copied to the folder "Selah copies"
    next to it. The changed show is then opened again. If it does not open, or
    lights or looks have gone missing that the script did not announce, the copy
    is put back.
  - What has been applied is kept in "<show name>.updates.json"; the script moves
    to "Selah copies".
  - A script: `id`, `title`, `notes`, and
    - `vars` (a list, in order): `{ "name", "alloc": "function" | "widget" |
      "fixturegroup" }` for a free id, `{ "name", "find": path, "attr" }` for a
      value looked up in the show, `{ "name", "value" }`. Used as `${NAME}`.
    - `ops` (in order): `require` (`at`, with `count` or `min`/`max`, `message`),
      `insert` (`into`, `xml`, and `before` / `after` / `"at": "start"`),
      `replace` (`at`, `xml`), `remove` (`at`, `optional`), `set` (`at`, with
      `attr` + `value`, or `text`).
    - `check`: `{ "functions": [names that must be in the show afterwards] }`;
      `mayRemoveFunctions`, `mayRemoveFixtures`.
    - `sidecars`: files written next to the show, `{ "suffix": ".rigcheck.json",
      "content": { ... } }`.
  - Paths count from the top element: `Engine/Function[@ID="16"]`,
    `//Button[@Caption="Go"]` (any depth), `Engine/Fixture[ID="21"]` (a child
    element's text), `Step[2]` (position).
- New build notice: a build made by the workflow knows its revision and commit
  time. It reads the list of successful runs of the build workflow shortly after
  the start and every six hours, and shows "New build ready" in the status line
  and the Actions menu when a run is newer and its commit message starts with
  "Build <number>" (the builds meant to be handed out). It opens the page of that
  run when asked; the disk image is under "Artifacts" there. Nothing is ever
  downloaded or installed by Selah, a console-only start does not mention it,
  and "Skip this build" silences it for that build. A build made by hand does
  not look.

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
