/* -----------------------------------------------------------------------------
 * File:        sd_spi.c
 * Path:        src/sd_spi.c
 *
 * Project:     Hazard3-Doom
 * Purpose:     Implement the resident monitor SD-card SPI transport and block-
 *              read operations.
 *
 * Copyright (c) 2026 gojimmypi
 *
 * Licensed under the Apache License, Version 2.0.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * This software is provided under the terms of the applicable license.
 * See LICENSES/Apache-2.0.txt for the complete license terms.
 * See LICENSING.md for project licensing policy and scope.
 * -------------------------------------------------------------------------- */

#include <stdint.h>

#include "sd_spi.h"
#include "doom/hazard3_platform.h"

#define SD_SPI_BASE        0x4000a000u
#ifndef SD_SPI_READ
#define SD_SPI_READ(offset) (*(volatile uint32_t *)(SD_SPI_BASE + (offset)))
#define SD_SPI_WRITE(offset, value) (SD_SPI_READ(offset) = (value))
#endif
#define SD_CTRL            0x00u
#define SD_CLKDIV          0x04u
#define SD_DATA            0x08u
#define SD_STATUS          0x0cu

#ifndef HAZARD3_SYS_CLK_HZ
#define HAZARD3_SYS_CLK_HZ 50000000u
#endif

#define SD_SPI_STATUS_BUSY (1u << 0)
#define SD_SPI_CS_HIGH     1u
#define SD_SPI_CS_LOW      0u
#define SD_SPI_SLOW_DIV    124u
#define SD_SPI_FAST_DIV    1u
#define SD_DIAG_SLOW_DIV   ((HAZARD3_SYS_CLK_HZ + 49999u) / 50000u - 1u)
#define SD_DIAG_POLL_LIMIT 1000000u
#define SD_DIAG_TRY_LIMIT  512u

#define SD_CMD0            0u
#define SD_CMD8            8u
#define SD_CMD16           16u
#define SD_CMD17           17u
#define SD_CMD41           41u
#define SD_CMD55           55u
#define SD_CMD58           58u

#define SD_R1_IDLE         0x01u
#define SD_R1_ILLEGAL      0x04u
#define SD_DATA_TOKEN      0xfeu
#define SD_TIMEOUT_MS      1500u
#define SD_TOKEN_TIMEOUT_MS 500u


#if HAZARD3_ULX5M_SD_DIAGNOSTICS
/* Trace only the first transaction of each command in a diagnostic run.
 * Collect bytes in SRAM and print after CS is released, not between clocks.
 * The largest transaction is 7 + 16 + 4 + 1 bytes. */
static uint8_t diag_tx[28], diag_rx[28];
static uint32_t diag_seen;
static unsigned int diag_count, diag_polls;
static uint8_t diag_r1;
static int diag_command;
static int diag_active, diag_trace, diag_fault;

static void diag_hex8(uint8_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    hazard3_console_putc((uint8_t)digits[value >> 4]);
    hazard3_console_putc((uint8_t)digits[value & 15u]);
}

static void diag_uint(uint32_t value)
{
    char digits[10];
    unsigned int n = 0;
    do {
        digits[n++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0u);
    while (n != 0u) hazard3_console_putc((uint8_t)digits[--n]);
}

static void diag_dump(void)
{
    if (!diag_trace) return;
    hazard3_console_puts("TX:");
    for (unsigned int i = 0; i < diag_count; ++i) {
        hazard3_console_putc(' ');
        diag_hex8(diag_tx[i]);
    }
    hazard3_console_puts("\r\nRX:");
    for (unsigned int i = 0; i < diag_count; ++i) {
        hazard3_console_putc(' ');
        diag_hex8(diag_rx[i]);
    }
    hazard3_console_puts("\r\n");
    if (diag_command) {
        hazard3_console_puts("R1=");
        diag_hex8(diag_r1);
        hazard3_console_puts(" poll_bytes=");
        diag_uint(diag_polls);
        hazard3_console_puts((diag_r1 & 0x80u) ? " (no valid R1)\r\n" : "\r\n");
    }
    diag_command = 0;
    diag_trace = 0;
    diag_count = 0;
}

static int spi_wait(void)
{
    uint32_t remaining = SD_DIAG_POLL_LIMIT;
    while ((SD_SPI_READ(SD_STATUS) & SD_SPI_STATUS_BUSY) != 0u) {
        /* Do not depend on timer interrupts to escape a stuck BUSY bit. */
        if (diag_active && --remaining == 0u) {
            diag_fault = 1;
            return 0;
        }
    }
    return 1;
}

#else
#define diag_active 0
#define diag_fault 0
#define diag_dump() ((void)0)
static int spi_wait(void)
{
    while ((SD_SPI_READ(SD_STATUS) & SD_SPI_STATUS_BUSY) != 0u) {
    }
    return 1;
}
#endif

static uint8_t spi_transfer(uint8_t value)
{
    uint8_t rx;
    if (diag_fault || !spi_wait()) return 0xffu;
    SD_SPI_WRITE(SD_DATA, value);
    if (!spi_wait()) return 0xffu;
    rx = (uint8_t)SD_SPI_READ(SD_DATA);
#if HAZARD3_ULX5M_SD_DIAGNOSTICS
    if (diag_trace && diag_count < sizeof(diag_tx)) {
        diag_tx[diag_count] = value;
        diag_rx[diag_count++] = rx;
    }
#endif
    return rx;
}

static void deselect_card(void)
{
    SD_SPI_WRITE(SD_CTRL, SD_SPI_CS_HIGH);
    (void)spi_transfer(0xffu);
    diag_dump();
}

static void select_card(void)
{
    if (!diag_fault) SD_SPI_WRITE(SD_CTRL, SD_SPI_CS_LOW);
}

static void startup_clocks(unsigned int bytes, uint32_t divider)
{
    SD_SPI_WRITE(SD_CTRL, SD_SPI_CS_HIGH);
    SD_SPI_WRITE(SD_CLKDIV, divider);
#if HAZARD3_ULX5M_SD_DIAGNOSTICS
    if (diag_active) {
        if (SD_SPI_READ(SD_CLKDIV) != divider ||
            SD_SPI_READ(SD_CTRL) != SD_SPI_CS_HIGH) {
            diag_fault = 1;
            hazard3_console_puts("SD: register readback failed\r\n");
            return;
        }
        diag_trace = 1;
        diag_command = 0;
        diag_count = 0;
    }
#endif
    for (unsigned int i = 0; i < bytes; ++i) (void)spi_transfer(0xffu);
    diag_dump();
}

static uint8_t command_crc(uint8_t command)
{
    if (command == SD_CMD0) {
        return 0x95u;
    }
    if (command == SD_CMD8) {
        return 0x87u;
    }
    return 0x01u;
}

static uint8_t command_begin(uint8_t command, uint32_t argument)
{
    uint8_t response = 0xffu;

#if HAZARD3_ULX5M_SD_DIAGNOSTICS
    if (diag_active) {
        /* CMD0, 8, 16, 41, 55, 58 have distinct low five bits. */
        uint32_t mask = 1u << (command & 31u);
        diag_trace = (diag_seen & mask) == 0u;
        diag_seen |= mask;
        diag_count = 0;
        diag_command = 1;
        diag_polls = 0;
    }
#endif
    select_card();
    (void)spi_transfer(0xffu);
    (void)spi_transfer((uint8_t)(0x40u | command));
    (void)spi_transfer((uint8_t)(argument >> 24));
    (void)spi_transfer((uint8_t)(argument >> 16));
    (void)spi_transfer((uint8_t)(argument >> 8));
    (void)spi_transfer((uint8_t)argument);
    (void)spi_transfer(command_crc(command));

    for (uint32_t i = 0u; i < 16u; ++i) {
        response = spi_transfer(0xffu);
#if HAZARD3_ULX5M_SD_DIAGNOSTICS
        if (diag_active && !diag_fault) ++diag_polls;
#endif
        if ((response & 0x80u) == 0u) {
            break;
        }
    }
#if HAZARD3_ULX5M_SD_DIAGNOSTICS
    if (diag_active) diag_r1 = response;
#endif
    return response;
}

static uint8_t command_simple(uint8_t command, uint32_t argument)
{
    uint8_t response = command_begin(command, argument);
    deselect_card();
    return response;
}

static uint32_t read_be32(void)
{
    uint32_t value = (uint32_t)spi_transfer(0xffu) << 24;
    value |= (uint32_t)spi_transfer(0xffu) << 16;
    value |= (uint32_t)spi_transfer(0xffu) << 8;
    value |= (uint32_t)spi_transfer(0xffu);
    return value;
}

static int sd_init(hazard3_sd_card_t* card, uint32_t divider)
{
    uint32_t start;
    uint8_t response;
    uint32_t r7 = 0u;
    uint32_t ocr;
    int version2 = 0;
    unsigned int tries = 0;

    if (card == (hazard3_sd_card_t*)0) {
        return 0;
    }

    card->initialized = 0u;
    card->high_capacity = 0u;
    card->ocr = 0u;

    startup_clocks(10u, divider);

    start = hazard3_ticks_ms();
    do {
        response = command_simple(SD_CMD0, 0u);
        if (response == SD_R1_IDLE) {
            break;
        }
    } while (!diag_fault && (!diag_active || ++tries < SD_DIAG_TRY_LIMIT) &&
        (uint32_t)(hazard3_ticks_ms() - start) < SD_TIMEOUT_MS);

    if (response != SD_R1_IDLE) {
        hazard3_console_puts("SD: CMD0 failed r1=");
        hazard3_console_put_hex32(response);
        hazard3_console_puts("\r\n");
        return 0;
    }

    response = command_begin(SD_CMD8, 0x000001aau);
    if (response == SD_R1_IDLE) {
        r7 = read_be32();
        version2 = (r7 & 0xfffu) == 0x1aau;
        if (diag_active && !version2) {
            deselect_card();
            hazard3_console_puts("SD: invalid CMD8 echo\r\n");
            return 0;
        }
    } else if ((response & 0x80u) == 0u && (response & SD_R1_ILLEGAL) != 0u) {
        version2 = 0;
    } else {
        deselect_card();
        hazard3_console_puts("SD: CMD8 failed r1=");
        hazard3_console_put_hex32(response);
        hazard3_console_puts("\r\n");
        return 0;
    }
    deselect_card();

    start = hazard3_ticks_ms();
    tries = 0;
    for (;;) {
        response = command_simple(SD_CMD55, 0u);
        if (response > SD_R1_IDLE) {
            break;
        }
        response = command_simple(SD_CMD41,
            version2 ? 0x40000000u : 0u);
        if (response == 0u) {
            break;
        }
        if (diag_fault || (diag_active && ++tries >= SD_DIAG_TRY_LIMIT) ||
            (uint32_t)(hazard3_ticks_ms() - start) >= SD_TIMEOUT_MS) {
            break;
        }
    }
    if (response != 0u) {
        hazard3_console_puts("SD: ACMD41 failed r1=");
        hazard3_console_put_hex32(response);
        hazard3_console_puts("\r\n");
        return 0;
    }

    response = command_begin(SD_CMD58, 0u);
    if (response != 0u) {
        deselect_card();
        hazard3_console_puts("SD: CMD58 failed r1=");
        hazard3_console_put_hex32(response);
        hazard3_console_puts("\r\n");
        return 0;
    }
    ocr = read_be32();
    deselect_card();

    card->ocr = ocr;
    card->high_capacity = (version2 && (ocr & 0x40000000u) != 0u) ? 1u : 0u;

    if (card->high_capacity == 0u) {
        response = command_simple(SD_CMD16, 512u);
        if (response != 0u) {
            hazard3_console_puts("SD: CMD16 failed r1=");
            hazard3_console_put_hex32(response);
            hazard3_console_puts("\r\n");
            return 0;
        }
    }

    if (diag_fault) return 0;
    if (!diag_active) SD_SPI_WRITE(SD_CLKDIV, SD_SPI_FAST_DIV);
    card->initialized = 1u;
    return 1;
}

int hazard3_sd_init(hazard3_sd_card_t* card)
{
    return sd_init(card, SD_SPI_SLOW_DIV);
}

#if HAZARD3_ULX5M_SD_DIAGNOSTICS
static void diag_frequency(uint32_t divider)
{
    hazard3_console_puts(" divider=");
    diag_uint(divider);
    hazard3_console_puts(" SPI Hz=");
    diag_uint(HAZARD3_SYS_CLK_HZ / (2u * (divider + 1u)));
    hazard3_console_puts("\r\n");
}

int hazard3_sd_diagnostic(hazard3_sd_diag_t action)
{
    uint32_t saved_div, divider;
    uint32_t start;
    hazard3_sd_card_t card;
    int ok = 1;

    if (action == SD_DIAG_HELP) {
        hazard3_console_puts("sd info|idle|clocks|cmd0|probe|slow|help\r\n"
            "idle: 8 deselected clocks; clocks: 80; cmd0: one CMD0.\r\n"
            "probe: init only; slow: init at <=25000 Hz. No FAT or writes.\r\n");
        return 0;
    }

    saved_div = SD_SPI_READ(SD_CLKDIV) & 0xffffu;
    if (action == SD_DIAG_INFO) {
        hazard3_console_puts("SD SPI mode 0, MSB first; CPU Hz=");
        diag_uint(HAZARD3_SYS_CLK_HZ);
        diag_frequency(saved_div);
        hazard3_console_puts("CTRL=");
        hazard3_console_put_hex32(SD_SPI_READ(SD_CTRL));
        hazard3_console_puts(" STATUS=");
        hazard3_console_put_hex32(SD_SPI_READ(SD_STATUS));
        hazard3_console_puts(" last RX=");
        diag_hex8((uint8_t)SD_SPI_READ(SD_DATA));
        hazard3_console_puts("\r\nNo live MISO register.\r\n");
        return 0;
    }

    if ((SD_SPI_READ(SD_STATUS) & SD_SPI_STATUS_BUSY) ||
        SD_SPI_READ(SD_CTRL) != SD_SPI_CS_HIGH) {
        hazard3_console_puts("SD: controller not idle; diagnostic refused.\r\n");
        return 0;
    }
    divider = action == SD_DIAG_SLOW ? SD_DIAG_SLOW_DIV : SD_SPI_SLOW_DIV;
    hazard3_console_puts("SD diagnostic");
    diag_frequency(divider);
    hazard3_console_puts("RX sampled during clocks, not live pin voltage.\r\n");
    diag_active = 1;
    diag_trace = diag_fault = diag_command = 0;
    diag_seen = 0;
    start = hazard3_ticks_ms();

    if (action == SD_DIAG_IDLE || action == SD_DIAG_CLOCKS ||
        action == SD_DIAG_CMD0) {
        startup_clocks(action == SD_DIAG_IDLE ? 1u : 10u, divider);
        if (action == SD_DIAG_CMD0 && !diag_fault) {
            ok = command_simple(SD_CMD0, 0u) == SD_R1_IDLE;
        }
    } else {
        ok = sd_init(&card, divider);
        hazard3_sd_print_status(&card);
    }

    SD_SPI_WRITE(SD_CTRL, SD_SPI_CS_HIGH);
    if (spi_wait()) {
        SD_SPI_WRITE(SD_CLKDIV, saved_div);
        if (SD_SPI_READ(SD_CLKDIV) != saved_div ||
            SD_SPI_READ(SD_CTRL) != SD_SPI_CS_HIGH) diag_fault = 1;
    } else {
        hazard3_console_puts("SD: divider restore blocked by BUSY.\r\n");
    }
    if (diag_fault) hazard3_console_puts("SD: SPI BUSY timeout or register fault.\r\n");
    hazard3_console_puts(ok && !diag_fault ? "SD diagnostic: PASS" : "SD diagnostic: FAIL");
    hazard3_console_puts(" elapsed ms=");
    diag_uint((uint32_t)(hazard3_ticks_ms() - start));
    hazard3_console_puts("\r\n");
    diag_active = diag_trace = diag_fault = diag_command = 0;
    return 1;
}

#endif

int hazard3_sd_read_block(const hazard3_sd_card_t* card, uint32_t lba,
    uint8_t* block512)
{
    uint32_t argument;
    uint32_t start;
    uint8_t response;
    uint8_t token = 0xffu;

    if (card == (const hazard3_sd_card_t*)0 || block512 == (uint8_t*)0 ||
        card->initialized == 0u) {
        return 0;
    }

    argument = card->high_capacity != 0u ? lba : lba * 512u;
    response = command_begin(SD_CMD17, argument);
    if (response != 0u) {
        deselect_card();
        return 0;
    }

    start = hazard3_ticks_ms();
    do {
        token = spi_transfer(0xffu);
        if (token == SD_DATA_TOKEN) {
            break;
        }
    } while ((uint32_t)(hazard3_ticks_ms() - start) < SD_TOKEN_TIMEOUT_MS);

    if (token != SD_DATA_TOKEN) {
        deselect_card();
        return 0;
    }

    for (uint32_t i = 0u; i < 512u; ++i) {
        block512[i] = spi_transfer(0xffu);
    }
    (void)spi_transfer(0xffu);
    (void)spi_transfer(0xffu);
    deselect_card();
    return 1;
}

void hazard3_sd_print_status(const hazard3_sd_card_t* card)
{
    hazard3_console_puts("sd_initialized=");
    hazard3_console_puts(card != (const hazard3_sd_card_t*)0 &&
        card->initialized != 0u ? "YES" : "NO");
    if (card != (const hazard3_sd_card_t*)0) {
        hazard3_console_puts(" type=");
        hazard3_console_puts(card->high_capacity != 0u ? "SDHC/SDXC" : "SDSC");
        hazard3_console_puts(" ocr=");
        hazard3_console_put_hex32(card->ocr);
    }
    hazard3_console_puts("\r\n");
}
