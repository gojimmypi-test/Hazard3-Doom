# SPDX-License-Identifier: Apache-2.0
"""Bounded serial payload transmission with fail-closed response handling."""
import sys
import time


def send_payload(port, payload, chunk_size, ok_marker, *, timeout=60.0):
    # At 115200 baud, 256 bytes occupy about 22 ms on the wire.
    chunk_size = min(chunk_size, 256)
    if chunk_size <= 0 or not payload:
        raise ValueError('empty payload or invalid chunk size')
    received = bytearray()
    sent = 0
    started = time.monotonic()
    next_report = started
    label = "IWAD" if ok_marker == b"H3W OK" else "payload"
    print(f"Uploading {label}: 0/{len(payload)} (0.0%)", flush=True)
    def poll():
        while port.in_waiting:
            chunk = port.read(min(port.in_waiting, 256))
            if not chunk:
                break
            received.extend(chunk)
            sys.stdout.write(chunk.decode('ascii', errors='backslashreplace'))
            sys.stdout.flush()
            # The loader emits nothing during payload reception. Only a final
            # OK line is valid, and only after all bytes have been submitted.
            line = bytes(received).lstrip(b'\r\n')
            if line and (sent != len(payload) or not (
                    ok_marker.startswith(line) or line.startswith(ok_marker + b' ') or line == ok_marker)):
                raise RuntimeError('unexpected target response during payload; target state unknown')
            if len(received) > 4096:
                raise RuntimeError('oversized loader response')
    try:
        while sent < len(payload):
            poll()
            end = min(sent + chunk_size, len(payload))
            if port.write(payload[sent:end]) != end - sent:
                raise RuntimeError('short serial write')
            sent = end
            deadline = time.monotonic() + 15.0
            while port.out_waiting:
                poll()
                if time.monotonic() >= deadline:
                    raise TimeoutError('serial drain stalled')
                time.sleep(0.001)
            now = time.monotonic()
            if now >= next_report or sent == len(payload):
                elapsed = max(now - started, 0.001)
                rate = sent / elapsed
                eta = (len(payload) - sent) / rate
                print(f"Uploading {label}: {sent}/{len(payload)} "
                      f"({sent * 100.0 / len(payload):5.1f}%) "
                      f"{rate / 1024:.1f} KiB/s ETA {eta:.0f}s", flush=True)
                next_report = now + 5.0
            if sent == len(payload):
                print("Host output drained; waiting for target CRC result", flush=True)
            poll()
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            poll()
            line = bytes(received).lstrip(b'\r\n')
            if b'\r\n' in line:
                first = line.split(b'\r\n', 1)[0]
                if first.startswith(ok_marker + b' elapsed_ms='):
                    return
                raise RuntimeError('invalid loader acceptance line')
            time.sleep(0.005)
        raise TimeoutError('timed out waiting for target CRC acceptance')
    except BaseException:
        # Bytes already on the wire cannot be recalled.
        try:
            port.reset_output_buffer()
        except Exception:
            pass
        raise
