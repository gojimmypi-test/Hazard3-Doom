# SPDX-License-Identifier: Apache-2.0
import unittest
import io
from contextlib import redirect_stdout
from serial_payload import send_payload


class Port:
    def __init__(self, response, short=False):
        self.response = response
        self.short = short
        self.writes = []
        self.rx = bytearray()
        self.cancelled = False
    @property
    def in_waiting(self):
        return min(1, len(self.rx))
    out_waiting = 0
    def read(self, n):
        data = bytes(self.rx[:n]); del self.rx[:n]; return data
    def write(self, data):
        self.writes.append(data)
        self.rx.extend(self.response(len(self.writes)))
        return len(data) - int(self.short)
    def reset_output_buffer(self):
        self.cancelled = True


class TransferTests(unittest.TestCase):
    def test_success(self):
        p = Port(lambda n: b'H3L OK elapsed_ms=0x10\r\n> ' if n == 3 else b'')
        send_payload(p, b'x'*600, 4096, b'H3L OK')
        self.assertEqual(list(map(len, p.writes)), [256, 256, 88])
    def test_progress(self):
        p = Port(lambda n: b"H3W OK elapsed_ms=0x10\r\n> " if n == 3 else b"")
        output = io.StringIO()
        with redirect_stdout(output):
            send_payload(p, b"x"*600, 4096, b"H3W OK")
        log = output.getvalue()
        self.assertIn("Uploading IWAD: 0/600", log)
        self.assertIn("600/600 (100.0%)", log)
        self.assertIn("waiting for target CRC result", log)
        self.assertIn("H3W OK", log)
    def test_reset(self):
        p = Port(lambda n: b'\r\nHazard3 GateMate board boot\r\n')
        with self.assertRaises(RuntimeError):
            send_payload(p, b'x'*600, 4096, b'H3L OK')
        self.assertEqual(len(p.writes), 1)
        self.assertTrue(p.cancelled)
    def test_short(self):
        p = Port(lambda n: b'', short=True)
        with self.assertRaises(RuntimeError):
            send_payload(p, b'x'*600, 4096, b'H3L OK')
        self.assertTrue(p.cancelled)
    def test_error(self):
        p = Port(lambda n: b'H3W ERROR CRC\r\n')
        with self.assertRaises(RuntimeError):
            send_payload(p, b'x'*20, 4096, b'H3W OK')
    def test_timeout(self):
        p = Port(lambda n: b'')
        with self.assertRaises(TimeoutError):
            send_payload(p, b'x'*20, 4096, b'H3W OK', timeout=0)


if __name__ == '__main__':
    unittest.main()
