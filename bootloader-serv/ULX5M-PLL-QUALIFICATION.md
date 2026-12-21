# ULX5M-GS 48 MHz USB PLL candidate qualification

The SERV primary, USB runtime secondary, maintenance and startup diagnostic
use the same explicit CC_PLL_ADV. Both banks must be
`01cb01106400640408206082` (nominal 1536 MHz DCO, nominal 48 MHz CLK0).
Do not revert to automatic CC_PLL: the earlier tool selected 47.5 MHz.
The old explicit 1920 MHz DCO configuration is not accepted by the qualifier.

The complete 96-bit field map, values, and reasons are documented beside
`CC_PLL_ADV` in `rtl/sysmgr_gatemate.v`. The mapping and divider selection
follow [nextpnr ff473630's GateMate packer](https://github.com/YosysHQ/nextpnr/blob/ff473630/himbaechel/uarch/gatemate/pack_clocking.cc)
and its [PLL search](https://github.com/YosysHQ/nextpnr/blob/ff473630/himbaechel/uarch/gatemate/pll.cc).
In particular, the packer interprets bit 87 (`PDIV0_MUX=1`) as the divided
output path; do not substitute the bare PLL core diagram's mux polarity.
The revised parameters change reference/PFD frequency from 5 to 1 MHz,
DCO from 1920 to 1536 MHz and output division from 40 to 32. The nominal
output stays 48 MHz. All non-divider settings are carried over unchanged,
not independently optimized for this board.

## Evidence and limitations

The December 18/19 V005 startup diagnostic investigation observed a loss of
raw PLL lock and the PLL clock for approximately 100 us with the old
1920 MHz DCO configuration, while the reference clock continued and
configuration reset and external reset were stable. The revised candidate
was monitored in SRAM for 60.013 s; no lock loss or bootloader reset was
observed during the 55.408 s after acquisition. This is preliminary
single-board evidence, not a comparative reliability qualification.

The same revised diagnostic was verified in primary flash, but its first
autonomous cold boot failed. Delayed external reset recovered startup.
Initial SPI configuration/POR remains a separate release blocker.
The installed diagnostic image is not a production release image. Its
hardware results do not automatically qualify a newly routed image.

## Offline acceptance

Use the existing pinned GateMate toolchain and seed 160. Require
the exact configuration guard, successful routing at the unchanged 25/48 MHz
constraints, source fingerprints, pack/command-ROM consistency and final
image qualification for the four selected USB-bearing build profiles:
runtime-capable primary, USB runtime secondary, SRAM-only maintenance and
startup diagnostic. Do not relax timing or bypass a failed check. The native LED-only secondary has no PLL.
The SERV regression workflow runs these profile builds without programming.

## Hardware acceptance (pending)

After reliable autonomous startup is established, test the exact identified
source revision, tool versions, build receipt and bitstream hashes.
Use a direct USB cable, no inline breakout/hub, and corrected native
session claiming (PR #29). Keep the POR investigation independent.

- Measure reference/2 (12.5 MHz) and PLL/2 (24 MHz) on the existing PR #30
  startup diagnostic witnesses (header pins 11 and 13). Verify carrier
  routing and bank voltage before passive probing. Calculate actual USB
  frequency from the divided output; include instrument timebase uncertainty.
  Full-speed USB nominal 48 MHz target: 47.88 to 48.12 MHz (+/-0.25%).
  Frequency alone does not establish USB signaling or jitter compliance.
- Monitor raw lock, configuration reset and bootloader reset for at least
  30 minutes after acquisition; no unexpected lock losses or resets.
  Use status-only long captures and short high-rate clock captures.
- Initial screen: 20 consecutive unassisted cold starts and 20 warm resets.
  Record acquisition and startup outcomes; distinguish inability to configure
  from post-configuration PLL loss.
- At least 10,000 control transfers on a direct connection, zero unexpected
  errors, retries or disconnects; stop and preserve evidence at first fault.
- Repeated read-only flash comparisons with identical hashes while monitoring
  lock; programming only with separate explicit authorization and verified
  backups, protected regions and complete postwrite readback.
- Ten BTN2 DFU entries and ten runtime-to-DFU returns/claims and secondary
  handoffs; verify the actual runtime USB clock too, not just walking LEDs.
- Preserve raw results, failures and exact artifacts. These counts are initial
  screening targets, not population reliability or USB certification.

No production bitstream replacement, flash programming, POR modification or
hardware acceptance is authorized or implied by this source-only change.
