#!/usr/bin/env bash
# Offline simulation and optional SRAM-only image build. Never loads hardware.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
root="$(cd ../.. && pwd -P)"
hdl="$root/third_party/Hazard3/hdl"
case "${1:-}" in
    test|build|prepare) mode="$1" ;;
    *) echo "Usage: bash run.sh test|build|prepare" >&2; exit 2 ;;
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
vvp "$tmp/tb" | tee "$tmp/sim.log"
if [[ "$mode" == test ]]; then exit 0; fi
# No bypass for timing failure or dirty source. Never overwrite a prior build.
[[ -z "$(git -C "$root" status --porcelain --untracked-files=no)" ]]
mkdir build
cp -- "$tmp/sim.log" build/sim.log
python3 "$root/scripts/check-ulx5m-por-pin.py" --ccf pins.ccf
# Paths in the Yosys command must not contain whitespace or shell syntax.
[[ "$hdl" =~ ^[a-zA-Z0-9_./-]+$ ]]
if ! yosys -p "read_verilog -I$hdl ${sources[*]} smoke.v; synth_gatemate -top ulx5m_hazard3_smoke -luttree -nomx8 -json build/smoke.json; select -assert-none t:CC_BRAM*" >build/synth.log 2>&1; then
    tail -n 80 build/synth.log >&2
    exit 1
fi
if [[ "$mode" == prepare ]]; then
    python3 sweep.py freeze
    exit 0
fi
# Bounded, reproducible placement search. Retry only a completed route whose
# sole error is the 25 MHz timing miss. Never pack a failed route.
selected_seed=""
for seed in 160 1 5 42 53 161 123 2026; do
    echo "Routing 25 MHz witness with seed $seed"
    log="build/pnr-seed-$seed.log"
    out="build/smoke-seed-$seed.txt"
    if nextpnr-himbaechel --device CCGM1A1 --json build/smoke.json -o ccf=pins.ccf -o "out=$out" --sdc clk.sdc --router router2 --placer-heap-beta=0.6 --seed "$seed" -l "$log" >"build/pnr-seed-$seed-console.log" 2>&1; then
        # Require a real post-route timing result as well as exit status zero.
        timing="$(grep -E "^(Info|ERROR): Max frequency for clock 'clk':" "$log" | tail -n 1)"
        echo "$timing"
        grep -Eq "^Info: Max frequency for clock 'clk': [0-9.]+ MHz \\(PASS at 25\\.00 MHz\\)$" <<< "$timing"
        grep -Fxq 'Info: Program finished normally.' "$log"
        test -s "$out"
        python3 "$root/scripts/check-ulx5m-por-pin.py" --ccf pins.ccf --pnr-log "$log"
        mv -- "$out" build/smoke.txt
        cp -- "$log" build/pnr.log
        selected_seed="$seed"
        break
    fi
    # The pinned nextpnr reports a completed timing-only failure this way.
    tail -n 35 "build/pnr-seed-$seed-console.log" >&2
    if [[ -f "$log" ]] &&
        [[ "$(grep -c '^ERROR:' "$log")" == 1 ]] &&
        grep -Eq "^ERROR: Max frequency for clock 'clk': [0-9.]+ MHz \(FAIL at 25\.00 MHz\)$" "$log" &&
        grep -Fxq 'Info: Program finished normally.' "$log"; then
        python3 "$root/scripts/check-ulx5m-por-pin.py" --ccf pins.ccf --pnr-log "$log"
        echo "Seed $seed missed timing; trying next seed" >&2
    else
        echo "Non-timing nextpnr failure; stopping" >&2
        exit 1
    fi
done
if [[ -z "$selected_seed" ]]; then
    echo "All eight seeds failed the 25 MHz timing requirement" >&2
    exit 1
fi
echo "Selected seed $selected_seed"
if ! gmpack build/smoke.txt build/ulx5m-hazard3-smoke-SRAM-ONLY.bit >build/pack.log 2>&1; then
    tail -n 80 build/pack.log >&2
    exit 1
fi
test -s build/ulx5m-hazard3-smoke-SRAM-ONLY.bit
(
    cd build
    sha256sum ulx5m-hazard3-smoke-SRAM-ONLY.bit smoke.json smoke.txt synth.log pnr.log pack.log > SHA256SUMS
    printf 'source=%s\nhazard3=%s\nclock_mhz=25\nseed=%s\nprofile=SRAM-ONLY\n' "$(git -C "$root" rev-parse HEAD)" "$actual" "$selected_seed" >build.ok
    yosys -V >>build.ok
    nextpnr-himbaechel --version >>build.ok 2>&1
    sha256sum "$(command -v gmpack)" >>build.ok
)
