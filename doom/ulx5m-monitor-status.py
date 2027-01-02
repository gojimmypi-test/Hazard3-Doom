#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
# Query the ULX5M resident monitor and determine whether its IWAD can be reused.
# Run only at the monitor prompt, not during Doom or a binary transfer.
import argparse
import pathlib
import re
import time
import zlib
import serial

p = argparse.ArgumentParser()
p.add_argument("--port", required=True)
p.add_argument("--wad", required=True, type=pathlib.Path)
p.add_argument("--status", required=True, type=pathlib.Path)
p.add_argument("--reuse", required=True, type=pathlib.Path)
a = p.parse_args()
# Fail closed: reuse is allowed only after a complete, healthy status response.
a.reuse.write_text("NO\n")
data = bytearray()
try:
    with serial.Serial(a.port, 115200, timeout=0.1, write_timeout=5) as port:
        # Clearing the host RX queue does not clear the FPGA command parser.
        port.reset_input_buffer()
        # Finish any pending SAO/I2C line before requesting status.
        if port.write(b"\r") != 1:
            raise SystemExit("Short synchronization write")
        end = time.monotonic() + 15
        while time.monotonic() < end:
            data.extend(port.read(512))
            if data.endswith(b"> "):
                break
        else:
            raise SystemExit(f"Monitor prompt synchronization failed; see {a.status}")
        # Keep synchronization output in the log, but validate only fresh status.
        sync_length = len(data)
        # The SAO parser recognizes status only as a complete one-character line.
        if port.write(b"s\r") != 2:
            raise SystemExit("Short status write")
        end = time.monotonic() + 15
        while time.monotonic() < end:
            data.extend(port.read(512))
            if b"doom_wad_crc_expected=" in data[sync_length:] and data.endswith(b"> "):
                break
        else:
            raise SystemExit(f"Monitor status handshake failed ({len(data)} bytes); see {a.status}")
finally:
    # Preserve raw responses even when synchronization or status retrieval fails.
    a.status.write_bytes(data)
    print(data.decode("ascii", errors="backslashreplace"), end="", flush=True)
s = data[sync_length:].decode("ascii", errors="replace")
# Verify board identity and basic health before permitting another upload.
if not all(x in s for x in ("fpga_id=0x554C354D", "build_match=YES", "external_memory_ready=YES", "unexpected_traps=0x00000000")):
    raise SystemExit("Monitor identity or health check failed")
# Compare the local IWAD against recorded monitor metadata.
# This is not a fresh CRC readback of SDRAM contents.
wad = a.wad.read_bytes()
crc = zlib.crc32(wad) & 0xffffffff
if ("doom_wad_loaded=YES" in s and
    re.search(r"doom_wad_name=doom1\.wad bytes=0x%08X\b" % len(wad), s, re.I) and
    re.search(r"doom_wad_crc_expected=0x%08X actual=0x%08X\b" % (crc, crc), s, re.I)):
    a.reuse.write_text("YES\n")
