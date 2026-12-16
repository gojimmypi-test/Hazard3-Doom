"""Run real OpenOCD against a local synthetic six-bit TAP, never an adapter."""
from pathlib import Path
import runpy
import socket
import subprocess
import tempfile
import threading
import unittest
from unittest.mock import MagicMock, patch

CONFIG = Path(__file__).with_name('ulx5m-primary.cfg').resolve()
# TMS=0,1 transitions in standard TAP order.
NEXT = [(1,0),(1,2),(3,9),(4,5),(4,5),(6,8),(6,7),(4,8),(1,2),
        (10,0),(11,12),(11,12),(13,15),(13,14),(11,15),(1,2)]


class Cable:
    def __init__(self, ident, ir):
        self.ident, self.ir = ident, ir
        self.loads = 0

    def serve(self, server):
        state = clock = data = 0
        with server.accept()[0] as conn:
            while block := conn.recv(4096):
                reply = bytearray()
                for c in block:
                    if c == ord('R'):
                        reply.append(48 + (data & 1))
                    elif 48 <= c <= 55:
                        if c & 4 and not clock:
                            if state == 3:
                                data = self.ident
                            elif state == 4:
                                data = (data >> 1) | ((c & 1) << 31)
                            elif state == 10:
                                data = self.ir
                            elif state == 11:
                                data = (data >> 1) | ((c & 1) << 5)
                            elif state == 15:
                                if data == 6:
                                    self.loads += 1
                            state = NEXT[state][(c >> 1) & 1]
                        clock = c & 4
                if reply:
                    conn.sendall(reply)


class Guard(unittest.TestCase):
    def run_case(self, ident=0x20000001, ir=1, load=True, missing=False, noise=False):
        cable = Cable(ident, ir)
        with tempfile.TemporaryDirectory() as tmp, socket.socket(socket.AF_UNIX) as server:
            path = Path(tmp) / 'tap'
            server.bind(str(path))
            server.listen()
            server.settimeout(5)
            image = Path(tmp) / 'bin/fpga_ulx5m_gs_bootloader.bit'
            image.parent.mkdir()
            if not missing:
                image.write_bytes(bytes(range(16)))
            thread = threading.Thread(target=cable.serve, args=(server,), daemon=True)
            thread.start()
            cmd = ['openocd', '-c', 'gdb_port disabled; telnet_port disabled; tcl_port disabled',
                   '-c', 'adapter driver remote_bitbang', '-c', 'remote_bitbang port 0',
                   '-c', f'remote_bitbang host {path}', '-c', f'set volatile_primary {int(load)}',
                   '-f', str(CONFIG)]
            if noise:
                cmd[-2:-2] = ['-c', 'proc extra {} {echo "simulated adapter fault"}',
                              '-c', 'rename init real_init; proc init {} {real_init; extra}']
            result = subprocess.run(cmd, cwd=tmp, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, timeout=10)
            thread.join(1)
            return result.returncode, cable.loads, result.stdout

    def test_transfer(self):
        rc, loads, log = self.run_case()
        self.assertEqual((rc, loads), (0, 1), log)
        self.assertIn('SRAM transfer only', log)

    def test_invalid(self):
        for args in [dict(ident=0xffffffff), dict(ident=0), dict(ident=0x10000001),
                     dict(ir=0x3f), dict(missing=True), dict(noise=True)]:
            with self.subTest(args=args):
                rc, loads, log = self.run_case(**args)
                self.assertNotEqual(rc, 0, log)
                if args.get('noise'):
                    self.assertIn('Unrecognized initialization output: simulated adapter fault', log)
                if args.get('ir'):
                    self.assertIn('IR capture error', log)
                if args.get('ident') == 0x10000001:
                    self.assertIn('UNEXPECTED', log)
                self.assertEqual(loads, 0, log)

    def test_id_only(self):
        rc, loads, log = self.run_case(load=False)
        self.assertEqual((rc, loads), (0, 0), log)


class Host(unittest.TestCase):
    def test_claim_after_transfer_only(self):
        run = runpy.run_path(str(CONFIG.with_suffix('.py')))['run']
        device = MagicMock(bus=1, port_numbers=(1,), bcdDevice=2)
        intf = device[0][(0, 0)]
        intf.bInterfaceClass, intf.bInterfaceSubClass, intf.bInterfaceProtocol = 254, 1, 2
        with patch('usb.core.find') as find, patch('usb.util.dispose_resources'), \
                patch('subprocess.run') as command, patch('time.sleep'):
            find.side_effect = [[], [], [device], [], [device]]
            command.side_effect = subprocess.CalledProcessError(1, 'openocd')
            with self.assertRaises(subprocess.CalledProcessError):
                run(True, '1-1')
            device.ctrl_transfer.assert_not_called()
            command.side_effect = None
            device.ctrl_transfer.side_effect = [0, b'\x02', b'\x02', b'FWTF' + bytes(20),
                                                0, b'\x02', b'\x02', b'FWPM' + bytes(20)]
            run(True, '1-1')
            with self.assertRaisesRegex(ValueError, 'FWTF'):
                run(True, '1-1')


if __name__ == '__main__':
    unittest.main()
