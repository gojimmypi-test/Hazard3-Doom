#!/usr/bin/env bash
# Offline simulation and optional SRAM-only image build. Never loads hardware.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
root="$(cd ../.. && pwd -P)"
hdl="$root/third_party/Hazard3/hdl"
case "${1:-}" in
    test|build) mode="$1" ;;
    *) echo "Usage: bash run.sh test|build" >&2; exit 2 ;;
esac
[[ $# == 1 ]]
expected="$(git -C "$root" ls-tree HEAD third_party/Hazard3 | awk '{print $3}')"
actual="$(git -C "$hdl" rev-parse HEAD)"
[[ -n "$expected" && "$actual" == "$expected" ]]
[[ -z "$(git -C "$hdl" status --porcelain --untracked-files=no)" ]]
# hazard3.f at the pinned revision is a flat list of file/include entries.
sources=()
while read -r kind path extra; do
    case "$kind" in
        file) [[ -z "$extra" && -f "$hdl/$path" ]]; sources+=("$hdl/$path") ;;
        include) [[ "$path" == "." && -z "$extra" ]] ;;
        '') ;;
        *) echo "Unsupported Hazard3 source-list entry: $kind $path" >&2; exit 1 ;;
    esac
done < "$hdl/hazard3.f"
(( ${#sources[@]} > 0 ))
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
iverilog -g2012 -s tb -I "$hdl" -o "$tmp/tb" "${sources[@]}" smoke.v tb.sv
vvp "$tmp/tb"
if [[ "$mode" == test ]]; then exit 0; fi
# No bypass for timing failure or dirty source. Never overwrite a prior build.
[[ -z "$(git -C "$root" status --porcelain --untracked-files=no)" ]]
mkdir build
python3 "$root/scripts/check-ulx5m-por-pin.py" --ccf pins.ccf
# Paths in the Yosys command must not contain whitespace or shell syntax.
[[ "$hdl" =~ ^[a-zA-Z0-9_./-]+$ ]]
yosys -p "read_verilog -I$hdl ${sources[*]} smoke.v; synth_gatemate -top ulx5m_hazard3_smoke -luttree -nomx8 -json build/smoke.json; select -assert-none t:CC_BRAM*" >build/synth.log 2>&1
nextpnr-himbaechel --device CCGM1A1 --json build/smoke.json -o ccf=pins.ccf -o out=build/smoke.txt --sdc clk.sdc --router router2 --placer-heap-beta=0.6 --seed 160 -l build/pnr.log >build/pnr-console.log 2>&1
python3 "$root/scripts/check-ulx5m-por-pin.py" --ccf pins.ccf --pnr-log build/pnr.log
gmpack build/smoke.txt build/ulx5m-hazard3-smoke-SRAM-ONLY.bit >build/pack.log 2>&1
test -s build/ulx5m-hazard3-smoke-SRAM-ONLY.bit
(
    cd build
    sha256sum ulx5m-hazard3-smoke-SRAM-ONLY.bit smoke.json smoke.txt synth.log pnr.log pack.log > SHA256SUMS
    printf 'source=%s\nhazard3=%s\nclock_mhz=25\nseed=160\nprofile=SRAM-ONLY\n' "$(git -C "$root" rev-parse HEAD)" "$actual" >build.ok
    yosys -V >>build.ok
    nextpnr-himbaechel --version >>build.ok 2>&1
    sha256sum "$(command -v gmpack)" >>build.ok
)
