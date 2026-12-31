#ifndef JR_BOARDPROFILE407_H
#define JR_BOARDPROFILE407_H
#include <stddef.h>
#include <stdint.h>
#include "assembly407.h"
#include "audio_backend407.h"
#include "display_backend407.h"
#include "receiver407.h"
#include "r8_usb407.h"
#include "target407.h"

/* RHB board profile for the Garmin 4.07 receiver.
 *
 * A board provider supplies the physical hardware hooks: the R8A66597 16-bit
 * register window, PORT0 route check, EP0/pull-up/drain/host-restore sequence
 * (implemented by r8_usb407 over that window), the display and audio/OEM
 * backend configurations, persistent storage, physical keys and temperature.
 * This module validates every section, initializes display_backend407,
 * audio_backend407 and r8_usb407 around those hooks and builds one valid
 * jr_assembly407_ops. No register address, framebuffer, decoder, codec or
 * timing value is invented here: a missing required callback fails with the
 * error of its own section.
 *
 * Slot 0 (dashboard) is the default USB port; slot 1 selects the faceplate
 * port. The profile struct owns the backends and must outlive the receiver
 * that uses the published ops. */
enum jr_boardprofile407_error {
    JR_BOARDPROFILE407_OK = 0,
    JR_BOARDPROFILE407_ERR_INPUT = -70,
    JR_BOARDPROFILE407_ERR_R8 = -71,
    JR_BOARDPROFILE407_ERR_USB = -72,
    JR_BOARDPROFILE407_ERR_DISPLAY = -73,
    JR_BOARDPROFILE407_ERR_AUDIO = -74,
    JR_BOARDPROFILE407_ERR_OEM = -75,
    JR_BOARDPROFILE407_ERR_STORAGE = -76,
    JR_BOARDPROFILE407_ERR_BUTTON = -77,
    JR_BOARDPROFILE407_ERR_THERMAL = -78,
    JR_BOARDPROFILE407_ERR_PHONE = -79,
    JR_BOARDPROFILE407_ERR_NET = -80,
    JR_BOARDPROFILE407_ERR_IDENTITY = -81,
    JR_BOARDPROFILE407_ERR_SCREEN = -82
};

struct jr_boardprofile407_config {
    void *ctx;
    /* R8A66597 hardware supplied by the provider. The 16-bit window is either
     * a 2-byte-aligned register pointer or the read16/write16 pair. */
    volatile uint16_t *r8_regs;
    int (*r8_read16)(void *, unsigned offset, uint16_t *value);
    int (*r8_write16)(void *, unsigned offset, uint16_t value);
    int (*r8_write8)(void *, unsigned offset, uint8_t value);
    /* Board-specific confirmed PORT0 route for the selected slot/generation. */
    int (*port0_route)(void *, unsigned slot, uint32_t generation);
    unsigned slot;            /* 0 dashboard (default), 1 faceplate */
    unsigned slot_mask;       /* bit 0 dashboard, bit 1 faceplate */
    uint32_t generation;      /* board attachment generation */
    /* Provider monotonic millisecond clock used by R8 waits and guards. */
    uint32_t (*time_ms)(void *);
    /* USB link guard hooks; the whole group is required when any is set. */
    int (*usb_count)(void *, unsigned *count);
    int (*usb_ready)(void *);
    uint32_t usb_stall_ms, usb_retry_ms;
    unsigned usb_error_limit, usb_max_resets;
    uint32_t dashboard_monitor_ms;
    /* Display backend hardware hooks (LCD, decoder, touch, optional
     * backlight/ambient and snapshot/restore). */
    struct jr_display_backend407_config display;
    /* Audio, microphone, factory Bluetooth, rear camera and OEM route
     * hardware hooks. */
    struct jr_audio_backend407_config audio;
    /* Phone stream/bridge platform hooks. */
    const char *state_dir;
    int width, height, fps;
    /* Target release/profile pair checked by receiver/assembly boot before
     * hardware stages (50.00.07 with Garmin 4.07). */
    struct jr_target407 target;
    int (*open_phone)(void *, unsigned address, int config,
                      struct rhb_phone *phone,
                      struct jr_device_stream *stream);
    void (*close_phone)(void *);
    int (*preflight)(void *);
    int (*audio_config)(void *, int rate, int channels, int format);
    void (*audio_frame)(void *, const uint8_t *data, size_t length,
                        uint32_t timestamp);
    void (*audio_reset)(void *);
    void (*state)(void *, unsigned value, const char *reason);
    /* Network and Apple accessory identity provider hooks. */
    struct jr_net407_backend net;
    const uint8_t *certificate;
    size_t certificate_length;
    jr_identity407_signer signer;
    void *signer_ctx;
    const struct jr_apple_auth407_ops *identity_files;
    const char *identity_certificate_path;
    const char *identity_key_path;
    /* Persistent storage hooks and USB backup path. All are required. */
    int (*settings_read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    int (*settings_write)(void *, const uint8_t *data, size_t length);
    int (*eventlog_read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    int (*eventlog_write)(void *, const uint8_t *data, size_t length);
    int (*backup_open_write)(void *, const char *path);
    int (*backup_write)(void *, const uint8_t *data, size_t length);
    void (*backup_close_write)(void *);
    int (*backup_open_read)(void *, const char *path, size_t *size);
    int (*backup_read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    void (*backup_close_read)(void *);
    const char *backup_path;
    /* Physical OEM/rear-camera and volume/mute keys. */
    int (*button_read)(void *);
    uint32_t button_debounce_ms, button_long_ms;
    int (*volume_keys_read)(void *);
    uint32_t volume_debounce_ms;
    unsigned volume_step, volume_min_gain, volume_max_gain;
    /* Optional install screen provider hooks; forwarded unchanged to the
     * assembly ops with the provider context. Missing hooks leave install
     * actions unavailable and writes disabled. */
    int (*install_boot_info)(void *,
                             struct jr_assembly407_install_boot_info *);
    int (*install_action)(void *, int action);
    /* Temperature sensor and safe-shutdown hooks. */
    int (*thermal_read)(void *, int32_t *millic);
    void (*thermal_shutdown)(void *);
    int32_t thermal_warning_mc, thermal_critical_mc, thermal_hysteresis_mc;
    unsigned thermal_confirm_samples;
    uint32_t thermal_interval_ms;
    /* LCD drawing hooks for the on-screen calibration/log/status pages.
     * Optional as a group: when any is set all six and the calibration
     * timings are required. */
    void (*screen_clear)(void *, uint32_t color);
    void (*screen_fill)(void *, int x, int y, int w, int h, uint32_t color);
    void (*screen_line)(void *, int x1, int y1, int x2, int y2,
                        int thickness, uint32_t color);
    void (*screen_circle)(void *, int cx, int cy, int radius, int thickness,
                          int filled, uint32_t color);
    void (*screen_text)(void *, int x, int y, const char *text,
                        uint32_t color, int scale);
    int (*screen_present)(void *);
    uint32_t calibration_timeout_ms, calibration_success_ms;
    /* Optional screen timeouts and key-combo holds; zero keeps the assembly
     * defaults. */
    uint32_t backup_screen_timeout_ms, eventlog_screen_timeout_ms;
    uint32_t status_screen_timeout_ms, selftest_combo_ms, backup_combo_ms;
};

struct jr_boardprofile407 {
    struct jr_boardprofile407_config cfg;
    struct jr_r8_usb407 r8;
    struct jr_r8_board_device board;
    struct jr_display_backend407 display;
    struct jr_audio_backend407 audio;
    struct jr_assembly407_ops ops;
    /* Placeholder pinned into the R8 board at init; rebound to the receiver's
     * published bridge once jr_boardprofile407_start succeeds. */
    struct rhb_bridge_v1 bridge;
    unsigned slot;
    int initialized, started;
};

/* Validate every provider section, initialize the three hardware backends and
 * build the assembly ops. Returns 0 or JR_BOARDPROFILE407_ERR_* for the
 * section whose required callback or value is missing. */
int jr_boardprofile407_init(struct jr_boardprofile407 *,
                            const struct jr_boardprofile407_config *);
const struct jr_assembly407_ops *jr_boardprofile407_ops(
    const struct jr_boardprofile407 *);
struct jr_r8_board_device *jr_boardprofile407_board(
    struct jr_boardprofile407 *);
struct jr_r8_usb407 *jr_boardprofile407_usb(struct jr_boardprofile407 *);
const struct jr_display_backend407 *jr_boardprofile407_display(
    const struct jr_boardprofile407 *);
const struct jr_audio_backend407 *jr_boardprofile407_audio(
    const struct jr_boardprofile407 *);
unsigned jr_boardprofile407_slot(const struct jr_boardprofile407 *);
/* Start the receiver with this profile's ops, then bind the R8 board to the
 * receiver's published bridge. Returns the receiver result. */
int jr_boardprofile407_start(struct jr_boardprofile407 *,
                             struct jr_receiver407 *,
                             const struct jr_provider407_boot_input *,
                             struct jr_front_client *,
                             const struct jr_front_config *,
                             struct jr_boot407_status *);
int jr_boardprofile407_started(const struct jr_boardprofile407 *);
const char *jr_boardprofile407_error_name(int error);
#endif
