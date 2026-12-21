#!/usr/bin/env bash
# Run in a disposable display: xvfb-run -a bash desktop/tests/x11.sh /path/to/sticky-notes
set -euo pipefail
app=${1:-sticky-notes}
export XDG_DATA_HOME="$(mktemp -d)" XDG_RUNTIME_DIR="$(mktemp -d)" QT_QPA_PLATFORM=xcb
data=$XDG_DATA_HOME/sticky-notes/notes.json
openbox > "$XDG_DATA_HOME/openbox.log" 2>&1 &
wm=$!
trap 'kill "$wm" 2>/dev/null || true' EXIT
sleep 0.5

wait_for_windows() {
    for _ in {1..80}; do
        if [[ "$(xdotool search --onlyvisible --all --pid "$pid" --class sticky-notes 2>/dev/null | wc -l)" -eq "$1" ]]; then
            return
        fi
        sleep 0.1
    done
    echo "Expected $1 visible notes" >&2
    return 1
}

"$app" &
pid=$!
wait_for_windows 1
sleep 0.3
xdotool type --delay 20 'first-note'
"$app" --new
wait_for_windows 2
sleep 0.3
xdotool type --delay 20 'second-note'
xdotool key ctrl+shift+p
sleep 0.6
xdotool key ctrl+q
wait "$pid"
grep -Fq '"plainText":"first-note"' "$data"
grep -Fq '"plainText":"second-note"' "$data"
grep -Fq '"isAlwaysOnTop":true' "$data"

"$app" &
pid=$!
wait_for_windows 2
sleep 0.3
xdotool type --delay 20 'reopened'
xdotool key ctrl+q
wait "$pid"
grep -Fq 'notereopened' "$data"
echo 'X11 passed: second launch, typing, pinning, save, exit and restore.'
