#!/usr/bin/env python3
# -----------------------------------------------------------------------------
# File:        upload-wad.py
# Path:        doom/upload-wad.py
#
# Project:     Hazard3-Doom
# Purpose:     Upload a Doom IWAD over the Hazard3-Doom monitor serial protocol.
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

import argparse
import binascii
import pathlib
import struct
import sys
import time
from serial_payload import send_payload

WAD_PACKAGE_MAGIC = 0x31573348
WAD_HEADER_BYTES = 64
MEMORY_PROFILES = {
    "64m": (0x22C00000, 0x23C00000),
    "32m": (0x21000000, 0x21C00000),
}
READY_MARKER = b"H3W READY\r\n"
DATA_MARKER = b"H3W DATA\r\n"
OK_MARKER = b"H3W OK"
ERROR_MARKER = b"H3W ERROR"
VERSION_END_MARKER = b"\r\n> "
PROFILE_MARKERS = {
    "32m": b"memory_profile=32m",
    "64m": b"memory_profile=64m",
}


def import_serial():
    try:
        import serial
    except ImportError as error:
        raise RuntimeError(
            "pyserial required: python -m pip install pyserial") from error
    return serial


# Unlike pySerial flush(), this polling loop has an explicit deadline.
# A drained host queue does not establish target acceptance.
def drain(port, timeout=15.0):
    deadline = time.monotonic() + timeout
    while port.out_waiting:
        if time.monotonic() >= deadline:
            raise TimeoutError(f"serial drain stalled: {port.out_waiting} bytes pending")
        time.sleep(0.02)


# Reject short payload writes rather than silently advancing the byte count.
def write_checked(port, data):
    if port.write(data) != len(data):
        raise RuntimeError("short serial write")


# Accumulate fragmented serial responses and retain partial text on timeout.
def read_until_any(port, markers: tuple[bytes, ...], timeout_seconds: float) -> bytes:
    deadline = time.monotonic() + timeout_seconds
    received = bytearray()
    while time.monotonic() < deadline:
        chunk = port.read(256)
        if chunk:
            received.extend(chunk)
            if any(marker in received for marker in markers):
                return bytes(received)
        else:
            time.sleep(0.01)
    raise TimeoutError(f"timed out waiting for WAD loader response; received={bytes(received)!r}")


def detect_memory_profile(port) -> str:
    port.write(b"v")
    drain(port)
    try:
        response = read_until_any(port, (VERSION_END_MARKER,), 5.0)
    except TimeoutError as error:
        raise RuntimeError(
            "monitor did not complete the version response; rebuild/reload the "
            "current monitor or pass --memory-profile 32m/64m explicitly") from error
    for profile, marker in PROFILE_MARKERS.items():
        if marker in response:
            return profile
    raise RuntimeError(
        "monitor did not report memory_profile; rebuild/reload the current "
        "monitor or pass --memory-profile 32m/64m explicitly")


def validate_name(name: str) -> bytes:
    encoded = name.encode("ascii")
    if len(encoded) < 5 or len(encoded) >= 16:
        raise RuntimeError("WAD name must be 5-15 ASCII characters")
    if not name.lower().endswith(".wad"):
        raise RuntimeError("WAD name must end in .wad")
    allowed = set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")
    if any(character not in allowed for character in name):
        raise RuntimeError("WAD name may contain only letters, digits, '.', '_' and '-'")
    return encoded + bytes(16 - len(encoded))


def validate_iwad(wad: bytes, wad_base: int, wad_limit: int) -> tuple[int, int]:
    if len(wad) < 12:
        raise RuntimeError("file is shorter than a WAD header")
    if len(wad) > wad_limit - wad_base:
        reserved_mib = (wad_limit - wad_base) // (1024 * 1024)
        raise RuntimeError(
            f"IWAD exceeds the reserved {reserved_mib} MiB SDRAM region")
    identification, lump_count, directory_offset = struct.unpack_from("<4sII", wad, 0)
    if identification != b"IWAD":
        raise RuntimeError("this milestone requires an IWAD file")
    directory_bytes = lump_count * 16
    if lump_count == 0 or directory_offset > len(wad) or \
            directory_bytes > len(wad) - directory_offset:
        raise RuntimeError("IWAD directory is outside the file")
    for index in range(lump_count):
        entry_offset = directory_offset + index * 16
        file_position, lump_bytes = struct.unpack_from("<II", wad, entry_offset)
        if file_position > len(wad) or lump_bytes > len(wad) - file_position:
            raise RuntimeError(f"IWAD lump {index} is outside the file")
    return lump_count, directory_offset


def create_header(wad: bytes, name: bytes, wad_base: int) -> tuple[bytes, int]:
    crc = binascii.crc32(wad) & 0xFFFFFFFF
    header = struct.pack(
        "<8I16s4I",
        WAD_PACKAGE_MAGIC,
        WAD_HEADER_BYTES,
        1,
        1,
        wad_base,
        len(wad),
        crc,
        0,
        name,
        0,
        0,
        0,
        0,
    )
    if len(header) != WAD_HEADER_BYTES:
        raise RuntimeError("internal WAD header size error")
    return header, crc


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Upload an IWAD to the Hazard3 ECP5 SDRAM WAD region")
    parser.add_argument("wad", type=pathlib.Path)
    parser.add_argument("--port", required=True)
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument(
        "--memory-profile", choices=("auto", *MEMORY_PROFILES), default="auto",
        help="monitor memory profile (default: auto-detect with monitor 'v' command)")
    parser.add_argument("--chunk-size", type=int, default=4096)
    parser.add_argument("--name", help="Doom-visible filename; defaults to the input basename")
    parser.add_argument("--launch", action="store_true")
    parser.add_argument("--launch-read-seconds", type=float, default=20.0)
    args = parser.parse_args()
    if args.chunk_size <= 0:
        raise RuntimeError("chunk size must be positive")
    wad = args.wad.read_bytes()
    visible_name = args.name if args.name is not None else args.wad.name.lower()
    encoded_name = validate_name(visible_name)
    serial = import_serial()
    with serial.Serial(
            args.port, args.baud, timeout=0.1, write_timeout=1.0) as port:
        port.reset_input_buffer()
        port.reset_output_buffer()
        memory_profile = args.memory_profile
        if memory_profile == "auto":
            memory_profile = detect_memory_profile(port)
        wad_base, wad_limit = MEMORY_PROFILES[memory_profile]
        lump_count, directory_offset = validate_iwad(wad, wad_base, wad_limit)
        header, crc = create_header(wad, encoded_name, wad_base)
        print(
            f"Opening {args.port} at {args.baud}; profile={memory_profile}, "
            f"load=0x{wad_base:08x}, name={visible_name}, bytes={len(wad)}, "
            f"lumps={lump_count}, directory=0x{directory_offset:08x}, "
            f"CRC32=0x{crc:08x}")
        port.write(b"w")
        drain(port)
        text = read_until_any(port, (READY_MARKER,), 10.0)
        sys.stdout.write(text.decode("ascii", errors="replace"))
        sys.stdout.flush()
        start = time.monotonic()
        # Send only the header until the monitor validates it and signals H3W DATA.
        # This avoids overrunning the small RX FIFO during the header summary.
        port.write(header)
        drain(port)
        response = read_until_any(port, (DATA_MARKER, ERROR_MARKER), 10.0)
        sys.stdout.write(response.decode("ascii", errors="replace"))
        sys.stdout.flush()
        if ERROR_MARKER in response:
            return 1
        send_payload(port, wad, args.chunk_size, OK_MARKER)
        print(f"IWAD accepted in {time.monotonic() - start:.1f} seconds")
        if args.launch:
            port.write(b"j")
            drain(port)
            deadline = time.monotonic() + args.launch_read_seconds
            while time.monotonic() < deadline:
                chunk = port.read(512)
                if chunk:
                    sys.stdout.write(chunk.decode("ascii", errors="replace"))
                    sys.stdout.flush()
                else:
                    time.sleep(0.01)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    # An interrupted transfer can leave the monitor in binary receive mode.
    # Do not assume it is safe to send another interactive command.
    except KeyboardInterrupt:
        print("Transfer interrupted; target state unknown", file=sys.stderr); raise SystemExit(130)
    except (OSError, RuntimeError, TimeoutError) as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
