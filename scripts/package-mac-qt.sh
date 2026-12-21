#!/usr/bin/env bash
# Pass a newly built, undeployed .app. Requires macdeployqt and qtpaths in PATH.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
app=${1:-"$root/build-qt/Sticky Notes Qt.app"}
plugins=$(qtpaths --query QT_INSTALL_PLUGINS)
dest="$app/Contents/PlugIns"
mkdir -p "$dest/platforms" "$dest/styles"
cp "$root/LICENSE" "$app/Contents/Resources/"
cp "$plugins/platforms/libqcocoa.dylib" "$dest/platforms/"
cp "$plugins/styles/libqmacstyle.dylib" "$dest/styles/"
printf '[Paths]\nPlugins = PlugIns\n' > "$app/Contents/Resources/qt.conf"
# The editor uses plain text and PNG. Avoid unrelated image codecs from the host.
macdeployqt "$app" -no-plugins -no-strip -codesign=- \
    -executable="$dest/platforms/libqcocoa.dylib" \
    -executable="$dest/styles/libqmacstyle.dylib"
codesign --verify --deep --strict "$app"
