#include "assembly407.h"
#include "front_probe.h"
#include "../radio/chain_health.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_present(const char *s)
{
    return s && s[0];
}

static int text_same(const char *a, const char *b)
{
    if (!a || !b) return 0;
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static int backup_clock_configured(const struct jr_assembly407_ops *ops);
static uint32_t platform_backup_time_ms(void *ctx);
static uint32_t platform_dashboard_time_ms(void *ctx);
static int dashboard_clock_configured(const struct jr_assembly407_ops *ops);
static void dashboard_monitor_probe_port(struct jr_assembly407 *a,
                                         unsigned port, uint32_t now_ms);
static uint32_t selftest_norm_coord(uint16_t raw, uint16_t lo, uint16_t hi,
                                    int invert);
static int install_check_path(const char *backup_path, char *out,
                              size_t cap);
static const char *install_check_result_name(int result);
static int install_check_internal(struct jr_assembly407 *a);
enum { INSTALL_CHECK_PATH_MAX = 160 };

static int fail(struct jr_boot407_status *status, int error, const char *name)
{
    if (status) {
        status->result = error;
        status->stage = JR_BOOT407_STAGE_NONE;
        status->stage_name = name;
    }
    return error;
}

static int eventlog_note(struct jr_assembly407 *a, unsigned type, int code)
{
    if (!a || !a->active || !a->eventlog_enabled) return 0;
    return jr_eventlog407_record(&a->eventlog, type, code);
}

static int restore_invalid_result(int result)
{
    return result == JR_BACKUP407_ERR_INCOMPLETE ||
        result == JR_BACKUP407_ERR_SIZE ||
        result == JR_BACKUP407_ERR_MAGIC ||
        result == JR_BACKUP407_ERR_VERSION ||
        result == JR_BACKUP407_ERR_CHECKSUM ||
        result == JR_BACKUP407_ERR_RANGE;
}

/* Settings backup/restore events are logged only when the rotating event log
 * is configured. Repeated identical error outcomes are suppressed until the
 * outcome state changes, while success events use the event log's own
 * coalescing. */
static void settings_event_note(struct jr_assembly407 *a, unsigned type,
                                int code, int is_error)
{
    if (!a || !a->eventlog_enabled) return;
    if (is_error && a->settings_event_valid &&
        a->settings_event_type == type && a->settings_event_code == code)
        return;
    a->settings_event_valid = 1;
    a->settings_event_type = type;
    a->settings_event_code = code;
    (void)eventlog_note(a, type, code);
}

static void settings_backup_event(struct jr_assembly407 *a, int result)
{
    if (result == JR_BACKUP407_OK)
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK, 0, 0);
    else
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_ERROR,
                            result, 1);
}

static void settings_restore_event(struct jr_assembly407 *a, int result)
{
    if (result == JR_BACKUP407_OK) {
        int code = jr_backup407_result(&a->backup) ==
            JR_BACKUP407_RESTORED_PREVIOUS ?
            JR_BACKUP407_RESTORED_PREVIOUS : 0;
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK,
                            code, 0);
    } else if (restore_invalid_result(result)) {
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_INVALID,
                            result, 1);
    } else {
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR,
                            result, 1);
    }
}

static void settings_reset_event(struct jr_assembly407 *a, int ok)
{
    if (ok)
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_RESET_OK,
                            0, 0);
    else
        settings_event_note(a, JR_EVENTLOG407_EVENT_SETTINGS_RESET_ERROR,
                            JR_ASSEMBLY407_ERR_SETTINGS, 1);
}

static int eventlog_usb_invalid_result(int result)
{
    return result == JR_EVENTLOGUSB407_ERR_SIZE ||
        result == JR_EVENTLOGUSB407_ERR_MAGIC ||
        result == JR_EVENTLOGUSB407_ERR_VERSION ||
        result == JR_EVENTLOGUSB407_ERR_CHECKSUM ||
        result == JR_EVENTLOGUSB407_ERR_RANGE;
}

static void eventlog_usb_export_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_EVENTLOGUSB407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_LOG_EXPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR, result);
}

static void eventlog_usb_restore_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_EVENTLOGUSB407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_LOG_RESTORE_OK, 0);
    else if (eventlog_usb_invalid_result(result))
        eventlog_note(a, JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID, result);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR, result);
}

static void status_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_STATUSREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_STATUS_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR, result);
}

static void selftest_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_SELFTESTREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR,
                      result);
}

static void usbdiag_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_USBDIAGREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBDIAG_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR,
                      result);
}

static void diag_bundle_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_DIAGBUNDLE407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_DIAG_BUNDLE_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR, result);
}

static void displaytest_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_DISPLAYTESTREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR,
                      result);
}

static void usbmonitor_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_USBMONITORREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR,
                      result);
}

static void port_monitor_reset_event(struct jr_assembly407 *a, int ok)
{
    if (!a || !a->eventlog_enabled) return;
    if (ok)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBMONITOR_RESET_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBMONITOR_RESET_ERROR,
                      JR_ASSEMBLY407_ERR_INPUT);
}

static void usbtransition_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_USBTRANSITIONREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR,
                      result);
}

static void usbtransition_clear_event(struct jr_assembly407 *a, int ok)
{
    if (!a || !a->eventlog_enabled) return;
    if (ok)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_ERROR, -1);
}

static void usbtransition_restore_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_USBTRANSITIONREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR,
                      result);
}

static void install_check_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_ASSEMBLY407_INSTALL_CHECK_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_INSTALL_CHECK_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR, result);
}

static const char *install_stage_name(int stage)
{
    switch (stage) {
    case JR_ASSEMBLY407_INSTALL_STAGE_INIT: return "init";
    case JR_ASSEMBLY407_INSTALL_STAGE_LOAD_PACKAGE: return "load-package";
    case JR_ASSEMBLY407_INSTALL_STAGE_VALIDATE_STOCK:
        return "validate-stock";
    case JR_ASSEMBLY407_INSTALL_STAGE_INSTALL: return "install";
    case JR_ASSEMBLY407_INSTALL_STAGE_BOOT_SELECT: return "boot-select";
    case JR_ASSEMBLY407_INSTALL_STAGE_CONFIRM: return "confirm";
    case JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK: return "recover-stock";
    default: return "none";
    }
}

static int install_stage_event_type(int stage, int ok)
{
    switch (stage) {
    case JR_ASSEMBLY407_INSTALL_STAGE_INIT:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_INIT_OK :
            JR_EVENTLOG407_EVENT_INSTALL_INIT_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_LOAD_PACKAGE:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_LOAD_OK :
            JR_EVENTLOG407_EVENT_INSTALL_LOAD_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_VALIDATE_STOCK:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_OK :
            JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_INSTALL:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK :
            JR_EVENTLOG407_EVENT_INSTALL_WRITE_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_BOOT_SELECT:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_BOOT_OK :
            JR_EVENTLOG407_EVENT_INSTALL_BOOT_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_CONFIRM:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_OK :
            JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_ERROR;
    case JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK:
        return ok ? JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK :
            JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR;
    default:
        return 0;
    }
}

static const char *install_result_name(int result)
{
    switch (result) {
    case JR_INSTALL407_OK: return "ok";
    case JR_INSTALL407_ERR_INPUT: return "invalid-input";
    case JR_INSTALL407_ERR_PACKAGE: return "invalid-package";
    case JR_INSTALL407_ERR_VERSION: return "version-mismatch";
    case JR_INSTALL407_ERR_CHECKSUM: return "checksum-mismatch";
    case JR_INSTALL407_ERR_LAYOUT: return "layout-mismatch";
    case JR_INSTALL407_ERR_IO: return "io-error";
    case JR_INSTALL407_ERR_VERIFY: return "verify-error";
    case JR_INSTALL407_ERR_RECOVERY: return "recovery-error";
    case JR_INSTALL407_ERR_STATE: return "state-error";
    default: return "error";
    }
}

static void install_record_event(struct jr_assembly407 *a, int stage,
                                 int result)
{
    if (!a || !a->eventlog_enabled) return;
    int ok = result == JR_INSTALL407_OK;
    int type = install_stage_event_type(stage, ok);
    if (!type) return;
    eventlog_note(a, (unsigned)type, ok ? 0 : result);
}

static void install_report_event(struct jr_assembly407 *a, int result)
{
    if (!a || !a->eventlog_enabled) return;
    if (result == JR_INSTALLREPORT407_OK)
        eventlog_note(a, JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK, 0);
    else
        eventlog_note(a, JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR,
                      result);
}

static int assembly_eventlog_path(const struct jr_assembly407 *a,
                                  char *out, size_t cap)
{
    if (!a || !a->ops || !text_present(a->ops->backup_path)) return 0;
    return jr_eventlogusb407_path(a->ops->backup_path, out, cap);
}

static int eventlog_usb_export_internal(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogusb_enabled)
        return JR_EVENTLOGUSB407_ERR_INPUT;
    char path[JR_EVENTLOGUSB407_PATH_MAX];
    int result;
    if (assembly_eventlog_path(a, path, sizeof path))
        result = jr_eventlogusb407_export(&a->eventlogusb, &a->eventlog,
                                          path);
    else
        result = JR_EVENTLOGUSB407_ERR_INPUT;
    eventlog_usb_export_event(a, result);
    return result;
}

static int eventlog_usb_restore_internal(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogusb_enabled)
        return JR_EVENTLOGUSB407_ERR_INPUT;
    char path[JR_EVENTLOGUSB407_PATH_MAX];
    int result;
    if (assembly_eventlog_path(a, path, sizeof path))
        result = jr_eventlogusb407_restore(&a->eventlogusb, &a->eventlog,
                                           path);
    else
        result = JR_EVENTLOGUSB407_ERR_INPUT;
    eventlog_usb_restore_event(a, result);
    return result;
}

static int backup_write_logged(struct jr_assembly407 *a, const char *path)
{
    int result = jr_backup407_write(&a->backup, &a->settings, path);
    a->backup_last_attempted = 1;
    a->backup_last_result = result;
    a->backup_last_have_time = backup_clock_configured(a->ops);
    a->backup_last_ms = a->backup_last_have_time ?
        platform_backup_time_ms(a) : 0;
    settings_backup_event(a, result);
    if (result == JR_BACKUP407_OK && a->active && a->eventlogusb_enabled)
        (void)eventlog_usb_export_internal(a);
    return result;
}

static void idle_start(struct jr_assembly407 *a)
{
    if (a && a->active && a->idle_enabled)
        (void)jr_idle407_start(&a->idle);
}

static void idle_activity(struct jr_assembly407 *a)
{
    if (a && a->active && a->idle_enabled)
        (void)jr_idle407_activity(&a->idle);
}

static void idle_stop(struct jr_assembly407 *a)
{
    if (a && a->active && a->idle_enabled)
        (void)jr_idle407_stop(&a->idle);
}

static uint32_t platform_idle_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (a->ops->idle_time_ms)
        return a->ops->idle_time_ms(a->ops->ctx);
    if (a->ops->display_time_ms)
        return a->ops->display_time_ms(a->ops->ctx);
    if (a->ops->usb_time_ms)
        return a->ops->usb_time_ms(a->ops->ctx);
    if (a->ops->thermal_time_ms)
        return a->ops->thermal_time_ms(a->ops->ctx);
    if (a->ops->audio_time_ms)
        return a->ops->audio_time_ms(a->ops->ctx);
    if (a->ops->oem_time_ms)
        return a->ops->oem_time_ms(a->ops->ctx);
    return 0;
}

static int eventlog_clock_configured(const struct jr_assembly407_ops *ops)
{
    return ops && (ops->eventlog_time_ms || ops->display_time_ms ||
                   ops->usb_time_ms || ops->thermal_time_ms ||
                   ops->audio_time_ms || ops->oem_time_ms);
}

static int platform_eventlog_read(void *ctx, uint8_t *buffer, size_t cap,
                                  size_t *length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->eventlog_read) return 0;
    return a->ops->eventlog_read(a->ops->ctx, buffer, cap, length);
}

static int platform_eventlog_write(void *ctx, const uint8_t *data,
                                   size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->eventlog_write) return 0;
    return a->ops->eventlog_write(a->ops->ctx, data, length);
}

static uint32_t platform_eventlog_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (a->ops->eventlog_time_ms)
        return a->ops->eventlog_time_ms(a->ops->ctx);
    if (a->ops->display_time_ms)
        return a->ops->display_time_ms(a->ops->ctx);
    if (a->ops->usb_time_ms)
        return a->ops->usb_time_ms(a->ops->ctx);
    if (a->ops->thermal_time_ms)
        return a->ops->thermal_time_ms(a->ops->ctx);
    if (a->ops->audio_time_ms)
        return a->ops->audio_time_ms(a->ops->ctx);
    if (a->ops->oem_time_ms)
        return a->ops->oem_time_ms(a->ops->ctx);
    return 0;
}

static void copy_net(struct rhb_net *dst, const struct rhb_net *src)
{
    dst->ctx = src->ctx;
    dst->tcp_listen = src->tcp_listen;
    dst->tcp_accept = src->tcp_accept;
    dst->tcp_read = src->tcp_read;
    dst->tcp_write = src->tcp_write;
    dst->tcp_stop = src->tcp_stop;
    dst->tcp_close = src->tcp_close;
    dst->udp_bind = src->udp_bind;
    dst->udp_recv = src->udp_recv;
    dst->udp_reply = src->udp_reply;
    dst->udp_close = src->udp_close;
}

static void copy_identity(struct rhb_identity *dst,
                          const struct rhb_identity *src)
{
    dst->ctx = src->ctx;
    dst->protocol_major = src->protocol_major;
    dst->certificate = src->certificate;
    dst->sign_digest = src->sign_digest;
}

static void copy_boot_interface(struct jr_boot407_interface *dst,
                                const struct jr_boot407_interface *src)
{
    dst->tasks.ctx = src->tasks.ctx;
    dst->tasks.create = src->tasks.create;
    dst->tasks.wait = src->tasks.wait;
    dst->tasks.destroy_finished = src->tasks.destroy_finished;
    dst->tasks.current = src->tasks.current;
    dst->allocator.ctx = src->allocator.ctx;
    dst->allocator.alloc = src->allocator.alloc;
    dst->allocator.free = src->allocator.free;
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        dst->runtime_slots[i] = src->runtime_slots[i];
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        dst->platform_slots[i] = src->platform_slots[i];
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        dst->io_slots[i] = src->io_slots[i];
    dst->gate.admit = src->gate.admit;
    dst->gate.ctx = src->gate.ctx;
    dst->entropy = src->entropy;
    dst->entropy_ctx = src->entropy_ctx;
    dst->tick_hz = src->tick_hz;
    dst->bridge = NULL;
}

/* Platform display/video/touch adapters. */
static int platform_display_allowed(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_allowed) return 0;
    return a->ops->display_allowed(a->ops->ctx) ? 1 : 0;
}

static void platform_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_restore) return;
    a->ops->display_restore(a->ops->ctx);
}

static int platform_decode(void *ctx, const uint8_t *au, size_t len,
                           unsigned width, unsigned height,
                           const uint8_t **rgb, unsigned *ow, unsigned *oh)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->decode) return 0;
    return a->ops->decode(a->ops->ctx, au, len, width, height, rgb, ow, oh);
}

static int platform_present(void *ctx, const uint8_t *pixels,
                            unsigned width, unsigned height)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->present_rgb565) return 0;
    return a->ops->present_rgb565(a->ops->ctx, pixels, width, height) ? 1 : 0;
}

static int platform_touch_read(void *ctx, uint16_t *x, uint16_t *y,
                               int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->touch_read) return -1;
    return a->ops->touch_read(a->ops->ctx, x, y, pressed);
}

static void platform_video_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->video_reset)
        a->ops->video_reset(a->ops->ctx);
}

static void platform_video_flush(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->video_flush)
        a->ops->video_flush(a->ops->ctx);
}

static int platform_backlight(void *ctx, unsigned level)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backlight) return 0;
    return a->ops->backlight(a->ops->ctx, level) ? 1 : 0;
}

static uint32_t platform_display_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->display_time_ms) return 0;
    return a->ops->display_time_ms(a->ops->ctx);
}

static int platform_ambient_read(void *ctx, unsigned *level)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->ambient_read || !level) return 0;
    return a->ops->ambient_read(a->ops->ctx, level) ? 1 : 0;
}

/* Platform PCM output/microphone adapters. */
static int platform_pcm_open(void *ctx, int rate, int channels, int big_endian)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_open) return 0;
    return a->ops->pcm_open(a->ops->ctx, rate, channels, big_endian) ? 1 : 0;
}

static int platform_pcm_write(void *ctx, const uint8_t *pcm, size_t frames,
                              uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_write) return 0;
    return a->ops->pcm_write(a->ops->ctx, pcm, frames, timestamp) ? 1 : 0;
}

static void platform_pcm_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->pcm_close)
        a->ops->pcm_close(a->ops->ctx);
}

static int platform_mic_open(void *ctx, int rate, int channels, int big_endian)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_open) return 0;
    return a->ops->mic_open(a->ops->ctx, rate, channels, big_endian) ? 1 : 0;
}

static int platform_mic_read(void *ctx, uint8_t *pcm, size_t cap_frames,
                             size_t *frames)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_read) return 0;
    return a->ops->mic_read(a->ops->ctx, pcm, cap_frames, frames) ? 1 : 0;
}

static void platform_mic_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->mic_close)
        a->ops->mic_close(a->ops->ctx);
}

static int platform_mic_config(void *ctx,
                               struct jr_media407_mic_config *config)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->mic_config) return 0;
    return a->ops->mic_config(a->ops->ctx, config) ? 1 : 0;
}

static int platform_pcm_control(void *ctx, int muted, unsigned gain)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->pcm_control) return 0;
    return a->ops->pcm_control(a->ops->ctx, muted, gain) ? 1 : 0;
}

static void platform_pcm_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->audio_reset)
        a->ops->audio_reset(a->ops->ctx);
}

static uint32_t platform_audio_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_time_ms) return 0;
    return a->ops->audio_time_ms(a->ops->ctx);
}

static int platform_settings_read(void *ctx, uint8_t *buf, size_t cap,
                                  size_t *length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->settings_read) return 0;
    return a->ops->settings_read(a->ops->ctx, buf, cap, length) ? 1 : 0;
}

static int platform_settings_write(void *ctx, const uint8_t *buf,
                                   size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->settings_write) return 0;
    return a->ops->settings_write(a->ops->ctx, buf, length) ? 1 : 0;
}

static void platform_screen_clear(void *ctx, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_clear)
        a->ops->screen_clear(a->ops->ctx, color);
}

static void platform_screen_fill(void *ctx, int x, int y, int w, int h,
                                 uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_fill)
        a->ops->screen_fill(a->ops->ctx, x, y, w, h, color);
}

static void platform_screen_line(void *ctx, int x1, int y1, int x2, int y2,
                                 int thickness, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_line)
        a->ops->screen_line(a->ops->ctx, x1, y1, x2, y2, thickness, color);
}

static void platform_screen_circle(void *ctx, int cx, int cy, int radius,
                                   int thickness, int filled, uint32_t color)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_circle)
        a->ops->screen_circle(a->ops->ctx, cx, cy, radius, thickness,
                              filled, color);
}

static void platform_screen_text(void *ctx, int x, int y, const char *text,
                                 uint32_t color, int scale)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->screen_text)
        a->ops->screen_text(a->ops->ctx, x, y, text, color, scale);
}

static int platform_screen_present(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->screen_present) return 0;
    return a->ops->screen_present(a->ops->ctx) ? 1 : 0;
}

static int backupscreen_status(void *ctx,
                               struct jr_backupscreen407_status *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    const char *path = (a->ops && a->ops->backup_path) ?
        a->ops->backup_path : "";
    out->configured = a->backup_enabled && a->settings_enabled &&
        path[0] ? 1 : 0;
    out->have_backup = a->backup_last_attempted;
    out->success = a->backup_last_result == JR_BACKUP407_OK;
    out->result = a->backup_last_attempted ?
        jr_backup407_result_name(a->backup_last_result) : NULL;
    out->path = path;
    out->time_ms = a->backup_last_ms;
    out->have_time = a->backup_last_have_time;
    return 1;
}

static int backupscreen_backup(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops || !a->ops->backup_path ||
        !a->ops->backup_path[0]) return 0;
    return jr_assembly407_backup_settings(a, a->ops->backup_path) ==
        JR_BACKUP407_OK ? 1 : 0;
}

static int backupscreen_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops || !a->ops->backup_path ||
        !a->ops->backup_path[0]) return 0;
    return jr_assembly407_restore_settings(a, a->ops->backup_path) ==
        JR_BACKUP407_OK ? 1 : 0;
}

static int backupscreen_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return 0;
    return jr_assembly407_reset_settings(a) ? 1 : 0;
}

static int eventlogscreen_collect(void *ctx,
                                  struct jr_eventlogscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    if (!a->eventlog_enabled) {
        out->available = 0;
        return 1;
    }
    out->available = 1;
    out->corrupt = (a->eventlog.corrupt || a->eventlog.load_errors) ? 1 : 0;
    int count = jr_eventlog407_snapshot(&a->eventlog, out->records,
                                        JR_EVENTLOGSCREEN407_MAX_RECORDS);
    if (count < 0) {
        out->available = 0;
        out->corrupt = 0;
        out->count = 0;
        return 1;
    }
    out->count = (unsigned)count;
    return 1;
}

static int eventlogscreen_clear(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->eventlog_enabled) return 0;
    return jr_eventlog407_clear(&a->eventlog) ? 1 : 0;
}

static int usbtransitionscreen_collect(
    void *ctx, struct jr_usbtransitionscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    if (!a->eventlog_enabled) {
        out->available = 0;
        return 1;
    }
    out->available = 1;
    out->corrupt = (a->eventlog.corrupt || a->eventlog.load_errors) ? 1 : 0;
    int count = jr_eventlog407_snapshot(
        &a->eventlog, out->records,
        JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
    if (count < 0) {
        out->available = 0;
        out->corrupt = 0;
        out->count = 0;
        return 1;
    }
    out->count = (unsigned)count;
    return 1;
}

static int usbtransitionscreen_clear_ports(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return 0;
    int ok = a->eventlog_enabled &&
        jr_eventlog407_clear_ports(&a->eventlog);
    usbtransition_clear_event(a, ok);
    return ok ? 1 : 0;
}

static void status_card_set(struct jr_statusscreen407_snapshot *out,
                            unsigned card, int level, const char *detail)
{
    if (!out || card >= JR_STATUSSCREEN407_CARDS) return;
    out->level[card] = level;
    size_t n = 0;
    if (detail) {
        while (detail[n] && n + 1 < JR_STATUSSCREEN407_DETAIL_MAX) {
            out->detail[card][n] = detail[n];
            n++;
        }
    }
    out->detail[card][n] = 0;
}

static void status_card_records(struct jr_statusscreen407_snapshot *out,
                                unsigned card, int level, unsigned count,
                                const char *suffix)
{
    char detail[JR_STATUSSCREEN407_DETAIL_MAX];
    char digits[12];
    unsigned nd = 0;
    if (!count) digits[nd++] = '0';
    while (count && nd < sizeof digits) {
        digits[nd++] = (char)('0' + count % 10u);
        count /= 10u;
    }
    size_t used = 0;
    while (nd && used + 1 < sizeof detail) detail[used++] = digits[--nd];
    if (suffix && suffix[0]) {
        if (used + 1 < sizeof detail) detail[used++] = ' ';
        for (size_t i = 0; suffix[i] && used + 1 < sizeof detail; i++)
            detail[used++] = suffix[i];
    }
    detail[used] = 0;
    status_card_set(out, card, level, detail);
}

static void status_append_text(char *buf, size_t cap, size_t *used,
                               const char *text)
{
    if (!buf || !used || *used + 1 >= cap || !text) return;
    while (*text && *used + 1 < cap) buf[(*used)++] = *text++;
    buf[*used] = 0;
}

static void status_append_uint(char *buf, size_t cap, size_t *used,
                               unsigned value)
{
    char digits[12];
    unsigned count = 0;
    if (!buf || !used) return;
    if (!value) {
        digits[count++] = '0';
    } else {
        while (value && count < sizeof digits) {
            digits[count++] = (char)('0' + value % 10u);
            value /= 10u;
        }
    }
    while (count && *used + 1 < cap) buf[(*used)++] = digits[--count];
    buf[*used] = 0;
}

static const char *status_dashboard_state_name(int state)
{
    switch (state) {
    case JR_ASSEMBLY407_DASHBOARD_HEALTHY: return "ok";
    case JR_ASSEMBLY407_DASHBOARD_PENDING: return "pending";
    case JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR: return "route error";
    case JR_ASSEMBLY407_DASHBOARD_MISMATCH: return "gen mismatch";
    case JR_ASSEMBLY407_DASHBOARD_NOT_READY: return "not ready";
    case JR_ASSEMBLY407_DASHBOARD_IO_ERROR: return "io error";
    case JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE: return "unavailable";
    default: return "waiting";
    }
}

static int status_dashboard_state_level(int state)
{
    switch (state) {
    case JR_ASSEMBLY407_DASHBOARD_HEALTHY:
        return JR_STATUSSCREEN407_OK;
    case JR_ASSEMBLY407_DASHBOARD_PENDING:
    case JR_ASSEMBLY407_DASHBOARD_NOT_READY:
        return JR_STATUSSCREEN407_WARN;
    case JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR:
    case JR_ASSEMBLY407_DASHBOARD_MISMATCH:
    case JR_ASSEMBLY407_DASHBOARD_IO_ERROR:
        return JR_STATUSSCREEN407_ERROR;
    default:
        return JR_STATUSSCREEN407_UNKNOWN;
    }
}

static void status_port_monitor_card(
    struct jr_assembly407 *a, unsigned port, unsigned card,
    struct jr_statusscreen407_snapshot *out)
{
    uint32_t now = platform_dashboard_time_ms(a);
    dashboard_monitor_probe_port(a, port, now);
    const struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
    char detail[JR_STATUSSCREEN407_DETAIL_MAX];
    detail[0] = 0;
    size_t used = 0;
    status_append_text(detail, sizeof detail, &used,
                       status_dashboard_state_name(m->state));
    status_append_text(detail, sizeof detail, &used, " T=");
    if (m->have_sample) {
        status_append_uint(detail, sizeof detail, &used,
                           (unsigned)m->last_ms);
        status_append_text(detail, sizeof detail, &used, "ms");
    } else {
        status_append_text(detail, sizeof detail, &used, "--");
    }
    status_append_text(detail, sizeof detail, &used, " tr=");
    status_append_uint(detail, sizeof detail, &used, m->transitions);
    unsigned errors = m->route_errors + m->generation_mismatches +
        m->not_ready + m->io_errors + m->unavailable;
    status_append_text(detail, sizeof detail, &used, " e=");
    status_append_uint(detail, sizeof detail, &used, errors);
    status_card_set(out, card, status_dashboard_state_level(m->state),
                    detail);
}

static void status_usb_dashboard_card(
    struct jr_assembly407 *a, struct jr_statusscreen407_snapshot *out)
{
    if (a && a->active && a->dashboard_monitor_enabled) {
        status_port_monitor_card(a, 0, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                                 out);
        return;
    }
    if (!a || !a->ops || !a->ops->usb_board) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_UNKNOWN,
                        "dashboard unavailable");
        return;
    }
    struct jr_r8_board_probe probe;
    if (jr_r8_board_probe_readonly(a->ops->usb_board, 0,
                                   a->ops->usb_generation, &probe) < 0) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_UNKNOWN,
                        "dashboard unavailable");
        return;
    }
    switch (probe.state) {
    case JR_R8_BOARD_PROBE_OK:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_OK, "route ok, ready");
        break;
    case JR_R8_BOARD_PROBE_NOT_READY:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_WARN, "route ok, not ready");
        break;
    case JR_R8_BOARD_PROBE_ROUTE_PENDING:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_WARN, "route pending");
        break;
    case JR_R8_BOARD_PROBE_ROUTE_ERROR:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_ERROR, "route error");
        break;
    case JR_R8_BOARD_PROBE_STALE_GENERATION:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_ERROR, "generation mismatch");
        break;
    case JR_R8_BOARD_PROBE_IO_ERROR:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_ERROR, "r8 io error");
        break;
    default:
        status_card_set(out, JR_STATUSSCREEN407_CARD_USB_DASHBOARD,
                        JR_STATUSSCREEN407_UNKNOWN,
                        probe.reason && probe.reason[0] ? probe.reason :
                        "dashboard unavailable");
        break;
    }
}

static const char *status_transition_export_trigger_name(int trigger)
{
    switch (trigger) {
    case JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR:
        return "route error";
    case JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_IO_ERROR: return "io error";
    case JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_FLAP_WARNING:
        return "flap warning";
    default: return "none";
    }
}

static void status_transition_export_card(
    struct jr_assembly407 *a, struct jr_statusscreen407_snapshot *out)
{
    unsigned card = JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT;
    if (!a || !a->dashboard_monitor_enabled) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "auto-export disabled");
        return;
    }
    if (!a->ops || !a->usbtransitionreport_enabled ||
        !text_present(a->ops->backup_path)) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "export not configured");
        return;
    }
    if (!a->transition_auto_export_valid) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "no export yet");
        return;
    }
    char detail[JR_STATUSSCREEN407_DETAIL_MAX];
    detail[0] = 0;
    size_t used = 0;
    status_append_text(detail, sizeof detail, &used,
                       jr_usbtransitionreport407_result_name(
                           a->transition_auto_result));
    status_append_text(detail, sizeof detail, &used, " ");
    status_append_text(detail, sizeof detail, &used,
                       status_transition_export_trigger_name(
                           a->transition_auto_trigger));
    status_append_text(detail, sizeof detail, &used, " T=");
    status_append_uint(detail, sizeof detail, &used,
                       (unsigned)a->transition_auto_export_ms);
    status_append_text(detail, sizeof detail, &used, "ms exp=");
    status_append_uint(detail, sizeof detail, &used,
                       a->transition_auto_exports);
    status_append_text(detail, sizeof detail, &used, " err=");
    status_append_uint(detail, sizeof detail, &used,
                       a->transition_auto_errors);
    status_append_text(detail, sizeof detail, &used, " sup=");
    status_append_uint(detail, sizeof detail, &used,
                       a->transition_auto_suppressed);
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    if (jr_usbtransitionreport407_path(a->ops->backup_path, path,
                                       sizeof path)) {
        status_append_text(detail, sizeof detail, &used, " ");
        status_append_text(detail, sizeof detail, &used, path);
    } else {
        status_append_text(detail, sizeof detail, &used,
                           " path unavailable");
    }
    int level = a->transition_auto_result == JR_USBTRANSITIONREPORT407_OK ?
        JR_STATUSSCREEN407_OK : JR_STATUSSCREEN407_ERROR;
    status_card_set(out, card, level, detail);
}

static void status_install_card(struct jr_assembly407 *a,
                                struct jr_statusscreen407_snapshot *out)
{
    unsigned card = JR_STATUSSCREEN407_CARD_INSTALL;
    if (!a || !a->ops || !text_present(a->ops->backup_path) ||
        !a->ops->backup_open_read || !a->ops->backup_read ||
        !a->ops->backup_close_read) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "usb not configured");
        return;
    }
    if (!a->eventlog_enabled) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "event log unavailable");
        return;
    }
    if (a->install_check_result == JR_ASSEMBLY407_INSTALL_CHECK_NOT_RUN) {
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "not checked");
        return;
    }
    char detail[JR_STATUSSCREEN407_DETAIL_MAX];
    detail[0] = 0;
    size_t used = 0;
    status_append_text(detail, sizeof detail, &used,
                       install_check_result_name(a->install_check_result));
    if (a->install_check_have_time) {
        status_append_text(detail, sizeof detail, &used, " T=");
        status_append_uint(detail, sizeof detail, &used,
                           (unsigned)a->install_check_ms);
        status_append_text(detail, sizeof detail, &used, "ms");
    }
    char path[INSTALL_CHECK_PATH_MAX];
    if (install_check_path(a->ops->backup_path, path, sizeof path)) {
        status_append_text(detail, sizeof detail, &used, " ");
        status_append_text(detail, sizeof detail, &used, path);
    } else {
        status_append_text(detail, sizeof detail, &used, " path unavailable");
    }
    int level = a->install_check_result == JR_ASSEMBLY407_INSTALL_CHECK_OK ?
        JR_STATUSSCREEN407_OK : JR_STATUSSCREEN407_ERROR;
    status_card_set(out, card, level, detail);
}

static int status_screen_collect(void *ctx,
                                 struct jr_statusscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++)
        status_card_set(out, card, JR_STATUSSCREEN407_UNKNOWN,
                        "unavailable");
    const struct jr_chain_health *health =
        (a->ops && a->ops->chain_health) ?
        a->ops->chain_health(a->ops->ctx) : NULL;

    if (!a->booted) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_ERROR, "not booted");
    } else if (health && health->startup_result != 0) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_ERROR,
                        text_present(health->startup_stage) ?
                        health->startup_stage : "startup failed");
    } else if (health && !health->heap_ok) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_ERROR, "heap invalid");
    } else if (a->boot_restore_state ==
               JR_ASSEMBLY407_BOOT_RESTORE_APPLIED) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_OK, "restored");
    } else if (a->boot_restore_state ==
               JR_ASSEMBLY407_BOOT_RESTORE_INVALID) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_WARN, "backup invalid");
    } else if (a->boot_restore_state ==
               JR_ASSEMBLY407_BOOT_RESTORE_FAILED) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_ERROR, "restore failed");
    } else if (a->boot_restore_state ==
               JR_ASSEMBLY407_BOOT_RESTORE_NOT_FOUND) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_WARN, "no backup");
    } else if (a->boot_restore_state ==
               JR_ASSEMBLY407_BOOT_RESTORE_DISABLED) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_UNKNOWN, "restore off");
    } else {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BOOT,
                        JR_STATUSSCREEN407_OK, "booted");
    }

    const char *path = (a->ops && a->ops->backup_path) ?
        a->ops->backup_path : "";
    int backup_configured = a->backup_enabled && a->settings_enabled &&
        path[0];
    if (!backup_configured) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BACKUP,
                        JR_STATUSSCREEN407_UNKNOWN, "not configured");
    } else if (!a->backup_last_attempted) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BACKUP,
                        JR_STATUSSCREEN407_UNKNOWN, "no backup");
    } else if (a->backup_last_result == JR_BACKUP407_OK) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BACKUP,
                        JR_STATUSSCREEN407_OK, "ok");
    } else {
        status_card_set(out, JR_STATUSSCREEN407_CARD_BACKUP,
                        JR_STATUSSCREEN407_ERROR,
                        jr_backup407_result_name(a->backup_last_result));
    }

    if (!a->eventlog_enabled) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_EVENTLOG,
                        JR_STATUSSCREEN407_UNKNOWN, "unavailable");
    } else if (a->eventlog.corrupt || a->eventlog.load_errors) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_EVENTLOG,
                        JR_STATUSSCREEN407_ERROR, "corrupt log");
    } else {
        int level = a->eventlog.write_errors ? JR_STATUSSCREEN407_WARN :
            JR_STATUSSCREEN407_OK;
        status_card_records(out, JR_STATUSSCREEN407_CARD_EVENTLOG, level,
                            a->eventlog.count,
                            a->eventlog.write_errors ?
                            "records, write error" : "records");
    }

    if (!a->display.active) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_ERROR, "display off");
    } else if (!a->ops || !a->ops->screen_clear || !a->ops->screen_text ||
               !a->ops->screen_present) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_ERROR, "no screen");
    } else if (a->display.video_stalled) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_ERROR, "video stalled");
    } else if (!a->media.active) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_WARN, "audio off");
    } else if (a->media.backend_errors || a->media.pcm_errors ||
               a->media.mic_errors || a->media.mic_config_errors) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_ERROR, "audio error");
    } else if (a->media.audio_stalled) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_WARN, "audio stalled");
    } else if (a->media.pcm_open || a->media.mic_open ||
               a->display.display_owned) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_OK, "active");
    } else {
        status_card_set(out, JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO,
                        JR_STATUSSCREEN407_OK, "ready");
    }

    if (a && a->active && a->dashboard_monitor_enabled) {
        status_port_monitor_card(a, 1, JR_STATUSSCREEN407_CARD_FRONT_USB,
                                 out);
    } else if (health) {
        if (health->route == JR_FRONT_CARPLAY) {
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_OK, "carplay");
        } else if (health->route == JR_FRONT_AUTH) {
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_OK, "auth");
        } else if (health->route == JR_FRONT_NEGOTIATE) {
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_OK, "negotiate");
        } else if (health->route == JR_FRONT_STOCK) {
            if (text_present(health->route_reason) &&
                !text_same(health->route_reason, "none"))
                status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                                JR_STATUSSCREEN407_ERROR,
                                health->route_reason);
            else
                status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                                JR_STATUSSCREEN407_UNKNOWN, "no phone");
        } else {
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_UNKNOWN, "waiting");
        }
    } else if (a->bridge.usb.used) {
        status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                        JR_STATUSSCREEN407_OK, "phone open");
    } else if (a->usbguard_enabled) {
        int state = jr_usbguard407_state(&a->usbguard);
        if (state == JR_USBGUARD407_FAILED ||
            state == JR_USBGUARD407_FAULT)
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_ERROR, "guard fault");
        else if (state == JR_USBGUARD407_HEALTHY)
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_OK, "link healthy");
        else if (state == JR_USBGUARD407_WAIT_READY ||
                 state == JR_USBGUARD407_RETRY_WAIT)
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_UNKNOWN, "recovering");
        else
            status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                            JR_STATUSSCREEN407_UNKNOWN, "no phone");
    } else {
        status_card_set(out, JR_STATUSSCREEN407_CARD_FRONT_USB,
                        JR_STATUSSCREEN407_UNKNOWN, "no phone");
    }
    status_usb_dashboard_card(a, out);
    status_transition_export_card(a, out);
    status_install_card(a, out);
    return 1;
}

static void status_report_fill(const struct jr_assembly407 *a,
                               struct jr_statusreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->overall = a->statusscreen.overall;
    out->updated_ms = a->statusscreen.last_refresh_ms;
    out->have_time = a->statusscreen.have_time;
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        out->level[card] = a->statusscreen.level[card];
        size_t n = 0;
        while (a->statusscreen.detail[card][n] &&
               n + 1 < JR_STATUSSCREEN407_DETAIL_MAX) {
            out->detail[card][n] = a->statusscreen.detail[card][n];
            n++;
        }
        out->detail[card][n] = 0;
    }
}

static void status_report_fill_snapshot(
    const struct jr_statusscreen407_snapshot *snap, uint32_t updated_ms,
    int have_time, struct jr_statusreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->updated_ms = updated_ms;
    out->have_time = have_time ? 1 : 0;
    out->overall = JR_STATUSSCREEN407_UNKNOWN;
    if (!snap) return;
    int any_ok = 0, any_unknown = 0, any_warn = 0, any_error = 0;
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        int level = snap->level[card];
        out->level[card] = level;
        size_t n = 0;
        while (snap->detail[card][n] &&
               n + 1 < JR_STATUSSCREEN407_DETAIL_MAX) {
            out->detail[card][n] = snap->detail[card][n];
            n++;
        }
        out->detail[card][n] = 0;
        if (level == JR_STATUSSCREEN407_ERROR) any_error = 1;
        else if (level == JR_STATUSSCREEN407_WARN) any_warn = 1;
        else if (level == JR_STATUSSCREEN407_UNKNOWN) any_unknown = 1;
        else any_ok = 1;
    }
    if (any_error)
        out->overall = JR_STATUSSCREEN407_ERROR;
    else if (any_warn)
        out->overall = JR_STATUSSCREEN407_WARN;
    else if (any_unknown)
        out->overall = any_ok ? JR_STATUSSCREEN407_WARN :
            JR_STATUSSCREEN407_UNKNOWN;
    else
        out->overall = JR_STATUSSCREEN407_OK;
}

static int status_screen_export(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->statusscreen_enabled) return -1;
    if (!a->statusreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        status_report_event(a, JR_STATUSREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_STATUSREPORT407_PATH_MAX];
    if (!jr_statusreport407_path(a->ops->backup_path, path, sizeof path)) {
        status_report_event(a, JR_STATUSREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_statusreport407_data data;
    status_report_fill(a, &data);
    int result = jr_statusreport407_export(&a->statusreport, &data, path);
    status_report_event(a, result);
    if (result == JR_STATUSREPORT407_OK) return 1;
    return result == JR_STATUSREPORT407_ERR_INPUT ? -1 : 0;
}

static void usbdiag_copy_text(char *dst, size_t cap, const char *src)
{
    if (!dst || !cap) return;
    size_t n = 0;
    if (src) {
        while (src[n] && n + 1 < cap) {
            dst[n] = src[n];
            n++;
        }
    }
    dst[n] = 0;
}

static const char *usbdiag_guard_state_name(int state)
{
    switch (state) {
    case JR_USBGUARD407_IDLE: return "IDLE";
    case JR_USBGUARD407_HEALTHY: return "HEALTHY";
    case JR_USBGUARD407_FAULT: return "FAULT";
    case JR_USBGUARD407_WAIT_READY: return "WAIT";
    case JR_USBGUARD407_RETRY_WAIT: return "RETRY";
    case JR_USBGUARD407_FAILED: return "FAILED";
    case JR_USBGUARD407_DETACHED: return "DETACHED";
    default: return "UNAVAILABLE";
    }
}

static void usbdiag_fill_guard(const struct jr_assembly407 *a,
                               struct jr_usbdiag407_port *p)
{
    p->guard_enabled = a->usbguard_enabled ? 1 : 0;
    p->guard_state = p->guard_enabled ?
        jr_usbguard407_state(&a->usbguard) : -1;
    p->guard_errors = p->guard_enabled ? a->usbguard.errors : 0;
    p->guard_resets = p->guard_enabled ? a->usbguard.resets : 0;
    p->guard_faults = p->guard_enabled ? a->usbguard.faults : 0;
    usbdiag_copy_text(p->guard_name, sizeof p->guard_name,
                      p->guard_enabled ?
                      usbdiag_guard_state_name(p->guard_state) :
                      "UNAVAILABLE");
}

static int usbdiag_guard_failed(const struct jr_usbdiag407_port *p)
{
    return p->guard_enabled &&
        (p->guard_state == JR_USBGUARD407_FAULT ||
         p->guard_state == JR_USBGUARD407_FAILED);
}

static int usbdiag_guard_warn(const struct jr_usbdiag407_port *p)
{
    if (!p->guard_enabled) return 0;
    return p->guard_state == JR_USBGUARD407_WAIT_READY ||
        p->guard_state == JR_USBGUARD407_RETRY_WAIT ||
        p->guard_state == JR_USBGUARD407_DETACHED;
}

static void usbdiag_fill_port(const struct jr_assembly407 *a,
                              struct jr_usbdiag407_port *p, unsigned slot)
{
    clear_bytes(p, sizeof *p);
    p->slot = slot;
    p->level = JR_USBDIAG407_UNKNOWN;
    p->route = JR_USBDIAG407_ROUTE_UNKNOWN;
    p->guard_state = -1;
    usbdiag_fill_guard(a, p);
    usbdiag_copy_text(p->last_error, sizeof p->last_error,
                      slot == 0 ? "dashboard unavailable" :
                                  "front unavailable");
    if (!a->ops || !a->ops->usb_board) return;
    struct jr_r8_board_probe probe;
    if (jr_r8_board_probe_readonly(a->ops->usb_board, slot,
                                   a->ops->usb_generation, &probe) < 0) {
        usbdiag_copy_text(p->last_error, sizeof p->last_error,
                          "probe error");
        return;
    }
    p->available = probe.state != JR_R8_BOARD_PROBE_UNAVAILABLE ? 1 : 0;
    p->have_cfg = probe.have_cfg ? 1 : 0;
    p->cfg = probe.cfg;
    p->generation = probe.generation;
    p->ready = probe.ready ? 1 : 0;
    if (probe.route == 1)
        p->route = JR_USBDIAG407_ROUTE_OK;
    else if (probe.route == 0)
        p->route = JR_USBDIAG407_ROUTE_PENDING;
    else if (probe.route == -1)
        p->route = JR_USBDIAG407_ROUTE_ERROR;
    else
        p->route = JR_USBDIAG407_ROUTE_UNKNOWN;
    if (probe.state == JR_R8_BOARD_PROBE_OK) {
        if (usbdiag_guard_failed(p))
            p->level = JR_USBDIAG407_ERROR;
        else if (usbdiag_guard_warn(p))
            p->level = JR_USBDIAG407_WARN;
        else
            p->level = JR_USBDIAG407_OK;
    } else if (probe.state == JR_R8_BOARD_PROBE_ROUTE_ERROR ||
               probe.state == JR_R8_BOARD_PROBE_STALE_GENERATION ||
               probe.state == JR_R8_BOARD_PROBE_IO_ERROR) {
        p->level = JR_USBDIAG407_ERROR;
    } else if (probe.state == JR_R8_BOARD_PROBE_ROUTE_PENDING ||
               probe.state == JR_R8_BOARD_PROBE_NOT_READY) {
        p->level = JR_USBDIAG407_WARN;
    }
    const char *last = "none";
    if (probe.state != JR_R8_BOARD_PROBE_OK) {
        last = probe.reason ? probe.reason : "unavailable";
    } else if (usbdiag_guard_failed(p)) {
        last = p->guard_state == JR_USBGUARD407_FAULT ?
            "guard fault" : "guard failed";
    } else if (p->guard_enabled &&
               p->guard_state == JR_USBGUARD407_RETRY_WAIT) {
        last = "guard retry";
    } else if (p->guard_enabled &&
               p->guard_state == JR_USBGUARD407_WAIT_READY) {
        last = "guard wait";
    } else if (p->guard_enabled &&
               p->guard_state == JR_USBGUARD407_DETACHED) {
        last = "guard detached";
    }
    usbdiag_copy_text(p->last_error, sizeof p->last_error, last);
}

static int usbdiag_collect(void *ctx, struct jr_usbdiag407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++)
        usbdiag_fill_port(a, &out->ports[slot], slot);
    return 1;
}

static int usbmonitor_collect(
    void *ctx, struct jr_usbmonitorscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    if (a->dashboard_monitor_enabled)
        (void)jr_assembly407_dashboard_update(a);
    out->monitor_enabled = a->dashboard_monitor_enabled ? 1 : 0;
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        const struct jr_assembly407_port_monitor *m = &a->port_monitor[slot];
        out->ports[slot].state = m->state;
        out->ports[slot].have_sample = m->have_sample ? 1 : 0;
        out->ports[slot].last_ms = m->last_ms;
        out->ports[slot].probes = m->probes;
        out->ports[slot].transitions = m->transitions;
        out->ports[slot].errors = m->route_errors +
            m->generation_mismatches + m->not_ready + m->io_errors +
            m->unavailable;
        out->ports[slot].flapping = m->flapping ? 1 : 0;
        out->ports[slot].flap_count = m->flap_count;
        out->ports[slot].flap_last_ms = m->flap_last_ms;
    }
    if (!a->eventlog_enabled) {
        out->log_available = 0;
        return 1;
    }
    out->log_available = 1;
    out->log_corrupt = (a->eventlog.corrupt ||
                        a->eventlog.load_errors) ? 1 : 0;
    struct jr_eventlog407_record records[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_eventlog407_snapshot(&a->eventlog, records,
                                        JR_EVENTLOG407_MAX_RECORDS);
    if (count < 0) {
        out->log_available = 0;
        return 1;
    }
    for (int i = count - 1; i >= 0 &&
            out->event_count < JR_USBMONITORSCREEN407_MAX_EVENTS; i--) {
        if (records[i].type != JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
            records[i].type != JR_EVENTLOG407_EVENT_FRONT_PORT)
            continue;
        struct jr_usbmonitorscreen407_event *ev =
            &out->events[out->event_count++];
        ev->port = records[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT ?
            0 : 1;
        ev->state = records[i].code;
        ev->have_time = (records[i].flags & JR_EVENTLOG407_FLAG_TIME) ?
            1 : 0;
        ev->timestamp = ev->have_time ? records[i].timestamp : 0;
        ev->repeat = records[i].repeat;
    }
    return 1;
}

static int usbport_state_is_error(int state)
{
    return state == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR ||
        state == JR_ASSEMBLY407_DASHBOARD_MISMATCH ||
        state == JR_ASSEMBLY407_DASHBOARD_NOT_READY ||
        state == JR_ASSEMBLY407_DASHBOARD_IO_ERROR ||
        state == JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE;
}

static int usbalerts_collect(
    void *ctx, struct jr_usbalertsscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    if (a->dashboard_monitor_enabled)
        (void)jr_assembly407_dashboard_update(a);
    out->monitor_enabled = a->dashboard_monitor_enabled ? 1 : 0;
    out->export_enabled = (a->usbtransitionreport_enabled && a->ops &&
        text_present(a->ops->backup_path)) ? 1 : 0;
    out->export_valid = a->transition_auto_export_valid ? 1 : 0;
    out->export_ms = a->transition_auto_export_ms;
    out->export_result = a->transition_auto_result;
    out->export_trigger = a->transition_auto_trigger;
    out->exports = a->transition_auto_exports;
    out->errors = a->transition_auto_errors;
    out->suppressed = a->transition_auto_suppressed;
    unsigned active = 0;
    for (unsigned slot = 0; slot < JR_USBALERTSCREEN407_PORTS; slot++) {
        const struct jr_assembly407_port_monitor *m = &a->port_monitor[slot];
        struct jr_usbalertscreen407_port *p = &out->ports[slot];
        p->state = m->state;
        p->have_sample = m->have_sample ? 1 : 0;
        p->last_ms = m->last_ms;
        p->alerts = m->route_errors + m->io_errors;
        p->flapping = m->flapping ? 1 : 0;
        p->flap_count = m->flap_count;
        p->flap_last_ms = m->flap_last_ms;
        if (usbport_state_is_error(m->state) || m->flapping)
            usbdiag_copy_text(p->last_alert, sizeof p->last_alert,
                              m->reason);
        p->export_valid = m->export_valid ? 1 : 0;
        p->export_ms = m->export_ms;
        p->export_result = m->export_result;
        p->export_trigger = m->export_trigger;
        if (usbport_state_is_error(m->state) || m->flapping) active++;
    }
    out->active_alerts = active;
    if (!a->eventlog_enabled) {
        out->log_available = 0;
        return 1;
    }
    out->log_available = 1;
    out->log_corrupt = (a->eventlog.corrupt ||
                        a->eventlog.load_errors) ? 1 : 0;
    struct jr_eventlog407_record records[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_eventlog407_snapshot(&a->eventlog, records,
                                        JR_EVENTLOG407_MAX_RECORDS);
    if (count < 0) {
        out->log_available = 0;
        return 1;
    }
    for (int i = count - 1; i >= 0 &&
            out->alert_count < JR_USBALERTSCREEN407_MAX_ALERTS; i--) {
        unsigned type = records[i].type;
        int port = 0;
        int kind = JR_USBALERTSCREEN407_KIND_PORT;
        if (type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT)
            port = 0;
        else if (type == JR_EVENTLOG407_EVENT_FRONT_PORT)
            port = 1;
        else if (type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP) {
            port = 0;
            kind = JR_USBALERTSCREEN407_KIND_FLAP;
        } else if (type == JR_EVENTLOG407_EVENT_FRONT_FLAP) {
            port = 1;
            kind = JR_USBALERTSCREEN407_KIND_FLAP;
        } else {
            continue;
        }
        if (kind == JR_USBALERTSCREEN407_KIND_PORT &&
            !usbport_state_is_error(records[i].code))
            continue;
        struct jr_usbalertscreen407_alert *ev =
            &out->alerts[out->alert_count++];
        ev->port = port;
        ev->kind = kind;
        ev->code = records[i].code;
        ev->have_time = (records[i].flags & JR_EVENTLOG407_FLAG_TIME) ?
            1 : 0;
        ev->timestamp = ev->have_time ? records[i].timestamp : 0;
        ev->repeat = records[i].repeat ? records[i].repeat : 1;
    }
    return 1;
}

static int installscreen_collect(
    void *ctx, struct jr_installrecoveryscreen407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !out) return 0;
    clear_bytes(out, sizeof *out);
    int configured = a->ops && text_present(a->ops->backup_path) &&
        a->ops->backup_open_read && a->ops->backup_read &&
        a->ops->backup_close_read;
    out->configured = configured ? 1 : 0;
    out->check_result = a->install_check_result;
    usbdiag_copy_text(out->check_message, sizeof out->check_message,
                      configured ?
                      jr_assembly407_install_check_message(a) :
                      "usb not configured");
    out->check_ms = a->install_check_ms;
    out->check_have_time = a->install_check_have_time ? 1 : 0;
    out->package_parsed = a->install_header_parsed ? 1 : 0;
    out->package_valid = a->install_package_valid ? 1 : 0;
    if (a->install_header_parsed) {
        out->package_garmin = a->install_package_garmin;
        out->package_radio = a->install_package_radio;
        out->package_crc32 = a->install_package_crc32;
        out->package_size = a->install_package_size;
    }
    if (a->ops && a->ops->install_boot_info) {
        struct jr_assembly407_install_boot_info info;
        clear_bytes(&info, sizeof info);
        if (a->ops->install_boot_info(a->ops->ctx, &info) == 1 &&
            info.valid &&
            info.garmin_version == JR_INSTALL407_GARMIN_407 &&
            info.radio_release == JR_INSTALL407_RADIO_500007) {
            out->boot_info_valid = 1;
            out->active_slot = info.active_slot;
            out->state = info.state;
            out->boot_attempts = info.boot_attempts;
            out->boot_limit = info.boot_limit;
        }
    }
    out->action_available = a->ops && a->ops->install_action &&
        a->ops->install_boot_info && out->boot_info_valid &&
        a->install_package_valid &&
        a->install_check_result == JR_ASSEMBLY407_INSTALL_CHECK_OK;
    out->log_available = a->eventlog_enabled ? 1 : 0;
    out->event_count = a->eventlog_enabled ?
        jr_eventlog407_count(&a->eventlog) : 0;
    out->op_valid = a->install_op_valid ? 1 : 0;
    out->op_stage = a->install_op_stage;
    out->op_result = a->install_op_result;
    usbdiag_copy_text(out->op_message, sizeof out->op_message,
                      a->install_op_message);
    return 1;
}

static int installscreen_verify(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return -1;
    int result = install_check_internal(a);
    if (result == JR_ASSEMBLY407_INSTALL_CHECK_OK) return 1;
    if (result == JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT) return -1;
    return 0;
}

static int installscreen_action(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops || !a->ops->install_action ||
        !a->ops->install_boot_info) return -1;
    struct jr_assembly407_install_boot_info info;
    clear_bytes(&info, sizeof info);
    if (a->ops->install_boot_info(a->ops->ctx, &info) != 1 || !info.valid ||
        info.garmin_version != JR_INSTALL407_GARMIN_407 ||
        info.radio_release != JR_INSTALL407_RADIO_500007)
        return -1;
    if (install_check_internal(a) != JR_ASSEMBLY407_INSTALL_CHECK_OK)
        return -1;
    int action = (info.active_slot == JR_INSTALL407_SLOT_JARMIN ||
                  info.state != JR_INSTALL407_STATE_STOCK) ?
        JR_ASSEMBLY407_INSTALL_ACTION_RESTORE_STOCK :
        JR_ASSEMBLY407_INSTALL_ACTION_INSTALL;
    int result = a->ops->install_action(a->ops->ctx, action);
    int stage = action == JR_ASSEMBLY407_INSTALL_ACTION_RESTORE_STOCK ?
        JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK :
        JR_ASSEMBLY407_INSTALL_STAGE_INSTALL;
    (void)jr_assembly407_install_record(a, stage, result);
    return result == JR_INSTALL407_OK ? 1 : 0;
}

static int installscreen_export(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return -1;
    int result = jr_assembly407_install_export(a);
    if (result == 1) return 1;
    if (result < 0) return -1;
    return 0;
}

static void usbmonitor_report_fill(
    const struct jr_assembly407 *a,
    struct jr_usbmonitorreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    const struct jr_usbmonitorscreen407_snapshot *s =
        &a->usbmonitorscreen.snapshot;
    out->monitor_enabled = s->monitor_enabled ? 1 : 0;
    out->log_available = s->log_available ? 1 : 0;
    out->log_corrupt = s->log_corrupt ? 1 : 0;
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++)
        out->ports[slot] = s->ports[slot];
    out->event_count = s->event_count;
    if (out->event_count > JR_USBMONITORSCREEN407_MAX_EVENTS)
        out->event_count = JR_USBMONITORSCREEN407_MAX_EVENTS;
    for (unsigned i = 0; i < out->event_count; i++)
        out->events[i] = s->events[i];
    out->checked_ms = a->usbmonitorscreen.last_refresh_ms;
    out->have_time = a->usbmonitorscreen.have_time;
}

static int usbmonitor_screen_export(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return -1;
    if (!a->usbmonitorreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        usbmonitor_report_event(a, JR_USBMONITORREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_USBMONITORREPORT407_PATH_MAX];
    if (!jr_usbmonitorreport407_path(a->ops->backup_path, path,
                                     sizeof path)) {
        usbmonitor_report_event(a, JR_USBMONITORREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_usbmonitorreport407_data data;
    usbmonitor_report_fill(a, &data);
    int result = jr_usbmonitorreport407_export(&a->usbmonitorreport, &data,
                                               path);
    usbmonitor_report_event(a, result);
    if (result == JR_USBMONITORREPORT407_OK) return 1;
    return result == JR_USBMONITORREPORT407_ERR_INPUT ? -1 : 0;
}

static int usbmonitor_screen_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return -1;
    return jr_assembly407_port_monitor_reset(a) ? 1 : 0;
}

static int transition_record_matches(
    const struct jr_usbtransitionscreen407 *s,
    const struct jr_eventlog407_record *r)
{
    if (r->type != JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
        r->type != JR_EVENTLOG407_EVENT_FRONT_PORT)
        return 0;
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD)
        return r->type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_FRONT)
        return r->type == JR_EVENTLOG407_EVENT_FRONT_PORT;
    return 1;
}

static void transition_report_fill_event(
    struct jr_usbtransitionreport407_event *ev,
    const struct jr_eventlog407_record *r)
{
    ev->sequence = r->sequence;
    ev->have_time = (r->flags & JR_EVENTLOG407_FLAG_TIME) ? 1 : 0;
    ev->timestamp = ev->have_time ? r->timestamp : 0;
    ev->type = r->type;
    ev->code = r->code;
    ev->repeat = r->repeat ? r->repeat : 1;
}

static void usbtransition_report_fill(
    const struct jr_assembly407 *a,
    struct jr_usbtransitionreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    const struct jr_usbtransitionscreen407 *s =
        &a->usbtransitionscreen;
    out->filter = s->filter;
    for (unsigned i = 0;
         i < s->count &&
         out->event_count < JR_USBTRANSITIONSCREEN407_MAX_RECORDS;
         i++) {
        const struct jr_eventlog407_record *r = &s->records[i];
        if (!transition_record_matches(s, r)) continue;
        transition_report_fill_event(&out->events[out->event_count++], r);
    }
    out->checked_ms = s->opened_ms;
    out->have_time = s->have_time;
}

static int usbtransition_report_fill_log(
    const struct jr_assembly407 *a, uint32_t checked_ms, int have_time,
    struct jr_usbtransitionreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->filter = JR_USBTRANSITIONSCREEN407_FILTER_ALL;
    out->checked_ms = checked_ms;
    out->have_time = have_time ? 1 : 0;
    struct jr_eventlog407_record
        records[JR_USBTRANSITIONSCREEN407_MAX_RECORDS];
    int count = jr_eventlog407_snapshot(&a->eventlog, records,
                                        JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
    if (count < 0) return 0;
    for (unsigned i = 0;
         i < (unsigned)count &&
         out->event_count < JR_USBTRANSITIONSCREEN407_MAX_RECORDS;
         i++) {
        const struct jr_eventlog407_record *r = &records[i];
        if (r->type != JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
            r->type != JR_EVENTLOG407_EVENT_FRONT_PORT)
            continue;
        transition_report_fill_event(&out->events[out->event_count++], r);
    }
    return 1;
}

static int usbtransition_auto_export(struct jr_assembly407 *a,
                                     uint32_t now_ms, int trigger, int port)
{
    if (!a || !a->active || !a->dashboard_monitor_enabled) return 0;
    if (!a->ops || !a->usbtransitionreport_enabled ||
        !text_present(a->ops->backup_path))
        return 0;
    if (a->transition_auto_export_valid &&
        (uint32_t)(now_ms - a->transition_auto_export_ms) <
            JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS) {
        a->transition_auto_suppressed++;
        return 0;
    }
    struct jr_assembly407_port_monitor *pm = NULL;
    if (port >= 0 && port < (int)JR_USBDIAGSCREEN407_PORTS)
        pm = &a->port_monitor[port];
    a->transition_auto_export_valid = 1;
    a->transition_auto_export_ms = now_ms;
    a->transition_auto_trigger = trigger;
    a->transition_auto_result = JR_USBTRANSITIONREPORT407_ERR_INPUT;
    if (pm) {
        pm->export_valid = 1;
        pm->export_ms = now_ms;
        pm->export_trigger = trigger;
        pm->export_result = JR_USBTRANSITIONREPORT407_ERR_INPUT;
    }
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    if (!jr_usbtransitionreport407_path(a->ops->backup_path, path,
                                        sizeof path)) {
        usbtransition_report_event(a, JR_USBTRANSITIONREPORT407_ERR_INPUT);
        a->transition_auto_errors++;
        return 0;
    }
    struct jr_usbtransitionreport407_data data;
    (void)usbtransition_report_fill_log(a, now_ms,
        dashboard_clock_configured(a->ops), &data);
    int result = jr_usbtransitionreport407_export(&a->usbtransitionreport,
                                                  &data, path);
    a->transition_auto_result = result;
    if (pm) pm->export_result = result;
    usbtransition_report_event(a, result);
    if (result == JR_USBTRANSITIONREPORT407_OK) {
        a->transition_auto_exports++;
        return 1;
    }
    a->transition_auto_errors++;
    return 0;
}

static int usbtransition_screen_export(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->usbtransitionscreen_enabled) return -1;
    if (!a->usbtransitionreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        usbtransition_report_event(a, JR_USBTRANSITIONREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    if (!jr_usbtransitionreport407_path(a->ops->backup_path, path,
                                        sizeof path)) {
        usbtransition_report_event(a, JR_USBTRANSITIONREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_usbtransitionreport407_data data;
    usbtransition_report_fill(a, &data);
    int result = jr_usbtransitionreport407_export(&a->usbtransitionreport,
                                                  &data, path);
    usbtransition_report_event(a, result);
    if (result == JR_USBTRANSITIONREPORT407_OK) return 1;
    return result == JR_USBTRANSITIONREPORT407_ERR_INPUT ? -1 : 0;
}

static void usbdiag_report_fill(const struct jr_assembly407 *a,
                                struct jr_usbdiagreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->checked_ms = a->usbdiagscreen.last_refresh_ms;
    out->have_time = a->usbdiagscreen.have_time;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++)
        out->ports[slot] = a->usbdiagscreen.ports[slot];
}

static int usbdiag_screen_export(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->usbdiagscreen_enabled) return -1;
    if (!a->usbdiagreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        usbdiag_report_event(a, JR_USBDIAGREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_USBDIAGREPORT407_PATH_MAX];
    if (!jr_usbdiagreport407_path(a->ops->backup_path, path, sizeof path)) {
        usbdiag_report_event(a, JR_USBDIAGREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_usbdiagreport407_data data;
    usbdiag_report_fill(a, &data);
    int result = jr_usbdiagreport407_export(&a->usbdiagreport, &data, path);
    usbdiag_report_event(a, result);
    if (result == JR_USBDIAGREPORT407_OK) return 1;
    return result == JR_USBDIAGREPORT407_ERR_INPUT ? -1 : 0;
}

static int calibration_save(void *ctx, uint16_t x_min, uint16_t x_max,
                            uint16_t y_min, uint16_t y_max, int swap_xy,
                            int invert_x, int invert_y)
{
    struct jr_assembly407 *a = ctx;
    return jr_assembly407_set_touch_settings(a, x_min, x_max, y_min, y_max,
                                             swap_xy, invert_x, invert_y);
}

static int platform_backup_open_write(void *ctx, const char *path)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_open_write) return 0;
    return a->ops->backup_open_write(a->ops->ctx, path) ? 1 : 0;
}

static int platform_backup_write(void *ctx, const uint8_t *data,
                                 size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_write) return 0;
    return a->ops->backup_write(a->ops->ctx, data, length) ? 1 : 0;
}

static void platform_backup_close_write(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->backup_close_write)
        a->ops->backup_close_write(a->ops->ctx);
}

static int platform_backup_open_read(void *ctx, const char *path,
                                     size_t *size)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_open_read) return 0;
    return a->ops->backup_open_read(a->ops->ctx, path, size) ? 1 : 0;
}

static int platform_backup_read(void *ctx, uint8_t *buffer, size_t cap,
                                size_t *length)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->backup_read) return 0;
    return a->ops->backup_read(a->ops->ctx, buffer, cap, length) ? 1 : 0;
}

static void platform_backup_close_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a && a->ops && a->ops->backup_close_read)
        a->ops->backup_close_read(a->ops->ctx);
}

static int autobackup_snapshot(void *ctx, uint8_t *blob, size_t cap)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->settings_enabled) return 0;
    return jr_settings407_export(&a->settings, blob, cap);
}

static int autobackup_write(void *ctx, const uint8_t *blob, size_t length)
{
    (void)blob;
    (void)length;
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->backup_enabled || !a->settings_enabled ||
        !a->ops || !a->ops->backup_path || !a->ops->backup_path[0])
        return 0;
    return backup_write_logged(a, a->ops->backup_path) ==
        JR_BACKUP407_OK ? 1 : 0;
}

static void autobackup_notify(struct jr_assembly407 *a)
{
    if (a && a->active && a->autobackup_enabled)
        (void)jr_autobackup407_notify(&a->autobackup);
}

static void autobackup_mark(struct jr_assembly407 *a)
{
    if (a && a->active && a->autobackup_enabled)
        (void)jr_autobackup407_mark(&a->autobackup);
}

static void autobackup_update(struct jr_assembly407 *a)
{
    if (a && a->active && a->autobackup_enabled)
        (void)jr_autobackup407_update(&a->autobackup);
}

/* When device settings are empty or corrupt and a USB backup path is
 * configured, restore the versioned backup before the receiver starts.
 * apply_settings_data saves through settings407 and rolls back settings,
 * display and media if any step fails; boot continues with defaults when no
 * valid backup exists. */
static void boot_restore_settings(struct jr_assembly407 *a)
{
    if (!a || !a->settings_enabled || a->settings.loaded_valid) {
        if (a) {
            a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED;
            a->boot_restore_result = JR_BACKUP407_OK;
        }
        return;
    }
    if (!a->backup_enabled || !a->ops || !a->ops->backup_path ||
        !a->ops->backup_path[0]) {
        a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_DISABLED;
        a->boot_restore_result = JR_BACKUP407_OK;
        return;
    }
    int result = jr_backup407_restore(&a->backup, a->ops->backup_path);
    a->boot_restore_result = jr_backup407_result(&a->backup);
    if (result == JR_BACKUP407_OK && a->eventlogusb_enabled)
        (void)eventlog_usb_restore_internal(a);
    settings_restore_event(a, result);
    if (result == JR_BACKUP407_OK) {
        a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_APPLIED;
        a->settings.loaded_valid = 1;
        autobackup_mark(a);
    } else if (result == JR_BACKUP407_ERR_FILE) {
        a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_NOT_FOUND;
    } else if (result == JR_BACKUP407_ERR_SAVE ||
               result == JR_BACKUP407_ERR_INPUT) {
        a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_FAILED;
    } else {
        a->boot_restore_state = JR_ASSEMBLY407_BOOT_RESTORE_INVALID;
    }
}

static void copy_settings_data(struct jr_settings407_data *dst,
                               const struct jr_settings407_data *src)
{
    dst->touch_x_min = src->touch_x_min;
    dst->touch_x_max = src->touch_x_max;
    dst->touch_y_min = src->touch_y_min;
    dst->touch_y_max = src->touch_y_max;
    dst->swap_xy = src->swap_xy;
    dst->invert_x = src->invert_x;
    dst->invert_y = src->invert_y;
    dst->pcm_big_endian = src->pcm_big_endian;
    dst->pcm_rate = src->pcm_rate;
    dst->pcm_channels = src->pcm_channels;
    dst->output_gain = src->output_gain;
    dst->output_muted = src->output_muted;
    dst->mic = src->mic;
    dst->backlight_normal = src->backlight_normal;
    dst->backlight_dim = src->backlight_dim;
    dst->idle_dim_ms = src->idle_dim_ms;
    dst->idle_off_ms = src->idle_off_ms;
    dst->ambient_min = src->ambient_min;
    dst->ambient_max = src->ambient_max;
}

static int apply_display_power(struct jr_assembly407 *a,
                               const struct jr_settings407_data *data)
{
    if (!a || !data) return 0;
    return jr_display407_configure_power(&a->display,
                                         data->backlight_normal,
                                         data->backlight_dim,
                                         data->idle_dim_ms, data->idle_off_ms,
                                         data->ambient_min, data->ambient_max);
}

static int apply_settings_data(struct jr_assembly407 *a,
                               const struct jr_settings407_data *data)
{
    if (!a || !a->active || !a->settings_enabled || !data) return 0;
    const struct jr_settings407_data *current =
        jr_settings407_data(&a->settings);
    if (!current) return 0;
    struct jr_settings407_data old;
    copy_settings_data(&old, current);
    if (!jr_settings407_import(&a->settings, data)) return 0;
    if (!jr_display407_calibrate(&a->display, data->touch_x_min,
                                 data->touch_x_max, data->touch_y_min,
                                 data->touch_y_max, data->swap_xy,
                                 data->invert_x, data->invert_y)) {
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels)) {
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_configure_mic(&a->media, &data->mic)) {
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!jr_media407_set_output(&a->media, data->output_gain,
                                data->output_muted)) {
        (void)jr_media407_configure_mic(&a->media, &old.mic);
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    if (!apply_display_power(a, data)) {
        (void)jr_media407_set_output(&a->media, old.output_gain,
                                     old.output_muted);
        (void)jr_media407_configure_mic(&a->media, &old.mic);
        (void)jr_media407_configure(&a->media, old.pcm_big_endian,
                                    old.pcm_rate, old.pcm_channels);
        (void)jr_display407_calibrate(&a->display, old.touch_x_min,
                                      old.touch_x_max, old.touch_y_min,
                                      old.touch_y_max, old.swap_xy,
                                      old.invert_x, old.invert_y);
        (void)jr_settings407_import(&a->settings, &old);
        return 0;
    }
    int be = jr_media407_pcm_big_endian(&a->media);
    a->media_ops.pcm_big_endian = be;
    a->bridge_ops.pcm_big_endian = be;
    a->bridge.table.media.pcm_big_endian = be;
    return 1;
}

static int backup_apply(void *ctx, const struct jr_settings407_data *data)
{
    return apply_settings_data(ctx, data);
}

/* Platform OEM adapters. Display restore is driven by display407 during the
 * coordinated session restore unless display ownership is already released. */
static int platform_bluetooth_get(void *ctx, struct jr_oem407_bluetooth *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->bluetooth_get) return 0;
    return a->ops->bluetooth_get(a->ops->ctx, out) ? 1 : 0;
}

static int platform_bluetooth_set(void *ctx,
                                  const struct jr_oem407_bluetooth *state)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->bluetooth_set) return 0;
    return a->ops->bluetooth_set(a->ops->ctx, state) ? 1 : 0;
}

static int platform_rear_camera_get(void *ctx, int *active)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->rear_camera_get) return 0;
    return a->ops->rear_camera_get(a->ops->ctx, active) ? 1 : 0;
}

static int platform_rear_camera_set(void *ctx, int active)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->rear_camera_set) return 0;
    return a->ops->rear_camera_set(a->ops->ctx, active) ? 1 : 0;
}

static int platform_audio_route_oem(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_route_oem) return 0;
    return a->ops->audio_route_oem(a->ops->ctx) ? 1 : 0;
}

static uint32_t platform_oem_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->oem_time_ms) return 0;
    return a->ops->oem_time_ms(a->ops->ctx);
}

static void oem_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    if (a->display.display_owned) return;
    if (a->ops->display_restore)
        a->ops->display_restore(a->ops->ctx);
}

/* Session coordination across display, audio/microphone and OEM state. */
static void session_stop_audio(struct jr_assembly407 *a)
{
    if (!a) return;
    jr_media407_stop_pcm(&a->media);
    jr_media407_mic_stop(&a->media);
}

static int session_display_allowed(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    if (!jr_display407_display_allowed(&a->display)) return 0;
    if (!jr_oem407_carplay(&a->oem)) {
        if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
            jr_oem407_return_oem(&a->oem);
        jr_display407_display_restore(&a->display);
        return 0;
    }
    if (a->ops->mic_rate > 0 || a->ops->mic_channels > 0) {
        if (!jr_media407_mic_start(&a->media, a->ops->mic_rate,
                                   a->ops->mic_channels,
                                   a->ops->mic_timestamp)) {
            jr_oem407_return_oem(&a->oem);
            jr_display407_display_restore(&a->display);
            return 0;
        }
    }
    (void)jr_media407_unmute_output(&a->media);
    idle_start(a);
    return 1;
}

static void session_display_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_return_oem(&a->oem);
    if (a->display.display_owned)
        jr_display407_display_restore(&a->display);
}

static void sync_idle_inhibit(struct jr_assembly407 *a)
{
    if (!a) return;
    int inhibit = 0;
    if (a->calibration_enabled &&
        jr_calibration407_running(&a->calibration)) inhibit = 1;
    if (a->selftest_enabled &&
        jr_selftest407_running(&a->selftest)) inhibit = 1;
    if (a->backupscreen_enabled &&
        jr_backupscreen407_running(&a->backupscreen)) inhibit = 1;
    if (a->eventlogscreen_enabled &&
        jr_eventlogscreen407_running(&a->eventlogscreen)) inhibit = 1;
    if (a->statusscreen_enabled &&
        jr_statusscreen407_running(&a->statusscreen)) inhibit = 1;
    if (a->usbdiagscreen_enabled &&
        jr_usbdiag407_running(&a->usbdiagscreen)) inhibit = 1;
    if (a->displaytestscreen_enabled &&
        jr_displaytest407_running(&a->displaytestscreen)) inhibit = 1;
    if (a->usbmonitorscreen_enabled &&
        jr_usbmonitorscreen407_running(&a->usbmonitorscreen)) inhibit = 1;
    if (a->usbtransitionscreen_enabled &&
        jr_usbtransitionscreen407_running(&a->usbtransitionscreen))
        inhibit = 1;
    if (a->usalertscreen_enabled &&
        jr_usbalertscreen407_running(&a->usalertscreen)) inhibit = 1;
    if (a->installscreen_enabled &&
        jr_installrecoveryscreen407_running(&a->installscreen))
        inhibit = 1;
    (void)jr_display407_idle_inhibit(&a->display, inhibit);
}

static int backup_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->backupscreen_enabled &&
        jr_backupscreen407_running(&a->backupscreen);
}

static int eventlog_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->eventlogscreen_enabled &&
        jr_eventlogscreen407_running(&a->eventlogscreen);
}

static int status_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->statusscreen_enabled &&
        jr_statusscreen407_running(&a->statusscreen);
}

static int usbdiag_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->usbdiagscreen_enabled &&
        jr_usbdiag407_running(&a->usbdiagscreen);
}

static int displaytest_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->displaytestscreen_enabled &&
        jr_displaytest407_running(&a->displaytestscreen);
}

static int usbmonitor_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->usbmonitorscreen_enabled &&
        jr_usbmonitorscreen407_running(&a->usbmonitorscreen);
}

static int usbtransition_screen_running_internal(
    const struct jr_assembly407 *a)
{
    return a && a->usbtransitionscreen_enabled &&
        jr_usbtransitionscreen407_running(&a->usbtransitionscreen);
}

static int usalerts_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->usalertscreen_enabled &&
        jr_usbalertscreen407_running(&a->usalertscreen);
}

static int install_screen_running_internal(const struct jr_assembly407 *a)
{
    return a && a->installscreen_enabled &&
        jr_installrecoveryscreen407_running(&a->installscreen);
}

static void close_selftest_screen(struct jr_assembly407 *a)
{
    if (!a || !a->selftest_enabled) return;
    if (jr_selftest407_running(&a->selftest)) {
        (void)jr_selftest407_close(&a->selftest);
        sync_idle_inhibit(a);
    }
}

static void close_backup_screen(struct jr_assembly407 *a)
{
    if (!a || !a->backupscreen_enabled) return;
    if (jr_backupscreen407_running(&a->backupscreen)) {
        (void)jr_backupscreen407_close(&a->backupscreen);
        sync_idle_inhibit(a);
    }
}

static void close_eventlog_screen(struct jr_assembly407 *a)
{
    if (!a || !a->eventlogscreen_enabled) return;
    if (jr_eventlogscreen407_running(&a->eventlogscreen)) {
        (void)jr_eventlogscreen407_close(&a->eventlogscreen);
        sync_idle_inhibit(a);
    }
}

static void close_status_screen(struct jr_assembly407 *a)
{
    if (!a || !a->statusscreen_enabled) return;
    if (jr_statusscreen407_running(&a->statusscreen)) {
        (void)jr_statusscreen407_close(&a->statusscreen);
        sync_idle_inhibit(a);
    }
}

static void close_usbdiag_screen(struct jr_assembly407 *a)
{
    if (!a || !a->usbdiagscreen_enabled) return;
    if (jr_usbdiag407_running(&a->usbdiagscreen)) {
        (void)jr_usbdiag407_close(&a->usbdiagscreen);
        sync_idle_inhibit(a);
    }
}

static void close_displaytest_screen(struct jr_assembly407 *a)
{
    if (!a || !a->displaytestscreen_enabled) return;
    if (jr_displaytest407_running(&a->displaytestscreen)) {
        (void)jr_displaytest407_close(&a->displaytestscreen);
        sync_idle_inhibit(a);
    }
}

static void close_usbmonitor_screen(struct jr_assembly407 *a)
{
    if (!a || !a->usbmonitorscreen_enabled) return;
    if (jr_usbmonitorscreen407_running(&a->usbmonitorscreen)) {
        (void)jr_usbmonitorscreen407_close(&a->usbmonitorscreen);
        sync_idle_inhibit(a);
    }
}

static void close_usbtransitions_screen(struct jr_assembly407 *a)
{
    if (!a || !a->usbtransitionscreen_enabled) return;
    if (jr_usbtransitionscreen407_running(&a->usbtransitionscreen)) {
        (void)jr_usbtransitionscreen407_close(&a->usbtransitionscreen);
        sync_idle_inhibit(a);
    }
}

static void close_usalerts_screen(struct jr_assembly407 *a)
{
    if (!a || !a->usalertscreen_enabled) return;
    if (jr_usbalertscreen407_running(&a->usalertscreen)) {
        (void)jr_usbalertscreen407_close(&a->usalertscreen);
        sync_idle_inhibit(a);
    }
}

static void close_install_screen(struct jr_assembly407 *a)
{
    if (!a || !a->installscreen_enabled) return;
    if (jr_installrecoveryscreen407_running(&a->installscreen)) {
        (void)jr_installrecoveryscreen407_close(&a->installscreen);
        sync_idle_inhibit(a);
    }
}

/* Physical OEM/rear-camera key actions. A short press toggles the OEM/rear
 * camera input; a long press ends the CarPlay session and restores display,
 * rear camera and factory Bluetooth through oem407. While the self-test
 * screen is open an OEM short press only closes it and does not toggle the
 * rear camera; a long press still restores OEM. */
static void end_carplay_session(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->ops) return;
    idle_stop(a);
    close_selftest_screen(a);
    close_backup_screen(a);
    close_eventlog_screen(a);
    close_status_screen(a);
    close_usbdiag_screen(a);
    close_displaytest_screen(a);
    close_usbmonitor_screen(a);
    close_usbtransitions_screen(a);
    close_usalerts_screen(a);
    eventlog_note(a, JR_EVENTLOG407_EVENT_OEM_RETURN, 0);
    if (a->bridge.active) {
        const struct rhb_bridge_v1 *base = jr_bridge407_bridge(&a->bridge);
        if (jr_bridge407_usb_open(&a->bridge) && base && base->usb_close)
            base->usb_close(base->ctx, &a->bridge.usb);
        if (jr_bridge407_display_owned(&a->bridge) && base &&
            base->display_restore)
            base->display_restore(base->ctx);
        else if (a->display.display_owned ||
                 jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
            session_display_restore(a);
    } else {
        session_display_restore(a);
    }
    if (a->eventlogusb_enabled) (void)eventlog_usb_export_internal(a);
}

static int idle_recover(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    jr_media407_mute_output(&a->media);
    end_carplay_session(a);
    int ok = jr_oem407_stage(&a->oem) == JR_OEM407_OEM &&
        !a->display.display_owned &&
        !jr_bridge407_display_owned(&a->bridge) &&
        !jr_bridge407_usb_open(&a->bridge);
    if (a->ops->idle_return_stock &&
        !a->ops->idle_return_stock(a->ops->ctx)) ok = 0;
    return ok ? 1 : 0;
}

static uint32_t selftest_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->selftest_combo_ms;
    if (hold) return hold;
    hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void selftest_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->selftest_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = selftest_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int vol_up = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_UP) &&
        !(a->volume_raw_cache & JR_VOLKEY407_DOWN) &&
        !(a->volume_raw_cache & JR_VOLKEY407_MUTE);
    if (oem && vol_up) {
        if (!a->combo_active) {
            a->combo_active = 1;
            a->combo_since_ms = now_ms;
        } else if (!a->combo_suppress &&
                   !jr_selftest407_running(&a->selftest) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   (uint32_t)(now_ms - a->combo_since_ms) >= hold) {
            if (jr_assembly407_selftest_open(a)) a->combo_suppress = 1;
        }
    } else {
        a->combo_active = 0;
        if (a->combo_suppress && a->button_raw_cache != 1)
            a->combo_suppress = 0;
    }
}

static uint32_t backup_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->backup_combo_ms;
    if (hold) return hold;
    hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void backup_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->backupscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = backup_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int vol_down = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_DOWN) &&
        !(a->volume_raw_cache & JR_VOLKEY407_UP) &&
        !(a->volume_raw_cache & JR_VOLKEY407_MUTE);
    if (oem && vol_down) {
        if (!a->backup_combo_active) {
            a->backup_combo_active = 1;
            a->backup_combo_since_ms = now_ms;
        } else if (!a->backup_combo_suppress &&
                   !backup_screen_running_internal(a) &&
                   !jr_selftest407_running(&a->selftest) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   (uint32_t)(now_ms - a->backup_combo_since_ms) >= hold) {
            if (jr_assembly407_backup_screen_open(a))
                a->backup_combo_suppress = 1;
        }
    } else {
        a->backup_combo_active = 0;
        if (a->backup_combo_suppress && a->button_raw_cache != 1)
            a->backup_combo_suppress = 0;
    }
}

static uint32_t eventlog_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void eventlog_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->eventlogscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = eventlog_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int mute = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE);
    int side = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN));
    if (oem && mute && !side) {
        if (!a->eventlog_combo_active) {
            a->eventlog_combo_active = 1;
            a->eventlog_combo_since_ms = now_ms;
        } else if (!a->eventlog_combo_suppress &&
                   !eventlog_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->eventlog_combo_since_ms) >= hold) {
            if (jr_assembly407_eventlog_screen_open(a))
                a->eventlog_combo_suppress = 1;
        }
    } else {
        a->eventlog_combo_active = 0;
        if (a->eventlog_combo_suppress && a->button_raw_cache != 1)
            a->eventlog_combo_suppress = 0;
    }
}

static uint32_t usbdiag_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void usbdiag_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->usbdiagscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = usbdiag_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int both = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN);
    int mute = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE);
    if (oem && both && !mute) {
        if (!a->usbdiag_combo_active) {
            a->usbdiag_combo_active = 1;
            a->usbdiag_combo_since_ms = now_ms;
        } else if (!a->usbdiag_combo_suppress &&
                   !usbdiag_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->usbdiag_combo_since_ms) >= hold) {
            if (jr_assembly407_usbdiag_screen_open(a))
                a->usbdiag_combo_suppress = 1;
        }
    } else {
        a->usbdiag_combo_active = 0;
        if (a->usbdiag_combo_suppress && a->button_raw_cache != 1)
            a->usbdiag_combo_suppress = 0;
    }
}

static uint32_t displaytest_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void displaytest_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->displaytestscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = displaytest_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int all = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_MASK_ALL) ==
            JR_VOLKEY407_MASK_ALL;
    if (oem && all) {
        if (!a->displaytest_combo_active) {
            a->displaytest_combo_active = 1;
            a->displaytest_combo_since_ms = now_ms;
        } else if (!a->displaytest_combo_suppress &&
                   !displaytest_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->displaytest_combo_since_ms) >=
                       hold) {
            if (jr_assembly407_displaytest_screen_open(a))
                a->displaytest_combo_suppress = 1;
        }
    } else {
        a->displaytest_combo_active = 0;
        if (a->displaytest_combo_suppress && a->button_raw_cache != 1)
            a->displaytest_combo_suppress = 0;
    }
}

static uint32_t usbmonitor_combo_hold_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->ops) return 0;
    uint32_t hold = a->ops->button_debounce_ms ?
        a->ops->button_debounce_ms * 2u : 60u;
    if (a->ops->button_long_ms && hold >= a->ops->button_long_ms)
        hold = a->ops->button_long_ms / 2u;
    return hold ? hold : 1u;
}

static void usbmonitor_combo_update(struct jr_assembly407 *a,
                                    uint32_t now_ms)
{
    if (!a || !a->usbmonitorscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = usbmonitor_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int combo = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_UP) &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE) &&
        !(a->volume_raw_cache & JR_VOLKEY407_DOWN);
    if (oem && combo) {
        if (!a->usbmonitor_combo_active) {
            a->usbmonitor_combo_active = 1;
            a->usbmonitor_combo_since_ms = now_ms;
        } else if (!a->usbmonitor_combo_suppress &&
                   !usbmonitor_screen_running_internal(a) &&
                    !usbtransition_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->usbmonitor_combo_since_ms) >=
                       hold) {
            if (jr_assembly407_usbmonitor_screen_open(a))
                a->usbmonitor_combo_suppress = 1;
        }
    } else {
        a->usbmonitor_combo_active = 0;
        if (a->usbmonitor_combo_suppress && a->button_raw_cache != 1)
            a->usbmonitor_combo_suppress = 0;
    }
}

static void usbtransition_combo_update(struct jr_assembly407 *a,
                                       uint32_t now_ms)
{
    if (!a || !a->usbtransitionscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = usbmonitor_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int combo = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_DOWN) &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE) &&
        !(a->volume_raw_cache & JR_VOLKEY407_UP);
    if (oem && combo) {
        if (!a->usbtransition_combo_active) {
            a->usbtransition_combo_active = 1;
            a->usbtransition_combo_since_ms = now_ms;
        } else if (!a->usbtransition_combo_suppress &&
                   !usbtransition_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->usbtransition_combo_since_ms) >=
                       hold) {
            if (jr_assembly407_usbtransitions_screen_open(a))
                a->usbtransition_combo_suppress = 1;
        }
    } else {
        a->usbtransition_combo_active = 0;
        if (a->usbtransition_combo_suppress &&
            a->button_raw_cache != 1)
            a->usbtransition_combo_suppress = 0;
    }
}

static void usbalerts_combo_update(struct jr_assembly407 *a,
                                   uint32_t now_ms)
{
    if (!a || !a->usalertscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = usbmonitor_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int mute = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE);
    int both = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN);
    if (!oem && both && !mute) {
        if (!a->usalerts_combo_active) {
            a->usalerts_combo_active = 1;
            a->usalerts_combo_since_ms = now_ms;
        } else if (!a->usalerts_combo_suppress &&
                   !usalerts_screen_running_internal(a) &&
                   !usbtransition_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->usalerts_combo_since_ms) >=
                       hold) {
            if (jr_assembly407_alerts_screen_open(a))
                a->usalerts_combo_suppress = 1;
        }
    } else {
        a->usalerts_combo_active = 0;
        if (a->usalerts_combo_suppress && !both)
            a->usalerts_combo_suppress = 0;
    }
}

static void install_combo_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->installscreen_enabled || !a->ops ||
        !a->button_enabled || !a->volkeys_enabled) return;
    uint32_t hold = usbmonitor_combo_hold_ms(a);
    if (!hold) return;
    int oem = a->button_raw_cache == 1;
    int up = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_UP);
    int mute = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_MUTE);
    int down = a->volume_raw_cache >= 0 &&
        (a->volume_raw_cache & JR_VOLKEY407_DOWN);
    if (!oem && up && mute && !down) {
        if (!a->install_combo_active) {
            a->install_combo_active = 1;
            a->install_combo_since_ms = now_ms;
        } else if (!a->install_combo_suppress &&
                   !install_screen_running_internal(a) &&
                   !usalerts_screen_running_internal(a) &&
                   !usbtransition_screen_running_internal(a) &&
                   !usbmonitor_screen_running_internal(a) &&
                   !usbdiag_screen_running_internal(a) &&
                   !displaytest_screen_running_internal(a) &&
                   !backup_screen_running_internal(a) &&
                   !eventlog_screen_running_internal(a) &&
                   !status_screen_running_internal(a) &&
                   !(a->selftest_enabled &&
                     jr_selftest407_running(&a->selftest)) &&
                   (uint32_t)(now_ms - a->install_combo_since_ms) >=
                       hold) {
            if (jr_assembly407_install_screen_open(a))
                a->install_combo_suppress = 1;
        }
    } else {
        a->install_combo_active = 0;
        if (a->install_combo_suppress && !(up && mute && !down))
            a->install_combo_suppress = 0;
    }
}

static void button_short_press(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return;
    if (a->combo_suppress || a->backup_combo_suppress ||
        a->eventlog_combo_suppress || a->usbdiag_combo_suppress ||
        a->displaytest_combo_suppress || a->usbmonitor_combo_suppress ||
        a->usbtransition_combo_suppress || a->usalerts_combo_suppress ||
        a->install_combo_suppress)
        return;
    if (install_screen_running_internal(a)) {
        close_install_screen(a);
        return;
    }
    if (usalerts_screen_running_internal(a)) {
        close_usalerts_screen(a);
        return;
    }
    if (usbtransition_screen_running_internal(a)) {
        close_usbtransitions_screen(a);
        return;
    }
    if (usbmonitor_screen_running_internal(a)) {
        close_usbmonitor_screen(a);
        return;
    }
    if (displaytest_screen_running_internal(a)) {
        close_displaytest_screen(a);
        return;
    }
    if (usbdiag_screen_running_internal(a)) {
        close_usbdiag_screen(a);
        return;
    }
    if (status_screen_running_internal(a)) {
        close_status_screen(a);
        return;
    }
    if (eventlog_screen_running_internal(a)) {
        close_eventlog_screen(a);
        return;
    }
    if (backup_screen_running_internal(a)) {
        close_backup_screen(a);
        return;
    }
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest)) {
        close_selftest_screen(a);
        return;
    }
    int current = 0;
    if (!platform_rear_camera_get(a, &current)) return;
    platform_rear_camera_set(a, current ? 0 : 1);
}

static void button_long_press(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return;
    if (a->combo_suppress || a->backup_combo_suppress ||
        a->eventlog_combo_suppress || a->usbdiag_combo_suppress ||
        a->displaytest_combo_suppress || a->usbmonitor_combo_suppress ||
        a->usbtransition_combo_suppress || a->install_combo_suppress)
        return;
    close_selftest_screen(a);
    end_carplay_session(a);
}

static int platform_thermal_read(void *ctx, int32_t *millic)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_read) return 0;
    return a->ops->thermal_read(a->ops->ctx, millic) ? 1 : 0;
}

static uint32_t platform_thermal_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_time_ms) return 0;
    return a->ops->thermal_time_ms(a->ops->ctx);
}

static void platform_thermal_shutdown(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->thermal_shutdown) return;
    a->ops->thermal_shutdown(a->ops->ctx);
}

/* Critical thermal action: fade and mute the audio output, end the CarPlay
 * session through the production path and restore display, rear camera and
 * factory Bluetooth through oem407; the thermal module then emits the
 * safe-shutdown signal. */
static int thermal_critical(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    jr_media407_mute_output(&a->media);
    end_carplay_session(a);
    if (!a->shutdown_backup_done && a->backup_enabled &&
        a->settings_enabled && a->ops->backup_path &&
        a->ops->backup_path[0]) {
        a->shutdown_backup_done = 1;
        if (backup_write_logged(a, a->ops->backup_path) ==
            JR_BACKUP407_OK)
            autobackup_mark(a);
    }
    return 1;
}

static uint32_t platform_usb_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_time_ms) return 0;
    return a->ops->usb_time_ms(a->ops->ctx);
}

static int platform_usb_count(void *ctx, unsigned *count)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_count) return 0;
    return a->ops->usb_count(a->ops->ctx, count) ? 1 : 0;
}

static int platform_usb_ready(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->usb_ready) return 0;
    return a->ops->usb_ready(a->ops->ctx);
}

static int guard_session_close(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    end_carplay_session(a);
    return 1;
}

static int guard_session_open(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    const struct rhb_bridge_v1 *base = jr_bridge407_bridge(&a->bridge);
    if (!base || !base->usb_open) return 0;
    struct rhb_phone phone;
    clear_bytes(&phone, sizeof phone);
    return base->usb_open(base->ctx, a->usb_phone_address,
                          (int)a->usb_phone_config, &phone) ? 1 : 0;
}

static int guard_oem_keep(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        (void)jr_oem407_guard(&a->oem);
    return 1;
}

static int guard_oem_restore(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->ops) return 0;
    idle_stop(a);
    close_backup_screen(a);
    close_eventlog_screen(a);
    close_status_screen(a);
    close_usbdiag_screen(a);
    close_displaytest_screen(a);
    close_usbmonitor_screen(a);
    close_usbtransitions_screen(a);
    if (a->display.display_owned ||
        jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        session_display_restore(a);
    return 1;
}

static int platform_button_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->button_read) return -1;
    int pressed = a->ops->button_read(a->ops->ctx);
    a->button_raw_cache = pressed > 0 ? 1 : (pressed < 0 ? -1 : 0);
    if (pressed > 0 && a->display.idle_enabled)
        (void)jr_display407_idle_wake(&a->display);
    return pressed;
}

static int platform_statusscreen_touch_read(void *ctx, uint16_t *x,
                                            uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->statusscreen.width ? a->statusscreen.width : 1;
    unsigned height = a->statusscreen.height ? a->statusscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_usbdiagscreen_touch_read(void *ctx, uint16_t *x,
                                             uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->usbdiagscreen.width ? a->usbdiagscreen.width : 1;
    unsigned height = a->usbdiagscreen.height ? a->usbdiagscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_volume_keys_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->volume_keys_read) return -1;
    int mask = a->ops->volume_keys_read(a->ops->ctx);
    a->volume_raw_cache = mask;
    /* Holding OEM + mute opens the Event Log screen; hide the mute bit from
     * the volume key handler so the combo does not toggle mute. Holding OEM
     * with both volume keys opens USB diagnostics; hide both so the combo
     * does not change the gain. Holding OEM + volume-up + mute opens the USB
     * port monitor; hide both bits so it does not change gain or mute. Holding
     * OEM + volume-down + mute opens the USB port transitions screen; hide
     * both bits so it does not change gain or mute. */
    if (mask > 0 && a->button_raw_cache == 1) {
        if ((mask & (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN))
            mask &= ~(JR_VOLKEY407_UP | JR_VOLKEY407_DOWN);
        if ((mask & (JR_VOLKEY407_UP | JR_VOLKEY407_MUTE)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_MUTE) &&
            !(mask & JR_VOLKEY407_DOWN))
            mask &= ~(JR_VOLKEY407_UP | JR_VOLKEY407_MUTE);
        if ((mask & (JR_VOLKEY407_DOWN | JR_VOLKEY407_MUTE)) ==
            (JR_VOLKEY407_DOWN | JR_VOLKEY407_MUTE) &&
            !(mask & JR_VOLKEY407_UP))
            mask &= ~(JR_VOLKEY407_DOWN | JR_VOLKEY407_MUTE);
        if (mask & JR_VOLKEY407_MUTE)
            mask &= ~JR_VOLKEY407_MUTE;
    }
    /* Holding both volume keys without the OEM key opens the USB Port Alerts
     * screen; hide both bits so the combo does not change the gain. */
    if (mask > 0 && a->button_raw_cache != 1 && a->usalertscreen_enabled &&
        (mask & (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_DOWN) &&
        !(mask & JR_VOLKEY407_MUTE))
        mask &= ~(JR_VOLKEY407_UP | JR_VOLKEY407_DOWN);
    /* Holding volume-up and mute without the OEM key opens the Install &
     * Recovery screen; hide both bits so it does not change gain or mute. */
    if (mask > 0 && a->button_raw_cache != 1 && a->installscreen_enabled &&
        (mask & (JR_VOLKEY407_UP | JR_VOLKEY407_MUTE)) ==
            (JR_VOLKEY407_UP | JR_VOLKEY407_MUTE) &&
        !(mask & JR_VOLKEY407_DOWN))
        mask &= ~(JR_VOLKEY407_UP | JR_VOLKEY407_MUTE);
    return mask;
}

static int volkey_get_output(void *ctx, unsigned *gain, int *muted)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->settings_enabled || !gain || !muted)
        return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    *gain = data->output_gain;
    *muted = data->output_muted;
    return 1;
}

static int volkey_apply_output(void *ctx, unsigned gain, int muted)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active) return 0;
    return jr_assembly407_set_audio_output(a, gain, muted);
}

/* Bridge407 provider callbacks. */
static int bridge_open_phone(void *ctx, unsigned address, int config,
                             struct rhb_phone *phone,
                             struct jr_device_stream *stream)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->open_phone) return 0;
    if (!a->ops->open_phone(a->ops->ctx, address, config, phone, stream))
        return 0;
    a->usb_phone_address = address;
    a->usb_phone_config = (unsigned)config;
    if (a->usbguard_enabled) {
        if (!jr_usbguard407_bind_stream(&a->usbguard, stream)) {
            if (a->ops->close_phone) a->ops->close_phone(a->ops->ctx);
            return 0;
        }
    }
    eventlog_note(a, JR_EVENTLOG407_EVENT_IPHONE_CONNECT, (int)address);
    idle_start(a);
    return 1;
}

static void bridge_close_phone(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    idle_stop(a);
    eventlog_note(a, JR_EVENTLOG407_EVENT_IPHONE_DISCONNECT,
                  (int)a->usb_phone_address);
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_disconnected(&a->oem);
    if (a->ops->close_phone) a->ops->close_phone(a->ops->ctx);
}

static int bridge_preflight(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (!a->ops->preflight) return 1;
    return a->ops->preflight(a->ops->ctx) ? 1 : 0;
}

static int bridge_audio_config(void *ctx, int rate, int channels, int format)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_config) return 0;
    return a->ops->audio_config(a->ops->ctx, rate, channels, format) ? 1 : 0;
}

static void bridge_audio_frame(void *ctx, const uint8_t *data, size_t length,
                               uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_frame) return;
    idle_activity(a);
    a->ops->audio_frame(a->ops->ctx, data, length, timestamp);
}

static void bridge_audio_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->audio_reset) return;
    a->ops->audio_reset(a->ops->ctx);
}

static void bridge_state(void *ctx, unsigned state, const char *reason)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return;
    idle_activity(a);
    eventlog_note(a, JR_EVENTLOG407_EVENT_ROUTE_CHANGE, (int)state);
    if (a->ops->state) a->ops->state(a->ops->ctx, state, reason);
}

static int bridge_ncm_prepare(void *ctx, const struct rhb_phone *phone,
                              const char *name, struct rhb_ncm *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    int ok = jr_net407_ncm_prepare(&a->net, phone, name, out);
    if (ok) idle_activity(a);
    return ok;
}

static int bridge_network_mac(void *ctx, const char *name, uint8_t mac[6])
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_net407_network_mac(&a->net, name, mac);
}

static int bridge_network_ipv6(void *ctx, const char *name, char *out,
                               size_t cap)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_net407_network_ipv6(&a->net, name, out, cap);
}

static void *bridge_mdns_start(void *ctx, const char *name, uint16_t port,
                               const char *const *records, size_t count)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return NULL;
    return jr_net407_mdns_start(&a->net, name, port, records, count);
}

static void bridge_mdns_stop(void *ctx, void *handle)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_net407_mdns_stop(&a->net, handle);
}

static int bridge_video_config(void *ctx, int width, int height, int fps,
                               const uint8_t *extra, size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    return jr_display407_video_config(&a->display, width, height, fps, extra,
                                      length);
}

static int bridge_video_frame(void *ctx, const uint8_t *data, size_t length)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    int ok = jr_display407_video_frame(&a->display, data, length);
    if (ok) idle_activity(a);
    return ok;
}

static void bridge_video_reset(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_display407_video_reset(&a->display);
}

static void bridge_video_flush(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_display407_video_flush(&a->display);
}

static int bridge_poll(void *ctx, struct rhb_event *events, unsigned count)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return -1;
    int n = jr_display407_poll(&a->display, events, count);
    if (n > 0) idle_activity(a);
    return n;
}

static int bridge_open_pcm16(void *ctx, int rate, int channels)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    int ok = jr_media407_open_pcm16(&a->media, rate, channels);
    if (ok) idle_activity(a);
    return ok;
}

static int bridge_write_pcm16(void *ctx, const int16_t *samples, size_t frames,
                              uint32_t timestamp)
{
    struct jr_assembly407 *a = ctx;
    if (!a) return 0;
    int ok = jr_media407_write_pcm16(&a->media, samples, frames, timestamp);
    if (ok) idle_activity(a);
    return ok;
}

static void bridge_stop_pcm(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (a) jr_media407_stop_pcm(&a->media);
}

static int prepare_display(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    struct jr_display407_ops *o = &a->display_ops;
    if (ops->display_override) {
        const struct jr_display407_ops *src = ops->display_override;
        if (!src->display_allowed || !src->display_restore || !src->decode ||
            !src->present_rgb565 || !src->touch_read || !src->au_scratch ||
            !src->au_scratch_size ||
            src->touch_x_max <= src->touch_x_min ||
            src->touch_y_max <= src->touch_y_min) return 0;
        *o = *src;
        return jr_display407_init(&a->display, o) == 0;
    }
    if (!ops->display_allowed || !ops->display_restore || !ops->decode ||
        !ops->present_rgb565 || !ops->touch_read || !ops->au_scratch ||
        !ops->au_scratch_size ||
        ops->touch_x_max <= ops->touch_x_min ||
        ops->touch_y_max <= ops->touch_y_min) return 0;
    o->ctx = a;
    o->display_allowed = platform_display_allowed;
    o->display_restore = platform_display_restore;
    o->decode = platform_decode;
    o->present_rgb565 = platform_present;
    o->touch_read = platform_touch_read;
    o->touch_x_min = ops->touch_x_min;
    o->touch_x_max = ops->touch_x_max;
    o->touch_y_min = ops->touch_y_min;
    o->touch_y_max = ops->touch_y_max;
    o->swap_xy = ops->swap_xy;
    o->invert_x = ops->invert_x;
    o->invert_y = ops->invert_y;
    o->reset = platform_video_reset;
    o->flush = platform_video_flush;
    o->au_scratch = ops->au_scratch;
    o->au_scratch_size = ops->au_scratch_size;
    o->backlight = ops->backlight ? platform_backlight : NULL;
    o->time_ms = ops->display_time_ms ? platform_display_time_ms : NULL;
    o->backlight_normal = ops->backlight_normal;
    o->backlight_dim = ops->backlight_dim;
    o->idle_dim_ms = ops->idle_dim_ms;
    o->idle_off_ms = ops->idle_off_ms;
    o->ambient_read = ops->ambient_read ? platform_ambient_read : NULL;
    o->ambient_min = ops->ambient_min;
    o->ambient_max = ops->ambient_max;
    o->video_stall_ms = ops->video_stall_ms;
    o->video_recovery_limit = ops->video_recovery_limit;
    return jr_display407_init(&a->display, o) == 0;
}

static int prepare_media(struct jr_assembly407 *a,
                         const struct jr_assembly407_ops *ops)
{
    struct jr_media407_ops *o = &a->media_ops;
    if (ops->media_override) {
        const struct jr_media407_ops *src = ops->media_override;
        if (!src->sink_open || !src->sink_write || !src->sink_close ||
            !src->mic_open || !src->mic_read || !src->mic_close ||
            !src->output_control || !src->initial_gain ||
            src->initial_gain > 1000 || !src->pcm_scratch ||
            !src->pcm_scratch_size) return 0;
        *o = *src;
        return jr_media407_init(&a->media, o) == 0;
    }
    if (!ops->pcm_open || !ops->pcm_write || !ops->pcm_close ||
        !ops->mic_open || !ops->mic_read || !ops->mic_close ||
        !ops->pcm_control || !ops->pcm_initial_gain ||
        ops->pcm_initial_gain > 1000 || !ops->pcm_scratch ||
        !ops->pcm_scratch_size) return 0;
    if (ops->mic_rate != 0 || ops->mic_channels != 0) {
        if (ops->mic_rate < 8000 || ops->mic_rate > 192000 ||
            ops->mic_channels < 1 || ops->mic_channels > 8) return 0;
    }
    o->ctx = a;
    o->sink_open = platform_pcm_open;
    o->sink_write = platform_pcm_write;
    o->sink_close = platform_pcm_close;
    o->mic_open = platform_mic_open;
    o->mic_read = platform_mic_read;
    o->mic_close = platform_mic_close;
    o->mic_config = ops->mic_config ? platform_mic_config : NULL;
    o->output_control = platform_pcm_control;
    o->reset_output = ops->audio_reset ? platform_pcm_reset : NULL;
    o->time_ms = ops->audio_time_ms ? platform_audio_time_ms : NULL;
    o->audio_stall_ms = ops->audio_stall_ms;
    o->audio_recovery_limit = ops->audio_recovery_limit;
    o->initial_gain = ops->pcm_initial_gain;
    o->pcm_big_endian = ops->pcm_big_endian;
    o->pcm_scratch = ops->pcm_scratch;
    o->pcm_scratch_size = ops->pcm_scratch_size;
    return jr_media407_init(&a->media, o) == 0;
}

static int prepare_oem(struct jr_assembly407 *a,
                       const struct jr_assembly407_ops *ops)
{
    struct jr_oem407_ops *o = &a->oem_ops;
    if (ops->oem_override) {
        const struct jr_oem407_ops *src = ops->oem_override;
        if (!src->bluetooth_get || !src->bluetooth_set ||
            !src->rear_camera_get || !src->rear_camera_set ||
            !src->display_restore) return 0;
        *o = *src;
        return jr_oem407_init(&a->oem, o) == 0;
    }
    if (!ops->bluetooth_get || !ops->bluetooth_set ||
        !ops->rear_camera_get || !ops->rear_camera_set) return 0;
    o->ctx = a;
    o->bluetooth_get = platform_bluetooth_get;
    o->bluetooth_set = platform_bluetooth_set;
    o->rear_camera_get = platform_rear_camera_get;
    o->rear_camera_set = platform_rear_camera_set;
    o->display_restore = oem_display_restore;
    o->audio_route_oem =
        ops->audio_route_oem ? platform_audio_route_oem : NULL;
    o->time_ms = ops->oem_time_ms ? platform_oem_time_ms : NULL;
    o->retry_interval_ms = ops->oem_retry_ms;
    o->retry_max = ops->oem_retry_limit;
    return jr_oem407_init(&a->oem, o) == 0;
}

static int prepare_button(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!ops->button_read) return 1;
    if (!ops->button_debounce_ms ||
        ops->button_long_ms <= ops->button_debounce_ms) return 0;
    struct jr_button407_ops *o = &a->button_ops;
    o->ctx = a;
    o->read_pressed = platform_button_read;
    o->short_press = button_short_press;
    o->long_press = button_long_press;
    o->debounce_ms = ops->button_debounce_ms;
    o->long_press_ms = ops->button_long_ms;
    if (jr_button407_init(&a->button, o) != 0) return 0;
    a->button_enabled = 1;
    return 1;
}

static int prepare_settings(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!ops->settings_read && !ops->settings_write) return 1;
    if (!ops->settings_read || !ops->settings_write) return 0;
    a->settings_ops.ctx = a;
    a->settings_ops.read = platform_settings_read;
    a->settings_ops.write = platform_settings_write;
    if (jr_settings407_init(&a->settings, &a->settings_ops) != 0) return 0;
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    if (!jr_display407_calibrate(&a->display, data->touch_x_min,
                                 data->touch_x_max, data->touch_y_min,
                                 data->touch_y_max, data->swap_xy,
                                 data->invert_x, data->invert_y) ||
        !jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels) ||
        !jr_media407_configure_mic(&a->media, &data->mic) ||
        !jr_media407_set_output(&a->media, data->output_gain,
                                data->output_muted) ||
        !apply_display_power(a, data))
        return 0;
    a->settings_enabled = 1;
    return 1;
}

static int volkeys_configured(const struct jr_assembly407_ops *ops)
{
    return ops->volume_keys_read || ops->volume_debounce_ms ||
        ops->volume_step || ops->volume_min_gain || ops->volume_max_gain;
}

static int prepare_volkeys(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    if (!volkeys_configured(ops)) return 1;
    if (!ops->volume_keys_read || !a->settings_enabled) return 0;
    struct jr_volkey407_ops *o = &a->volkeys_ops;
    o->ctx = a;
    o->read_keys = platform_volume_keys_read;
    o->get_output = volkey_get_output;
    o->apply_output = volkey_apply_output;
    o->debounce_ms = ops->volume_debounce_ms;
    o->step = ops->volume_step;
    o->min_gain = ops->volume_min_gain;
    o->max_gain = ops->volume_max_gain;
    if (jr_volkey407_init(&a->volkeys, o) != 0) return 0;
    a->volkeys_enabled = 1;
    return 1;
}

static uint32_t selftest_scale_q16(uint32_t num, uint32_t den)
{
    uint32_t q = 0, rem = num;
    for (unsigned i = 0; i < 16; i++) {
        q <<= 1;
        rem <<= 1;
        if (rem >= den) {
            rem -= den;
            q |= 1u;
        }
    }
    return q;
}

static uint32_t selftest_norm_coord(uint16_t raw, uint16_t lo, uint16_t hi,
                                    int invert)
{
    if (hi <= lo) return 0;
    uint32_t q;
    if (raw <= lo) q = 0;
    else if (raw >= hi) q = 65536u;
    else q = selftest_scale_q16((uint32_t)(raw - lo),
                                (uint32_t)(hi - lo));
    return invert ? 65536u - q : q;
}

static int platform_selftest_touch_read(void *ctx, uint16_t *x, uint16_t *y,
                                        int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->selftest.width ? a->selftest.width : 1;
    unsigned height = a->selftest.height ? a->selftest.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_backupscreen_touch_read(void *ctx, uint16_t *x,
                                            uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->backupscreen.width ? a->backupscreen.width : 1;
    unsigned height = a->backupscreen.height ? a->backupscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_eventlogscreen_touch_read(void *ctx, uint16_t *x,
                                              uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->eventlogscreen.width ? a->eventlogscreen.width : 1;
    unsigned height = a->eventlogscreen.height ? a->eventlogscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_eventlogscreen_keys_read(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops || !a->ops->volume_keys_read) return 0;
    int mask = a->ops->volume_keys_read(a->ops->ctx);
    if (mask < 0) return -1;
    int keys = 0;
    if (mask & JR_VOLKEY407_UP) keys |= JR_EVENTLOGSCREEN407_KEY_PREV;
    if (mask & JR_VOLKEY407_DOWN) keys |= JR_EVENTLOGSCREEN407_KEY_NEXT;
    return keys;
}

static int platform_usbmonitorscreen_touch_read(void *ctx, uint16_t *x,
                                                uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->usbmonitorscreen.width ?
        a->usbmonitorscreen.width : 1;
    unsigned height = a->usbmonitorscreen.height ?
        a->usbmonitorscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_usbtransitionscreen_touch_read(void *ctx, uint16_t *x,
                                                   uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->usbtransitionscreen.width ?
        a->usbtransitionscreen.width : 1;
    unsigned height = a->usbtransitionscreen.height ?
        a->usbtransitionscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_usbalertscreen_touch_read(void *ctx, uint16_t *x,
                                              uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->usalertscreen.width ? a->usalertscreen.width : 1;
    unsigned height = a->usalertscreen.height ? a->usalertscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static int platform_installscreen_touch_read(void *ctx, uint16_t *x,
                                             uint16_t *y, int *pressed)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !x || !y || !pressed) return -1;
    uint16_t raw_x = 0, raw_y = 0;
    int down = 0;
    int rc = platform_touch_read(a, &raw_x, &raw_y, &down);
    if (rc <= 0) return rc;
    uint32_t nx = selftest_norm_coord(raw_x, a->display.touch_x_min,
                                      a->display.touch_x_max,
                                      a->display.invert_x);
    uint32_t ny = selftest_norm_coord(raw_y, a->display.touch_y_min,
                                      a->display.touch_y_max,
                                      a->display.invert_y);
    if (a->display.swap_xy) {
        uint32_t t = nx;
        nx = ny;
        ny = t;
    }
    unsigned width = a->installscreen.width ? a->installscreen.width : 1;
    unsigned height = a->installscreen.height ? a->installscreen.height : 1;
    uint32_t px = (nx * width) >> 16;
    uint32_t py = (ny * height) >> 16;
    if (px >= width) px = width - 1;
    if (py >= height) py = height - 1;
    *x = (uint16_t)px;
    *y = (uint16_t)py;
    *pressed = down ? 1 : 0;
    return 1;
}

static uint32_t platform_selftest_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (a->ops->display_time_ms)
        return a->ops->display_time_ms(a->ops->ctx);
    if (a->ops->usb_time_ms)
        return a->ops->usb_time_ms(a->ops->ctx);
    if (a->ops->thermal_time_ms)
        return a->ops->thermal_time_ms(a->ops->ctx);
    if (a->ops->audio_time_ms)
        return a->ops->audio_time_ms(a->ops->ctx);
    if (a->ops->oem_time_ms)
        return a->ops->oem_time_ms(a->ops->ctx);
    return 0;
}

static int screen_clock_configured(const struct jr_assembly407_ops *ops)
{
    return ops && (ops->display_time_ms || ops->usb_time_ms ||
                   ops->thermal_time_ms || ops->audio_time_ms ||
                   ops->oem_time_ms);
}

static void selftest_set_row(struct jr_selftest407_snapshot *out,
                             unsigned row, int status, const char *reason)
{
    if (!out || row >= JR_SELFTEST407_ROWS) return;
    out->rows[row].status = status;
    out->rows[row].reason = reason;
}

static void selftest_reason_append(char *out, size_t cap, size_t *used,
                                   const char *text)
{
    if (!out || !used || !text) return;
    size_t i = 0;
    while (text[i] && *used + 1 < cap) out[(*used)++] = text[i++];
    out[*used] = 0;
}

static void selftest_reason_uint(char *out, size_t cap, size_t *used,
                                 unsigned value)
{
    char digits[12];
    unsigned count = 0;
    if (!out || !used) return;
    if (!value) digits[count++] = '0';
    while (value && count < sizeof digits) {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    }
    while (count && *used + 1 < cap) out[(*used)++] = digits[--count];
    out[*used] = 0;
}

static const char *selftest_backup_reason(struct jr_assembly407 *a,
                                          const char *result,
                                          int have_result, const char *path)
{
    char *out = a->selftest_backup_reason;
    size_t used = 0;
    out[0] = 0;
    selftest_reason_append(out, JR_SELFTEST407_REASON_MAX, &used, result);
    if (have_result && a->backup_last_have_time) {
        selftest_reason_append(out, JR_SELFTEST407_REASON_MAX, &used, " T=");
        selftest_reason_uint(out, JR_SELFTEST407_REASON_MAX, &used,
                             (unsigned)a->backup_last_ms);
        selftest_reason_append(out, JR_SELFTEST407_REASON_MAX, &used, "ms");
    }
    if (path && path[0]) {
        selftest_reason_append(out, JR_SELFTEST407_REASON_MAX, &used, " ");
        selftest_reason_append(out, JR_SELFTEST407_REASON_MAX, &used, path);
    }
    return out;
}

static void selftest_set_backup_row(struct jr_assembly407 *a,
                                    struct jr_selftest407_snapshot *out)
{
    const char *path = (a->ops && a->ops->backup_path) ?
        a->ops->backup_path : "";
    int configured = a->backup_enabled && a->settings_enabled && path[0];
    if (!configured) {
        selftest_set_row(out, JR_SELFTEST407_ROW_BACKUP,
                         JR_SELFTEST407_UNKNOWN, "backup not configured");
        return;
    }
    if (!a->backup_last_attempted) {
        selftest_set_row(out, JR_SELFTEST407_ROW_BACKUP,
                         JR_SELFTEST407_UNKNOWN,
                         selftest_backup_reason(a, "no backup", 0, path));
        return;
    }
    int ok = a->backup_last_result == JR_BACKUP407_OK;
    selftest_set_row(out, JR_SELFTEST407_ROW_BACKUP,
                     ok ? JR_SELFTEST407_PASS : JR_SELFTEST407_FAIL,
                     selftest_backup_reason(a,
                         jr_backup407_result_name(a->backup_last_result), 1,
                         path));
}

static unsigned assembly_error_count(const struct jr_assembly407 *a,
                                     const char **reason)
{
    unsigned count = 0;
    const char *first = NULL;
    if (!a) {
        if (reason) *reason = "none";
        return 0;
    }
    if (a->media.backend_errors) {
        count += a->media.backend_errors;
        if (!first) first = "audio backend";
    }
    if (a->media.pcm_errors) {
        count += a->media.pcm_errors;
        if (!first) first = "pcm error";
    }
    if (a->media.mic_errors) {
        count += a->media.mic_errors;
        if (!first) first = "mic error";
    }
    if (a->media.mic_config_errors) {
        count += a->media.mic_config_errors;
        if (!first) first = "mic config";
    }
    if (a->usbguard_enabled && a->usbguard.errors) {
        count += a->usbguard.errors;
        if (!first) first = "usb guard";
    }
    if (a->thermal_enabled && a->thermal.sensor_errors) {
        count += a->thermal.sensor_errors;
        if (!first) first = "thermal sensor";
    }
    if (reason) *reason = first ? first : "none";
    return count;
}

static void selftest_set_dashboard_row(struct jr_assembly407 *a,
                                       struct jr_selftest407_snapshot *out)
{
    const struct jr_r8_board_device *board =
        (a && a->ops) ? a->ops->usb_board : NULL;
    uint32_t generation = (a && a->ops) ? a->ops->usb_generation : 0;
    struct jr_r8_board_probe probe;
    if (jr_r8_board_probe_readonly(board, 0, generation, &probe) != 0) {
        selftest_set_row(out, JR_SELFTEST407_ROW_USB_DASHBOARD,
                         JR_SELFTEST407_UNKNOWN, "dashboard unavailable");
        return;
    }
    int status = JR_SELFTEST407_UNKNOWN;
    switch (probe.state) {
    case JR_R8_BOARD_PROBE_OK:
        status = JR_SELFTEST407_PASS;
        break;
    case JR_R8_BOARD_PROBE_ROUTE_ERROR:
    case JR_R8_BOARD_PROBE_STALE_GENERATION:
    case JR_R8_BOARD_PROBE_IO_ERROR:
        status = JR_SELFTEST407_FAIL;
        break;
    default:
        status = JR_SELFTEST407_UNKNOWN;
        break;
    }
    selftest_set_row(out, JR_SELFTEST407_ROW_USB_DASHBOARD, status,
                     probe.reason ? probe.reason : "dashboard unavailable");
}

static int selftest_collect(void *ctx, struct jr_selftest407_snapshot *out)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !out) return 0;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        out->rows[row].status = JR_SELFTEST407_UNKNOWN;
        out->rows[row].reason = "unavailable";
    }
    out->error_count = 0;
    const struct jr_chain_health *health =
        (a->ops && a->ops->chain_health) ?
        a->ops->chain_health(a->ops->ctx) : NULL;

    if (health) {
        if (health->startup_result == 0 && health->heap_ok) {
            if (a->target_checked && a->target_result != 0) {
                selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                                 JR_SELFTEST407_FAIL, a->target_reason);
            } else if (a->target_checked) {
                char *reason = a->selftest_boot_reason;
                size_t used = 0;
                reason[0] = 0;
                selftest_reason_append(reason, JR_SELFTEST407_REASON_MAX,
                                       &used, "boot ok ");
                selftest_reason_append(reason, JR_SELFTEST407_REASON_MAX,
                                       &used, a->target_reason);
                selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                                 JR_SELFTEST407_PASS, reason);
            } else {
                selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                                 JR_SELFTEST407_PASS, "boot ok");
            }
        } else if (health->startup_result != 0) {
            selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                             JR_SELFTEST407_FAIL,
                             text_present(health->startup_stage) ?
                             health->startup_stage : "startup failed");
        } else {
            selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                             JR_SELFTEST407_FAIL, "heap invalid");
        }
    } else if (a->target_checked && a->target_result != 0) {
        selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                         JR_SELFTEST407_FAIL, a->target_reason);
    } else if (a->booted && a->active) {
        if (a->target_checked) {
            char *reason = a->selftest_boot_reason;
            size_t used = 0;
            reason[0] = 0;
            selftest_reason_append(reason, JR_SELFTEST407_REASON_MAX,
                                   &used, "booted ");
            selftest_reason_append(reason, JR_SELFTEST407_REASON_MAX,
                                   &used, a->target_reason);
            selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                             JR_SELFTEST407_PASS, reason);
        } else {
            selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                             JR_SELFTEST407_PASS, "booted");
        }
    } else if (a->active) {
        selftest_set_row(out, JR_SELFTEST407_ROW_BOOT,
                         JR_SELFTEST407_FAIL, "not booted");
    }

    if (health) {
        if (health->route == JR_FRONT_CARPLAY) {
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_PASS, "carplay");
        } else if (health->route == JR_FRONT_AUTH) {
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_PASS, "auth");
        } else if (health->route == JR_FRONT_NEGOTIATE) {
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_PASS, "negotiate");
        } else if (health->route == JR_FRONT_STOCK) {
            if (text_present(health->route_reason) &&
                !text_same(health->route_reason, "none"))
                selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                                 JR_SELFTEST407_FAIL,
                                 health->route_reason);
            else
                selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                                 JR_SELFTEST407_UNKNOWN, "no phone");
        } else {
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_UNKNOWN, "waiting");
        }
    } else if (a->bridge.usb.used) {
        selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                         JR_SELFTEST407_PASS, "phone open");
    } else if (a->usbguard_enabled) {
        int state = jr_usbguard407_state(&a->usbguard);
        if (state == JR_USBGUARD407_FAILED ||
            state == JR_USBGUARD407_FAULT)
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_FAIL, "guard fault");
        else if (state == JR_USBGUARD407_HEALTHY)
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_PASS, "link healthy");
        else if (state == JR_USBGUARD407_WAIT_READY ||
                 state == JR_USBGUARD407_RETRY_WAIT)
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_UNKNOWN, "recovering");
        else
            selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                             JR_SELFTEST407_UNKNOWN, "no phone");
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_USB,
                         JR_SELFTEST407_UNKNOWN, "no phone");
    }
    selftest_set_dashboard_row(a, out);

    if (health) {
        if (health->auth_state == JR_CHAIN_AUTH_VERIFIED &&
            health->authenticated)
            selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                             JR_SELFTEST407_PASS, "verified");
        else if (health->auth_state == JR_CHAIN_AUTH_PENDING)
            selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                             JR_SELFTEST407_UNKNOWN, "pending");
        else if (text_present(health->route_reason) &&
                 text_same(health->route_reason, "auth-timeout"))
            selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                             JR_SELFTEST407_FAIL, "auth-timeout");
        else if (health->route == JR_FRONT_CARPLAY)
            selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                             JR_SELFTEST407_FAIL, "not verified");
        else
            selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                             JR_SELFTEST407_UNKNOWN, "not started");
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUTH,
                         JR_SELFTEST407_UNKNOWN, "no health");
    }

    if (health) {
        const struct jr_chain_error *pnd_error = NULL;
        for (unsigned i = health->error_count; i > 0; i--) {
            if (text_same(health->errors[i - 1].source, "pnd")) {
                pnd_error = &health->errors[i - 1];
                break;
            }
        }
        if (pnd_error) {
            selftest_set_row(out, JR_SELFTEST407_ROW_PND,
                             JR_SELFTEST407_FAIL,
                             text_present(pnd_error->reason) ?
                             pnd_error->reason : "pnd error");
        } else if (health->pnd_state == 3) {
            selftest_set_row(out, JR_SELFTEST407_ROW_PND,
                             JR_SELFTEST407_UNKNOWN, "closed");
        } else if (health->pnd_state >= 2 && health->pnd_state <= 7) {
            selftest_set_row(out, JR_SELFTEST407_ROW_PND,
                             JR_SELFTEST407_PASS, "session active");
        } else {
            selftest_set_row(out, JR_SELFTEST407_ROW_PND,
                             JR_SELFTEST407_UNKNOWN, "idle");
        }
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_PND,
                         JR_SELFTEST407_UNKNOWN, "no health");
    }

    if (!a->display.active) {
        selftest_set_row(out, JR_SELFTEST407_ROW_DISPLAY,
                         JR_SELFTEST407_FAIL, "display off");
    } else if (a->display.video_stalled) {
        selftest_set_row(out, JR_SELFTEST407_ROW_DISPLAY,
                         JR_SELFTEST407_FAIL, "video stalled");
    } else if (!a->ops || !a->ops->screen_clear || !a->ops->screen_text ||
               !a->ops->screen_present) {
        selftest_set_row(out, JR_SELFTEST407_ROW_DISPLAY,
                         JR_SELFTEST407_FAIL, "no screen");
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_DISPLAY,
                         JR_SELFTEST407_PASS,
                         a->display.display_owned ? "owned" : "ready");
    }

    if (!a->media.active) {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUDIO,
                         JR_SELFTEST407_UNKNOWN, "inactive");
    } else if (a->media.backend_errors || a->media.mic_errors ||
               a->media.pcm_errors || a->media.mic_config_errors) {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUDIO,
                         JR_SELFTEST407_FAIL, "audio/mic error");
    } else if (a->media.pcm_open && a->media.mic_open) {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUDIO,
                         JR_SELFTEST407_PASS, "audio+mic open");
    } else if (a->media.pcm_open || a->media.mic_open) {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUDIO,
                         JR_SELFTEST407_UNKNOWN, "partial");
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_AUDIO,
                         JR_SELFTEST407_UNKNOWN, "idle");
    }

    if (!a->net.active) {
        selftest_set_row(out, JR_SELFTEST407_ROW_NETWORK,
                         JR_SELFTEST407_FAIL, "net inactive");
    } else if (a->net.ncm_ready) {
        selftest_set_row(out, JR_SELFTEST407_ROW_NETWORK,
                         JR_SELFTEST407_PASS,
                         a->net.mdns.active ? "ncm+mdns" : "ncm ready");
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_NETWORK,
                         JR_SELFTEST407_UNKNOWN, "not bound");
    }

    selftest_set_backup_row(a, out);

    const char *assembly_reason = "none";
    unsigned assembly_errors = assembly_error_count(a, &assembly_reason);
    unsigned health_errors = health ? health->error_count : 0;
    if (health && health->error_count) {
        const struct jr_chain_error *last =
            &health->errors[health->error_count - 1];
        selftest_set_row(out, JR_SELFTEST407_ROW_ERRORS,
                         JR_SELFTEST407_FAIL,
                         text_present(last->reason) ? last->reason :
                         (text_present(last->source) ? last->source :
                          "chain error"));
    } else if (assembly_errors) {
        selftest_set_row(out, JR_SELFTEST407_ROW_ERRORS,
                         JR_SELFTEST407_FAIL, assembly_reason);
    } else {
        selftest_set_row(out, JR_SELFTEST407_ROW_ERRORS,
                         JR_SELFTEST407_PASS, "none");
    }
    out->error_count = health_errors + assembly_errors;
    for (unsigned row = 0; row < JR_SELFTEST407_ROW_ERRORS; row++) {
        if (out->rows[row].status == JR_SELFTEST407_FAIL &&
            out->rows[JR_SELFTEST407_ROW_ERRORS].status ==
                JR_SELFTEST407_PASS) {
            out->rows[JR_SELFTEST407_ROW_ERRORS].status =
                JR_SELFTEST407_FAIL;
            out->rows[JR_SELFTEST407_ROW_ERRORS].reason =
                out->rows[row].reason;
            break;
        }
    }
    return 1;
}

static void selftest_report_fill(const struct jr_assembly407 *a,
                                 struct jr_selftestreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->overall = a->selftest.overall_status;
    out->error_count = a->selftest.error_count;
    out->updated_ms = a->selftest.last_refresh_ms;
    out->have_time = screen_clock_configured(a->ops) &&
        a->selftest.ops && a->selftest.ops->time_ms ? 1 : 0;
    unsigned dashboard = JR_SELFTEST407_ROW_USB_DASHBOARD;
    out->dashboard_status = a->selftest.row_status[dashboard];
    size_t n = 0;
    while (a->selftest.row_reason[dashboard][n] &&
           n + 1 < JR_SELFTEST407_REASON_MAX) {
        out->dashboard_reason[n] =
            a->selftest.row_reason[dashboard][n];
        n++;
    }
    out->dashboard_reason[n] = 0;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        out->row_status[row] = a->selftest.row_status[row];
        out->row_checked_ms[row] = a->selftest.row_checked_ms[row];
        n = 0;
        while (a->selftest.row_reason[row][n] &&
               n + 1 < JR_SELFTEST407_REASON_MAX) {
            out->row_reason[row][n] = a->selftest.row_reason[row][n];
            n++;
        }
        out->row_reason[row][n] = 0;
    }
}

static void selftest_report_fill_snapshot(
    const struct jr_assembly407_selftest_snapshot *snap,
    struct jr_selftestreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->overall = snap->overall_status;
    out->error_count = snap->error_count;
    out->updated_ms = snap->checked_ms;
    out->have_time = snap->have_time ? 1 : 0;
    out->dashboard_status = snap->dashboard_status;
    size_t n = 0;
    while (snap->dashboard_reason[n] &&
           n + 1 < JR_SELFTEST407_REASON_MAX) {
        out->dashboard_reason[n] = snap->dashboard_reason[n];
        n++;
    }
    out->dashboard_reason[n] = 0;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        out->row_status[row] = snap->row_status[row];
        out->row_checked_ms[row] = snap->checked_ms;
        n = 0;
        while (snap->row_reason[row][n] &&
               n + 1 < JR_SELFTEST407_REASON_MAX) {
            out->row_reason[row][n] = snap->row_reason[row][n];
            n++;
        }
        out->row_reason[row][n] = 0;
    }
}

static int selftest_save_report(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->selftest_enabled) return -1;
    if (!a->selftestreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        selftest_report_event(a, JR_SELFTESTREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_SELFTESTREPORT407_PATH_MAX];
    if (!jr_selftestreport407_path(a->ops->backup_path, path, sizeof path)) {
        selftest_report_event(a, JR_SELFTESTREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_selftestreport407_data data;
    selftest_report_fill(a, &data);
    int result = jr_selftestreport407_export(&a->selftestreport, &data,
                                             path);
    selftest_report_event(a, result);
    if (result == JR_SELFTESTREPORT407_OK) return 1;
    return result == JR_SELFTESTREPORT407_ERR_INPUT ? -1 : 0;
}

static void displaytest_report_fill(
    struct jr_assembly407 *a,
    struct jr_displaytestreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    const struct jr_displaytest407 *s = &a->displaytestscreen;
    out->color = s->color;
    out->have_touch = s->have_touch ? 1 : 0;
    out->last_x = s->last_x;
    out->last_y = s->last_y;
    out->touches = s->touches;
    out->timed_out = s->timed_out ? 1 : 0;
    out->timeout_ready = (s->have_time && s->timeout_ms) ? 1 : 0;
    out->timeout_ms = s->timeout_ms;
    out->have_time = screen_clock_configured(a->ops) ? 1 : 0;
    uint32_t now = out->have_time ? platform_selftest_time_ms(a) : 0;
    out->updated_ms = out->have_time ? now : 0;
    out->elapsed_ms = out->have_time ?
        (uint32_t)(now - s->opened_ms) : 0;
}

static int displaytest_save_report(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->active || !a->displaytestscreen_enabled) return -1;
    if (!a->displaytestreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        displaytest_report_event(a, JR_DISPLAYTESTREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_DISPLAYTESTREPORT407_PATH_MAX];
    if (!jr_displaytestreport407_path(a->ops->backup_path, path,
                                      sizeof path)) {
        displaytest_report_event(a, JR_DISPLAYTESTREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_displaytestreport407_data data;
    displaytest_report_fill(a, &data);
    int result = jr_displaytestreport407_export(&a->displaytestreport,
                                                &data, path);
    displaytest_report_event(a, result);
    if (result == JR_DISPLAYTESTREPORT407_OK) return 1;
    return result == JR_DISPLAYTESTREPORT407_ERR_INPUT ? -1 : 0;
}

static int prepare_eventlog(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!ops->eventlog_read && !ops->eventlog_write) return 1;
    if (!ops->eventlog_read || !ops->eventlog_write) return 0;
    struct jr_eventlog407_ops *o = &a->eventlog_ops;
    o->ctx = a;
    o->read = platform_eventlog_read;
    o->write = platform_eventlog_write;
    o->time_ms = eventlog_clock_configured(ops) ?
        platform_eventlog_time_ms : NULL;
    o->max_records = ops->eventlog_max_records;
    o->dedup_ms = ops->eventlog_dedup_ms;
    if (jr_eventlog407_init(&a->eventlog, o) != 0) return 0;
    a->eventlog_enabled = 1;
    return 1;
}

static int prepare_eventlogusb(struct jr_assembly407 *a,
                               const struct jr_assembly407_ops *ops)
{
    if (!a->eventlog_enabled || !a->backup_enabled ||
        !text_present(ops->backup_path)) return 1;
    struct jr_eventlogusb407_ops *o = &a->eventlogusb_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    o->open_read = platform_backup_open_read;
    o->read = platform_backup_read;
    o->close_read = platform_backup_close_read;
    if (jr_eventlogusb407_init(&a->eventlogusb, o) != 0) return 0;
    a->eventlogusb_enabled = 1;
    return 1;
}

static int prepare_idle(struct jr_assembly407 *a,
                        const struct jr_assembly407_ops *ops)
{
    int configured = ops->idle_time_ms || ops->idle_timeout_ms ||
        ops->idle_retry_ms || ops->idle_recovery_limit ||
        ops->idle_return_stock;
    if (!configured) return 1;
    int have_clock = ops->idle_time_ms || ops->display_time_ms ||
        ops->usb_time_ms || ops->thermal_time_ms ||
        ops->audio_time_ms || ops->oem_time_ms;
    struct jr_idle407_ops *o = &a->idle_ops;
    o->ctx = a;
    o->time_ms = have_clock ? platform_idle_time_ms : NULL;
    o->recover = idle_recover;
    o->timeout_ms = ops->idle_timeout_ms;
    o->retry_ms = ops->idle_retry_ms;
    o->recovery_limit = ops->idle_recovery_limit;
    if (jr_idle407_init(&a->idle, o) != 0) return 0;
    a->idle_enabled = a->idle.enabled ? 1 : 0;
    return 1;
}

static int screen_configured(const struct jr_assembly407_ops *ops);

static int prepare_selftest(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) {
        if (ops->selftest_combo_ms) return 0;
        return 1;
    }
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !ops->touch_read || ops->width < 200 || ops->height < 200) return 0;
    if (ops->selftest_combo_ms &&
        (!a->button_enabled || !a->volkeys_enabled ||
         !ops->button_read || !ops->volume_keys_read)) return 0;
    struct jr_selftest407_ops *o = &a->selftest_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_selftest_touch_read;
    o->time_ms = platform_selftest_time_ms;
    o->collect = selftest_collect;
    o->save_report = selftest_save_report;
    if (jr_selftest407_init(&a->selftest, o) != 0) return 0;
    a->selftest_enabled = 1;
    return 1;
}

static int screen_configured(const struct jr_assembly407_ops *ops)
{
    return ops->screen_clear || ops->screen_fill || ops->screen_line ||
        ops->screen_circle || ops->screen_text || ops->screen_present;
}

static int prepare_backupscreen(struct jr_assembly407 *a,
                                const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) {
        if (ops->backup_combo_ms) return 0;
        return 1;
    }
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !ops->touch_read || ops->width < 200 || ops->height < 200) return 0;
    if (ops->backup_combo_ms &&
        (!a->button_enabled || !a->volkeys_enabled ||
         !ops->button_read || !ops->volume_keys_read)) return 0;
    struct jr_backupscreen407_ops *o = &a->backupscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_backupscreen_touch_read;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->status = backupscreen_status;
    o->backup_now = backupscreen_backup;
    o->restore_backup = backupscreen_restore;
    o->factory_reset = backupscreen_reset;
    o->timeout_ms = ops->backup_screen_timeout_ms;
    if (jr_backupscreen407_init(&a->backupscreen, o) != 0) return 0;
    a->backupscreen_enabled = 1;
    return 1;
}

static int prepare_eventlogscreen(struct jr_assembly407 *a,
                                  const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !ops->touch_read || ops->width < 200 || ops->height < 200) return 0;
    struct jr_eventlogscreen407_ops *o = &a->eventlogscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_eventlogscreen_touch_read;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->keys_read = ops->volume_keys_read ?
        platform_eventlogscreen_keys_read : NULL;
    o->key_debounce_ms = ops->volume_debounce_ms;
    o->read_log = eventlogscreen_collect;
    o->clear_log = eventlogscreen_clear;
    o->timeout_ms = ops->eventlog_screen_timeout_ms;
    if (jr_eventlogscreen407_init(&a->eventlogscreen, o) != 0) return 0;
    a->eventlogscreen_enabled = 1;
    return 1;
}

static int prepare_statusscreen(struct jr_assembly407 *a,
                                const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !ops->touch_read || ops->width < 200 || ops->height < 200) return 0;
    struct jr_statusscreen407_ops *o = &a->statusscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_statusscreen_touch_read;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->collect = status_screen_collect;
    o->export_report = status_screen_export;
    o->timeout_ms = ops->status_screen_timeout_ms;
    if (jr_statusscreen407_init(&a->statusscreen, o) != 0) return 0;
    a->statusscreen_enabled = 1;
    return 1;
}

static int prepare_usbdiagscreen(struct jr_assembly407 *a,
                                 const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !ops->touch_read || ops->width < 200 || ops->height < 200) return 0;
    struct jr_usbdiag407_ops *o = &a->usbdiagscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_usbdiagscreen_touch_read;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->collect = usbdiag_collect;
    o->export_report = usbdiag_screen_export;
    o->timeout_ms = ops->usbdiag_screen_timeout_ms;
    if (jr_usbdiag407_init(&a->usbdiagscreen, o) != 0) return 0;
    a->usbdiagscreen_enabled = 1;
    return 1;
}

static int prepare_displaytestscreen(struct jr_assembly407 *a,
                                     const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        ops->width < 200 || ops->height < 200) return 0;
    struct jr_displaytest407_ops *o = &a->displaytestscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = ops->touch_read ? platform_selftest_touch_read : NULL;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->save_report = displaytest_save_report;
    o->timeout_ms = ops->displaytest_screen_timeout_ms;
    if (jr_displaytest407_init(&a->displaytestscreen, o) != 0) return 0;
    a->displaytestscreen_enabled = 1;
    return 1;
}

static int prepare_usbmonitorscreen(struct jr_assembly407 *a,
                                    const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        ops->width < 200 || ops->height < 200) return 0;
    struct jr_usbmonitorscreen407_ops *o = &a->usbmonitorscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = ops->touch_read ?
        platform_usbmonitorscreen_touch_read : NULL;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->collect = usbmonitor_collect;
    o->export_report = usbmonitor_screen_export;
    o->reset_counters = usbmonitor_screen_reset;
    o->timeout_ms = ops->usbmonitor_screen_timeout_ms;
    if (jr_usbmonitorscreen407_init(&a->usbmonitorscreen, o) != 0) return 0;
    a->usbmonitorscreen_enabled = 1;
    return 1;
}

static int prepare_usbtransitionscreen(struct jr_assembly407 *a,
                                       const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        ops->width < 200 || ops->height < 200) return 0;
    struct jr_usbtransitionscreen407_ops *o =
        &a->usbtransitionscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = ops->touch_read ?
        platform_usbtransitionscreen_touch_read : NULL;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->read_log = usbtransitionscreen_collect;
    o->export_report = usbtransition_screen_export;
    o->clear_ports = usbtransitionscreen_clear_ports;
    o->timeout_ms = ops->usbtransitions_screen_timeout_ms;
    if (jr_usbtransitionscreen407_init(&a->usbtransitionscreen, o) != 0)
        return 0;
    a->usbtransitionscreen_enabled = 1;
    return 1;
}

static int prepare_usbalertscreen(struct jr_assembly407 *a,
                                  const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        ops->width < 200 || ops->height < 200) return 0;
    struct jr_usbalertscreen407_ops *o = &a->usalertscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = ops->touch_read ?
        platform_usbalertscreen_touch_read : NULL;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->collect = usbalerts_collect;
    o->timeout_ms = ops->usalerts_screen_timeout_ms;
    if (jr_usbalertscreen407_init(&a->usalertscreen, o) != 0) return 0;
    a->usalertscreen_enabled = 1;
    return 1;
}

static int prepare_installscreen(struct jr_assembly407 *a,
                                 const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        ops->width < 200 || ops->height < 200) return 0;
    struct jr_installrecoveryscreen407_ops *o = &a->installscreen_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = ops->touch_read ?
        platform_installscreen_touch_read : NULL;
    o->time_ms = screen_clock_configured(ops) ?
        platform_selftest_time_ms : NULL;
    o->collect = installscreen_collect;
    o->verify = installscreen_verify;
    o->action = installscreen_action;
    o->export_report = installscreen_export;
    o->timeout_ms = ops->install_screen_timeout_ms;
    if (jr_installrecoveryscreen407_init(&a->installscreen, o) != 0)
        return 0;
    a->installscreen_enabled = 1;
    return 1;
}

static int prepare_calibration(struct jr_assembly407 *a,
                               const struct jr_assembly407_ops *ops)
{
    if (!screen_configured(ops)) return 1;
    if (!ops->screen_clear || !ops->screen_fill || !ops->screen_line ||
        !ops->screen_circle || !ops->screen_text || !ops->screen_present ||
        !a->settings_enabled || !ops->calibration_timeout_ms ||
        !ops->calibration_success_ms || !ops->touch_read) return 0;
    struct jr_calibration407_ops *o = &a->calibration_ops;
    o->ctx = a;
    o->width = (unsigned)ops->width;
    o->height = (unsigned)ops->height;
    o->clear = platform_screen_clear;
    o->fill_rect = platform_screen_fill;
    o->draw_line = platform_screen_line;
    o->draw_circle = platform_screen_circle;
    o->draw_text = platform_screen_text;
    o->present = platform_screen_present;
    o->touch_read = platform_touch_read;
    o->save_touch = calibration_save;
    o->timeout_ms = ops->calibration_timeout_ms;
    o->success_ms = ops->calibration_success_ms;
    if (jr_calibration407_init(&a->calibration, o) != 0) return 0;
    a->calibration_enabled = 1;
    return 1;
}

static int backup_configured(const struct jr_assembly407_ops *ops)
{
    return ops->backup_open_write || ops->backup_write ||
        ops->backup_close_write || ops->backup_open_read ||
        ops->backup_read || ops->backup_close_read;
}

static int prepare_backup(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!backup_configured(ops)) return 1;
    if (!ops->backup_open_write || !ops->backup_write ||
        !ops->backup_close_write || !ops->backup_open_read ||
        !ops->backup_read || !ops->backup_close_read ||
        !a->settings_enabled) return 0;
    struct jr_backup407_ops *o = &a->backup_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    o->open_read = platform_backup_open_read;
    o->read = platform_backup_read;
    o->close_read = platform_backup_close_read;
    o->apply = backup_apply;
    if (jr_backup407_init(&a->backup, o) != 0) return 0;
    a->backup_enabled = 1;
    return 1;
}

static int backup_clock_configured(const struct jr_assembly407_ops *ops)
{
    return ops && (ops->backup_time_ms || ops->display_time_ms ||
                   ops->usb_time_ms || ops->thermal_time_ms ||
                   ops->audio_time_ms || ops->oem_time_ms ||
                   ops->eventlog_time_ms || ops->idle_time_ms);
}

static uint32_t platform_backup_time_ms(void *ctx)
{
    struct jr_assembly407 *a = ctx;
    if (!a || !a->ops) return 0;
    if (a->ops->backup_time_ms)
        return a->ops->backup_time_ms(a->ops->ctx);
    if (a->ops->display_time_ms)
        return a->ops->display_time_ms(a->ops->ctx);
    if (a->ops->usb_time_ms)
        return a->ops->usb_time_ms(a->ops->ctx);
    if (a->ops->thermal_time_ms)
        return a->ops->thermal_time_ms(a->ops->ctx);
    if (a->ops->audio_time_ms)
        return a->ops->audio_time_ms(a->ops->ctx);
    if (a->ops->oem_time_ms)
        return a->ops->oem_time_ms(a->ops->ctx);
    if (a->ops->eventlog_time_ms)
        return a->ops->eventlog_time_ms(a->ops->ctx);
    if (a->ops->idle_time_ms)
        return a->ops->idle_time_ms(a->ops->ctx);
    return 0;
}

static int dashboard_clock_configured(const struct jr_assembly407_ops *ops)
{
    return ops && (ops->display_time_ms || ops->usb_time_ms ||
                   ops->thermal_time_ms || ops->audio_time_ms ||
                   ops->oem_time_ms || ops->backup_time_ms ||
                   ops->eventlog_time_ms || ops->idle_time_ms);
}

static uint32_t platform_dashboard_time_ms(void *ctx)
{
    return platform_backup_time_ms(ctx);
}

static int prepare_statusreport(struct jr_assembly407 *a,
                                const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_statusreport407_ops *o = &a->statusreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_statusreport407_init(&a->statusreport, o) == 0)
        a->statusreport_enabled = 1;
    return 1;
}

static int prepare_selftestreport(struct jr_assembly407 *a,
                                  const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_selftestreport407_ops *o = &a->selftestreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_selftestreport407_init(&a->selftestreport, o) == 0)
        a->selftestreport_enabled = 1;
    return 1;
}

static int prepare_usbdiagreport(struct jr_assembly407 *a,
                                 const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_usbdiagreport407_ops *o = &a->usbdiagreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_usbdiagreport407_init(&a->usbdiagreport, o) == 0)
        a->usbdiagreport_enabled = 1;
    return 1;
}

static int prepare_diagbundle(struct jr_assembly407 *a,
                              const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_diagbundle407_ops *o = &a->diagbundle_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_diagbundle407_init(&a->diagbundle, o) == 0)
        a->diagbundle_enabled = 1;
    return 1;
}

static int prepare_displaytestreport(struct jr_assembly407 *a,
                                     const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_displaytestreport407_ops *o = &a->displaytestreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_displaytestreport407_init(&a->displaytestreport, o) == 0)
        a->displaytestreport_enabled = 1;
    return 1;
}

static int prepare_usbmonitorreport(struct jr_assembly407 *a,
                                     const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_usbmonitorreport407_ops *o = &a->usbmonitorreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_usbmonitorreport407_init(&a->usbmonitorreport, o) == 0)
        a->usbmonitorreport_enabled = 1;
    return 1;
}

static int prepare_usbtransitionreport(struct jr_assembly407 *a,
                                       const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_usbtransitionreport407_ops *o = &a->usbtransitionreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_usbtransitionreport407_init(&a->usbtransitionreport, o) == 0)
        a->usbtransitionreport_enabled = 1;
    return 1;
}

static int prepare_installreport(struct jr_assembly407 *a,
                                 const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !text_present(ops->backup_path)) return 1;
    struct jr_installreport407_ops *o = &a->installreport_ops;
    o->ctx = a;
    o->open_write = platform_backup_open_write;
    o->write = platform_backup_write;
    o->close_write = platform_backup_close_write;
    if (jr_installreport407_init(&a->installreport, o) == 0)
        a->installreport_enabled = 1;
    return 1;
}

static int prepare_autobackup(struct jr_assembly407 *a,
                              const struct jr_assembly407_ops *ops)
{
    if (!a->backup_enabled || !a->settings_enabled || !ops->backup_path ||
        !ops->backup_path[0]) return 1;
    struct jr_autobackup407_ops *o = &a->autobackup_ops;
    o->ctx = a;
    o->time_ms = backup_clock_configured(ops) ?
        platform_backup_time_ms : NULL;
    o->snapshot = autobackup_snapshot;
    o->write = autobackup_write;
    o->delay_ms = ops->backup_delay_ms ? ops->backup_delay_ms :
        JR_AUTOBACKUP407_DEFAULT_DELAY_MS;
    if (jr_autobackup407_init(&a->autobackup, o) != 0) return 0;
    a->autobackup_enabled = 1;
    return 1;
}

static int thermal_configured(const struct jr_assembly407_ops *ops)
{
    return ops->thermal_read || ops->thermal_time_ms ||
        ops->thermal_shutdown || ops->thermal_warning_mc ||
        ops->thermal_critical_mc || ops->thermal_hysteresis_mc ||
        ops->thermal_confirm_samples || ops->thermal_interval_ms;
}

static int prepare_thermal(struct jr_assembly407 *a,
                           const struct jr_assembly407_ops *ops)
{
    if (!thermal_configured(ops)) return 1;
    if (!ops->thermal_read || !ops->thermal_time_ms ||
        !ops->thermal_shutdown) return 0;
    struct jr_thermal407_ops *o = &a->thermal_ops;
    o->ctx = a;
    o->read_temperature = platform_thermal_read;
    o->read_time_ms = platform_thermal_time_ms;
    o->on_critical = thermal_critical;
    o->safe_shutdown = platform_thermal_shutdown;
    o->warning_millic = ops->thermal_warning_mc;
    o->critical_millic = ops->thermal_critical_mc;
    o->hysteresis_millic = ops->thermal_hysteresis_mc;
    o->confirm_samples = ops->thermal_confirm_samples;
    o->sample_interval_ms = ops->thermal_interval_ms;
    if (jr_thermal407_init(&a->thermal, o) != JR_THERMAL407_OK) return 0;
    a->thermal_enabled = 1;
    return 1;
}

static int usbguard_configured(const struct jr_assembly407_ops *ops)
{
    return ops->usb_time_ms || ops->usb_count || ops->usb_ready ||
        ops->usb_board || ops->usb_slot || ops->usb_generation ||
        ops->usb_stall_ms || ops->usb_retry_ms || ops->usb_error_limit ||
        ops->usb_max_resets;
}

static int prepare_usbguard(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (!usbguard_configured(ops)) return 1;
    if (!ops->usb_time_ms || !ops->usb_count || !ops->usb_ready)
        return 0;
    struct jr_usbguard407_ops *o = &a->usbguard_ops;
    o->ctx = a;
    o->time_ms = platform_usb_time_ms;
    o->count_phones = platform_usb_count;
    o->board = ops->usb_board;
    o->slot = ops->usb_slot;
    o->generation = ops->usb_generation;
    o->session_close = guard_session_close;
    o->session_open = guard_session_open;
    o->session_ready = platform_usb_ready;
    o->oem_keep = guard_oem_keep;
    o->oem_restore = guard_oem_restore;
    o->stall_ms = ops->usb_stall_ms;
    o->retry_ms = ops->usb_retry_ms;
    o->error_limit = ops->usb_error_limit;
    o->max_resets = ops->usb_max_resets;
    if (jr_usbguard407_init(&a->usbguard, o) != 0) return 0;
    a->usbguard_enabled = 1;
    return 1;
}

static int prepare_identity(struct jr_assembly407 *a,
                            const struct jr_assembly407_ops *ops)
{
    if (ops->identity_files) {
        struct jr_apple_auth407_config cfg;
        cfg.ops = ops->identity_files;
        cfg.certificate_path = ops->identity_certificate_path;
        cfg.key_path = ops->identity_key_path;
        a->identity_file_mode = 1;
        int rc = jr_apple_auth407_init(&a->apple_auth, &cfg);
        a->identity_error = rc;
        if (rc != JR_APPLE_AUTH407_OK) {
            a->apple_auth_enabled = 0;
            a->identity_loaded = 0;
            return 1;
        }
        a->apple_auth_enabled = 1;
        a->identity_loaded = 1;
        return 1;
    }
    int rc = jr_identity407_init(&a->identity, ops->certificate,
                                 ops->certificate_length, ops->signer,
                                 ops->signer_ctx);
    a->identity_error = rc;
    a->identity_loaded = rc == 0 ? 1 : 0;
    return rc == 0;
}

static const struct rhb_identity *active_identity(
    const struct jr_assembly407 *a)
{
    if (!a) return NULL;
    if (a->identity_file_mode)
        return a->apple_auth_enabled ?
            jr_apple_auth407_identity(&a->apple_auth) : NULL;
    return jr_identity407_identity(&a->identity);
}

static int prepare_bridge(struct jr_assembly407 *a,
                          const struct jr_assembly407_ops *ops)
{
    if (!text_present(ops->state_dir) || ops->width <= 0 ||
        ops->height <= 0 || ops->fps <= 0 || !ops->open_phone ||
        !ops->close_phone || !ops->audio_config || !ops->audio_frame ||
        !ops->audio_reset) return 0;
    const struct rhb_net *net = jr_net407_net(&a->net);
    const struct rhb_identity *id = active_identity(a);
    if (!net) return 0;
    struct jr_bridge407_ops *o = &a->bridge_ops;
    o->ctx = a;
    o->state_dir = ops->state_dir;
    o->width = ops->width;
    o->height = ops->height;
    o->fps = ops->fps;
    o->open_phone = bridge_open_phone;
    o->close_phone = bridge_close_phone;
    o->preflight = bridge_preflight;
    copy_net(&o->net, net);
    clear_bytes(&o->identity, sizeof o->identity);
    if (id) copy_identity(&o->identity, id);
    o->present_rgb565 = platform_present;
    o->open_pcm16 = bridge_open_pcm16;
    o->write_pcm16 = bridge_write_pcm16;
    o->stop_pcm = bridge_stop_pcm;
    o->pcm_big_endian = jr_media407_pcm_big_endian(&a->media);
    o->ncm_prepare = bridge_ncm_prepare;
    o->network_mac = bridge_network_mac;
    o->network_ipv6 = bridge_network_ipv6;
    o->mdns_start = bridge_mdns_start;
    o->mdns_stop = bridge_mdns_stop;
    o->display_allowed = session_display_allowed;
    o->display_restore = session_display_restore;
    o->poll = bridge_poll;
    o->state = bridge_state;
    o->video_config = bridge_video_config;
    o->video_frame = bridge_video_frame;
    o->video_reset = bridge_video_reset;
    o->video_flush = bridge_video_flush;
    o->audio_config = bridge_audio_config;
    o->audio_frame = bridge_audio_frame;
    o->audio_reset = bridge_audio_reset;
    return jr_bridge407_init(&a->bridge, o) == 0;
}

int jr_assembly407_target_check(struct jr_assembly407 *a,
                                const struct jr_target407 *target)
{
    if (!a) return JR_ASSEMBLY407_ERR_INPUT;
    a->target_checked = 1;
    a->target_result = JR_ASSEMBLY407_ERR_TARGET;
    a->target_reason[0] = 0;
    clear_bytes(&a->target, sizeof a->target);
    char described[32];
    described[0] = 0;
    size_t used = 0;
    if (!target) {
        selftest_reason_append(a->target_reason, sizeof a->target_reason,
                               &used, "target-version input");
        return JR_ASSEMBLY407_ERR_TARGET;
    }
    a->target = *target;
    jr_target407_describe(target, described, sizeof described);
    if (jr_target407_check(target) != JR_TARGET407_OK) {
        selftest_reason_append(a->target_reason, sizeof a->target_reason,
                               &used, "target-version ");
        selftest_reason_append(a->target_reason, sizeof a->target_reason,
                               &used, described);
        return JR_ASSEMBLY407_ERR_TARGET;
    }
    a->target_result = 0;
    selftest_reason_append(a->target_reason, sizeof a->target_reason,
                           &used, described);
    return 0;
}

int jr_assembly407_target_result(const struct jr_assembly407 *a)
{
    if (!a) return JR_ASSEMBLY407_ERR_INPUT;
    if (!a->target_checked) return JR_ASSEMBLY407_ERR_TARGET;
    return a->target_result;
}

const char *jr_assembly407_target_status(const struct jr_assembly407 *a)
{
    if (!a || !a->target_checked) return "unchecked";
    return a->target_reason;
}

int jr_assembly407_cold_start(struct jr_assembly407 *a,
                              const struct jr_assembly407_ops *ops,
                              struct jr_front_client *client,
                              const struct jr_front_config *front,
                              struct jr_boot407_status *status)
{
    if (!a || !ops)
        return fail(status, JR_ASSEMBLY407_ERR_INPUT, "assembly-input");
    clear_bytes(a, sizeof *a);
    a->ops = ops;
    a->transition_restore_result = JR_USBTRANSITIONREPORT407_ERR_INPUT;
    a->install_check_result = JR_ASSEMBLY407_INSTALL_CHECK_NOT_RUN;
    a->dashboard_monitor_enabled = ops->dashboard_monitor_ms &&
        dashboard_clock_configured(ops);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
        m->state = JR_ASSEMBLY407_DASHBOARD_DISABLED;
        m->last_result = -1;
        m->have_sample = 0;
        m->last_ms = 0;
        usbdiag_copy_text(m->reason, sizeof m->reason,
                          a->dashboard_monitor_enabled ? "waiting" :
                                                         "disabled");
    }
    int target_error = jr_assembly407_target_check(a, &ops->target);
    if (target_error != 0)
        return fail(status, target_error, jr_target407_stage_name());
    if (!prepare_identity(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_IDENTITY,
                    "assembly-identity");
    if (jr_net407_init(&a->net, &ops->net) != 0)
        return fail(status, JR_ASSEMBLY407_ERR_NET, "assembly-net");
    if (!prepare_display(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_DISPLAY,
                    "assembly-display");
    if (!prepare_media(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    if (!prepare_oem(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_OEM, "assembly-oem");
    if (!prepare_settings(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_SETTINGS,
                    "assembly-settings");
    if (!prepare_volkeys(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_VOLKEY,
                    "assembly-volkey");
    if (!prepare_calibration(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_CALIBRATION,
                    "assembly-calibration");
    if (!prepare_backup(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP, "assembly-backup");
    if (!prepare_statusreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-status-report");
    if (!prepare_selftestreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-selftest-report");
    if (!prepare_usbdiagreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-usbdiag-report");
    if (!prepare_diagbundle(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-diag-bundle");
    if (!prepare_displaytestreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-displaytest-report");
    if (!prepare_usbmonitorreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-usbmonitor-report");
    if (!prepare_usbtransitionreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-usbtransition-report");
    if (!prepare_installreport(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP,
                    "assembly-install-report");
    if (!prepare_autobackup(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP, "assembly-backup");
    if (!prepare_thermal(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_THERMAL, "assembly-thermal");
    if (!prepare_usbguard(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBGUARD,
                    "assembly-usbguard");
    if (!prepare_bridge(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    if (!prepare_button(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BUTTON, "assembly-button");
    if (!prepare_eventlog(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_EVENTLOG,
                    "assembly-eventlog");
    if (!prepare_eventlogusb(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_EVENTLOG_USB,
                    "assembly-eventlog-usb");
    if (!prepare_idle(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_IDLE, "assembly-idle");
    if (!prepare_selftest(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_SELFTEST,
                    "assembly-selftest");
    if (!prepare_backupscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_BACKUP_SCREEN,
                    "assembly-backup-screen");
    if (!prepare_eventlogscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_EVENTLOG_SCREEN,
                    "assembly-eventlog-screen");
    if (!prepare_statusscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_STATUS_SCREEN,
                    "assembly-status-screen");
    if (!prepare_usbdiagscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBDIAG_SCREEN,
                    "assembly-usbdiag-screen");
    if (!prepare_displaytestscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_DISPLAYTEST_SCREEN,
                    "assembly-displaytest-screen");
    if (!prepare_usbmonitorscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBMONITOR_SCREEN,
                    "assembly-usbmonitor-screen");
    if (!prepare_usbtransitionscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBTRANSITION_SCREEN,
                    "assembly-usbtransition-screen");
    if (!prepare_usbalertscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_USBALERTS_SCREEN,
                    "assembly-usbalerts-screen");
    if (!prepare_installscreen(a, ops))
        return fail(status, JR_ASSEMBLY407_ERR_STATUS_SCREEN,
                    "assembly-install-screen");
    a->active = 1;
    boot_restore_settings(a);
    copy_boot_interface(&a->boot_interface, &ops->boot);
    a->boot_interface.bridge = jr_bridge407_bridge(&a->bridge);
    int result = jr_boot407_cold_start(&a->boot_device, &a->boot_interface,
                                       client, front, status);
    if (result != 0) {
        eventlog_note(a, JR_EVENTLOG407_EVENT_STARTUP_ERROR, result);
        jr_assembly407_shutdown(a);
        return result;
    }
    a->booted = 1;
    return 0;
}

int jr_assembly407_shutdown(struct jr_assembly407 *a)
{
    if (!a || !a->ops) return -1;
    if (!a->active) return 0;
    int returning = a->display.display_owned ||
        jr_oem407_stage(&a->oem) != JR_OEM407_OEM ||
        jr_bridge407_usb_open(&a->bridge) ||
        jr_bridge407_display_owned(&a->bridge);
    idle_stop(a);
    close_selftest_screen(a);
    close_backup_screen(a);
    close_eventlog_screen(a);
    close_status_screen(a);
    close_usbdiag_screen(a);
    close_displaytest_screen(a);
    close_usbmonitor_screen(a);
    close_usbtransitions_screen(a);
    close_usalerts_screen(a);
    close_install_screen(a);
    if (a->bridge.active) jr_bridge407_shutdown(&a->bridge);
    session_stop_audio(a);
    if (jr_oem407_stage(&a->oem) != JR_OEM407_OEM)
        jr_oem407_return_oem(&a->oem);
    if (a->display.display_owned)
        jr_display407_display_restore(&a->display);
    jr_net407_shutdown(&a->net);
    if (returning)
        eventlog_note(a, JR_EVENTLOG407_EVENT_OEM_RETURN, 0);
    if (a->eventlog_enabled) (void)jr_eventlog407_flush(&a->eventlog);
    if (a->eventlogusb_enabled) (void)eventlog_usb_export_internal(a);
    a->active = 0;
    a->booted = 0;
    return 0;
}

const struct rhb_bridge_v1 *jr_assembly407_bridge(
    const struct jr_assembly407 *a)
{
    return a ? jr_bridge407_bridge(&a->bridge) : NULL;
}

int jr_assembly407_booted(const struct jr_assembly407 *a)
{
    return a && a->active && a->booted ? 1 : 0;
}

int jr_assembly407_identity_loaded(const struct jr_assembly407 *a)
{
    return a && a->identity_loaded ? 1 : 0;
}

int jr_assembly407_identity_error(const struct jr_assembly407 *a)
{
    if (!a) return JR_APPLE_AUTH407_ERR_INPUT;
    return a->identity_error;
}

int jr_assembly407_identity_probe(
    struct jr_assembly407 *a,
    struct jr_assembly407_identity_diagnostic *out)
{
    if (!a || !out) return 0;
    clear_bytes(out, sizeof *out);
    if (!a->identity_file_mode || !a->ops || !a->ops->identity_files)
        return 0;
    out->configured = 1;
    struct jr_apple_auth407_config cfg;
    cfg.ops = a->ops->identity_files;
    cfg.certificate_path = a->ops->identity_certificate_path;
    cfg.key_path = a->ops->identity_key_path;
    int rc = jr_apple_auth407_init(&a->identity_probe, &cfg);
    out->error = rc;
    if (rc == JR_APPLE_AUTH407_OK) {
        const struct rhb_identity *id =
            jr_apple_auth407_identity(&a->identity_probe);
        out->loaded = 1;
        out->protocol_major = id && id->protocol_major ?
            id->protocol_major(id->ctx) : 0;
        out->certificate_length = a->identity_probe.certificate_length;
    }
    clear_bytes(&a->identity_probe, sizeof a->identity_probe);
    return 1;
}

int jr_assembly407_mic_read(struct jr_assembly407 *a, int16_t *samples,
                            size_t cap_frames, size_t *frames,
                            uint32_t *timestamp)
{
    if (!a || !a->active) return 0;
    return jr_media407_mic_read(&a->media, samples, cap_frames, frames,
                                timestamp);
}

int jr_assembly407_button_update(struct jr_assembly407 *a, uint32_t now_ms)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    if (!a->button_enabled) return 0;
    int rc = jr_button407_update(&a->button, now_ms);
    selftest_combo_update(a, now_ms);
    backup_combo_update(a, now_ms);
    eventlog_combo_update(a, now_ms);
    usbdiag_combo_update(a, now_ms);
    displaytest_combo_update(a, now_ms);
    usbmonitor_combo_update(a, now_ms);
    usbtransition_combo_update(a, now_ms);
    usbalerts_combo_update(a, now_ms);
    install_combo_update(a, now_ms);
    return rc;
}

int jr_assembly407_button_poll(struct jr_assembly407 *a,
                               struct jr_button407_event *events,
                               unsigned count)
{
    if (!a || !a->active || !a->button_enabled) return -1;
    return jr_button407_poll(&a->button, events, count);
}

int jr_assembly407_set_touch_settings(struct jr_assembly407 *a,
                                      uint16_t x_min, uint16_t x_max,
                                      uint16_t y_min, uint16_t y_max,
                                      int swap_xy, int invert_x, int invert_y)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_touch(&a->settings, x_min, x_max, y_min, y_max,
                                  swap_xy, invert_x, invert_y)) return 0;
    autobackup_notify(a);
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_display407_calibrate(&a->display, data->touch_x_min,
                                   data->touch_x_max, data->touch_y_min,
                                   data->touch_y_max, data->swap_xy,
                                   data->invert_x, data->invert_y);
}

int jr_assembly407_set_audio_settings(struct jr_assembly407 *a, int big_endian,
                                      unsigned rate, unsigned channels)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_audio(&a->settings, big_endian, rate, channels))
        return 0;
    autobackup_notify(a);
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    if (!jr_media407_configure(&a->media, data->pcm_big_endian,
                               data->pcm_rate, data->pcm_channels))
        return 0;
    int be = jr_media407_pcm_big_endian(&a->media);
    a->media_ops.pcm_big_endian = be;
    a->bridge_ops.pcm_big_endian = be;
    a->bridge.table.media.pcm_big_endian = be;
    return 1;
}

int jr_assembly407_set_audio_output(struct jr_assembly407 *a, unsigned gain,
                                    int muted)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_output(&a->settings, gain, muted)) return 0;
    autobackup_notify(a);
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_media407_set_output(&a->media, data->output_gain,
                                  data->output_muted);
}

int jr_assembly407_set_mic_config(struct jr_assembly407 *a,
                                  const struct jr_media407_mic_config *cfg)
{
    if (!a || !a->active || !a->settings_enabled || !cfg) return 0;
    if (!jr_settings407_set_mic(&a->settings, cfg)) return 0;
    autobackup_notify(a);
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return jr_media407_configure_mic(&a->media, &data->mic);
}

int jr_assembly407_set_display_settings(struct jr_assembly407 *a,
                                        unsigned backlight_normal,
                                        unsigned backlight_dim,
                                        uint32_t idle_dim_ms,
                                        uint32_t idle_off_ms,
                                        unsigned ambient_min,
                                        unsigned ambient_max)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    if (!jr_settings407_set_display(&a->settings, backlight_normal,
                                    backlight_dim, idle_dim_ms, idle_off_ms,
                                    ambient_min, ambient_max)) return 0;
    autobackup_notify(a);
    const struct jr_settings407_data *data =
        jr_settings407_data(&a->settings);
    if (!data) return 0;
    return apply_display_power(a, data);
}

const struct jr_settings407_data *jr_assembly407_settings(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->settings_enabled) return NULL;
    return jr_settings407_data(&a->settings);
}

int jr_assembly407_touch_calibration_start(struct jr_assembly407 *a,
                                           uint32_t now_ms)
{
    if (!a || !a->active || !a->calibration_enabled) return 0;
    if (!jr_calibration407_start(&a->calibration, now_ms)) return 0;
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_touch_calibration_update(struct jr_assembly407 *a,
                                            uint32_t now_ms)
{
    if (!a || !a->active || !a->calibration_enabled) return -1;
    int result = jr_calibration407_update(&a->calibration, now_ms);
    sync_idle_inhibit(a);
    return result;
}

int jr_assembly407_touch_calibration_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled) return 0;
    return jr_calibration407_running(&a->calibration);
}

int jr_assembly407_touch_calibration_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled)
        return JR_CALIBRATION407_IDLE;
    return jr_calibration407_state(&a->calibration);
}

int jr_assembly407_touch_calibration_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->calibration_enabled)
        return JR_CALIBRATION407_RESULT_NONE;
    return jr_calibration407_result(&a->calibration);
}

int jr_assembly407_backup_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->autobackup_enabled) return 0;
    return jr_autobackup407_update(&a->autobackup);
}

int jr_assembly407_backup_settings(struct jr_assembly407 *a, const char *path)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    int result = backup_write_logged(a, path);
    if (result == JR_BACKUP407_OK && a->autobackup_enabled && a->ops &&
        text_same(path, a->ops->backup_path))
        autobackup_mark(a);
    return result;
}

int jr_assembly407_restore_settings(struct jr_assembly407 *a,
                                    const char *path)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    int result = jr_backup407_restore(&a->backup, path);
    if (result == JR_BACKUP407_OK && a->eventlogusb_enabled)
        (void)eventlog_usb_restore_internal(a);
    settings_restore_event(a, result);
    if (result == JR_BACKUP407_OK && a->autobackup_enabled) {
        if (a->ops && text_same(path, a->ops->backup_path))
            autobackup_mark(a);
        else
            autobackup_notify(a);
    }
    return result;
}

int jr_assembly407_reset_settings(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->settings_enabled) return 0;
    struct jr_settings407_data defaults;
    if (!jr_settings407_defaults(&defaults)) {
        settings_reset_event(a, 0);
        return 0;
    }
    int ok = apply_settings_data(a, &defaults);
    if (ok) autobackup_notify(a);
    settings_reset_event(a, ok);
    return ok;
}

int jr_assembly407_backup_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backup_enabled)
        return JR_BACKUP407_ERR_INPUT;
    return jr_backup407_result(&a->backup);
}

const char *jr_assembly407_backup_message(const struct jr_assembly407 *a)
{
    return jr_backup407_result_name(jr_assembly407_backup_result(a));
}

int jr_assembly407_boot_restore_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED;
    return a->boot_restore_state;
}

const char *jr_assembly407_boot_restore_message(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "not-needed";
    switch (a->boot_restore_state) {
    case JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED:
        return "not-needed";
    case JR_ASSEMBLY407_BOOT_RESTORE_DISABLED:
        return "backup-unconfigured";
    case JR_ASSEMBLY407_BOOT_RESTORE_NOT_FOUND:
        return "no-backup";
    case JR_ASSEMBLY407_BOOT_RESTORE_APPLIED:
    case JR_ASSEMBLY407_BOOT_RESTORE_INVALID:
    case JR_ASSEMBLY407_BOOT_RESTORE_FAILED:
        return jr_backup407_result_name(a->boot_restore_result);
    default:
        return "unknown";
    }
}

int jr_assembly407_thermal_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return JR_THERMAL407_ERR_INPUT;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    if (!a->thermal_enabled) return 0;
    return jr_thermal407_update(&a->thermal);
}

int jr_assembly407_thermal_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->thermal_enabled)
        return JR_THERMAL407_NORMAL;
    return jr_thermal407_state(&a->thermal);
}

int jr_assembly407_thermal_fault(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->thermal_enabled) return 0;
    return jr_thermal407_fault(&a->thermal);
}

static int dashboard_state_for_probe(int probe_state)
{
    switch (probe_state) {
    case JR_R8_BOARD_PROBE_OK:
        return JR_ASSEMBLY407_DASHBOARD_HEALTHY;
    case JR_R8_BOARD_PROBE_ROUTE_PENDING:
        return JR_ASSEMBLY407_DASHBOARD_PENDING;
    case JR_R8_BOARD_PROBE_ROUTE_ERROR:
        return JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR;
    case JR_R8_BOARD_PROBE_STALE_GENERATION:
        return JR_ASSEMBLY407_DASHBOARD_MISMATCH;
    case JR_R8_BOARD_PROBE_NOT_READY:
        return JR_ASSEMBLY407_DASHBOARD_NOT_READY;
    case JR_R8_BOARD_PROBE_IO_ERROR:
        return JR_ASSEMBLY407_DASHBOARD_IO_ERROR;
    default:
        return JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE;
    }
}

static int port_monitor_event_type(unsigned port)
{
    return port == 0 ? JR_EVENTLOG407_EVENT_DASHBOARD_PORT :
        JR_EVENTLOG407_EVENT_FRONT_PORT;
}

static int port_monitor_flap_event_type(unsigned port)
{
    return port == 0 ? JR_EVENTLOG407_EVENT_DASHBOARD_FLAP :
        JR_EVENTLOG407_EVENT_FRONT_FLAP;
}

static int port_monitor_flap_enabled(const struct jr_assembly407 *a)
{
    return a && a->ops && a->dashboard_monitor_enabled &&
        a->ops->port_monitor_flap_ms && a->ops->port_monitor_flap_count;
}

/* Mode 1 healthy, mode 2 error, 0 neutral (disabled/pending). */
static int port_state_mode(int state)
{
    if (state == JR_ASSEMBLY407_DASHBOARD_HEALTHY) return 1;
    switch (state) {
    case JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR:
    case JR_ASSEMBLY407_DASHBOARD_MISMATCH:
    case JR_ASSEMBLY407_DASHBOARD_NOT_READY:
    case JR_ASSEMBLY407_DASHBOARD_IO_ERROR:
    case JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE:
        return 2;
    default:
        return 0;
    }
}

static void port_monitor_flap_clear(struct jr_assembly407_port_monitor *m)
{
    m->flapping = 0;
    m->flap_count = 0;
    m->flap_window_start_ms = 0;
    m->flap_last_ms = 0;
}

/* Stable for a whole window clears the warning and flap counter. */
static void port_monitor_flap_tick(struct jr_assembly407 *a, unsigned port,
                                   uint32_t now_ms)
{
    if (!port_monitor_flap_enabled(a)) return;
    struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
    if (!m->flap_count && !m->flapping) return;
    if (!m->flap_count ||
        (uint32_t)(now_ms - m->flap_window_start_ms) >=
            a->ops->port_monitor_flap_ms)
        port_monitor_flap_clear(m);
}

static int port_monitor_flap_update(struct jr_assembly407 *a, unsigned port,
                                    int prev_state, int new_state,
                                    uint32_t now_ms)
{
    if (!port_monitor_flap_enabled(a)) return 0;
    int prev_mode = port_state_mode(prev_state);
    int new_mode = port_state_mode(new_state);
    if (!prev_mode || !new_mode || prev_mode == new_mode) return 0;
    struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
    if (!m->flap_count) m->flap_window_start_ms = now_ms;
    m->flap_count++;
    m->flap_last_ms = now_ms;
    if (m->flap_count >= a->ops->port_monitor_flap_count && !m->flapping) {
        m->flapping = 1;
        eventlog_note(a, port_monitor_flap_event_type(port),
                      (int)m->flap_count);
        return 1;
    }
    return 0;
}

static void port_monitor_apply(struct jr_assembly407 *a, unsigned port,
                               int last_result, int state,
                               const char *reason, uint32_t now_ms)
{
    struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
    m->last_result = last_result;
    usbdiag_copy_text(m->reason, sizeof m->reason, reason);
    if (state == m->state) return;
    int prev_state = m->state;
    m->state = state;
    m->transitions++;
    switch (state) {
    case JR_ASSEMBLY407_DASHBOARD_HEALTHY:
        m->healthy++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_PENDING:
        m->pending++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR:
        m->route_errors++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_MISMATCH:
        m->generation_mismatches++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_NOT_READY:
        m->not_ready++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_IO_ERROR:
        m->io_errors++;
        break;
    case JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE:
        m->unavailable++;
        break;
    default:
        break;
    }
    eventlog_note(a, port_monitor_event_type(port), state);
    int flap_triggered =
        port_monitor_flap_update(a, port, prev_state, state, now_ms);
    int trigger = JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_NONE;
    if (state == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR)
        trigger = JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR;
    else if (state == JR_ASSEMBLY407_DASHBOARD_IO_ERROR)
        trigger = JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_IO_ERROR;
    else if (flap_triggered)
        trigger = JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_FLAP_WARNING;
    if (trigger != JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_NONE)
        (void)usbtransition_auto_export(a, now_ms, trigger, (int)port);
}

static void dashboard_monitor_probe_port(struct jr_assembly407 *a,
                                         unsigned port, uint32_t now_ms)
{
    if (!a || port >= JR_USBDIAGSCREEN407_PORTS) return;
    struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
    m->probes++;
    m->have_sample = 1;
    m->last_ms = now_ms;
    int state;
    int last_result;
    const char *reason;
    if (!a->ops || !a->ops->usb_board) {
        last_result = JR_R8_BOARD_PROBE_UNAVAILABLE;
        state = JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE;
        reason = port == 0 ? "dashboard unavailable" : "front unavailable";
    } else {
        struct jr_r8_board_probe probe;
        if (jr_r8_board_probe_readonly(a->ops->usb_board, port,
                                       a->ops->usb_generation, &probe) < 0) {
            last_result = -1;
            state = JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE;
            reason = "probe error";
        } else {
            last_result = probe.state;
            state = dashboard_state_for_probe(probe.state);
            reason = probe.reason && probe.reason[0] ? probe.reason :
                "unavailable";
        }
    }
    port_monitor_flap_tick(a, port, now_ms);
    port_monitor_apply(a, port, last_result, state, reason, now_ms);
}

int jr_assembly407_dashboard_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->ops || !a->dashboard_monitor_enabled ||
        !a->ops->dashboard_monitor_ms) return 0;
    uint32_t now = platform_dashboard_time_ms(a);
    if (a->dashboard_have_sample &&
        (uint32_t)(now - a->dashboard_last_ms) <
            a->ops->dashboard_monitor_ms)
        return 0;
    a->dashboard_have_sample = 1;
    a->dashboard_last_ms = now;
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++)
        dashboard_monitor_probe_port(a, port, now);
    return 1;
}

int jr_assembly407_port_monitor_reset(struct jr_assembly407 *a)
{
    if (!a || !a->active) return 0;
    if (!a->dashboard_monitor_enabled || !a->ops) {
        port_monitor_reset_event(a, 0);
        return 0;
    }
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        struct jr_assembly407_port_monitor *m = &a->port_monitor[port];
        m->probes = 0;
        m->transitions = 0;
        m->healthy = 0;
        m->pending = 0;
        m->route_errors = 0;
        m->generation_mismatches = 0;
        m->not_ready = 0;
        m->io_errors = 0;
        m->unavailable = 0;
        port_monitor_flap_clear(m);
    }
    port_monitor_reset_event(a, 1);
    return 1;
}

static const struct jr_assembly407_port_monitor *port_monitor_get(
    const struct jr_assembly407 *a, unsigned port)
{
    if (!a || !a->active || port >= JR_USBDIAGSCREEN407_PORTS)
        return NULL;
    return &a->port_monitor[port];
}

int jr_assembly407_dashboard_state(const struct jr_assembly407 *a)
{
    return jr_assembly407_port_monitor_state(a, 0);
}

int jr_assembly407_dashboard_last_result(const struct jr_assembly407 *a)
{
    return jr_assembly407_port_monitor_last_result(a, 0);
}

const char *jr_assembly407_dashboard_message(const struct jr_assembly407 *a)
{
    return jr_assembly407_port_monitor_message(a, 0);
}

int jr_assembly407_port_monitor_state(const struct jr_assembly407 *a,
                                      unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m ? m->state : JR_ASSEMBLY407_DASHBOARD_DISABLED;
}

int jr_assembly407_port_monitor_last_result(const struct jr_assembly407 *a,
                                            unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m ? m->last_result : -1;
}

const char *jr_assembly407_port_monitor_message(
    const struct jr_assembly407 *a, unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m && m->reason[0] ? m->reason : "disabled";
}

int jr_assembly407_port_monitor_flapping(const struct jr_assembly407 *a,
                                         unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m && m->flapping ? 1 : 0;
}

unsigned jr_assembly407_port_monitor_flap_count(
    const struct jr_assembly407 *a, unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m ? m->flap_count : 0;
}

uint32_t jr_assembly407_port_monitor_flap_last_ms(
    const struct jr_assembly407 *a, unsigned port)
{
    const struct jr_assembly407_port_monitor *m = port_monitor_get(a, port);
    return m ? m->flap_last_ms : 0;
}

int jr_assembly407_usb_guard_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    if (!a->usbguard_enabled) return 0;
    return jr_usbguard407_update(&a->usbguard);
}

int jr_assembly407_usb_guard_count(struct jr_assembly407 *a, unsigned *count)
{
    if (!a || !a->active || !a->usbguard_enabled || !count) return 0;
    return jr_usbguard407_count(&a->usbguard, count);
}

int jr_assembly407_usb_guard_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbguard_enabled)
        return JR_USBGUARD407_IDLE;
    return jr_usbguard407_state(&a->usbguard);
}

int jr_assembly407_oem_audio_retry_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    return jr_oem407_audio_retry_update(&a->oem);
}

int jr_assembly407_display_idle_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    if (!a->display.idle_enabled) return 0;
    return jr_display407_idle_update(&a->display);
}

int jr_assembly407_display_idle_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return JR_DISPLAY407_IDLE_AWAKE;
    return jr_display407_idle_state(&a->display);
}

int jr_assembly407_video_stall_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    return jr_display407_video_stall_update(&a->display);
}

int jr_assembly407_audio_stall_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    return jr_media407_audio_stall_update(&a->media);
}

int jr_assembly407_set_ambient_range(struct jr_assembly407 *a, unsigned min,
                                     unsigned max)
{
    if (!a || !a->active) return 0;
    return jr_display407_set_ambient_range(&a->display, min, max);
}

int jr_assembly407_volume_keys_update(struct jr_assembly407 *a,
                                      uint32_t now_ms)
{
    if (!a || !a->active) return -1;
    (void)jr_assembly407_eventlog_sync(a);
    (void)jr_assembly407_idle_update(a);
    autobackup_update(a);
    (void)jr_assembly407_dashboard_update(a);
    if (eventlog_screen_running_internal(a)) {
        int sample = platform_volume_keys_read(a);
        selftest_combo_update(a, now_ms);
        backup_combo_update(a, now_ms);
        eventlog_combo_update(a, now_ms);
        usbdiag_combo_update(a, now_ms);
        displaytest_combo_update(a, now_ms);
        usbmonitor_combo_update(a, now_ms);
        usbtransition_combo_update(a, now_ms);
        usbalerts_combo_update(a, now_ms);
        install_combo_update(a, now_ms);
        return sample < 0 ? -1 : 1;
    }
    if (!a->volkeys_enabled) return 0;
    int rc = jr_volkey407_update(&a->volkeys, now_ms);
    selftest_combo_update(a, now_ms);
    backup_combo_update(a, now_ms);
    eventlog_combo_update(a, now_ms);
    usbdiag_combo_update(a, now_ms);
    displaytest_combo_update(a, now_ms);
    usbmonitor_combo_update(a, now_ms);
    usbtransition_combo_update(a, now_ms);
    usbalerts_combo_update(a, now_ms);
    install_combo_update(a, now_ms);
    return rc;
}

int jr_assembly407_selftest_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->selftest_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_selftest407_open(&a->selftest)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_selftest_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->selftest_enabled) return 0;
    int was_open = jr_selftest407_running(&a->selftest);
    (void)jr_selftest407_close(&a->selftest);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_selftest_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->selftest_enabled) return -1;
    return jr_selftest407_update(&a->selftest);
}

int jr_assembly407_selftest_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->selftest_enabled) return 0;
    return jr_selftest407_running(&a->selftest);
}

static void selftest_reason_copy(char *out, size_t cap, const char *src)
{
    if (!out || !cap) return;
    size_t n = 0;
    if (src) {
        while (src[n] && n + 1 < cap) {
            out[n] = src[n];
            n++;
        }
    }
    out[n] = 0;
}

static void selftest_snapshot_unavailable(
    struct jr_assembly407_selftest_snapshot *out)
{
    clear_bytes(out, sizeof *out);
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        out->row_status[row] = JR_SELFTEST407_UNKNOWN;
        selftest_reason_copy(out->row_reason[row],
                             JR_SELFTEST407_REASON_MAX, "unavailable");
    }
    out->overall_status = JR_SELFTEST407_UNKNOWN;
    out->dashboard_status = JR_SELFTEST407_UNKNOWN;
    selftest_reason_copy(out->dashboard_reason,
                         JR_SELFTEST407_REASON_MAX, "unavailable");
}

int jr_assembly407_selftest_snapshot(
    struct jr_assembly407 *a, struct jr_assembly407_selftest_snapshot *out)
{
    if (!out) return 0;
    selftest_snapshot_unavailable(out);
    if (!a || !a->active) return 0;
    struct jr_selftest407_snapshot raw;
    clear_bytes(&raw, sizeof raw);
    if (!selftest_collect(a, &raw)) return 0;
    clear_bytes(out, sizeof *out);
    unsigned fail_rows = 0;
    int any_unknown = 0;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        int status = raw.rows[row].status;
        if (status != JR_SELFTEST407_PASS &&
            status != JR_SELFTEST407_FAIL)
            status = JR_SELFTEST407_UNKNOWN;
        out->row_status[row] = status;
        selftest_reason_copy(out->row_reason[row],
                             JR_SELFTEST407_REASON_MAX,
                             raw.rows[row].reason);
        if (status == JR_SELFTEST407_FAIL) fail_rows++;
        else if (status != JR_SELFTEST407_PASS) any_unknown = 1;
    }
    unsigned reported = raw.error_count;
    out->error_count = reported > fail_rows ? reported : fail_rows;
    if (fail_rows)
        out->overall_status = JR_SELFTEST407_FAIL;
    else if (any_unknown)
        out->overall_status = JR_SELFTEST407_UNKNOWN;
    else
        out->overall_status = JR_SELFTEST407_PASS;
    unsigned dashboard = JR_SELFTEST407_ROW_USB_DASHBOARD;
    out->dashboard_status = out->row_status[dashboard];
    selftest_reason_copy(out->dashboard_reason,
                         JR_SELFTEST407_REASON_MAX,
                         out->row_reason[dashboard]);
    out->have_time = screen_clock_configured(a->ops) ? 1 : 0;
    out->checked_ms = out->have_time ? platform_selftest_time_ms(a) : 0;
    a->selftest_last = *out;
    a->selftest_last_valid = 1;
    return 1;
}

const struct jr_assembly407_selftest_snapshot *
jr_assembly407_selftest_last(const struct jr_assembly407 *a)
{
    return a && a->selftest_last_valid ? &a->selftest_last : NULL;
}

int jr_assembly407_selftest_export(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->selftestreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        selftest_report_event(a, JR_SELFTESTREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_SELFTESTREPORT407_PATH_MAX];
    if (!jr_selftestreport407_path(a->ops->backup_path, path, sizeof path)) {
        selftest_report_event(a, JR_SELFTESTREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_assembly407_selftest_snapshot snap;
    if (!jr_assembly407_selftest_snapshot(a, &snap)) {
        selftest_report_event(a, JR_SELFTESTREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_selftestreport407_data data;
    selftest_report_fill_snapshot(&snap, &data);
    int result = jr_selftestreport407_export(&a->selftestreport, &data,
                                             path);
    selftest_report_event(a, result);
    if (result == JR_SELFTESTREPORT407_OK) return 1;
    return result == JR_SELFTESTREPORT407_ERR_INPUT ? -1 : 0;
}

int jr_assembly407_selftest_export_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->selftestreport_enabled)
        return JR_SELFTESTREPORT407_ERR_INPUT;
    return jr_selftestreport407_result(&a->selftestreport);
}

const char *jr_assembly407_selftest_export_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->selftestreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path))
        return "usb not configured";
    return jr_selftestreport407_result_name(
        jr_selftestreport407_result(&a->selftestreport));
}

int jr_assembly407_diag_export(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->diagbundle_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        diag_bundle_event(a, JR_DIAGBUNDLE407_ERR_INPUT);
        return -1;
    }
    char path[JR_DIAGBUNDLE407_PATH_MAX];
    if (!jr_diagbundle407_path(a->ops->backup_path, path, sizeof path)) {
        diag_bundle_event(a, JR_DIAGBUNDLE407_ERR_INPUT);
        return -1;
    }
    int have_time = screen_clock_configured(a->ops) ? 1 : 0;
    uint32_t now = have_time ? platform_selftest_time_ms(a) : 0;
    struct jr_diagbundle407_section sections[JR_DIAGBUNDLE407_SECTIONS];
    clear_bytes(sections, sizeof sections);
    unsigned count = 0;

    uint8_t status_blob[JR_STATUSREPORT407_PACKAGE_SIZE];
    size_t status_len = 0;
    struct jr_statusscreen407_snapshot status_snap;
    if (status_screen_collect(a, &status_snap)) {
        struct jr_statusreport407_data data;
        status_report_fill_snapshot(&status_snap, now, have_time, &data);
        if (jr_statusreport407_encode(&data, status_blob,
                                      sizeof status_blob,
                                      &status_len) ==
                JR_STATUSREPORT407_OK && status_len) {
            sections[count].type = JR_DIAGBUNDLE407_SECTION_STATUS;
            sections[count].data = status_blob;
            sections[count].length = status_len;
            count++;
        }
    }

    uint8_t selftest_blob[JR_SELFTESTREPORT407_PACKAGE_SIZE];
    size_t selftest_len = 0;
    struct jr_assembly407_selftest_snapshot selftest_snap;
    if (jr_assembly407_selftest_snapshot(a, &selftest_snap)) {
        struct jr_selftestreport407_data data;
        selftest_report_fill_snapshot(&selftest_snap, &data);
        if (jr_selftestreport407_encode(&data, selftest_blob,
                                        sizeof selftest_blob,
                                        &selftest_len) ==
                JR_SELFTESTREPORT407_OK && selftest_len) {
            sections[count].type = JR_DIAGBUNDLE407_SECTION_SELFTEST;
            sections[count].data = selftest_blob;
            sections[count].length = selftest_len;
            count++;
        }
    }

    uint8_t usbdiag_blob[JR_USBDIAGREPORT407_PACKAGE_SIZE];
    size_t usbdiag_len = 0;
    struct jr_usbdiagreport407_data usbdiag;
    clear_bytes(&usbdiag, sizeof usbdiag);
    usbdiag.checked_ms = now;
    usbdiag.have_time = have_time;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++)
        usbdiag_fill_port(a, &usbdiag.ports[slot], slot);
    if (jr_usbdiagreport407_encode(&usbdiag, usbdiag_blob,
                                   sizeof usbdiag_blob, &usbdiag_len) ==
            JR_USBDIAGREPORT407_OK && usbdiag_len) {
        sections[count].type = JR_DIAGBUNDLE407_SECTION_USBDIAG;
        sections[count].data = usbdiag_blob;
        sections[count].length = usbdiag_len;
        count++;
    }

    uint8_t transitions_blob[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t transitions_len = 0;
    if (a->eventlog_enabled) {
        struct jr_usbtransitionreport407_data data;
        if (usbtransition_report_fill_log(a, now, have_time, &data) &&
            jr_usbtransitionreport407_encode(&data, transitions_blob,
                                             sizeof transitions_blob,
                                             &transitions_len) ==
                JR_USBTRANSITIONREPORT407_OK && transitions_len) {
            sections[count].type = JR_DIAGBUNDLE407_SECTION_TRANSITIONS;
            sections[count].data = transitions_blob;
            sections[count].length = transitions_len;
            count++;
        }
    }

    uint8_t eventlog_blob[JR_EVENTLOG407_PACKAGE_MAX_SIZE];
    size_t eventlog_len = 0;
    if (a->eventlog_enabled &&
        jr_eventlog407_export(&a->eventlog, eventlog_blob,
                              sizeof eventlog_blob, &eventlog_len) ==
            JR_EVENTLOG407_PACKAGE_OK && eventlog_len) {
        sections[count].type = JR_DIAGBUNDLE407_SECTION_EVENTLOG;
        sections[count].data = eventlog_blob;
        sections[count].length = eventlog_len;
        count++;
    }

    int result = jr_diagbundle407_export(&a->diagbundle, sections, count,
                                         now, have_time, path);
    diag_bundle_event(a, result);
    if (result == JR_DIAGBUNDLE407_OK) return 1;
    return result == JR_DIAGBUNDLE407_ERR_FILE ? 0 : -1;
}

int jr_assembly407_diag_export_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->diagbundle_enabled)
        return JR_DIAGBUNDLE407_ERR_INPUT;
    return jr_diagbundle407_result(&a->diagbundle);
}

const char *jr_assembly407_diag_export_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->diagbundle_enabled || !a->ops ||
        !text_present(a->ops->backup_path))
        return "usb not configured";
    return jr_diagbundle407_result_name(
        jr_diagbundle407_result(&a->diagbundle));
}

int jr_assembly407_backup_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backupscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_backupscreen407_open(&a->backupscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_backup_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backupscreen_enabled) return 0;
    int was_open = jr_backupscreen407_running(&a->backupscreen);
    (void)jr_backupscreen407_close(&a->backupscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_backup_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backupscreen_enabled) return -1;
    int rc = jr_backupscreen407_update(&a->backupscreen);
    if (!jr_backupscreen407_running(&a->backupscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_backup_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->backupscreen_enabled) return 0;
    return jr_backupscreen407_running(&a->backupscreen);
}

int jr_assembly407_eventlog_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_eventlogscreen407_open(&a->eventlogscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_eventlog_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogscreen_enabled) return 0;
    int was_open = jr_eventlogscreen407_running(&a->eventlogscreen);
    (void)jr_eventlogscreen407_close(&a->eventlogscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_eventlog_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogscreen_enabled) return -1;
    int rc = jr_eventlogscreen407_update(&a->eventlogscreen);
    if (!jr_eventlogscreen407_running(&a->eventlogscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_eventlog_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogscreen_enabled) return 0;
    return jr_eventlogscreen407_running(&a->eventlogscreen);
}

int jr_assembly407_status_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->statusscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_statusscreen407_open(&a->statusscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_status_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->statusscreen_enabled) return 0;
    int was_open = jr_statusscreen407_running(&a->statusscreen);
    (void)jr_statusscreen407_close(&a->statusscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_status_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->statusscreen_enabled) return -1;
    int rc = jr_statusscreen407_update(&a->statusscreen);
    if (!jr_statusscreen407_running(&a->statusscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_status_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->statusscreen_enabled) return 0;
    return jr_statusscreen407_running(&a->statusscreen);
}

int jr_assembly407_usbdiag_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbdiagscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_usbdiag407_open(&a->usbdiagscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_usbdiag_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbdiagscreen_enabled) return 0;
    int was_open = jr_usbdiag407_running(&a->usbdiagscreen);
    (void)jr_usbdiag407_close(&a->usbdiagscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_usbdiag_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbdiagscreen_enabled) return -1;
    int rc = jr_usbdiag407_update(&a->usbdiagscreen);
    if (!jr_usbdiag407_running(&a->usbdiagscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_usbdiag_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbdiagscreen_enabled) return 0;
    return jr_usbdiag407_running(&a->usbdiagscreen);
}

int jr_assembly407_displaytest_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->displaytestscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_displaytest407_open(&a->displaytestscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_displaytest_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->displaytestscreen_enabled) return 0;
    int was_open = jr_displaytest407_running(&a->displaytestscreen);
    (void)jr_displaytest407_close(&a->displaytestscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_displaytest_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->displaytestscreen_enabled) return -1;
    int rc = jr_displaytest407_update(&a->displaytestscreen);
    if (!jr_displaytest407_running(&a->displaytestscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_displaytest_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->displaytestscreen_enabled) return 0;
    return jr_displaytest407_running(&a->displaytestscreen);
}

const char *jr_assembly407_displaytest_message(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->displaytestscreen_enabled) return "display unavailable";
    if (a->displaytestscreen.ops && !a->displaytestscreen.ops->touch_read)
        return "touch callback missing";
    return "ready";
}

int jr_assembly407_usbmonitor_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_usbmonitorscreen407_open(&a->usbmonitorscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_usbmonitor_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return 0;
    int was_open = jr_usbmonitorscreen407_running(&a->usbmonitorscreen);
    (void)jr_usbmonitorscreen407_close(&a->usbmonitorscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_usbmonitor_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return -1;
    int rc = jr_usbmonitorscreen407_update(&a->usbmonitorscreen);
    if (!jr_usbmonitorscreen407_running(&a->usbmonitorscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_usbmonitor_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbmonitorscreen_enabled) return 0;
    return jr_usbmonitorscreen407_running(&a->usbmonitorscreen);
}

const char *jr_assembly407_usbmonitor_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->usbmonitorscreen_enabled) return "display unavailable";
    if (a->usbmonitorscreen.ops && !a->usbmonitorscreen.ops->touch_read)
        return "touch callback missing";
    return "ready";
}

int jr_assembly407_usbtransitions_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbtransitionscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (!jr_usbtransitionscreen407_open(&a->usbtransitionscreen))
        return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_usbtransitions_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbtransitionscreen_enabled) return 0;
    int was_open =
        jr_usbtransitionscreen407_running(&a->usbtransitionscreen);
    (void)jr_usbtransitionscreen407_close(&a->usbtransitionscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_usbtransitions_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbtransitionscreen_enabled) return -1;
    int rc = jr_usbtransitionscreen407_update(&a->usbtransitionscreen);
    if (!jr_usbtransitionscreen407_running(&a->usbtransitionscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_usbtransitions_screen_running(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usbtransitionscreen_enabled) return 0;
    return jr_usbtransitionscreen407_running(&a->usbtransitionscreen);
}

const char *jr_assembly407_usbtransitions_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->usbtransitionscreen_enabled) return "display unavailable";
    if (a->usbtransitionscreen.ops &&
        !a->usbtransitionscreen.ops->touch_read)
        return "touch callback missing";
    return "ready";
}

int jr_assembly407_alerts_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usalertscreen_enabled) return 0;
    if (install_screen_running_internal(a)) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (!jr_usbalertscreen407_open(&a->usalertscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_alerts_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usalertscreen_enabled) return 0;
    int was_open = jr_usbalertscreen407_running(&a->usalertscreen);
    (void)jr_usbalertscreen407_close(&a->usalertscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_alerts_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usalertscreen_enabled) return -1;
    int rc = jr_usbalertscreen407_update(&a->usalertscreen);
    if (!jr_usbalertscreen407_running(&a->usalertscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_alerts_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usalertscreen_enabled) return 0;
    return jr_usbalertscreen407_running(&a->usalertscreen);
}

int jr_assembly407_alerts_screen_refresh(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->usalertscreen_enabled) return 0;
    return jr_usbalertscreen407_refresh(&a->usalertscreen);
}

const char *jr_assembly407_alerts_message(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->usalertscreen_enabled) return "display unavailable";
    if (a->usalertscreen.ops && !a->usalertscreen.ops->touch_read)
        return "touch callback missing";
    return "ready";
}

static int transition_restore_done(struct jr_assembly407 *a, int result)
{
    if (a) a->transition_restore_result = result;
    usbtransition_restore_event(a, result);
    return result;
}

static int transition_restore_internal(struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    if (!a->usbtransitionreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path) ||
        !a->ops->backup_open_read || !a->ops->backup_read ||
        !a->ops->backup_close_read || !a->eventlog_enabled)
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_INPUT);
    char path[JR_USBTRANSITIONREPORT407_PATH_MAX];
    if (!jr_usbtransitionreport407_path(a->ops->backup_path, path,
                                        sizeof path))
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_INPUT);
    size_t declared = 0;
    if (!platform_backup_open_read(a, path, &declared))
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_FILE);
    if (declared > JR_USBTRANSITIONREPORT407_PACKAGE_SIZE) {
        platform_backup_close_read(a);
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_SIZE);
    }
    uint8_t blob[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t total = 0;
    int read_ok = 1;
    int too_big = 0;
    while (total < JR_USBTRANSITIONREPORT407_PACKAGE_SIZE) {
        size_t got = 0;
        size_t remaining =
            JR_USBTRANSITIONREPORT407_PACKAGE_SIZE - total;
        if (!platform_backup_read(a, blob + total, remaining, &got)) {
            read_ok = 0;
            break;
        }
        if (got == 0) break;
        if (got > remaining) {
            read_ok = 0;
            break;
        }
        total += got;
    }
    if (read_ok && total == JR_USBTRANSITIONREPORT407_PACKAGE_SIZE) {
        uint8_t extra = 0;
        size_t got = 0;
        if (!platform_backup_read(a, &extra, 1, &got)) read_ok = 0;
        else if (got) too_big = 1;
    }
    platform_backup_close_read(a);
    if (!read_ok)
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_FILE);
    if (too_big ||
        total != JR_USBTRANSITIONREPORT407_PACKAGE_SIZE)
        return transition_restore_done(a,
            JR_USBTRANSITIONREPORT407_ERR_SIZE);
    struct jr_usbtransitionreport407_data data;
    int result = jr_usbtransitionreport407_decode(blob, total, &data);
    if (result != JR_USBTRANSITIONREPORT407_OK)
        return transition_restore_done(a, result);
    struct jr_eventlog407_record
        records[JR_USBTRANSITIONSCREEN407_MAX_RECORDS];
    clear_bytes(records, sizeof records);
    for (unsigned i = 0; i < data.event_count; i++) {
        const struct jr_usbtransitionreport407_event *ev =
            &data.events[i];
        records[i].sequence = ev->sequence;
        records[i].timestamp = ev->have_time ? ev->timestamp : 0;
        records[i].code = ev->code;
        records[i].type = (uint8_t)ev->type;
        records[i].flags =
            ev->have_time ? JR_EVENTLOG407_FLAG_TIME : 0;
        records[i].repeat = (uint16_t)ev->repeat;
    }
    int replaced = jr_eventlog407_replace_ports(
        &a->eventlog, records, data.event_count);
    if (replaced == JR_EVENTLOG407_REPLACE_OK)
        result = JR_USBTRANSITIONREPORT407_OK;
    else if (replaced == JR_EVENTLOG407_REPLACE_ERR_RANGE)
        result = JR_USBTRANSITIONREPORT407_ERR_RANGE;
    else if (replaced == JR_EVENTLOG407_REPLACE_ERR_STORAGE)
        result = JR_USBTRANSITIONREPORT407_ERR_STORAGE;
    else
        result = JR_USBTRANSITIONREPORT407_ERR_INPUT;
    return transition_restore_done(a, result);
}

int jr_assembly407_usbtransitions_restore(struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    return transition_restore_internal(a);
}

int jr_assembly407_usbtransitions_restore_result(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_USBTRANSITIONREPORT407_ERR_INPUT;
    return a->transition_restore_result;
}

const char *jr_assembly407_usbtransitions_restore_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->usbtransitionreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path) ||
        !a->ops->backup_open_read || !a->ops->backup_read ||
        !a->ops->backup_close_read)
        return "usb not configured";
    if (!a->eventlog_enabled) return "event log unavailable";
    return jr_usbtransitionreport407_result_name(
        a->transition_restore_result);
}

static uint32_t install_check_get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t install_check_crc32(const uint8_t *p, size_t n)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    return crc ^ 0xffffffffu;
}

static int install_check_header_valid(
    const uint8_t raw[JR_INSTALL407_HEADER_SIZE])
{
    if (install_check_get_le32(raw) != JR_INSTALL407_MAGIC ||
        raw[4] != 1 || raw[5] != 0 ||
        raw[6] != (uint8_t)JR_INSTALL407_HEADER_SIZE || raw[7] != 0)
        return 0;
    uint8_t copy[JR_INSTALL407_HEADER_SIZE];
    for (unsigned i = 0; i < sizeof copy; i++) copy[i] = raw[i];
    for (unsigned i = 0; i < 4; i++) copy[72 + i] = 0;
    return install_check_crc32(copy, sizeof copy) ==
        install_check_get_le32(raw + 72);
}

static int install_check_path(const char *backup_path, char *out,
                              size_t cap)
{
    if (!text_present(backup_path) || !out || cap < 2) return 0;
    size_t used = 0;
    while (backup_path[used]) {
        if (used + 1 >= cap) return 0;
        out[used] = backup_path[used];
        used++;
    }
    const char *suffix = ".jrm";
    for (size_t i = 0; suffix[i]; i++) {
        if (used + 1 >= cap) return 0;
        out[used++] = suffix[i];
    }
    out[used] = 0;
    return 1;
}

static const char *install_check_result_name(int result)
{
    switch (result) {
    case JR_ASSEMBLY407_INSTALL_CHECK_OK: return "ready";
    case JR_ASSEMBLY407_INSTALL_CHECK_NOT_RUN: return "not-checked";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT: return "invalid-input";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB: return "usb-file-error";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE:
        return "invalid-package";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION:
        return "version-mismatch";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM:
        return "checksum-mismatch";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_LAYOUT: return "layout-mismatch";
    case JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE:
        return "incomplete-package";
    default: return "unknown";
    }
}

static uint32_t install_check_layout_size(uint32_t size)
{
    if (!size || size > 0x0ffff000u) return 4096u;
    return (size + 4095u) & ~4095u;
}

static int install_check_flash_read(void *ctx, uint32_t offset,
                                    uint8_t *buffer, size_t len)
{
    (void)ctx;
    (void)offset;
    (void)buffer;
    (void)len;
    return 0;
}

static int install_check_flash_erase(void *ctx, uint32_t offset, size_t len)
{
    (void)ctx;
    (void)offset;
    (void)len;
    return 0;
}

static int install_check_flash_write(void *ctx, uint32_t offset,
                                     const uint8_t *buffer, size_t len)
{
    (void)ctx;
    (void)offset;
    (void)buffer;
    (void)len;
    return 0;
}

struct install_check_reader {
    struct jr_assembly407 *a;
    const char *path;
    size_t declared, pos;
    int have_header, handle_open;
    uint8_t header[JR_INSTALL407_HEADER_SIZE];
    int truncated, io_error, open_failed;
};

static int install_reader_reopen(struct install_check_reader *r)
{
    if (r->handle_open) {
        platform_backup_close_read(r->a);
        r->handle_open = 0;
    }
    size_t size = 0;
    if (!platform_backup_open_read(r->a, r->path, &size)) {
        r->open_failed = 1;
        return 0;
    }
    r->handle_open = 1;
    if (size != r->declared) {
        r->io_error = 1;
        return 0;
    }
    r->pos = 0;
    return 1;
}

static int install_reader_read(void *ctx, uint32_t offset, uint8_t *buffer,
                               size_t len)
{
    struct install_check_reader *r = ctx;
    if (!r || !r->a || !buffer || !len) return 0;
    size_t off = offset;
    if (off > r->declared || len > r->declared - off) {
        r->truncated = 1;
        return 0;
    }
    if (off == 0 && r->have_header && len <= JR_INSTALL407_HEADER_SIZE) {
        for (size_t i = 0; i < len; i++) buffer[i] = r->header[i];
        return 1;
    }
    if (off < r->pos && !install_reader_reopen(r)) return 0;
    uint8_t discard[64];
    while (r->pos < off) {
        size_t want = off - r->pos;
        if (want > sizeof discard) want = sizeof discard;
        size_t got = 0;
        if (!platform_backup_read(r->a, discard, want, &got)) {
            r->io_error = 1;
            return 0;
        }
        if (!got) {
            r->truncated = 1;
            return 0;
        }
        if (got > want) {
            r->io_error = 1;
            return 0;
        }
        r->pos += got;
    }
    size_t done = 0;
    while (done < len) {
        size_t got = 0;
        if (!platform_backup_read(r->a, buffer + done, len - done,
                                  &got)) {
            r->io_error = 1;
            return 0;
        }
        if (!got) {
            r->truncated = 1;
            return 0;
        }
        if (got > len - done) {
            r->io_error = 1;
            return 0;
        }
        done += got;
    }
    r->pos = off + len;
    return 1;
}

static int install_check_done(struct jr_assembly407 *a, int result)
{
    if (a) {
        a->install_check_result = result;
        a->install_check_have_time = backup_clock_configured(a->ops) ? 1 : 0;
        a->install_check_ms = a->install_check_have_time ?
            platform_backup_time_ms(a) : 0;
    }
    install_check_event(a, result);
    return result;
}

static int install_check_internal(struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT;
    a->install_package_valid = 0;
    a->install_header_parsed = 0;
    a->install_package_garmin = 0;
    a->install_package_radio = 0;
    a->install_package_crc32 = 0;
    a->install_package_size = 0;
    if (!a->ops || !text_present(a->ops->backup_path) ||
        !a->ops->backup_open_read || !a->ops->backup_read ||
        !a->ops->backup_close_read || !a->eventlog_enabled)
        return install_check_done(a, JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    char path[INSTALL_CHECK_PATH_MAX];
    if (!install_check_path(a->ops->backup_path, path, sizeof path))
        return install_check_done(a, JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    size_t declared = 0;
    if (!platform_backup_open_read(a, path, &declared))
        return install_check_done(a, JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    if (declared < JR_INSTALL407_HEADER_SIZE) {
        platform_backup_close_read(a);
        return install_check_done(a,
            JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE);
    }
    uint8_t raw[JR_INSTALL407_HEADER_SIZE];
    size_t total = 0;
    int read_ok = 1;
    while (total < sizeof raw) {
        size_t got = 0;
        size_t remaining = sizeof raw - total;
        if (!platform_backup_read(a, raw + total, remaining, &got)) {
            read_ok = 0;
            break;
        }
        if (!got) break;
        if (got > remaining) {
            read_ok = 0;
            break;
        }
        total += got;
    }
    if (!read_ok) {
        platform_backup_close_read(a);
        return install_check_done(a, JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    }
    if (total < sizeof raw) {
        platform_backup_close_read(a);
        return install_check_done(a,
            JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE);
    }
    if (install_check_header_valid(raw)) {
        a->install_header_parsed = 1;
        a->install_package_garmin = install_check_get_le32(raw + 12);
        a->install_package_radio = install_check_get_le32(raw + 16);
        a->install_package_crc32 = install_check_get_le32(raw + 72);
        a->install_package_size = install_check_get_le32(raw + 68);
    }
    struct jr_install407_layout layout;
    clear_bytes(&layout, sizeof layout);
    layout.jarmin_slot_offset = 0x20000000u;
    layout.jarmin_slot_size =
        install_check_layout_size(install_check_get_le32(raw + 32));
    layout.boot_record_offset = 0x30000000u;
    layout.boot_record_size = 2u * 4096u;
    layout.stock_cpu0_offset = 0x40000000u;
    layout.stock_cpu0_size =
        install_check_layout_size(install_check_get_le32(raw + 44));
    layout.stock_gcd_offset = 0x50000000u;
    layout.stock_gcd_size =
        install_check_layout_size(install_check_get_le32(raw + 56));
    layout.erase_size = 4096u;
    layout.write_size = 256u;
    struct install_check_reader r;
    clear_bytes(&r, sizeof r);
    r.a = a;
    r.path = path;
    r.declared = declared;
    r.pos = JR_INSTALL407_HEADER_SIZE;
    r.have_header = 1;
    r.handle_open = 1;
    for (unsigned i = 0; i < sizeof r.header; i++)
        r.header[i] = raw[i];
    struct jr_install407_ops iops;
    clear_bytes(&iops, sizeof iops);
    iops.ctx = &r;
    iops.package_read = install_reader_read;
    iops.flash_read = install_check_flash_read;
    iops.flash_erase = install_check_flash_erase;
    iops.flash_write = install_check_flash_write;
    struct jr_install407_device device;
    device.hwid = JR_INSTALL407_HWID;
    device.garmin_version = JR_INSTALL407_GARMIN_407;
    device.radio_release = JR_INSTALL407_RADIO_500007;
    struct jr_install407 install;
    int rc = jr_install407_init(&install, &iops, &layout, &device);
    if (rc == JR_INSTALL407_OK) {
        uint32_t limit = declared > (size_t)0xffffffffu ?
            0xffffffffu : (uint32_t)declared;
        rc = jr_install407_load_package(&install, limit);
    }
    if (r.handle_open) platform_backup_close_read(a);
    int result;
    if (rc == JR_INSTALL407_OK) {
        if ((size_t)install.header.package_size != declared)
            result = declared < (size_t)install.header.package_size ?
                JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE :
                JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE;
        else
            result = JR_ASSEMBLY407_INSTALL_CHECK_OK;
    } else if (rc == JR_INSTALL407_ERR_VERSION) {
        result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION;
    } else if (rc == JR_INSTALL407_ERR_CHECKSUM) {
        result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM;
    } else if (rc == JR_INSTALL407_ERR_LAYOUT) {
        result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_LAYOUT;
    } else if (rc == JR_INSTALL407_ERR_IO) {
        result = r.truncated ?
            JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE :
            JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB;
    } else if (rc == JR_INSTALL407_ERR_PACKAGE) {
        if (r.truncated)
            result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE;
        else if (install_check_header_valid(raw) &&
                 declared < (size_t)install_check_get_le32(raw + 68))
            result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE;
        else
            result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE;
    } else {
        result = JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT;
    }
    a->install_package_valid =
        result == JR_ASSEMBLY407_INSTALL_CHECK_OK ? 1 : 0;
    return install_check_done(a, result);
}

int jr_assembly407_install_check(struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT;
    return install_check_internal(a);
}

int jr_assembly407_install_check_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active)
        return JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT;
    return a->install_check_result;
}

const char *jr_assembly407_install_check_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->ops || !text_present(a->ops->backup_path) ||
        !a->ops->backup_open_read || !a->ops->backup_read ||
        !a->ops->backup_close_read)
        return "usb not configured";
    if (!a->eventlog_enabled) return "event log unavailable";
    return install_check_result_name(a->install_check_result);
}

int jr_assembly407_install_record(struct jr_assembly407 *a, int stage,
                                  int result)
{
    if (!a || !a->active) return 0;
    if (stage < JR_ASSEMBLY407_INSTALL_STAGE_INIT ||
        stage > JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK) return 0;
    a->install_op_valid = 1;
    a->install_op_stage = stage;
    a->install_op_result = result;
    a->install_op_have_time = backup_clock_configured(a->ops) ? 1 : 0;
    a->install_op_ms = a->install_op_have_time ?
        platform_backup_time_ms(a) : 0;
    char message[JR_INSTALLRECOVERYSCREEN407_MESSAGE_MAX];
    size_t used = 0;
    message[0] = 0;
    const char *name = install_stage_name(stage);
    while (name[used] && used + 1 < sizeof message) {
        message[used] = name[used];
        used++;
    }
    if (used + 1 < sizeof message) message[used++] = ':';
    if (used + 1 < sizeof message) message[used++] = ' ';
    const char *result_name = install_result_name(result);
    for (size_t i = 0; result_name[i] && used + 1 < sizeof message; i++)
        message[used++] = result_name[i];
    message[used] = 0;
    usbdiag_copy_text(a->install_op_message,
                      sizeof a->install_op_message, message);
    install_record_event(a, stage, result);
    return 1;
}

int jr_assembly407_install_last_stage(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->install_op_valid)
        return JR_ASSEMBLY407_INSTALL_STAGE_NONE;
    return a->install_op_stage;
}

int jr_assembly407_install_last_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active) return JR_INSTALL407_ERR_INPUT;
    if (!a->install_op_valid) return 0;
    return a->install_op_result;
}

int jr_assembly407_install_last_have_time(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->install_op_valid) return 0;
    return a->install_op_have_time ? 1 : 0;
}

int jr_assembly407_install_last_time_ms(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->install_op_valid ||
        !a->install_op_have_time) return 0;
    return (int)a->install_op_ms;
}

const char *jr_assembly407_install_status_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->install_op_valid) return "not-recorded";
    return a->install_op_message;
}

int jr_assembly407_install_package_info(const struct jr_assembly407 *a,
                                        uint32_t *garmin_version,
                                        uint32_t *radio_release,
                                        uint32_t *header_crc32)
{
    if (!a || !a->active || !a->install_header_parsed) return 0;
    if (garmin_version) *garmin_version = a->install_package_garmin;
    if (radio_release) *radio_release = a->install_package_radio;
    if (header_crc32) *header_crc32 = a->install_package_crc32;
    return 1;
}

int jr_assembly407_install_package_verified(const struct jr_assembly407 *a)
{
    return a && a->active && a->install_package_valid ? 1 : 0;
}

static void install_report_fill(const struct jr_assembly407 *a,
                                struct jr_installreport407_data *out)
{
    clear_bytes(out, sizeof *out);
    out->check_result = a->install_check_result;
    out->check_ms = a->install_check_ms;
    out->check_have_time = a->install_check_have_time ? 1 : 0;
    out->package_valid = a->install_package_valid ? 1 : 0;
    out->hwid = JR_INSTALL407_HWID;
    out->garmin_version = JR_INSTALL407_GARMIN_407;
    out->radio_release = JR_INSTALL407_RADIO_500007;
    if (a->install_header_parsed) {
        out->package_garmin = a->install_package_garmin;
        out->package_radio = a->install_package_radio;
        out->package_crc32 = a->install_package_crc32;
        out->package_size = a->install_package_size;
    }
    out->event_count = a->eventlog_enabled ?
        jr_eventlog407_count(&a->eventlog) : 0;
    usbdiag_copy_text(out->check_message, sizeof out->check_message,
                      jr_assembly407_install_check_message(a));
}

int jr_assembly407_install_export(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->installreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path)) {
        install_report_event(a, JR_INSTALLREPORT407_ERR_INPUT);
        return -1;
    }
    char path[JR_INSTALLREPORT407_PATH_MAX];
    if (!jr_installreport407_path(a->ops->backup_path, path, sizeof path)) {
        install_report_event(a, JR_INSTALLREPORT407_ERR_INPUT);
        return -1;
    }
    struct jr_installreport407_data data;
    install_report_fill(a, &data);
    int result = jr_installreport407_export(&a->installreport, &data, path);
    install_report_event(a, result);
    if (result == JR_INSTALLREPORT407_OK) return 1;
    return result == JR_INSTALLREPORT407_ERR_INPUT ? -1 : 0;
}

int jr_assembly407_install_export_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installreport_enabled)
        return JR_INSTALLREPORT407_ERR_INPUT;
    return jr_installreport407_result(&a->installreport);
}

const char *jr_assembly407_install_export_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->installreport_enabled || !a->ops ||
        !text_present(a->ops->backup_path))
        return "usb not configured";
    return jr_installreport407_result_name(
        jr_installreport407_result(&a->installreport));
}

int jr_assembly407_install_screen_open(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installscreen_enabled) return 0;
    if (a->selftest_enabled && jr_selftest407_running(&a->selftest))
        return 0;
    if (backup_screen_running_internal(a)) return 0;
    if (eventlog_screen_running_internal(a)) return 0;
    if (status_screen_running_internal(a)) return 0;
    if (usbdiag_screen_running_internal(a)) return 0;
    if (displaytest_screen_running_internal(a)) return 0;
    if (usbmonitor_screen_running_internal(a)) return 0;
    if (usbtransition_screen_running_internal(a)) return 0;
    if (usalerts_screen_running_internal(a)) return 0;
    if (!jr_installrecoveryscreen407_open(&a->installscreen)) return 0;
    (void)jr_display407_idle_wake(&a->display);
    sync_idle_inhibit(a);
    return 1;
}

int jr_assembly407_install_screen_close(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installscreen_enabled) return 0;
    int was_open = jr_installrecoveryscreen407_running(&a->installscreen);
    (void)jr_installrecoveryscreen407_close(&a->installscreen);
    sync_idle_inhibit(a);
    return was_open;
}

int jr_assembly407_install_screen_update(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installscreen_enabled) return -1;
    int rc = jr_installrecoveryscreen407_update(&a->installscreen);
    if (!jr_installrecoveryscreen407_running(&a->installscreen))
        sync_idle_inhibit(a);
    return rc;
}

int jr_assembly407_install_screen_running(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installscreen_enabled) return 0;
    return jr_installrecoveryscreen407_running(&a->installscreen);
}

int jr_assembly407_install_screen_refresh(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->installscreen_enabled) return 0;
    return jr_installrecoveryscreen407_refresh(&a->installscreen);
}

const char *jr_assembly407_install_screen_message(
    const struct jr_assembly407 *a)
{
    if (!a || !a->active) return "disabled";
    if (!a->installscreen_enabled) return "display unavailable";
    if (a->installscreen.ops && !a->installscreen.ops->touch_read)
        return "touch callback missing";
    return "ready";
}

int jr_assembly407_eventlog_record(struct jr_assembly407 *a, unsigned type,
                                   int code)
{
    if (!a || !a->active || !a->eventlog_enabled) return 0;
    return jr_eventlog407_record(&a->eventlog, type, code);
}

int jr_assembly407_eventlog_flush(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlog_enabled) return 0;
    return jr_eventlog407_flush(&a->eventlog);
}

int jr_assembly407_eventlog_snapshot(const struct jr_assembly407 *a,
                                     struct jr_eventlog407_record *out,
                                     unsigned capacity)
{
    if (!a || !a->active || !a->eventlog_enabled) return -1;
    return jr_eventlog407_snapshot(&a->eventlog, out, capacity);
}

unsigned jr_assembly407_eventlog_count(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlog_enabled) return 0;
    return jr_eventlog407_count(&a->eventlog);
}

int jr_assembly407_eventlog_export(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogusb_enabled)
        return JR_EVENTLOGUSB407_ERR_INPUT;
    return eventlog_usb_export_internal(a);
}

int jr_assembly407_eventlog_restore(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogusb_enabled)
        return JR_EVENTLOGUSB407_ERR_INPUT;
    return eventlog_usb_restore_internal(a);
}

int jr_assembly407_eventlog_usb_result(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->eventlogusb_enabled)
        return JR_EVENTLOGUSB407_ERR_INPUT;
    return jr_eventlogusb407_result(&a->eventlogusb);
}

const char *jr_assembly407_eventlog_usb_message(const struct jr_assembly407 *a)
{
    return jr_eventlogusb407_result_name(
        jr_assembly407_eventlog_usb_result(a));
}

int jr_assembly407_eventlog_sync(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->eventlog_enabled) return 0;
    const struct jr_chain_health *health =
        (a->ops && a->ops->chain_health) ?
        a->ops->chain_health(a->ops->ctx) : NULL;
    if (!health) return 1;
    int startup = health->startup_result ? health->startup_result :
        (health->heap_ok ? 0 : -16);
    if (startup) {
        if (a->eventlog_startup_result != startup) {
            eventlog_note(a, JR_EVENTLOG407_EVENT_STARTUP_ERROR, startup);
            a->eventlog_startup_result = startup;
        }
    } else {
        a->eventlog_startup_result = 0;
    }
    if (health->route != a->eventlog_route) {
        eventlog_note(a, JR_EVENTLOG407_EVENT_ROUTE_CHANGE, health->route);
        a->eventlog_route = health->route;
    }
    int authenticated = health->authenticated ? 1 : 0;
    if (health->auth_state != a->eventlog_auth_state ||
        authenticated != a->eventlog_authenticated) {
        eventlog_note(a, JR_EVENTLOG407_EVENT_AUTH_RESULT,
                      health->auth_state);
        a->eventlog_auth_state = health->auth_state;
        a->eventlog_authenticated = authenticated;
    }
    unsigned pnd_errors = 0;
    int last_pnd_code = 0;
    for (unsigned i = 0; i < health->error_count; i++) {
        if (text_same(health->errors[i].source, "pnd")) {
            pnd_errors++;
            last_pnd_code = health->errors[i].code;
        }
    }
    if (pnd_errors &&
        (pnd_errors != (unsigned)a->eventlog_pnd_errors ||
         last_pnd_code != a->eventlog_pnd_last_code)) {
        eventlog_note(a, JR_EVENTLOG407_EVENT_PND_ERROR, last_pnd_code);
    }
    a->eventlog_pnd_errors = (int)pnd_errors;
    if (pnd_errors) a->eventlog_pnd_last_code = last_pnd_code;
    a->eventlog_health_valid = 1;
    return 1;
}

int jr_assembly407_idle_update(struct jr_assembly407 *a)
{
    if (!a || !a->active) return -1;
    if (!a->idle_enabled) return 0;
    return jr_idle407_update(&a->idle);
}

int jr_assembly407_idle_stop(struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->idle_enabled) return 0;
    return jr_idle407_stop(&a->idle);
}

int jr_assembly407_idle_state(const struct jr_assembly407 *a)
{
    if (!a || !a->active || !a->idle_enabled) return JR_IDLE407_DISABLED;
    return jr_idle407_state(&a->idle);
}
