# Opt-in SD SPI diagnostics

The ULX5M-GS headless build enables these commands by default. Other
board builds retain their existing feature set. The diagnostic profile
omits only the HDMI I2CDriver GUI (not usable on the headless ULX5M);
SAO/I2C serial commands remain available. The 16 KiB stack reservation
is unchanged. To build an ULX5M monitor without the diagnostics, set
HAZARD3_ULX5M_SD_DIAGNOSTICS=0. To build just the diagnostic monitor:

```sh
HAZARD3_MEMORY_PROFILE=32m HAZARD3_SYS_CLK_HZ=12500000 \
HAZARD3_ULX5M_SD_DIAGNOSTICS=1 ./scripts/build.sh
```

At the resident monitor prompt, enter a complete command followed by Enter.

| Command | Operation |
| --- | --- |
| `sd info` | Read registers, configured CPU/SPI frequency, last received byte |
| `sd idle` | Clock one FF byte with CS high; observe sampled MISO bits |
| `sd clocks` | Clock ten FF bytes (80 clocks) with CS high |
| `sd cmd0` | Startup clocks followed by one CMD0 attempt |
| `sd probe` | Full card initialization only, with bounded retries |
| `sd slow` | Same initialization at no more than 25 kHz |
| `sd help` | List diagnostics |

At 12.5 MHz, the normal initialization divider 124 gives 50 kHz, divider
249 gives 25 kHz, and the normal data divider 1 gives 3.125 MHz.
The displayed frequency is calculated from the firmware's clock setting,
not measured. DATA readback is the last sampled byte, not live MISO.

For a Saleae capture, first verify card VDD, then start a capture and enter
`sd clocks` or `sd cmd0`. Repeat for CS, CLK, MOSI and MISO. CMD0 should
send 40 00 00 00 00 95 and return R1=01. TX/RX are chronological paired
bytes, including leading FF, response polling, optional R7/OCR bytes and
the trailing deselected FF. The first transaction per command is dumped
after CS is released; retries are not dumped. poll_bytes is the number
of response polling bytes; elapsed ms includes console output and is not
an electrical timing measurement. R1=FF means no valid response, not
proof of a missing card, a particular voltage or a broken pin.

No diagnostic mounts FAT, writes sectors, loads assets or launches Doom.
Active commands leave CS high, restore the saved divider when BUSY clears,
and invalidate cached card/FAT state because the card may have reset.
Use the unchanged b command to reinitialize and load from SD afterward
only when desired. c continues to report the boot state. Existing resident
Doom image and IWAD are not invalidated by these commands. Loading a new
FPGA bitstream to install the monitor is a separate hardware operation.

A stuck BUSY is bounded by a software polling limit; if it prevents divider
restoration, the monitor reports it. A frozen timer is bounded by a retry
count. The interface cannot detect physical pin voltage or continuity.
The normal SD boot uses the existing 124/1 dividers.

## Host regression

From the repository root, with a native C compiler installed:

```sh
python3 tests/test_sd_spi.py -v
```

No hardware or RISC-V compiler is required for this mocked test. The test
is also discovered by the existing Software CI host-tool unittest job.
