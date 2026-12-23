#!/bin/bash
# Builds, runs a scripted capture and prints the interesting log lines.
# usage: tools/test.sh <name> <seconds,seconds,...> [input script] ; NOBUILD=1 skips the build, SLOT=n runs in
# out/sweep/n beside others, RENDERER=d3d11|vulkan (with SLOT) picks the renderer, KEYS=s:vk,... presses window keys
cd "$(dirname "$0")/.." || exit 1
if [ -z "$NOBUILD" ]; then
  MSYS_NO_PATHCONV=1 cmd /c "tools\\build.bat -j 14" > analysis/build.log 2>&1
  tail -1 analysis/build.log | grep -q "BUILD OK" || { grep -n -A4 "error" analysis/build.log | head -40; exit 1; }
fi
O=out/build/release; args=(-At "$2" -Name "$1" -Verbose2); [ -n "$3" ] && args+=(-Script "$3"); [ -n "$KEYS" ] && args+=(-Keys "$KEYS")
[ -n "$SLOT" ] && args+=(-Slot "$SLOT") && O=out/sweep/$SLOT; [ -n "$RENDERER" ] && args+=(-Renderer "$RENDERER")
[ -n "$SIZE" ] && args+=(-Size "$SIZE")
powershell -NoProfile -ExecutionPolicy Bypass -File tools/capture.ps1 "${args[@]}" | grep -v saved
python -P tools/sheet.py "$1" "$2"
L=$(ls -t $O/logs/*.log | head -1); cp "$L" "analysis/$1.log"
# crashes and warnings only: an F3 capture writes every thread's registers and stack as errors
grep -E "\[(warn|error)\]" "$L" | grep -v "esp\|kernel import\|  eax" | cut -c1-200 | tail -"${LINES_OUT:-20}"
ls $O/CrashDumps 2>/dev/null; true
