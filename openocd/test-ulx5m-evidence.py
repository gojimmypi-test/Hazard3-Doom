"""Offline fixtures only."""
from pathlib import Path
import tempfile
import unittest

from ulx5m_evidence import FLASH_SIZE, PRIMARY_SIZE, compare, primary


class Evidence(unittest.TestCase):
    def test_comparison(self):
        expected = primary().ljust(FLASH_SIZE, b'\xff')
        with tempfile.TemporaryDirectory() as tmp:
            a, b = Path(tmp) / 'a', Path(tmp) / 'b'
            a.write_bytes(expected)
            b.write_bytes(expected)
            compare(a, b)
            with self.assertRaises(ValueError):
                compare(a, a)
            for offset in (0, PRIMARY_SIZE - 1, PRIMARY_SIZE, 0x201000, FLASH_SIZE - 1):
                bad = bytearray(expected)
                bad[offset] ^= 1
                b.write_bytes(bad)
                with self.assertRaises(ValueError):
                    compare(a, b)
            b.write_bytes(expected[:-1])
            with self.assertRaises(ValueError):
                compare(a, b)
            for path in (a, b):
                path.write_bytes(b'\xff' * FLASH_SIZE)
            with self.assertRaisesRegex(ValueError, 'indeterminate'):
                compare(a, b)


if __name__ == '__main__':
    unittest.main()
