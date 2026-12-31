# ULX5M-GS V005 isolated Hazard3 CPU witness

Status: proposed offline diagnostic. No hardware operation authorized by this
file. No persistent flash, USB, SD, SDRAM or HDMI access is implemented.

## Audit at 98512e319a5baaf54289edb7230fadcabde73c1d

- The pinned [Hazard3 integration](https://github.com/gojimmypi/Hazard3/tree/5ee9cf1b99370b4d532d4751af11efaf91f19f16)
  already has example_soc/fpga/fpga_ulx5m_gs.v and
  example_soc/synth/ULX5M_GS.mk. The nested libfpga is pinned at
  2c430246892d52c41c610bfdb2afc88992986e00. No submodule changes are needed
  for this diagnostic.
- The full wrapper uses a single AHB Hazard3 hart, reset vector 0x40,
  64 KiB of preloaded writable monitor SRAM at 0x00000000, UART at
  0x40004000, GPIO at 0x40008000, 32 MiB native SDR SDRAM at
  0x20000000, a 32 KiB two-way cache and SD SPI. The CPU debug DTM is
  held in reset; GateMate configuration JTAG is not CPU JTAG.
- Its 25 MHz oscillator is on IO_SB_A8. The build scripts default to
  12 MHz (or 20/25 MHz selectable); 12/20 use CC_PLL, 25 uses the
  reference. CC_USR_RSTN, BTN0 and clock-ready feed reset_sync.
  The historical [12 MHz sweep](../../scripts/build-ulx5m-gs-sweep_summary.md)
  passed 260/260 routes, not physical execution of the current design.
- Phase 1 is deliberately headless: the APB shim supplies memory status and
  IDs, the video request master is disabled, and DVI is not implemented.
  [Build wrapper](../../scripts/build-ulx5m-gs-doom.sh) embeds the monitor
  binary and creates the 32 MiB headless Doom image. It is not a
  hardware qualification record.
- The pinned example_soc instantiates ahb_sync_sram with PRELOAD_FILE,
  which uses writable sram_sync with readmemh. The production SERV
  workaround in [soc_bram.v](../../bootloader-serv/rtl/soc_bram.v) instead
  copies an initialized read-only ROM into RAM, then reads back all words
  before releasing firmware reset. This workaround is not present in
  the separate Hazard3 AHB SRAM path. Adapting it requires new integration
  and bus/reset tests; the SERV Wishbone-facing module is not a drop-in.
- [BRAM evidence](../ulx5m-bram/README.md): physical read-only screen
  passed 64/64 halves and 786432 comparisons on one board. Writable
  initialization failures were not retested; cause remains unknown.
  The test deliberately excludes memory macros, not just memory writes.
- [Production qualification](../../bootloader-serv/ULX5M-PLL-QUALIFICATION.md)
  and [native USB results](../../bootloader-serv/ULX5M-USB-RELIABILITY-20261230.md)
  support the SERV bootloader and walking-LED secondary, not Hazard3
  instruction execution. No change to those images or their inventories.

## Stage A: isolated instruction fetch and execution

Use the same pinned hazard3_cpu_1port, but configure RV32I without
compressed, multiply or atomic extensions, debug or external interrupts.
RESET_REGFILE=1 uses resettable registers rather than relying on writable
BRAM initialization. The logic ROM has no initializer file or write port.
A tiny AHB slave registers read data and write address selection for the
following data phase. It contains no external bus or flash controller.

The stackless program performs ADDI, ADD, BNE, LUI, SW, XORI and JAL.
At reset 0x40 it calculates 0x12 + 0x34, checks 0x46, then repeatedly
writes 0xA5 and 0x5A to 0x40008000. Each interval is a CPU countdown
(0x00400000 iterations in hardware), not a fabric LED timer. The trap
vector at 0x0 writes 0xE1 and halts in a loop. Unexpected bus addresses
or store values latch E1 until reset. This diagnostic does not implement
general-purpose AHB error responses.

Active-low LEDs: logical A5 illuminates D0/D2/D5/D7, 5A illuminates
D1/D3/D4/D6. E1 illuminates D0/D5/D6/D7 and is a failure.
All off or a static pattern is not a PASS. No USB identity is expected.

Run from the repository root with the pinned OSS CAD Suite 2026-12-05:

    bash diagnostics/ulx5m-hazard3-smoke/run.sh test
    bash diagnostics/ulx5m-hazard3-smoke/run.sh build

The testbench uses the actual CPU RTL and shortened countdown, checks four
alternating stores twice (with reset), and runs a negative arithmetic
comparison which must latch E1. The build checks clean tracked source and
the recorded submodule, rejects synthesized CC_BRAM cells, requires
25 MHz routing without timing bypass and audits the reserved POR_EN pad
before packing. Seed 160 initially routed at 23.39 MHz (42.75 ns), so the
build tries a fixed list of eight seeds (160, 1, 5, 42, 53, 161, 123, 2026).
Only a completed timing-only failure permits another attempt; all other
errors stop the build. Only the first passing route can be packed. The
selected seed is recorded in build.ok; per-seed logs are retained. It
refuses an existing output directory.

The initial eight-seed hosted build failed timing. The dedicated smoke CI
now freezes one simulated, BRAM-free 25 MHz netlist, verifies source,
constraints and tool hashes in eight parallel jobs, and routes seeds 1-64
without a timing bypass. The final job requires all 64 classified results
and verifies the resolved POR pin assignments and route hashes. It ranks
Fmax in results.csv, packs only the highest-frequency passing route (lowest
seed breaks ties), and publishes a single candidate with SHA256SUMS and a
JSON build.ok receipt. A non-timing failure or missing result blocks
qualification; an all-timing-miss sweep publishes the ranking but no image.
Local build mode keeps the short eight-seed search. The separate full SoC
seed-sweep workflow is unchanged.
Do not relax constraints to obtain a bitstream. A successful build is
not a successful hardware test. The exact generated bitstream is not
committed or copied into bin/. The workflow publishes it only on success.

## Stage A hardware acceptance - pending explicit approval

1. Review the PR, successful offline test, post-route timing, exact source
   and SHA256SUMS/build.ok. Check the actual top-level port and resolved
   CCF assignments. Only clk25 and led_n[7:0] are allowed; IO_WA_A3 / U1
   must remain unused. Confirm JP1 closed and V005 carrier routing.
2. Follow the existing [hardware preflight](../../docs/hardware/ulx5m/hardware-test-preflight.rst)
   and [guarded SRAM procedure](../ulx5m-bram/README.md#guarded-jtag-loading).
   Record normal walking LEDs and runtime revision 0100 first. Remove all
   power before changing SW1 to ON/ON; BTN2 released, JP1 unchanged.
   Start without Saleae attached. Tigard at 1.8 V, VTGT disconnected.
3. Require successful read-only TAP detection and same-session guarded
   volatile load using openocd/ulx5m-sram.cfg and the exact approved
   ulx5m-hazard3-smoke-SRAM-ONLY.bit. Require TAP ID 0x20000001; no load on invalid ID
   or IR capture; stop on any JTAG error. Do not use factory installers,
   DFU downloads, flash programming, or manual reset as a retry shortcut.
4. Record the LED sequence and require at least ten complete A5/5A pairs,
   no E1 or unexpected value. Repeat three independent SRAM configuration
   sessions subject to a successful JTAG guard each time. An OpenOCD
   completion message alone is not CPU execution evidence.
5. Remove all power; disconnect debug equipment, restore SW1 OFF/OFF,
   keep JP1 closed and BTN2 released. Verify autonomous walking-LED
   runtime, USB revision 0100 and read-only appIDLE GETSTATE. Stop and
   preserve evidence if restoration fails; do not write flash.

Record the exact image, receipt, tool version, configuration logs, LED
observations, repetitions and restored runtime. This is one-board initial
screening, not statistical qualification.

## Subsequent milestones (not part of this PR)

B. Add a small explicitly initialized-after-reset scratch RAM with
word/byte store/load, address alias and boundary tests. Evaluate adapting
ROM-to-RAM copy/readback to the actual Hazard3 AHB path; hold CPU and other
masters in reset until verified, and fail closed on mismatch.

C. Qualify actual headless SoC clock/reset and resident monitor startup
at 12 MHz, then UART, native SDRAM uncached tests and cache coherence,
SD SPI and headless Doom image loading. Audit the full wrapper's pinout
and toolchain before any load. Do not assume a successful Stage A
qualifies its different clock, debug reset path or SRAM implementation.

D. Add and physically qualify GateMate DVI/framebuffer and controls,
then demonstrate sustained playable Doom. Preserve the SERV recovery path
throughout; any persistent update is a separate approved task.
