# LED event diagnostic r4

Restore original 1920 MHz DCO, exact 16 MHz CPU. Apply over r2 or r3.
Keep r2 monitor. LED logical bits 7 and 6 light permanently after sampled
PLL readiness loss and CPU reset respectively. Physical LED numbering may
differ. Other six bits retain normal GPIO behavior.
Status presents=0xD1A6xxxx: low nibble sticky flags, bits 9:4 PLL event
count, bits 15:10 CPU reset event count. Counts saturate at 63.
For one event of each with flags 9, expect 0xD1A60419.
Counts are sampled reference-domain events, not guaranteed to catch short
pulses. Full reconfiguration clears them. No reset protection changes.
