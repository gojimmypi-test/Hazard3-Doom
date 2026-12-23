# ULX5M-GS V005 standalone BRAM screen

This GateMate CCGM1A1 example tests all 64 20-Kbit halves without CPU,
firmware, PLL, USB logic or an SPI controller. A 25 MHz oscillator drives
the test. Each 4096 x 5 memory starts with a distinct address-dependent
pattern. The design reads every word, writes the same pattern and reads
it back, then writes and reads its complement. The writes affect only
volatile FPGA memory. This is a functional screen of one build and board.
A failing half may reflect routing or logic. A pass does not qualify other
memory modes, clock frequencies, retention or every coupling fault.

## Build and simulation

From this directory in a clean checkout use Bash, Python 3.10+, Icarus
Verilog and OSS CAD Suite (tested with 2026-12-05 on Linux).

    bash test.sh
    bash build.sh

Simulation checks 786496 samples and an injected error. The build checks
the reserved pad, timing, command CRCs and the unique 2560-byte signature
of each logical bank in the routed and unpacked configuration. Use only
a successful build. Keep screen.bit and mapping.csv together with their
SHA256 hashes. Never reuse a mapping from another build.

## Bench procedure

Follow the [hardware preflight](../../docs/hardware/ulx5m/hardware-test-preflight.rst) and
[POR_EN reservation](../../bootloader-serv/ULX5M-POR-PIN-SAFETY.md).
Power everything down before wiring. Keep IO_WA_A3 / U1 unused. Use
1.8 V JTAG with VTGT as a reference only. Connect Logic Pro 16 D0-D5
to carrier pins 11,13,15,16,18,22 respectively, grounds to 14 and 34.
Check plug orientation. Use SW1 ON/ON with BTN2 released. Power the
board before the adapter. Arm digital capture at 250 MS/s, 1.8 V before
configuration. Use only a guarded volatile JTAG transfer verifying
TAP 0x20000001 and IR capture in the same session. Never write flash.
Stop on any initialization or transfer error. Capture through at least
0.6 seconds after configuration. Export digital binary v0 channels into
a fresh directory as digital_0.bin through digital_5.bin.

    python3 decode.py CAPTURE_DIRECTORY mapping.csv

D5 strobes D0-D4 (least significant bit first in the parallel word).
A counting preamble 0..31 and trailer 31..0 bracket three passes in
address order, banks 0..63 per address. Each sample takes 16 clocks.
The silent interval between scans adds 4096 write slots. The decoder
rejects invalid framing, unstable data or a malformed map. Use only a
capture with all six channels initially low and no unrelated edges.

summary.csv lists failing word counts for each packed half. errors.csv
lists decimal addresses, expected, observed and XOR for phases 0 (initial),
1 (rewrite) and 2 (complement). Half 0/1 selects the first/second five
bytes in each ten-byte group of a packed BRAM initializer. Require exit
status zero and 64 passing halves. On a nonzero exit inspect the message
before interpreting any results. Keep raw traces for independent review.
