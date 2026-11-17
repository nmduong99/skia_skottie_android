# Font fixture

`NotoSerif-Regular.ttf` is Noto Serif Regular, version 2.004, SIL Open Font License 1.1
(`OFL.txt`). It was copied unchanged from the Debian/Ubuntu package `fonts-noto-core`
20201225-2 and is used only by the acceptance checks.

SHA-256: `9d7583b7dc9e812afd32a14280c5cac3160012efe50c8d08938f4fea266ff67f`

The foundation's demo reads `/system/fonts/NotoSerif-Regular.ttf` from the phone. That file can
be a different version of the same family, so glyph outlines and metrics on a device may differ
slightly from what the tool draws with this fixture.
