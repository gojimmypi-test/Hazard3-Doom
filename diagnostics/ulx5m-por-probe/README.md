# ULX5M-GS V005 SRAM-only POR probe

This is an isolated, input-only diagnostic for reading POR_EN (IO_WA_A3,
ball U1). It is not a bootloader, production design or SPI image.
**Never install it in flash.** Do not bridge JP1 or drive POR_EN as part of
this procedure. It intentionally uses the otherwise reserved POR pin; it
must not be added to any production build or weaken the POR safety gate.

Recovered source from the Dec 18, 2026 experiment is included for review.
It uses an input buffer with pulls and keeper disabled, and two active-high
LED outputs:

| D0 | D1 | Sampled state |
|---|---|---|
| off | on | Low |
| on | off | High |

The original SRAM test on V005 showed D0 off and D1 on. The routed
diagnostic reported GPIO.BANK_CFG 1. This is consistent with POR_EN low
and an open JP1; it does not independently establish the physical jumper
state, the high-state behavior, or the cause of cold-start failures.
Reconfiguring the GPIO bank may affect JTAG access; power cycling returns
to normal configuration.

## Preservation checkpoint

The original files remain on D7 in the operator's
`~/workspace/ULX5M-por-probe/` directory:

- `por_probe.v`
- `por_probe.ccf`
- `por_probe.bit`

The experimentally loaded bitstream was reported as SHA-256:

`6f4b0299eb43e7947e16d1d4948c5e9384b1c4f44088e58f7651ac5213bac857`

This draft has recovered source but **not** the original binary or exact
source-file hashes. Before merge, compare the recovered files against the
original D7 files, preserve their exact bytes, independently verify the
binary hash and review the actual routed input-only assignment. Preserve
the verified binary as `bin/fpga_ulx5m_gs_por_probe-SRAM-ONLY.bit` only
after independent review and regenerate the bin inventory. Do not rebuild
and label a replacement as the tested binary. Do not run a hardware test
merely to recover the already-tested artifact.

## Historical offline build

The original seed-160 build was reported using the following commands in
the standalone diagnostic directory (no hardware operation):

```sh
yosys -p 'read_verilog por_probe.v; synth_gatemate -top top -luttree -nomx8 -json por_probe.json'
nextpnr-himbaechel --device CCGM1A1 --json por_probe.json -o ccf=por_probe.ccf -o out=por_probe.txt --seed 160
gmpack por_probe.txt por_probe.bit
```

This record is not authorization to load a new image or alter the board.
