# Selah Console (macOS)

A second icon for the Dock. It opens Selah with the editor hidden (console
only) and full screen, on the show picked the first time it runs.

It is a small script in an application bundle. It starts Selah with two
switches, `-k` (console only) and `-f` (full screen), and changes nothing in
Selah or in the show. The show's path is kept with
`defaults write io.github.cureck.selah.console show <path>`.

- Selah must be in `/Applications` (or `~/Applications`).
- To pick another show: open Selah Console while Selah is running and choose
  "Pick another show", or run `defaults delete io.github.cureck.selah.console show`.
- The build job checks the bundle (`plutil -lint`, `bash -n`), signs it ad hoc
  and stores it as `Selah-Console-<revision>.zip` next to the disk image.

Licensed under the Apache License, Version 2.0, like the rest of the Selah
additions.
