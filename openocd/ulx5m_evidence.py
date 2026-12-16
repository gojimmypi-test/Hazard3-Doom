"""Offline V005 bootstrap evidence only. No device discovery or write commands."""
import argparse
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'bootloader-serv/tests'))
from ulx5m_flash_install import FLASH_SIZE, PRIMARY_SIZE, require

STOCK = 'fdfb074c15bd7416ab54458ba4b1781c81686b53b992d8f5639e4e3e7804b508'
BOOT = '449bedd8475ca2f0f9c5d2ad528fcd975bca8fe0ae1d899195b41166f0c938a4'
PAYLOAD = '1711496388d9f3b1c4c0a1a278c27169b210979e34180c07521352ffec2c40ff'


def primary():
    image = (ROOT / 'bin/fpga_ulx5m_gs_bootloader.bit').read_bytes()
    require(sha256(image).hexdigest() == BOOT, 'Unqualified primary')
    padded = image.ljust(PRIMARY_SIZE, b'\xff')
    require(sha256(padded).hexdigest() == PAYLOAD, 'Wrong primary payload')
    return padded


def compare(jtag, native):
    require(not jtag.samefile(native), 'Same file cannot establish independence')
    expected = primary().ljust(FLASH_SIZE, b'\xff')
    for path in (jtag, native):
        data = path.read_bytes()
        require(len(data) == FLASH_SIZE, 'Incomplete readback')
        require(data != b'\xff' * FLASH_SIZE, 'All FF is indeterminate, never proof of erase')
        require(data == expected, f'{path}: full primary-only comparison failed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stock', type=Path, help='v1.2.0 ELF to hash, never executed')
    parser.add_argument('--compare', type=Path, nargs=2, metavar=('JTAG', 'NATIVE'))
    args = parser.parse_args()
    require(sha256(args.stock.read_bytes()).hexdigest() == STOCK, 'Unexpected executable')
    print('Pinned inputs match. Primary payload SHA256', sha256(primary()).hexdigest())
    if args.compare:
        compare(*args.compare)
        print('Both files match primary-only contents. Verify acquisition provenance separately.')


if __name__ == '__main__':
    main()
