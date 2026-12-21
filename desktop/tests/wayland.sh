#!/usr/bin/env bash
# Run inside a disposable test environment with Weston and the Qt Wayland plugin.
set -euo pipefail
app=${1:-sticky-notes}
export XDG_RUNTIME_DIR="$(mktemp -d)" XDG_DATA_HOME="$(mktemp -d)"
export WAYLAND_DISPLAY=sticky-test QT_QPA_PLATFORM=wayland
weston --backend=headless-backend.so --socket="$WAYLAND_DISPLAY" --idle-time=0 > "$XDG_RUNTIME_DIR/weston.log" 2>&1 &
wm=$!
trap 'kill "$wm" 2>/dev/null || true' EXIT
for _ in {1..80}; do
    [[ -S "$XDG_RUNTIME_DIR/$WAYLAND_DISPLAY" ]] && break
    sleep 0.1
done
"$app" &
pid=$!
trap 'kill "$pid" "$wm" 2>/dev/null || true' EXIT
sleep 1.5
"$app" --new
sleep 1
kill -0 "$pid"
count=$(grep -o '"plainText"' "$XDG_DATA_HOME/sticky-notes/notes.json" | wc -l)
[[ "$count" -eq 2 ]]
echo 'Wayland passed: startup, second launch and autosave.'
