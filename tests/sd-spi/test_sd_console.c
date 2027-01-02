/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdio.h>
#include "src/sao_console.h"
#include "src/sd_boot.h"
#include "doom/hazard3_sao.h"

static unsigned calls, last;
static void putc_noop(uint8_t c) { (void)c; }
static void puts_noop(const char* s) { (void)s; }
void hazard3_sd_boot_diagnostic(hazard3_sd_diag_t action) { ++calls; last = action; }
uint32_t hazard3_sao_bridge_id(void) { return 0; }
uint32_t hazard3_sao_bridge_version(void) { return 0; }
uint32_t hazard3_sao_status(void) { return 0; }
void hazard3_sao_init(uint32_t sys, uint32_t hz) { (void)sys; (void)hz; }
int hazard3_sao_recover(void) { return 0; }
int hazard3_sao_probe(uint8_t addr) { (void)addr; return 0; }
size_t hazard3_sao_scan(uint8_t* addr, size_t n) { (void)addr; (void)n; return 0; }
int hazard3_sao_read_reg8(uint8_t a, uint8_t r, uint8_t* v)
{ (void)a; (void)r; *v = 0; return 0; }
int hazard3_sao_write_reg8(uint8_t a, uint8_t r, uint8_t v)
{ (void)a; (void)r; (void)v; return 0; }
void hazard3_i2cdriver_hdmi_run(void) {}

static void feed(const char* s)
{
    while (*s) assert(hazard3_sao_console_feed((uint8_t)*s++) ==
        HAZARD3_SAO_CONSOLE_CONSUMED);
}
int main(void)
{
    hazard3_sao_console_init(putc_noop, puts_noop, 12500000u);
    feed("sd info\r\n");
    assert(calls == 1 && last == SD_DIAG_INFO);
    feed("SD IDLE\n"); assert(last == SD_DIAG_IDLE);
    feed("sd clocks\r"); assert(last == SD_DIAG_CLOCKS);
    feed("sd cmd0\r"); assert(last == SD_DIAG_CMD0);
    feed("sd probe\r"); assert(last == SD_DIAG_PROBE);
    feed("sd slow\r"); assert(last == SD_DIAG_SLOW);
    feed("sd help\r"); assert(last == SD_DIAG_HELP);
    feed("sd cmd0 extra\r"); assert(last == SD_DIAG_HELP);
    assert(calls == 8);
    feed("sd ");
    for (unsigned i = 0; i < 100; ++i) feed("b");
    feed("\r\n");
    assert(calls == 8);
    assert(hazard3_sao_console_feed('b') == HAZARD3_SAO_CONSOLE_NOT_CONSUMED);
    assert(hazard3_sao_console_feed('c') == HAZARD3_SAO_CONSOLE_NOT_CONSUMED);
    feed("s");
    assert(hazard3_sao_console_feed('\r') == HAZARD3_SAO_CONSOLE_STATUS);
    feed("\n");
    feed("sao info\r\ni2c scan\r\n");
    assert(calls == 8);
    puts("PASS: opt-in SD console dispatch and existing command routing");
    return 0;
}
