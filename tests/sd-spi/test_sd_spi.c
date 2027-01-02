/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static uint32_t mock_read(unsigned offset);
static void mock_write(unsigned offset, uint32_t value);
#define SD_SPI_READ(offset) mock_read(offset)
#define SD_SPI_WRITE(offset, value) mock_write(offset, value)
#include "../../src/sd_spi.c"

static unsigned cs, div, rx, transfers, deselected, pos, cmd, selected;
static unsigned first_command[6], cmd0_count, slow_div;
static int present, stuck, stick_on_write, frozen;
static uint32_t ticks;
static char output[8192];
static size_t output_len;

void hazard3_console_putc(uint8_t value)
{
    assert(output_len + 1 < sizeof(output));
    output[output_len++] = (char)value;
    output[output_len] = 0;
}
void hazard3_console_puts(const char* s)
{
    while (*s) hazard3_console_putc((uint8_t)*s++);
}
void hazard3_console_put_hex32(uint32_t value)
{
    char buf[12];
    snprintf(buf, sizeof(buf), "0x%08X", (unsigned)value);
    hazard3_console_puts(buf);
}
uint32_t hazard3_ticks_ms(void) { return ticks; }

static uint32_t mock_read(unsigned offset)
{
    switch (offset) {
    case SD_CTRL: return cs;
    case SD_CLKDIV: return div;
    case SD_DATA: return rx;
    case SD_STATUS: return stuck;
    default: assert(0); return 0;
    }
}
static void mock_write(unsigned offset, uint32_t value)
{
    switch (offset) {
    case SD_CTRL:
        if (cs && !value) {
            pos = 0;
            ++selected;
        }
        cs = value;
        return;
    case SD_CLKDIV:
        assert(!stuck);
        div = value;
        if (value == SD_DIAG_SLOW_DIV) slow_div = value;
        return;
    case SD_DATA:
        assert(!stuck);
        ++transfers;
        if (!frozen) ++ticks;
        if (stick_on_write) stuck = 1;
        rx = 0xff;
        if (cs) {
            assert(value == 0xff);
            ++deselected;
            return;
        }
        if (pos == 0) assert(value == 0xff);
        if (pos == 1) {
            cmd = value & 63;
            assert(cmd == 0 || cmd == 8 || cmd == 55 || cmd == 41 ||
                cmd == 58 || cmd == 16);
            if (cmd == 0) ++cmd0_count;
        }
        if (cmd == 0 && pos >= 1 && pos <= 6) first_command[pos - 1] = value;
        if (present) {
            if (pos == 7) {
                rx = cmd == 0 || cmd == 8 || cmd == 55 ? 1 : 0;
            } else if (cmd == 8 && pos >= 8 && pos <= 11) {
                const unsigned r7[] = {0, 0, 1, 0xaa};
                rx = r7[pos - 8];
            } else if (cmd == 58 && pos >= 8 && pos <= 11) {
                const unsigned ocr[] = {0xc0, 0xff, 0x80, 0};
                rx = ocr[pos - 8];
            }
        }
        ++pos;
        return;
    default: assert(0);
    }
}
static void reset(int card_present)
{
    cs = 1; div = 124; rx = 0xff; transfers = deselected = pos = cmd = selected = 0;
    cmd0_count = slow_div = 0; ticks = 0; present = card_present;
    stuck = stick_on_write = frozen = 0;
    output_len = 0; output[0] = 0;
}

int main(void)
{
    hazard3_sd_card_t card;
    reset(0);
    assert(!hazard3_sd_diagnostic(SD_DIAG_INFO));
    assert(strstr(output, "CPU Hz=12500000 divider=124 SPI Hz=50000"));
    assert(!transfers && !selected);
    assert(!hazard3_sd_diagnostic(SD_DIAG_HELP));
    assert(!transfers && !selected);
    reset(0);
    assert(hazard3_sd_diagnostic(SD_DIAG_IDLE));
    assert(transfers == 1 && deselected == 1 && cs && div == 124);
    reset(0);
    assert(hazard3_sd_diagnostic(SD_DIAG_CLOCKS));
    assert(transfers == 10 && deselected == 10 && cs && div == 124);
    reset(0);
    div = 1;
    assert(hazard3_sd_diagnostic(SD_DIAG_CMD0));
    assert(cmd0_count == 1 && deselected == 11 && cs && div == 1);
    assert(first_command[0] == 0x40 && first_command[5] == 0x95);
    for (unsigned i = 1; i < 5; ++i) assert(first_command[i] == 0);
    assert(strstr(output, "TX: FF 40 00 00 00 00 95"));
    assert(strstr(output, "R1=FF poll_bytes=16"));
    assert(strstr(output, "SD diagnostic: FAIL"));
    reset(1);
    assert(hazard3_sd_diagnostic(SD_DIAG_CMD0));
    assert(strstr(output, "R1=01 poll_bytes=1"));
    assert(strstr(output, "SD diagnostic: PASS"));
    reset(1);
    assert(hazard3_sd_diagnostic(SD_DIAG_PROBE));
    assert(cmd0_count == 1 && selected == 5 && div == 124 && cs);
    assert(strstr(output, "sd_initialized=YES type=SDHC/SDXC"));
    assert(strstr(output, "SD diagnostic: PASS"));
    reset(1);
    assert(hazard3_sd_diagnostic(SD_DIAG_SLOW));
    assert(slow_div == 249 && div == 124 && cs);
    assert(strstr(output, "SPI Hz=25000"));
    assert(strstr(output, "SD diagnostic: PASS"));
    reset(0);
    frozen = 1;
    assert(hazard3_sd_diagnostic(SD_DIAG_PROBE));
    assert(cmd0_count == SD_DIAG_TRY_LIMIT && div == 124 && cs);
    assert(strstr(output, "SD diagnostic: FAIL"));
    reset(0);
    stuck = 1;
    assert(!hazard3_sd_diagnostic(SD_DIAG_CLOCKS));
    assert(!transfers);
    reset(0);
    stick_on_write = 1;
    assert(hazard3_sd_diagnostic(SD_DIAG_CMD0));
    assert(transfers == 1 && cs);
    assert(strstr(output, "BUSY timeout"));
    assert(strstr(output, "SD diagnostic: FAIL"));
    reset(1);
    assert(hazard3_sd_init(&card));
    assert(card.initialized && card.high_capacity && div == 1 && cs);
    assert(!output_len); /* No diagnostic output during normal init. */
    puts("PASS: SD SPI diagnostics and normal initialization");
    return 0;
}
