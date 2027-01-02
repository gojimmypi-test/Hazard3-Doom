#!/usr/bin/env python3
"""Offline regression tests for timing classification and sweep qualification."""
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import sweep


def log_for(mhz, passing):
    level, status = ("Info", "PASS") if passing else ("ERROR", "FAIL")
    return (
        "Info: Max frequency for clock 'clk': 15.00 MHz (FAIL at 25.00 MHz)\n"
        f"{level}: Max frequency for clock 'clk': {mhz} MHz "
        f"({status} at 25.00 MHz)\nInfo: Program finished normally.\n"
    )


class TimingTests(unittest.TestCase):
    def test_pass_and_timing_miss(self):
        self.assertEqual(sweep.classify(log_for("25.40", True), 0),
                         ("PASS", "25.40"))
        self.assertEqual(sweep.classify(log_for("22.20", False), 1),
                         ("FAIL", "22.20"))

    def test_reject_malformed_or_non_timing(self):
        good = log_for("25.40", True)
        bad = log_for("22.20", False)
        for log, rc in [(good, 1), (bad, 0), (bad + "ERROR: other\n", 1),
                        (good.replace("25.40", "24.90"), 0),
                        (good.replace("Program finished normally.", ""), 0),
                        (good.replace("25.00 MHz", "12.00 MHz"), 0)]:
            with self.subTest(log=log, rc=rc), self.assertRaises(ValueError):
                sweep.classify(log, rc)


class SummaryTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.here = Path(self.tmp.name)
        self.build = self.here / "build"
        self.build.mkdir()
        self.manifest = self.build / "frozen.json"
        self.manifest.write_text('{"source":"test-only"}')
        self.frozen = sweep.sha(self.manifest)
        for name in sweep.FILES:
            (self.here / name).write_text("fixture")
        for seed in sweep.SEEDS:
            folder = self.build / "shards" / f"smoke-shard-{((seed-1)//8)*8+1}"
            folder.mkdir(parents=True, exist_ok=True)
            self.record(seed, passing=seed in (7, 42),
                        mhz="26.10" if seed in (7, 42) else "22.20")
        for name, value in (("HERE", self.here), ("BUILD", self.build),
                            ("MANIFEST", self.manifest)):
            p = patch.object(sweep, name, value)
            p.start()
            self.addCleanup(p.stop)
        for name, value in (("verify_frozen", self.frozen), ("audit", None)):
            p = patch.object(sweep, name, return_value=value)
            p.start()
            self.addCleanup(p.stop)

    def record(self, seed, passing, mhz):
        folder = self.build / "shards" / f"smoke-shard-{((seed-1)//8)*8+1}"
        log, out = folder / f"seed-{seed}.log", folder / f"seed-{seed}.txt"
        log.write_text(log_for(mhz, passing))
        if passing:
            out.write_text(f"route {seed}")
        else:
            out.unlink(missing_ok=True)
        (folder / f"seed-{seed}.json").write_text(json.dumps({
            "seed": seed, "status": "PASS" if passing else "FAIL",
            "fmax_mhz": mhz, "rc": 0 if passing else 1,
            "frozen_sha256": self.frozen, "log_sha256": sweep.sha(log),
            "route_sha256": sweep.sha(out) if passing else None,
        }))

    def test_select_best_tie_and_pack_once(self):
        def pack(args, cwd, **kwargs):
            self.assertEqual(args, ["gmpack", "smoke.txt", sweep.BIT])
            (cwd / sweep.BIT).write_bytes(b"mock bitstream")
        with patch.object(sweep.subprocess, "run", side_effect=pack) as call:
            sweep.summarize()
            call.assert_called_once()
        candidate = self.build / "candidate"
        self.assertEqual((candidate / "smoke.txt").read_text(), "route 7")
        self.assertEqual(json.loads((candidate / "build.ok").read_text())["seed"], 7)
        self.assertEqual(len((self.build / "results.csv").read_text().splitlines()), 65)

    def test_all_fail_reports_without_pack(self):
        for seed in (7, 42):
            self.record(seed, False, "22.20")
        with patch.object(sweep.subprocess, "run") as pack:
            with self.assertRaisesRegex(ValueError, "All 64"):
                sweep.summarize()
            pack.assert_not_called()
        self.assertTrue((self.build / "results.csv").exists())

    def test_tampered_route_rejected(self):
        (self.build / "shards/smoke-shard-1/seed-7.txt").write_text("tampered")
        with patch.object(sweep.subprocess, "run") as pack:
            with self.assertRaisesRegex(ValueError, "Invalid evidence"):
                sweep.summarize()
            pack.assert_not_called()


if __name__ == "__main__":
    unittest.main()
