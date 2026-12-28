#!/usr/bin/env bash
# Checks what the game needs from the DLL: 32-bit, and the three XInput exports without decoration.
set -euo pipefail
dll=${1:-build/xinput9_1_0.dll}
info=$(i686-w64-mingw32-objdump -p "$dll")
grep -q 'file format pei-i386' <<<"$info" || { echo "not a 32-bit DLL" >&2; exit 1; }
for name in XInputGetState XInputSetState XInputGetCapabilities; do
  grep -qE "[[:space:]]$name\$" <<<"$info" || { echo "missing export: $name" >&2; exit 1; }
done
echo "ok: $dll"
