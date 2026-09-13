#!/bin/zsh
set -euo pipefail

PROJECT_DIR="${0:A:h}"
BUILD_DIR="$PROJECT_DIR/build"
BUILD_BIN="libtask_assistant_pi.dylib"
PLUGIN_DIR="$HOME/Library/Application Support/OpenCPN/Contents/PlugIns"
CONFIG_FILE="$HOME/Library/Preferences/opencpn/opencpn.ini"

cmake -S "$PROJECT_DIR" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR" --target task_assistant_pi --parallel 8

if [[ ! -f "$BUILD_DIR/$BUILD_BIN" ]]; then
    print -u2 "Nie znaleziono biblioteki: $BUILD_DIR/$BUILD_BIN"
    exit 1
fi

# Stop OpenCPN before replacing its plugin library.
killall OpenCPN 2>/dev/null || true
for attempt in {1..50}; do
    if ! pgrep -x OpenCPN >/dev/null; then
        break
    fi
    sleep 0.2
done
if pgrep -x OpenCPN >/dev/null; then
    print -u2 "OpenCPN nadal działa. Zamknij go przed wdrożeniem wtyczki."
    exit 1
fi
mkdir -p "$PLUGIN_DIR"
cp "$BUILD_DIR/$BUILD_BIN" "$PLUGIN_DIR/$BUILD_BIN"

# Enable the new filename before removing the old installation. OpenCPN stores
# bEnabled per library filename, so renaming the library loses its enabled state.
python3 "$PROJECT_DIR/src/utils/enable_opencpn_plugin.py" "$CONFIG_FILE"

# Migration from the previous plugin filename; avoid loading both copies.
if [[ -f "$PLUGIN_DIR/libdemo_pi.dylib" ]]; then
    rm "$PLUGIN_DIR/libdemo_pi.dylib"
fi

print "Zainstalowano Navigation Task Assistant."
open -a OpenCPN
