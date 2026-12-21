# Contributing

The main desktop target is in `desktop/`. Follow the [build instructions](README.md)
for your system. Use a separate build directory and leave generated binaries out of Git.

- `desktop/src/main.cpp` owns startup, the profile lock and local activation.
- `Notebook` manages windows, the tray and save scheduling.
- `NoteWindow` contains window controls, styles and rich-text editing.
- `NoteStore` manages persistence, recovery and legacy Swift import.

Keep persisted theme and color IDs stable. Add regression tests for storage
and window behavior in `desktop/tests/NotesTests.cpp`. Run the suite with
`ctest --test-dir build-qt -C Release --output-on-failure`.

On Debian 12, the integration tests run in temporary profiles on disposable displays.

```sh
sudo apt install xvfb xauth openbox xdotool weston fonts-dejavu-core qt6-wayland
timeout 45 xvfb-run -a bash desktop/tests/x11.sh ./build-linux/sticky-notes
timeout 45 bash desktop/tests/wayland.sh ./build-linux/sticky-notes
```

The [macOS Swift implementation](docs/macos-swift.md) has its own tests.
Run `swift test` on macOS when changing `Sources/`, `Tests/` or `Package.swift`.

For bugs, include the OS version, CPU architecture, build or commit, theme and
steps to reproduce. On Linux, include your desktop and session type (X11 or Wayland).
Use synthetic notes for screenshots and test fixtures.
