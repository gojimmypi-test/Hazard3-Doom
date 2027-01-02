"""Host-only regression tests for opt-in SD diagnostics."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


class SDSPITests(unittest.TestCase):
    def test_sd_diagnostics(self):
        with tempfile.TemporaryDirectory() as directory:
            for name, sources in (
                ("spi", ["tests/sd-spi/test_sd_spi.c"]),
                ("console", ["tests/sd-spi/test_sd_console.c", "src/sao_console.c"]),
            ):
                with self.subTest(name=name):
                    executable = Path(directory) / name
                    subprocess.run(
                        [os.environ.get("CC", "cc"), "-std=c11", "-Wall",
                         "-Wextra", "-Werror", "-O2",
                         "-DHAZARD3_SYS_CLK_HZ=12500000u",
                         "-DHAZARD3_ULX5M_SD_DIAGNOSTICS=1", "-I.",
                         *sources, "-o", str(executable)],
                        cwd=ROOT, check=True,
                    )
                    subprocess.run([str(executable)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
