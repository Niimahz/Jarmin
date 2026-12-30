#ifndef JR_DISPLAY_BACKEND407_H
#define JR_DISPLAY_BACKEND407_H
#include <stddef.h>
#include <stdint.h>
#include "display407.h"

/* Production RHB display, H.264 decode path and touch backend.
 *
 * The module implements the display407 callbacks over a memory-mapped RGB565
 * LCD framebuffer, a provider-supplied H.264 decoder returning planar YUV420
 * (converted here to RGB565), a register-based touch controller, optional
 * PWM backlight/ambient ADC and OEM display state snapshot/restore. No
 * hardware address, register offset, panel resolution or decoder is guessed:
 * the board provider supplies the framebuffer and low-level hooks, while this
 * module owns format conversion, presentation, ownership handover, touch
 * sampling and the measured timing counters.
 *
 * Both the direct jr_display407_ops form (jr_display_backend407_ops) and the
 * assembly407 display_override form are supported. */
enum { JR_DISPLAY_BACKEND407_SNAPSHOT_REGS = 8 };

struct jr_display_backend407_yuv420 {
    const uint8_t *y, *u, *v;
    unsigned width, height;
    unsigned stride_y, stride_uv;
    int full_range;
};

struct jr_display_backend407_config {
    void *ctx;
    /* Provider hardware hooks. Register addresses/values are board specific;
     * none are assumed or hard-coded here. */
    int (*read32)(void *, uint32_t address, uint32_t *value);
    int (*write32)(void *, uint32_t address, uint32_t value);
    uint32_t (*time_ms)(void *);
    int (*panel_acquire)(void *);
    void (*panel_release)(void *);
    /* Memory-mapped RGB565 LCD framebuffer. lcd_stride is bytes per row. */
    uint8_t *lcd_framebuffer;
    size_t lcd_stride;
    unsigned lcd_width, lcd_height;
    int lcd_big_endian_pixels;
    int (*lcd_flush)(void *, unsigned x, unsigned y, unsigned width,
                     unsigned height);
    /* Canonical little-endian RGB565 output buffer for decoded frames. */
    uint8_t *rgb_scratch;
    size_t rgb_scratch_size;
    unsigned max_width, max_height;
    /* Annex-B access-unit assembly buffer used by display407. */
    uint8_t *au_scratch;
    size_t au_scratch_size;
    /* Optional backup of the OEM LCD image for exact restore; when supplied
     * it must hold lcd_width*lcd_height*2 bytes. */
    uint8_t *oem_backup;
    size_t oem_backup_size;
    /* Registers saved before ownership and written back on restore. */
    uint32_t snapshot_regs[JR_DISPLAY_BACKEND407_SNAPSHOT_REGS];
    unsigned snapshot_reg_count;
    /* Optional backlight PWM field inside a 32-bit register. */
    uint32_t backlight_reg, backlight_mask;
    unsigned backlight_shift;
    uint32_t backlight_max_duty;
    /* Optional ambient light ADC channel and raw range. */
    int (*adc_read)(void *, unsigned channel, uint16_t *value);
    unsigned ambient_channel;
    uint16_t ambient_raw_min, ambient_raw_max;
    /* Existing/verified H.264 decoder returning planar YUV420. */
    int (*decode_yuv420)(void *, const uint8_t *, size_t, unsigned, unsigned,
                         struct jr_display_backend407_yuv420 *);
    void (*decoder_reset)(void *);
    void (*decoder_flush)(void *);
    /* Touch controller register interface and press polarity. */
    int (*touch_read_reg)(void *, uint8_t reg, uint16_t *value);
    uint8_t touch_x_reg, touch_y_reg, touch_status_reg;
    uint16_t touch_x_mask, touch_y_mask, touch_pressed_mask;
    int touch_pressed_active_low;
    uint16_t touch_x_min, touch_x_max, touch_y_min, touch_y_max;
    int swap_xy, invert_x, invert_y;
    /* Power policy forwarded to display407 (required with backlight). */
    unsigned backlight_normal, backlight_dim;
    uint32_t idle_dim_ms, idle_off_ms;
    unsigned ambient_min, ambient_max;
    uint32_t video_stall_ms;
    unsigned video_recovery_limit;
};

struct jr_display_backend407_stats {
    uint32_t acquire_count, restore_count, acquire_failures, restore_errors;
    uint32_t decoder_calls, decoder_failures;
    uint32_t convert_calls, convert_failures;
    uint32_t present_calls, present_failures;
    uint32_t last_decode_ms, last_present_ms, max_decode_ms, max_present_ms;
    uint32_t total_present_ms;
    uint32_t last_frame_interval_ms, max_frame_interval_ms;
    uint32_t touch_reads, touch_errors, touch_presses;
    uint32_t backlight_writes, backlight_errors;
    uint32_t ambient_reads, ambient_errors;
    unsigned last_width, last_height;
};

struct jr_display_backend407 {
    struct jr_display_backend407_config cfg;
    struct jr_display407_ops ops;
    int initialized, active, owned;
    uint32_t saved_regs[JR_DISPLAY_BACKEND407_SNAPSHOT_REGS];
    unsigned saved_reg_count;
    uint32_t saved_backlight;
    int saved_backlight_valid;
    int last_touch_down;
    uint16_t last_touch_x, last_touch_y;
    int have_present_time;
    uint32_t last_present_time;
    struct jr_display_backend407_stats stats;
};

int jr_display_backend407_init(struct jr_display_backend407 *,
                               const struct jr_display_backend407_config *);
const struct jr_display407_ops *jr_display_backend407_ops(
    struct jr_display_backend407 *);
const struct jr_display_backend407_stats *jr_display_backend407_stats(
    const struct jr_display_backend407 *);
int jr_display_backend407_active(const struct jr_display_backend407 *);
int jr_display_backend407_owned(const struct jr_display_backend407 *);
/* Restore OEM display state if owned and reject further callbacks. */
void jr_display_backend407_shutdown(struct jr_display_backend407 *);
/* Direct callback entry points matching jr_display407_ops and the display
 * callbacks of jr_assembly407_ops. */
int jr_display_backend407_display_allowed(void *);
void jr_display_backend407_display_restore(void *);
int jr_display_backend407_decode(void *, const uint8_t *, size_t, unsigned,
                                 unsigned, const uint8_t **, unsigned *,
                                 unsigned *);
int jr_display_backend407_present_rgb565(void *, const uint8_t *, unsigned,
                                         unsigned);
int jr_display_backend407_touch_read(void *, uint16_t *, uint16_t *, int *);
void jr_display_backend407_video_reset(void *);
void jr_display_backend407_video_flush(void *);
int jr_display_backend407_backlight(void *, unsigned);
uint32_t jr_display_backend407_time_ms(void *);
int jr_display_backend407_ambient_read(void *, unsigned *);
#endif
