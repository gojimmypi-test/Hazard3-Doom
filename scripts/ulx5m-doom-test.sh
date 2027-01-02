#!/bin/bash
# -----------------------------------------------------------------------------
# File:        ulx5m-doom-test.sh
# Path:        scripts/ulx5m-doom-test.sh
#
# Project:     Hazard3-Doom
# Purpose:     test doom loader for ULX5M
#
# Copyright (c) 2026 gojimmypi
#
# Licensed under the Apache License, Version 2.0.
#
# SPDX-License-Identifier: Apache-2.0
#
# This software is provided under the terms of the applicable license.
# See LICENSES/Apache-2.0.txt for the complete license terms.
# See LICENSING.md for project licensing policy and scope.
# -----------------------------------------------------------------------------
set -euo pipefail
# Run from the repository root, regardless of the invocation directory.
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

TEST=${1:-headless-only}
case "$TEST" in
  headless-only|headless-stack|headless-guard) ;;
  *) echo "Usage: $0 [headless-only|headless-stack|headless-guard]" >&2; exit 2 ;;
esac

MODE=${2:-build}
[[ "$MODE" == build || "$MODE" == reuse ]] || exit 2
BUILD="$PWD/build/ulx5m-gs/doom-image-$TEST"
IMG="$BUILD/hazard3-doom.h3img"
D="build/ulx5m-reset-tests/$TEST-$(date -u +%Y%m%dT%H%M%SZ)-$$"
PORT=${PORT:-COM10}
PY=/mnt/c/Windows/py.exe
WAD=wads/DOOM1.WAD
mkdir -p "$D"
# Require the operator to identify the actual SRAM-loaded artifact.
: "${TEST_BITSTREAM:?Set TEST_BITSTREAM to the SRAM-loaded bitstream path}"
: "${TEST_SEED:?Set TEST_SEED to its routed seed}"
sha256sum "$TEST_BITSTREAM" | tee "$D/bitstream.sha256"
printf 'Operator-reported loaded seed: %s\n' "$TEST_SEED" | tee "$D/seed.log"

# Refuse a mismatch between the experiment label and the working-tree assembly.
if git diff --quiet HEAD -- doom/doom_image_entry.S; then
  [[ "$TEST" != headless-stack ]] || { echo 'Stack changes absent; refusing mislabeled test.' >&2; exit 1; }
else
  [[ "$TEST" == headless-stack ]] || { echo 'Assembly differs from HEAD; refusing headless-only test.' >&2; exit 1; }
fi

[[ -f "$WAD" ]]

"$PY" -3 -c 'import serial'

printf '%s\n' 'Close PuTTY and ensure the resident monitor is at its prompt.'
read -r -p 'Type READY to build and upload: ' answer
[[ "$answer" == READY ]] || exit 1

WIN_WAD=$(wslpath -w "$PWD/$WAD")
status_check() {
  "$PY" -3 -u doom/ulx5m-monitor-status.py --port "$PORT" --wad "$WIN_WAD" \
    --status "$(wslpath -w "$PWD/$D/$1.log")" \
    --reuse "$(wslpath -w "$PWD/$D/reuse.txt")"
}
# The guard uses the bottom of the qualified monitor's 16 KiB BRAM stack.
# Refuse this experiment if the local monitor map does not prove that layout.
if [[ "$TEST" == headless-guard ]]; then
  MAP=${MONITOR_MAP:-build/ulx5m-gs/monitor/hazard3-boot-monitor.map}
  python3 - "$MAP" <<'PYMAP'
import pathlib, re, sys
text = pathlib.Path(sys.argv[1]).read_text()
def symbol(name):
    match = re.search(r"^\s*(0x[0-9a-fA-F]+)\s+" + name + r"\s*=", text, re.M)
    if not match:
        raise SystemExit("Missing monitor map symbol: " + name)
    return int(match.group(1), 16)
if symbol("__bss_end") > 0xc000 or symbol("__stack_top") != 0x10000:
    raise SystemExit("Monitor map does not match qualified stack layout")
print("Monitor map stack reservation: PASS (verify resident bitstream matches map)")
PYMAP
fi
status_check preflight
if [[ "$MODE" == build ]]; then
  GUARD=0
  [[ "$TEST" != headless-guard ]] || GUARD=1
  HAZARD3_ULX5M_STACK_DIAGNOSTIC="$GUARD" \
  HAZARD3_MEMORY_PROFILE=32m HAZARD3_DOOM_BUILD_DIR="$BUILD" \
    ./doom/build-doom-image.sh 2>&1 | tee "$D/build.log"
fi

python3 doom/upload-doom-image.py "$IMG" --validate-only 2>&1 | tee "$D/validate.log"

# Windows Python must receive Windows paths, not WSL absolute paths.
WIN_IMG=$(wslpath -w "$IMG")
WIN_WAD=$(wslpath -w "$PWD/$WAD")
"$PY" -3 -c 'import pathlib, sys; [pathlib.Path(p).stat() for p in sys.argv[1:]]' "$WIN_IMG" "$WIN_WAD"

sha256sum "$IMG" "$WAD" | tee "$D/sha256.log"

# Upload doom code
"$PY" -3 -u doom/upload-doom-image.py "$WIN_IMG" --port "$PORT" --baud 115200 \
  2>&1 | tee "$D/upload-doom-image.log" || {
    echo 'Upload failed. Target parser state unknown; do not send automatic commands.' >&2
    echo "Collect manual status at a confirmed monitor prompt before reset; logs: $D" >&2
    exit 1
  }
if [[ ${IMAGE_ONLY:-0} == 1 ]]; then
  status_check after-image
  echo "Image-only test complete; no WAD upload. Logs: $D"
  exit 0
fi

# Recheck after image upload; reuse only matching monitor metadata.
status_check after-image
if [[ $(tr -d '\r' < "$D/reuse.txt") != YES || ${FORCE_WAD:-0} == 1 ]]; then
# Upload WAD
"$PY" -3 -u doom/upload-wad.py "$WIN_WAD" --port "$PORT" --baud 115200 \
  --memory-profile 32m --name doom1.wad 2>&1 | tee "$D/upload-wad.log" || {
    echo "WAD upload failed; collect manual status at confirmed prompt. Logs: $D" >&2
    exit 1
  }

else
  echo 'Reusing matching resident IWAD (reported CRC, not fresh readback).'
fi
status_check final
[[ $(tr -d '\r' < "$D/reuse.txt") == YES ]] || { echo 'IWAD verification failed' >&2; exit 1; }
printf '\nUploads complete. Logs: %s\nReopen PuTTY, enter s, verify both CRCs, then enter j.\n' "$D"
