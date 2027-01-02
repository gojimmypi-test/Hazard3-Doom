#!/usr/bin/env python3
"""Frozen-netlist 25 MHz SRAM-only sweep. No hardware access."""
import hashlib
import json
import re
import shutil
import subprocess
import sys
from decimal import Decimal
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BUILD = HERE / "build"
MANIFEST = BUILD / "frozen.json"
FILES = ("build/smoke.json", "build/synth.log", "build/sim.log", "pins.ccf", "clk.sdc")
SEEDS = range(1, 65)
TIMING = re.compile(
    r"^(Info|ERROR): Max frequency for clock 'clk': (\d+\.\d+) MHz "
    r"\((PASS|FAIL) at 25\.00 MHz\)$", re.M
)
BIT = "ulx5m-hazard3-smoke-SRAM-ONLY.bit"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def command(*args):
    return subprocess.check_output(args, cwd=HERE, stderr=subprocess.STDOUT,
                                   text=True).strip()


def identity():
    return {
        "source": command("git", "rev-parse", "HEAD"),
        "hazard3": command("git", "-C", str(ROOT), "ls-tree", "HEAD",
                           "third_party/Hazard3").split()[2],
        "clock_mhz": 25,
        "tools": {tool: sha(Path(shutil.which(tool))) for tool in
                  ("yosys", "nextpnr-himbaechel", "gmpack")},
        "yosys_version": command("yosys", "-V"),
        "nextpnr_version": command("nextpnr-himbaechel", "--version"),
        "files": {name: sha(HERE / name) for name in FILES},
    }


def write_json(path, value):
    with path.open("x", encoding="ascii") as stream:
        json.dump(value, stream, indent=2, sort_keys=True)
        stream.write("\n")


def verify_frozen():
    require(json.loads(MANIFEST.read_text()) == identity(),
            "Frozen netlist, source, constraints or tools differ")
    return sha(MANIFEST)


def audit(log):
    subprocess.run(["python3", str(ROOT / "scripts/check-ulx5m-por-pin.py"),
                    "--ccf", str(HERE / "pins.ccf"), "--pnr-log", str(log)],
                   check=True)


def classify(log, rc):
    matches = TIMING.findall(log)
    require(matches and "Info: Program finished normally." in log.splitlines(),
            "No completed 25 MHz timing report")
    level, mhz, result = matches[-1]
    fmax = Decimal(mhz)
    errors = [line for line in log.splitlines() if line.startswith("ERROR:")]
    if (rc == 0 and level == "Info" and result == "PASS"
            and fmax >= 25 and not errors):
        return "PASS", mhz
    if (rc != 0 and level == "ERROR" and result == "FAIL" and fmax < 25
            and errors == [f"ERROR: Max frequency for clock 'clk': {mhz} MHz "
                           "(FAIL at 25.00 MHz)"]):
        return "FAIL", mhz
    raise ValueError("Non-timing or inconsistent nextpnr failure")


def route(first, last):
    require(first in range(1, 65, 8) and last == first + 7,
            "Expected one fixed eight-seed shard")
    frozen = verify_frozen()
    folder = BUILD / f"shard-{first}"
    folder.mkdir()
    for seed in range(first, last + 1):
        log = folder / f"seed-{seed}.log"
        out = folder / f"seed-{seed}.txt"
        with (folder / f"seed-{seed}-console.log").open("x") as console:
            rc = subprocess.run(
                ["nextpnr-himbaechel", "--device", "CCGM1A1",
                 "--json", str(BUILD / "smoke.json"),
                 "-o", "ccf=pins.ccf", "-o", f"out={out}",
                 "--sdc", "clk.sdc", "--router", "router2",
                 "--placer-heap-beta=0.6", "--seed", str(seed), "-l", str(log)],
                cwd=HERE, stdout=console, stderr=subprocess.STDOUT).returncode
        try:
            status, mhz = classify(log.read_text(), rc)
            audit(log)
            if status == "PASS":
                require(out.stat().st_size > 0, "Missing successful route")
                route_hash = sha(out)
            else:
                out.unlink(missing_ok=True)
                route_hash = None
            write_json(folder / f"seed-{seed}.json", {
                "seed": seed, "status": status, "fmax_mhz": mhz, "rc": rc,
                "frozen_sha256": frozen, "log_sha256": sha(log),
                "route_sha256": route_hash,
            })
            print(f"Seed {seed}: {status} {mhz} MHz", flush=True)
        except (ValueError, OSError, subprocess.CalledProcessError):
            print((folder / f"seed-{seed}-console.log").read_text()[-6000:],
                  file=sys.stderr)
            raise


def summarize():
    frozen = verify_frozen()
    shards = BUILD / "shards"
    results = []
    for seed in SEEDS:
        first = ((seed - 1) // 8) * 8 + 1
        folder = shards / f"smoke-shard-{first}"
        record = json.loads((folder / f"seed-{seed}.json").read_text())
        log = folder / f"seed-{seed}.log"
        out = folder / f"seed-{seed}.txt"
        status, mhz = classify(log.read_text(), record["rc"])
        require(record == {
            "seed": seed, "status": status, "fmax_mhz": mhz,
            "rc": record["rc"], "frozen_sha256": frozen,
            "log_sha256": sha(log),
            "route_sha256": sha(out) if status == "PASS" else None,
        }, f"Invalid evidence for seed {seed}")
        audit(log)
        results.append((seed, status, Decimal(mhz), log, out))
    ranked = sorted(results, key=lambda row: (-row[2], row[0]))
    table = "seed,status,fmax_mhz\n" + "".join(
        f"{seed},{status},{mhz}\n" for seed, status, mhz, _, _ in ranked)
    (BUILD / "results.csv").write_text(table, encoding="ascii")
    print(table, end="")
    passing = [row for row in ranked if row[1] == "PASS"]
    require(passing, "All 64 seeds missed the 25 MHz requirement")
    seed, _, mhz, log, out = passing[0]
    candidate = BUILD / "candidate"
    candidate.mkdir()
    for src, name in ((out, "smoke.txt"), (log, "pnr.log"),
                      (BUILD / "smoke.json", "smoke.json"),
                      (BUILD / "synth.log", "synth.log"),
                      (BUILD / "sim.log", "sim.log"),
                      (MANIFEST, "frozen.json"),
                      (HERE / "pins.ccf", "pins.ccf"),
                      (HERE / "clk.sdc", "clk.sdc")):
        shutil.copyfile(src, candidate / name)
    with (candidate / "pack.log").open("x") as stream:
        subprocess.run(["gmpack", "smoke.txt", BIT], cwd=candidate,
                       stdout=stream, stderr=subprocess.STDOUT, check=True)
    require((candidate / BIT).stat().st_size > 0, "Empty bitstream")
    receipt = json.loads(MANIFEST.read_text())
    receipt.update(seed=seed, fmax_mhz=str(mhz), profile="SRAM-ONLY",
                   frozen_sha256=frozen)
    write_json(candidate / "build.ok", receipt)
    (candidate / "SHA256SUMS").write_text(
        "".join(f"{sha(p)}  {p.name}\n" for p in sorted(candidate.iterdir())),
        encoding="ascii")
    print(f"Selected seed {seed}: {mhz} MHz ({len(passing)}/64 passed)")


def main():
    if sys.argv[1:] == ["freeze"]:
        write_json(MANIFEST, identity())
    elif len(sys.argv) == 4 and sys.argv[1] == "route":
        route(int(sys.argv[2]), int(sys.argv[3]))
    elif sys.argv[1:] == ["summarize"]:
        summarize()
    else:
        raise ValueError("Usage: sweep.py freeze|route FIRST LAST|summarize")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
