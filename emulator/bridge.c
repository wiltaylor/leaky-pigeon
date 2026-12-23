/* SPDX-License-Identifier: GPL-2.0-or-later
 * Small, single-player libretro frontend for PCSX ReARMed. Shared between
 * the browser and the native test runner. The disc is the only game code.
 */
#include "libretro.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

static unsigned pad, width, height, samples;
static uint32_t pixels[1024 * 576];
static int16_t sound[8192 * 2];
static enum retro_pixel_format format;

static void logger(enum retro_log_level level, const char *fmt, ...) {
    va_list ap;
    if (level < RETRO_LOG_INFO) return;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static bool environment(unsigned cmd, void *data) {
    switch (cmd) {
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
            *(const char **)data = ".";
            return true;
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
            ((struct retro_log_callback *)data)->log = logger;
            return true;
        case RETRO_ENVIRONMENT_GET_CAN_DUPE:
            *(bool *)data = true;
            return true;
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
            format = *(enum retro_pixel_format *)data;
            return format == RETRO_PIXEL_FORMAT_RGB565 || format == RETRO_PIXEL_FORMAT_XRGB8888;
        case RETRO_ENVIRONMENT_GET_VARIABLE: {
            struct retro_variable *v = data;
            if (!strcmp(v->key, "pcsx_rearmed_bios")) v->value = "HLE";
            else if (!strcmp(v->key, "pcsx_rearmed_rgb32_output")) v->value = "enabled";
            else if (!strcmp(v->key, "pcsx_rearmed_pad1type")) v->value = "standard";
            else { v->value = NULL; return false; }
            return true;
        }
        case RETRO_ENVIRONMENT_SET_GEOMETRY:
        case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
        case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
            return true;
        default: return false;
    }
}

static void video(const void *data, unsigned w, unsigned h, size_t pitch) {
    if (!data || w > 1024 || h > 576) return;
    width = w;
    height = h;
    for (unsigned y = 0; y < h; ++y) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;
        uint32_t *out = pixels + y * w;
        if (format == RETRO_PIXEL_FORMAT_XRGB8888) {
            for (unsigned x = 0; x < w; ++x) {
                uint32_t c = ((const uint32_t *)row)[x];
                out[x] = 0xff000000 | ((c & 255) << 16) | (c & 0xff00) | ((c >> 16) & 255);
            }
        } else {
            for (unsigned x = 0; x < w; ++x) {
                uint32_t c = ((const uint16_t *)row)[x];
                out[x] = 0xff000000 | ((c & 31) << 19) | ((c & 2016) << 5) | ((c >> 8) & 248);
            }
        }
    }
}

static size_t audio(const int16_t *data, size_t frames) {
    size_t n = frames < 8192 - samples ? frames : 8192 - samples;
    memcpy(sound + 2 * samples, data, n * 4);
    samples += n;
    return frames;
}
static void sample(int16_t left, int16_t right) {
    int16_t pair[] = {left, right};
    audio(pair, 1);
}
static void poll(void) {}
static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id) {
    (void)index;
    if (port || device != RETRO_DEVICE_JOYPAD) return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return (int16_t)pad;
    return id < 16 && (pad & (1u << id));
}

API int boot(const char *path) {
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_audio_sample(sample);
    retro_set_audio_sample_batch(audio);
    retro_set_input_poll(poll);
    retro_set_input_state(input);
    retro_init();
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_set_controller_port_device(1, RETRO_DEVICE_NONE);
    struct retro_game_info disc = { .path = path };
    return retro_load_game(&disc);
}
API unsigned frame(unsigned buttons) {
    pad = buttons;
    samples = 0;
    retro_run();
    return samples;
}
API unsigned frame_width(void) { return width; }
API unsigned frame_height(void) { return height; }
API uint32_t *frame_pixels(void) { return pixels; }
API int16_t *frame_audio(void) { return sound; }
API void power_cycle(void) { retro_reset(); }
#ifndef __EMSCRIPTEN__
/* Only the desktop regression runner inspects the PS1's memory. */
void *memory(void) { return retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); }
void quit(void) { retro_unload_game(); retro_deinit(); }
#endif
