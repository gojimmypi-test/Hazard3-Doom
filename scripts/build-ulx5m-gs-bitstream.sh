#!/bin/bash
# -----------------------------------------------------------------------------
# Build the Hazard3 ULX5M-GS GateMate A1 phase-1 bitstream.
# -----------------------------------------------------------------------------

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
REPO_ROOT="$(cd -- "${SCRIPT_DIR}/.." && pwd -P)"
HAZARD3_ROOT="${HAZARD3_ROOT:-${REPO_ROOT}/third_party/Hazard3}"
HAZARD3_SYNTH="${HAZARD3_ROOT}/example_soc/synth"
BUILD_DIR="${REPO_ROOT}/build/ulx5m-gs/fpga"
BITSTREAM_OUTPUT="${REPO_ROOT}/build/fpga_ulx5m_gs.bit"
PNR_LOG_OUTPUT="${REPO_ROOT}/build/fpga_ulx5m_gs.pnr.log"
CLOCK_OUTPUT="${REPO_ROOT}/build/fpga_ulx5m_gs.clock_mhz"
SEED_OUTPUT="${REPO_ROOT}/build/fpga_ulx5m_gs.seed"
HEAP_BETA_OUTPUT="${REPO_ROOT}/build/fpga_ulx5m_gs.heap_beta"
ALLOW_TIMING_FAILURE="${ALLOW_TIMING_FAILURE:-0}"
FORCE_BITSTREAM_REBUILD="${FORCE_BITSTREAM_REBUILD:-0}"
ULX5M_SYS_CLK_MHZ="${ULX5M_SYS_CLK_MHZ:-12}"

# shellcheck source=scripts/gatemate-board-defaults.sh
# shellcheck disable=SC1091
source "${SCRIPT_DIR}/gatemate-board-defaults.sh"
gatemate_board_defaults ulx5m-gs
NEXTPNR_SEED="${NEXTPNR_SEED:-${GATEMATE_DEFAULT_NEXTPNR_SEED}}"
NEXTPNR_HEAP_BETA="${NEXTPNR_HEAP_BETA:-${SWEEP_ULX5M_HEAP_BETA:-${GATEMATE_DEFAULT_NEXTPNR_HEAP_BETA}}}"

if [[ ! "${NEXTPNR_SEED}" =~ ^[0-9]+$ ]]; then
    echo "NEXTPNR_SEED must be a nonnegative integer." >&2
    exit 1
fi
if [[ ! "${NEXTPNR_HEAP_BETA}" =~ ^[0-9]+([.][0-9]+)?$ ]]; then
    echo "NEXTPNR_HEAP_BETA must be a nonnegative decimal value." >&2
    exit 1
fi

case "${ULX5M_SYS_CLK_MHZ}" in
12|12.5|16|20|25)
    ;;
*)
    echo "ULX5M_SYS_CLK_MHZ must be 12, 12.5, 16, 20 or 25" >&2
    exit 1
    ;;
esac

require_tool()
{
    local tool="$1"

    if ! command -v "${tool}" >/dev/null 2>&1; then
        printf 'Missing required tool: %s\n' "${tool}" >&2
        exit 1
    fi
}

require_file()
{
    local path="$1"

    if [[ ! -f "${path}" ]]; then
        printf 'Missing required file: %s\n' "${path}" >&2
        exit 1
    fi
}

if [[ "$ULX5M_SYS_CLK_MHZ" == 12.5 && "$ALLOW_TIMING_FAILURE" != 0 ]]; then
    echo "PLL-free diagnostic requires strict timing" >&2; exit 1
fi
case "${ALLOW_TIMING_FAILURE}" in
0)
    timing_option=""
    ;;
1)
    timing_option="--timing-allow-fail"
    ;;
*)
    echo "ALLOW_TIMING_FAILURE must be 0 or 1" >&2
    exit 1
    ;;
esac

case "${FORCE_BITSTREAM_REBUILD}" in
0|1)
    ;;
*)
    echo "FORCE_BITSTREAM_REBUILD must be 0 or 1" >&2
    exit 1
    ;;
esac

check_pll_frequency()
{
    if [[ "${ULX5M_SYS_CLK_MHZ}" == 12.5 ]]; then
        python3 - "$1" "${BUILD_DIR}/fpga_ulx5m_gs.json" <<'PYDIV'
import json, re, sys
from pathlib import Path
cells = json.loads(Path(sys.argv[2]).read_text())["modules"]["fpga_ulx5m_gs"]["cells"]
assert not any(c["type"] in ("CC_PLL", "CC_PLL_ADV") for c in cells.values()), "PLL present"
assert cells["system_clock_buf_u"]["type"] == "CC_BUFG", "Missing global buffer"
log = Path(sys.argv[1]).read_text()
assert re.search(r"constraining clock net 'divided_clk' to 12\.5[0-9]* MHz", log), "Missing 12.5 MHz constraint"
assert re.search(r"Max frequency for clock.*PASS at 12\.5[0-9]* MHz", log), "Missing divided clock timing PASS"
print("PLL-free clock checks PASS")
PYDIV
        return
    fi
    if [[ "${ULX5M_SYS_CLK_MHZ}" != 16 ]]; then
        return 0
    fi
    python3 - "$1" "${BUILD_DIR}/fpga_ulx5m_gs.json" <<'PYPLL'
import json
import re
import sys
from fractions import Fraction
from pathlib import Path

log = Path(sys.argv[1]).read_text()
design = json.loads(Path(sys.argv[2]).read_text())
cells = design["modules"]["fpga_ulx5m_gs"]["cells"]
plls = [(name, cell) for name, cell in cells.items()
        if cell["type"] in ("CC_PLL", "CC_PLL_ADV")]
if len(plls) != 1 or plls[0][0] != "system_pll_u":
    sys.exit("ERROR: expected exactly one system PLL")
pll = plls[0][1]
if pll["type"] != "CC_PLL_ADV" or pll["connections"].get("USR_SEL_A_B") != ["0"]:
    sys.exit("ERROR: expected advanced PLL with bank A selected")
expected = format(int("01CB01106400140F08103082", 16), "096b")
for bank in ("PLL_CFG_A", "PLL_CFG_B"):
    if pll["parameters"].get(bank) != expected:
        sys.exit("ERROR: unexpected " + bank)
word = int(expected, 2)
def field(offset, width):
    return (word >> offset) & ((1 << width) - 1)
frequency = Fraction(25 * field(10, 6) * field(16, 10),
                     field(42, 12) * 2 * field(26, 6) * field(32, 10))
if abs(frequency - 16) > Fraction(16, 1000):
    sys.exit("ERROR: PLL divider frequency outside tolerance")
for net, target in (("clk25", 25), ("pll_clk", 16)):
    values = re.findall(r"constraining clock net '" + net +
                        r"' to ([0-9]+(?:\.[0-9]+)?) MHz", log)
    if len(values) != 1 or abs(Fraction(values[0]) - target) > Fraction(target, 1000):
        sys.exit("ERROR: unexpected clock constraint for " + net + ": " + repr(values))
print("PLL configuration and timing constraint verified: %.4f MHz" % frequency)
PYPLL
}

require_tool make
require_tool yosys
require_tool nextpnr-himbaechel
require_tool gmpack
require_tool install
require_tool python3
require_file "${HAZARD3_SYNTH}/ULX5M_GS.mk"
require_file "${HAZARD3_SYNTH}/fpga_ulx5m_gs.ccf"
require_file "${HAZARD3_SYNTH}/fpga_ulx5m_gs.sdc"
require_file "${HAZARD3_ROOT}/example_soc/soc/hazard3-boot-monitor.hex"
require_file "${HAZARD3_ROOT}/example_soc/soc/cache_tags_zero_12f.hex"

# Always rebuild 16 MHz until cached artifacts have configuration provenance.
if [[ -s "${BITSTREAM_OUTPUT}" && "${FORCE_BITSTREAM_REBUILD}" == 0 &&
      "${ULX5M_SYS_CLK_MHZ}" != 16 && "${ULX5M_SYS_CLK_MHZ}" != 12.5 ]]; then
    existing_clock=""
    existing_seed=""
    existing_beta=""
    if [[ -f "${CLOCK_OUTPUT}" ]]; then
        existing_clock="$(tr -d '\r\n' < "${CLOCK_OUTPUT}")"
    fi

    if [[ -f "${SEED_OUTPUT}" ]]; then
        existing_seed="$(tr -d '\r\n' < "${SEED_OUTPUT}")"
    fi
    if [[ -f "${HEAP_BETA_OUTPUT}" ]]; then
        existing_beta="$(tr -d '\r\n' < "${HEAP_BETA_OUTPUT}")"
    fi

    # Rebuild older bitstreams without seed/beta records or with different settings.
    if [[ "${existing_clock}" == "${ULX5M_SYS_CLK_MHZ}" &&
          "${existing_seed}" == "${NEXTPNR_SEED}" &&
          "${existing_beta}" == "${NEXTPNR_HEAP_BETA}" ]]; then
        python3 "${SCRIPT_DIR}/check-ulx5m-por-pin.py" --ccf "${HAZARD3_SYNTH}/fpga_ulx5m_gs.ccf" --pnr-log "${PNR_LOG_OUTPUT}"
        check_pll_frequency "${PNR_LOG_OUTPUT}"
        printf 'Reusing existing ULX5M-GS %s MHz bitstream: %s\n' \
            "${ULX5M_SYS_CLK_MHZ}" "${BITSTREAM_OUTPUT}"
        printf 'Set FORCE_BITSTREAM_REBUILD=1 to rebuild it.\n'
        exit 0
    fi

    printf 'Existing ULX5M-GS bitstream settings differ; rebuilding for %s MHz, seed %s, HeAP beta %s.\n' \
        "${ULX5M_SYS_CLK_MHZ}" "${NEXTPNR_SEED}" "${NEXTPNR_HEAP_BETA}"
fi

# The selected clock is a synthesis define. Always remove the per-target build
# directory before a rebuild so make cannot reuse a JSON or routed image from a
# different ULX5M_SYS_CLK_MHZ selection.
rm -rf -- "${BUILD_DIR}"
mkdir -p "${BUILD_DIR}" "${REPO_ROOT}/build"

pnr_options="--placer-heap-beta=${NEXTPNR_HEAP_BETA} --seed ${NEXTPNR_SEED}"
if [[ -n "${timing_option}" ]]; then
    pnr_options+=" ${timing_option}"
fi

printf 'ULX5M-GS system clock: %s MHz\n' "${ULX5M_SYS_CLK_MHZ}"
printf 'ULX5M-GS nextpnr seed: %s, HeAP beta: %s\n' "${NEXTPNR_SEED}" "${NEXTPNR_HEAP_BETA}"
make -C "${HAZARD3_SYNTH}" -f ULX5M_GS.mk \
    BUILD_DIR="${BUILD_DIR}" \
    ULX5M_SYS_CLK_MHZ="${ULX5M_SYS_CLK_MHZ}" \
    PNR_OPT="${pnr_options}" \
    pnr
python3 "${SCRIPT_DIR}/check-ulx5m-por-pin.py" --ccf "${HAZARD3_SYNTH}/fpga_ulx5m_gs.ccf" --pnr-log "${BUILD_DIR}/pnr.log"
check_pll_frequency "${BUILD_DIR}/pnr.log"
make -C "${HAZARD3_SYNTH}" -f ULX5M_GS.mk \
    BUILD_DIR="${BUILD_DIR}" \
    ULX5M_SYS_CLK_MHZ="${ULX5M_SYS_CLK_MHZ}" \
    PNR_OPT="${pnr_options}" \
    bit

require_file "${BUILD_DIR}/fpga_ulx5m_gs.bit"
require_file "${BUILD_DIR}/pnr.log"
install -m 0644 "${BUILD_DIR}/fpga_ulx5m_gs.bit" "${BITSTREAM_OUTPUT}"
install -m 0644 "${BUILD_DIR}/pnr.log" "${PNR_LOG_OUTPUT}"
printf '%s\n' "${ULX5M_SYS_CLK_MHZ}" > "${CLOCK_OUTPUT}"
printf '%s\n' "${NEXTPNR_SEED}" > "${SEED_OUTPUT}"
printf '%s\n' "${NEXTPNR_HEAP_BETA}" > "${HEAP_BETA_OUTPUT}"

printf 'ULX5M-GS bitstream: %s\n' "${BITSTREAM_OUTPUT}"
printf 'PNR log:            %s\n' "${PNR_LOG_OUTPUT}"
