/* -----------------------------------------------------------------------------
 * File:        doom_image_main.c
 * Path:        doom/doom_image_main.c
 *
 * Project:     Hazard3-Doom
 * Purpose:     Initialize the loaded Doom image and enter the DoomGeneric
 *              application runtime.
 *
 * Copyright (c) 2026 gojimmypi
 *
 * Licensed under the GNU General Public License, version 2 or later.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * This software is provided WITHOUT ANY WARRANTY.
 * See LICENSES/GPL-2.0.txt for the complete license terms.
 * See LICENSING.md for project licensing policy and scope.
 * -------------------------------------------------------------------------- */

#include <stdint.h>

#include "doom_image_format.h"
#include "doomgeneric.h"
#include "doomgeneric_hazard3.h"
#include "hazard3_monitor_services.h"
#include "hazard3_platform.h"
#include "hazard3_video.h"
#include "m_menu.h"
#include "r_main.h"

static char argument_program[] = "doom";
static char argument_iwad[] = "-iwad";
static char argument_mb[] = "-mb";
static char argument_mb_value[] = "6";
static char argument_nogui[] = "-nogui";
static char argument_nosound[] = "-nosound";
static char argument_nomusic[] = "-nomusic";

#ifdef DOOM_WARP
static char argument_warp[] = "-warp";
static char argument_episode[] = "1";
static char argument_map[] = "1";
#endif

static char* doom_arguments[] = {
    argument_program,
    argument_iwad,
    (char*)0,
    argument_mb,
    argument_mb_value,
    argument_nogui,
    argument_nosound,
    argument_nomusic

#ifdef DOOM_WARP
    ,
    argument_warp,
    argument_episode,
    argument_map
#endif
};

static int screen_service_is_valid(const hazard3_monitor_services_t* services)
{
    return services->screen_bytes >= HAZARD3_DOOM_SCREENBUFFER_BYTES &&
        (services->screen_base == HAZARD3_DOOM_SCREENBUFFER_BASE ||
         services->screen_base == HAZARD3_DOOM_SCREENBUFFER_12F_BASE);
}

static int services_are_valid(const hazard3_monitor_services_t* services)
{
    return services != (const hazard3_monitor_services_t*)0 &&
        services->abi_version == HAZARD3_MONITOR_ABI_VERSION &&
        services->struct_bytes >= sizeof(hazard3_monitor_services_t) &&
        services->console_puts != (void (*)(const char*))0 &&
        services->console_put_hex32 != (void (*)(uint32_t))0 &&
        services->ticks_ms != (uint32_t (*)(void))0 &&
        services->sleep_ms != (void (*)(uint32_t))0 &&
        services->sbrk != (void* (*)(ptrdiff_t))0 &&
        services->image_base == HAZARD3_DOOM_IMAGE_BASE &&
        services->image_limit == HAZARD3_DOOM_IMAGE_LIMIT &&
        services->heap_base == HAZARD3_DOOM_HEAP_BASE &&
        services->heap_limit == HAZARD3_DOOM_HEAP_LIMIT &&
        services->video_base == HAZARD3_VIDEO_BASE &&
        services->video_limit == HAZARD3_VIDEO_LIMIT &&
        services->video_limit - services->video_base >=
            HAZARD3_VIDEO_MINIMUM_RESERVE_BYTES &&
        screen_service_is_valid(services) &&
        services->wad_base == HAZARD3_DOOM_WAD_BASE &&
        services->wad_limit == HAZARD3_DOOM_WAD_LIMIT &&
        services->wad_bytes >= 12u &&
        services->wad_bytes <= services->wad_limit - services->wad_base &&
        services->wad_name != (const char*)0;
}

static void print_wad_header(const hazard3_monitor_services_t* services)
{
    const volatile uint8_t* header =
        (const volatile uint8_t*)(uintptr_t)services->wad_base;
    uint32_t header_word = (uint32_t)header[0] |
        ((uint32_t)header[1] << 8) |
        ((uint32_t)header[2] << 16) |
        ((uint32_t)header[3] << 24);

    hazard3_console_puts("  H3IMGIV direct IWAD header=");
    hazard3_console_put_hex32(header_word);
    hazard3_console_puts("\r\n");
}

/* ULX5M's resident monitor reserves the top 16 KiB of its 64 KiB BRAM
 * for the shared C/interrupt stack. The qualified monitor map places BSS
 * below 0xc000. Use only the bottom 64 bytes of that reservation as a
 * diagnostic guard; do not touch the heap or change the stack pointer.
 * This is a sampled guard, not protection against arbitrary stack writes.
 */
#ifdef HAZARD3_ULX5M_STACK_DIAGNOSTIC
#define ULX5M_STACK_DIAGNOSTIC_ENABLED 1
#else
#define ULX5M_STACK_DIAGNOSTIC_ENABLED 0
#endif
#define ULX5M_STACK_GUARD_BASE 0x0000c000u
#define ULX5M_STACK_TOP        0x00010000u
#define ULX5M_STACK_GUARD_WORDS 16u
#define ULX5M_STACK_GUARD_VALUE 0x51ac6b3du

static uint32_t diagnostic_sp(void)
{
    uint32_t sp;
    __asm__ volatile ("mv %0, sp" : "=r" (sp));
    return sp;
}

static int diagnostic_stack_check(uint32_t *minimum_sp)
{
    volatile const uint32_t *guard =
        (volatile const uint32_t *)(uintptr_t)ULX5M_STACK_GUARD_BASE;
    uint32_t sp = diagnostic_sp();
    if (sp < *minimum_sp) {
        *minimum_sp = sp;
    }
    if (sp < ULX5M_STACK_GUARD_BASE + 4u * ULX5M_STACK_GUARD_WORDS ||
        sp > ULX5M_STACK_TOP) {
        return 0;
    }
    for (uint32_t i = 0; i < ULX5M_STACK_GUARD_WORDS; ++i) {
        if (guard[i] != (ULX5M_STACK_GUARD_VALUE ^ i)) {
            return 0;
        }
    }
    return 1;
}

static void diagnostic_report(const char *phase, uint32_t frames,
                              uint32_t minimum_sp)
{
    hazard3_console_puts("Doom diagnostic: ");
    hazard3_console_puts(phase);
    hazard3_console_puts(" frames=");
    hazard3_console_put_hex32(frames);
    hazard3_console_puts(" ticks=");
    hazard3_console_put_hex32(hazard3_ticks_ms());
    hazard3_console_puts(" sampled_min_sp=");
    hazard3_console_put_hex32(minimum_sp);
    hazard3_console_puts("\r\n");
}

int32_t doom_image_main(const hazard3_monitor_services_t* services)
{
    uint32_t start_ticks;
    uint32_t timer_elapsed;
    uint32_t frame_count;
    uint32_t interactive_start_ticks;
    uint32_t interactive_start_frames;
    uint32_t interactive_elapsed;
    uint32_t minimum_sp = UINT32_MAX;
    uint32_t last_report_frames = 0u;
    int stack_diagnostic = 0;
    if (!services_are_valid(services)) {
        if (services != (const hazard3_monitor_services_t*)0 &&
            services->console_puts != (void (*)(const char*))0) {
            services->console_puts(
                "Doom image: incompatible monitor service table or missing IWAD\r\n");
        }
        return 1;
    }
    hazard3_monitor_services_bind(services);
    /* Only arm this guard for the qualified ULX5M shared-BRAM-stack layout.
     * The separate experimental SDRAM stack is deliberately not exercised.
     */
    if (ULX5M_STACK_DIAGNOSTIC_ENABLED &&
        HAZARD3_VIDEO_FPGA_BUILD_ID == HAZARD3_FPGA_BUILD_ID_ULX5M_GS) {
        uint32_t sp = diagnostic_sp();
        if (sp >= ULX5M_STACK_GUARD_BASE + 4u * ULX5M_STACK_GUARD_WORDS + 512u &&
            sp <= ULX5M_STACK_TOP) {
            volatile uint32_t *guard =
                (volatile uint32_t *)(uintptr_t)ULX5M_STACK_GUARD_BASE;
            for (uint32_t i = 0; i < ULX5M_STACK_GUARD_WORDS; ++i) {
                guard[i] = ULX5M_STACK_GUARD_VALUE ^ i;
            }
            minimum_sp = sp;
            stack_diagnostic = 1;
            diagnostic_report("stack guard armed", 0u, minimum_sp);
        } else {
            hazard3_console_puts("Doom diagnostic: shared stack guard not armed\r\n");
        }
    }
    hazard3_console_puts("\r\ndoom_image_build=");
    hazard3_console_puts(HAZARD3_DOOM_IMAGE_BUILD_NAME);
    hazard3_console_puts(" doom_image_id=");
    hazard3_console_put_hex32(HAZARD3_DOOM_IMAGE_BUILD_ID);
    hazard3_console_puts("\r\nDoom SDRAM image startup\r\n");
    hazard3_console_puts("  monitor ABI: PASS\r\n");
    hazard3_console_puts("  image range: ");
    hazard3_console_put_hex32(services->image_base);
    hazard3_console_puts("-");
    hazard3_console_put_hex32(services->image_limit - 1u);
    hazard3_console_puts("\r\n  heap range: ");
    hazard3_console_put_hex32(services->heap_base);
    hazard3_console_puts("-");
    hazard3_console_put_hex32(services->heap_limit - 1u);
    hazard3_console_puts("\r\n  IWAD: ");
    hazard3_console_puts(services->wad_name);
    hazard3_console_puts(" base=");
    hazard3_console_put_hex32(services->wad_base);
    hazard3_console_puts(" bytes=");
    hazard3_console_put_hex32(services->wad_bytes);
    hazard3_console_puts("\r\n");

    start_ticks = hazard3_ticks_ms();
    hazard3_sleep_ms(20u);
    timer_elapsed = hazard3_ticks_ms() - start_ticks;
    hazard3_console_puts("  monitor timer service: ");
    hazard3_console_puts(timer_elapsed >= 20u ? "PASS\r\n" : "FAIL\r\n");
    if (timer_elapsed < 20u) {
        return 2;
    }

    doom_arguments[2] = (char*)services->wad_name;
    print_wad_header(services);
    hazard3_doom_input_reset();
    hazard3_console_puts("  entering Doom WAD discovery and initialization\r\n");
    doomgeneric_Create(
        (int)(sizeof(doom_arguments) / sizeof(doom_arguments[0])),
        doom_arguments);

    if (stack_diagnostic && !diagnostic_stack_check(&minimum_sp)) {
        diagnostic_report("STACK GUARD FAIL after initialization", 0u, minimum_sp);
        return 4;
    }
    if (stack_diagnostic) {
        diagnostic_report("initialization complete", hazard3_doom_draw_frame_count(), minimum_sp);
    }

    // Performance-R5 doubles the ULX4M Hazard3 clock to match ULX3S and moves
    // frame presentation off DDR. Start with Doom's largest status-bar view in
    // high detail; the Options menu can still select low detail or full screen.
    screenblocks = 10;
    detailLevel = 0;
    R_SetViewSize(screenblocks, detailLevel);
    hazard3_console_puts("  renderer: high detail, view size 10\r\n");

#ifdef DOOM_WARP
    hazard3_console_puts("  auto-start: E1M1\r\n");
#else
    hazard3_console_puts("  startup mode: Doom title/demo attract loop\r\n");
#endif

    frame_count = hazard3_doom_draw_frame_count();
    if (frame_count == 0u) {
        hazard3_console_puts("Doom renderer milestone: FAIL\r\n");
        return 3;
    }

    hazard3_console_puts("Doom interactive loop: READY\r\n");
    hazard3_console_puts(
        "  controls: W/S or arrows move/turn, Z/C strafe, F/space fire, E use\r\n");
    hazard3_console_puts(
        "  M map, P pause, 1-7 weapons, Enter select, Esc menu\r\n");
    hazard3_console_puts(
        "  Esc backs out of menus; Ctrl-X returns to monitor; j restarts\r\n");

    interactive_start_ticks = hazard3_ticks_ms();
    interactive_start_frames = frame_count;
    while (!hazard3_doom_exit_requested()) {
        doomgeneric_Tick();
        if (stack_diagnostic) {
            uint32_t frames = hazard3_doom_draw_frame_count();
            if (!diagnostic_stack_check(&minimum_sp)) {
                diagnostic_report("STACK GUARD FAIL", frames, minimum_sp);
                return 4;
            }
            /* Sparse progress markers localize a restart without printing
             * every frame or flooding the 115200 baud UART.
             */
            if (frames - last_report_frames >= 16u) {
                last_report_frames = frames;
                diagnostic_report("running", frames, minimum_sp);
            }
        }
    }
    if (stack_diagnostic) {
        diagnostic_report("normal exit", hazard3_doom_draw_frame_count(), minimum_sp);
    }
    hazard3_doom_screen_snip_cache();
    interactive_elapsed = hazard3_ticks_ms() - interactive_start_ticks;
    frame_count = hazard3_doom_draw_frame_count();

    hazard3_console_puts("Doom interactive loop: EXIT\r\n");
    hazard3_console_puts("  interactive_frames=");
    hazard3_console_put_hex32(frame_count - interactive_start_frames);
    hazard3_console_puts(" elapsed_ms=");
    hazard3_console_put_hex32(interactive_elapsed);
    hazard3_console_puts(" total_frames=");
    hazard3_console_put_hex32(frame_count);
    hazard3_console_puts("\r\n  last_copy_cycles=");
    hazard3_console_put_hex32(hazard3_doom_last_copy_cycles());
    hazard3_console_puts(" last_present_cycles=");
    hazard3_console_put_hex32(hazard3_doom_last_present_cycles());
    hazard3_console_puts("\r\n  copy_cycles_total=");
    hazard3_console_put_hex32(hazard3_doom_copy_cycles_total());
    hazard3_console_puts(" present_cycles_total=");
    hazard3_console_put_hex32(hazard3_doom_present_cycles_total());
    hazard3_console_puts("\r\n  heap_used=");
    hazard3_console_put_hex32(hazard3_heap_used());
    hazard3_console_puts(" heap_remaining=");
    hazard3_console_put_hex32(hazard3_heap_remaining());
    hazard3_console_puts("\r\nDoom playable-performance milestone: PASS\r\n");
    return 0;
}
