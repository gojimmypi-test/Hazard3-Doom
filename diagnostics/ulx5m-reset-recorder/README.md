# ULX5M reset recorder experiment

Use only a new volatile SRAM bitstream. Preserve the qualified bitstream and
existing headless-guard image (CRC32 99AC8A10). Build at 16 MHz, seed 53,
uncached SDRAM, using the existing build script. Check timing and monitor map
(stack bottom >= 0xc000) before loading. Use `bash ulx5m-doom-test.sh headless-guard reuse`.
Capture the entire UART session including startup and subsequent restart.

Recorder flags (sticky after all four inputs first become healthy):
bit 0 clock not ready; bit 1 button reset; bit 2 configuration reset;
bit 3 actual CPU reset. Boot count increments on monitor main entry.
Fault count increments after recording unexpected trap CSRs; timer IRQs excluded.
Flags are sampled at 25 MHz, synchronized into the system clock. Short pulses
can be missed. No event counters for reset edges in this first experiment.
Registers use configuration initialization, not CPU reset. Verify initialization
and retention on hardware; power loss or reconfiguration can erase evidence.
A boot count increment without flags suggests software reentry, but does not
prove it. Fault writes are not atomic if reset interrupts the sequence.

First boot should show flags=0, boots=1, faults=0. If feasible, test a deliberate
button reset before uploading Doom; confirm flags and boot count survive.
Reprogram volatile SRAM to clear the experiment before the Doom run.
No flash writes. No SD card needed. Other board tops leave the new SoC output
unconnected. The diagnostic changes placement and must be timing qualified.
