# Sticky Notes

Small, independent sticky notes for **Linux, Windows and macOS**. The desktop app
uses Qt 6 Widgets and C++17. It works offline and stores notes locally.

![Three notes on a Linux desktop](docs/linux.png)

## Linux

Install the matching Debian package from the directory containing the download.
On Debian 12 and 13, APT selects the Qt runtime dependencies.

```sh
sudo apt install "./sticky-notes_2.0.0_$(dpkg --print-architecture).deb"
sticky-notes
```

Launch **Sticky Notes** from the application menu, or run `sticky-notes --new`
to add a note to the running session. The launcher includes a **New note** action.
Use the menu on any note if the desktop has no system tray.

### Build a Debian package

From the repository root on Debian 12 or 13, run

```sh
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-qpa-plugins qt6-wayland dpkg-dev file desktop-file-utils
bash scripts/build-linux.sh
```

The script builds for the machine's architecture, runs the tests, validates the
desktop entry and writes a `.deb` to `build-linux/`. Run the app directly with
`./build-linux/sticky-notes`. The Linux CI builds separate amd64 and arm64 packages.

### Other Linux distributions

Install a C++17 compiler, CMake 3.21+, Ninja and Qt 6.2+ development packages
(Core, Widgets, Network and Test). Install the platform plugin for your session.

```sh
cmake -S . -B build-qt -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-qt --parallel 2
ctest --test-dir build-qt --output-on-failure
cmake --install build-qt --prefix "$HOME/.local"
```

The desktop entry uses `sticky-notes` from the launcher’s PATH. Include
`~/.local/bin` there for a per-user install.

On X11, the app remembers positions and moves notes back onto a visible screen
if a monitor is removed. On Wayland, drag notes by their header. The compositor
controls placement and may ignore requests to stay on top. The app restores sizes
and skips absolute positioning. See [Qt window positioning](https://doc.qt.io/qt-6/qwindow.html#setPosition).

## Windows

For a packaged build, extract the entire zip and launch `sticky-notes.exe`.
Keep its DLLs and plugin folders next to the executable.

For a source build, use a Visual Studio 2022 x64 developer PowerShell with
CMake and a matching Qt 6 MSVC desktop kit. Set `QTDIR` to that kit.

```powershell
cmake -S . -B build-qt -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$env:QTDIR"
cmake --build build-qt --config Release --parallel 2
$env:Path = "$env:QTDIR\bin;$env:Path"
ctest --test-dir build-qt -C Release --output-on-failure
cmake --install build-qt --config Release --prefix dist
windeployqt --release --no-translations --compiler-runtime dist/bin/sticky-notes.exe
Compress-Archive dist/bin/* sticky-notes-windows-x64.zip
```

See [Qt for Windows deployment](https://doc.qt.io/qt-6/windows-deployment.html).

## macOS

Open **Sticky Notes Qt.app** from the extracted download. Local packages are
ad-hoc signed. The CPU architecture and minimum macOS version depend on the Qt
kit and deployment target.

Build with Xcode command line tools and Qt 6. With Homebrew, use

```sh
brew install cmake ninja qtbase
export PATH="$(brew --prefix qtbase)/bin:$PATH"
cmake -S . -B build-qt -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build-qt --parallel 2
ctest --test-dir build-qt --output-on-failure
bash scripts/package-mac-qt.sh "build-qt/Sticky Notes Qt.app"
ditto -c -k --keepParent "build-qt/Sticky Notes Qt.app" sticky-notes-macos.zip
```

The packaging script expects a fresh build. It bundles the Cocoa platform
and macOS style plugins with [macdeployqt](https://doc.qt.io/qt-6/macos-deployment.html).

The [original Swift app](docs/macos-swift.md) remains available via
`swift run StickyNotes`. The Swift package and its release scripts are independent.

## Using the app

- Drag the header to move a note. Resize from the lower-right corner.
- Use **+** for a new note, the pin to keep it on top and **…** for colors,
  themes, formatting, import and app controls. Right-click the header for the same menu.
- **×** deletes a note. A confirmation appears for notes containing text.
  Closing through the window manager saves and exits the app.
- Use the tray menu, where supported, to open one note, show all or hide all.
- The app includes Portuguese and English labels, six colors and eight themes.
  Appearance and fonts vary by desktop. Pasted content uses plain text.

| Shortcut | Action |
| --- | --- |
| Ctrl+N | New note |
| Ctrl+B, Ctrl+I, Ctrl+U, Ctrl+T | Bold, italic, underline, strikethrough |
| Ctrl+Shift+P | Toggle pin |
| Ctrl+Shift+A | Show all notes |
| Ctrl+Shift+Backspace | Delete note |
| Ctrl+Q | Save and quit |

Use Command in place of Ctrl on macOS.

## Storage and migration

Autosave runs after 400 ms of inactivity and when the app loses focus or exits.
The app uses an atomic write and keeps a previous copy in `notes.json.bak`.
If the primary file fails to load, the app attempts backup recovery. If both
files are unreadable, it stops before writing. Only one instance owns each profile.

| System | Default Qt data file |
| --- | --- |
| Linux | `$XDG_DATA_HOME/sticky-notes/notes.json` or `~/.local/share/sticky-notes/notes.json` |
| Windows | `%LOCALAPPDATA%\sticky-notes\notes.json` |
| macOS | `~/Library/Application Support/sticky-notes/notes.json` |

To move from the Swift app, use **… → Import Swift notes** and select a copy of
`~/Library/Application Support/co.akari.stickynotes/notes.json`. The importer
reads plain text, theme, color and pin state, skips existing IDs and leaves the
source untouched. RTF formatting and original window positions are omitted.
This is a one-time copy with no synchronization. To move between Qt installations,
quit both apps and back up the destination before copying the Qt file.

## Development

See [CONTRIBUTING.md](CONTRIBUTING.md) and the
[desktop workflow](.github/workflows/desktop.yml). Source code is licensed
under [MIT](LICENSE). Qt and packaged dependencies retain their own licenses.
