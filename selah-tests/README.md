# Selah self-tests

Selah can test itself. Started with `--selftest <script.json>`, it opens the
show it was given, plays the script (real touches and key presses on the
window), reads the signal that would leave for the lights, and exits with
code 0 when every step passed.

The "Selah self-tests" job in `.github/workflows/selah.yml` runs every script
in `scripts/` on Linux for each push. The macOS build waits for that job, so a
build that fails a test never becomes a disk image.

The same job also builds and runs the unit tests of the console widgets
(`qmlui/test`, from QLC+), which the macOS job compiles as part of its build.

## Running them

    selah-tests/run-all.sh  <path to qlcplus5>
    selah-tests/run-test.sh <path to qlcplus5> <show.qxw> <script.json> [Selah options]
    selah-tests/run-unit.sh <build folder>     (after: cmake --build <build folder> --target qmlui/test/all)

`run-test.sh` copies the show (and a `<show>.rigcheck.json` beside it) to a
scratch folder, starts Selah under `xvfb-run` at 1920 x 1080 and prints the
`[selftest]` lines. `KEEP=1` keeps the scratch folder (log, pictures, reports).
`NO_RIGCHECK=1` leaves the rig check questions behind, `RIG_AS=<name>` gives
them another name than the show's. `UPDATES="a.json b.json"` puts show updates
(from `updates/`) next to the show. `SELAH_BUILD_FEED=<file>` and
`SELAH_BUILD_TIME=<seconds>` give Selah a list of published builds (from
`feeds/`) and the age it should pretend to have.
A `<show>.guides.json` beside the show travels with it, and `SELAH_PRACTICE_IDLE_MS=<ms>`
shortens the ten minutes after which Practice ends by itself.
A `<show>.stagemap.json` beside the show travels with it too (`NO_STAGEMAP=1`
leaves it behind, `MAP_OPEN=1` marks it as open to everyone in the service screen).
`AUTOSAVE=1` leaves an autosave copy next to the show, as a session that did not
end properly would. `REUSE=<folder>` runs in that folder and leaves it behind; a
second run with the same folder opens the show as the first run left it.

The show in `shows/` is made for the tests. Do not put a real show in this
repository: run a real show the same way from a copy outside it.

## Writing a script

A script is a JSON object: `name`, `steps`, and optionally `settle` (pause
after each step, in ms) and `keepGoing` (do not stop at the first failure).
Each step has a `do` and may have `note`, `after` (ms to wait afterwards) and
`optional` (pass over it when it cannot be done).

| do | what it does |
| --- | --- |
| `note` | prints the note |
| `wait` | waits `ms` |
| `waitText` | waits until `text` is on screen (or gone, with `absent`); `timeout`; `contains` matches a part of a text |
| `tap` | a touch on `text`, a console widget by `caption` or `widget` id, an item by `object` name, or `x`,`y`; `fx`,`fy` pick the spot inside it, `button: "right"`, `nth`; `hold` keeps the finger down for that many ms |
| `randomTaps` | `count` taps anywhere in the window, the same ones on every run for the same `seed`: what a hand resting on the glass would do. The steps after it say what must not have happened |
| `drag` | a drag inside a target, `from` [fx, fy] `to` [fx, fy] |
| `key`, `type` | a key by name (`Space`, `Escape`, ...) or a text |
| `page`, `setPin`, `editMode` | go to a console page, set a page PIN, switch edit mode |
| `expectPage`, `expectText`, `expectObject`, `expectWindows`, `expectModified`, `expectFunction` | what the screen and the show should be like (`expectObject`: an item by `object` name is on screen, or `absent`) |
| `expectChannel`, `expectFixture` | a value on the signal: `universe` + `address`, or `fixture` + `channel`; `value` (with `tol`) or `min`/`max`; `timeout` for fades; `from` counts the value from a remembered picture |
| `expectHeld` | Practice: how many outputs of the show are held, `count` or at least `min` |
| `remember`, `expectSame` | take a picture of every channel of every universe under `name`, and later require the signal to be back to it; `only: "position,level"` compares just those kinds of channel (`position`, `level`, `colour`, `other`) |
| `expectFile` | a file next to the show (or in `folder` there): `name` (wildcards), `contains`, `lacks`, `absent`, `count`; with several matches the newest is read |
| `rememberFile`, `expectFileSame` | keep a file next to the show byte for byte, and later require it to be unchanged |
| `closeWindows`, `shot` | close extra windows; save a picture of the window |

A text matches an item's `text`, `label` or `entryText`. When the same text is
on screen more than once, the last one drawn (a dialog) is used.

Values on the signal are counted from 0: `fixture` is the fixture id,
`channel` the channel inside the fixture, `address` the address minus one.
