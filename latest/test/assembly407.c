#include "../usb/assembly407.h"
#include "../usb/front_probe.h"
#include "../radio/chain_health.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

struct fake {
    int preflight_result;
    int open_phone_calls, close_phone_calls, open_phone_result;
    int stream_send_calls, stream_read_calls;
    int state_calls, state_value;
    int audio_config_calls, audio_frame_calls, audio_reset_calls;
    int display_allowed_calls, display_restore_calls;
    int video_reset_calls, video_flush_calls;
    int display_allow_result, decode_calls, decode_result, present_calls;
    unsigned present_w, present_h;
    unsigned char pixels[16];
    int touch_read_calls, touch_pressed, touch_available;
    uint16_t touch_x, touch_y;
    int pcm_open_calls, pcm_write_calls, pcm_close_calls;
    int pcm_open_result, pcm_write_result;
    int pcm_control_calls, pcm_control_fail_remaining;
    int pcm_muted;
    unsigned pcm_gain;
    uint32_t audio_now;
    int audio_time_calls;
    int muted_at_close;
    unsigned gain_at_close;
    unsigned pcm_rate, pcm_channels;
    int pcm_be;
    unsigned char pcm_last[32];
    size_t pcm_last_bytes, pcm_last_frames;
    uint32_t pcm_last_ts;
    int mic_open_calls, mic_read_calls, mic_close_calls;
    int mic_open_result, mic_read_result;
    unsigned mic_rate, mic_channels;
    int mic_be;
    unsigned char mic_data[16];
    size_t mic_data_bytes, mic_give;
    int mic_config_calls, mic_config_result;
    struct jr_media407_mic_config mic_cfg;
    int ncm_bind_calls, ncm_unbind_calls;
    int tcp_listen_calls, tcp_accept_calls, tcp_read_calls, tcp_write_calls;
    int tcp_stop_calls, tcp_close_calls;
    int udp_bind_calls, udp_recv_calls, udp_reply_calls, udp_close_calls;
    int signer_calls;
    struct jr_oem407_bluetooth bt;
    int rear;
    int bluetooth_get_calls, bluetooth_set_calls;
    int rear_get_calls, rear_set_calls;
    int bluetooth_get_result, bluetooth_set_result;
    int rear_get_result, rear_set_result;
    int audio_route_calls, audio_route_result;
    int audio_route_seen_muted, audio_route_seen_pcm_closed;
    int audio_route_seen_bt_sets;
    uint32_t oem_now;
    int oem_time_calls;
    int order[32];
    unsigned order_count;
    int tokens;
    int button_raw, button_read_calls, button_error;
    int volume_mask, volume_read_calls, volume_read_error;
    uint8_t settings_data[JR_SETTINGS407_BLOB_SIZE];
    size_t settings_length;
    int settings_present, settings_read_fail, settings_write_fail;
    int settings_read_calls, settings_write_calls;
    int screen_clear_calls, screen_fill_calls, screen_line_calls;
    int screen_circle_calls, screen_text_calls, screen_present_calls;
    int screen_header_seen, screen_hint_seen, screen_success_seen;
    int screen_green_lines, screen_orange_fills;
    int selftest_header_seen, selftest_exit_seen, selftest_rerun_seen;
    int selftest_pass_seen, selftest_fail_seen, selftest_unknown_seen;
    int selftest_backup_seen;
    int selftest_save_seen, selftest_report_saved_seen;
    int selftest_save_failed_seen, selftest_unconfigured_seen;
    int bs_header_seen, bs_last_seen, bs_no_backup_seen;
    int bs_unconfigured_seen, bs_unavailable_seen;
    int bs_backup_button_seen, bs_restore_button_seen, bs_exit_seen;
    int bs_time_seen, bs_path_seen, bs_ok_seen, bs_error_seen;
    int bs_confirm_backup_seen, bs_confirm_restore_seen;
    int bs_backup_ok_seen, bs_backup_fail_seen;
    int bs_restore_ok_seen, bs_restore_fail_seen, bs_ready_seen;
    int bs_reset_button_seen, bs_confirm_reset_seen;
    int bs_reset_ok_seen, bs_reset_fail_seen;
    int es_header_seen, es_records_seen, es_healthy_seen;
    int es_unavailable_seen, es_exit_seen, es_prev_seen, es_next_seen;
    int es_export_row_seen, es_no_events_seen, es_clear_seen;
    int es_confirm_seen, es_clear_failed_seen;
    int ss_header_seen, ss_exit_seen, ss_refresh_seen;
    int ss_overall_ok_seen, ss_overall_warning_seen;
    int ss_overall_error_seen, ss_overall_unknown_seen;
    int ss_updated_seen, ss_boot_seen, ss_backup_seen, ss_eventlog_seen;
    int ss_display_seen, ss_front_seen;
    int ss_dashboard_seen, ss_dashboard_route_ok_seen;
    int ss_dashboard_route_error_seen, ss_dashboard_unavailable_seen;
    int ss_dashboard_callback_seen, ss_dashboard_generation_seen;
    int ss_records2_seen, ss_records3_seen, ss_records4_seen;
    int ss_ready_seen, ss_no_phone_seen;
    int ss_export_seen, ss_report_saved_seen, ss_export_failed_seen;
    int ss_unconfigured_seen;
    int ss_transition_seen, ss_transition_ok_seen;
    int ss_transition_error_seen, ss_transition_suppressed_seen;
    int ss_transition_retry_seen, ss_transition_disabled_seen;
    int ss_transition_unconfigured_seen;
    int ud_header_seen, ud_dash_seen, ud_front_seen, ud_exit_seen;
    int ud_refresh_seen;
    int ud_time_seen, ud_time_none_seen;
    int ud_route_ok_seen, ud_route_error_seen, ud_route_unavail_seen;
    int ud_gen_seen, ud_gen_none_seen;
    int ud_ready_yes_seen, ud_ready_no_seen, ud_ready_none_seen;
    int ud_guard_healthy_seen, ud_guard_unavail_seen;
    int ud_counters_zero_seen, ud_counters_none_seen;
    int ud_lasterr_none_seen, ud_lasterr_route_seen;
    int ud_lasterr_dash_unavail_seen, ud_lasterr_front_unavail_seen;
    int ud_lasterr_callback_seen;
    int ud_export_seen, ud_report_saved_seen, ud_export_failed_seen;
    int ud_unconfigured_seen;
    int dt_header_seen, dt_last_touch_seen, dt_no_touch_seen;
    int dt_touches_zero_seen, dt_touches_one_seen, dt_coord_seen;
    int dt_next_color_seen, dt_exit_seen;
    int dt_save_label_seen, dt_report_saved_seen, dt_save_failed_seen;
    int dt_unconfigured_seen;
    int um_header_seen, um_dash_seen, um_front_seen, um_refresh_seen;
    int ua_header_seen, ua_refresh_seen, ua_exit_seen, ua_dash_seen;
    int ua_front_seen, ua_active_seen, ua_clear_seen, ua_disabled_seen;
    int ua_unavail_seen, ua_touch_missing_seen, ua_log_unavail_seen;
    int ua_log_corrupt_seen, ua_no_alerts_seen, ua_recent_seen;
    int ua_count1_seen, ua_count0_seen, ua_export_disabled_seen;
    int ua_no_export_seen, ua_export_ok_seen, ua_export_err_seen;
    int ua_trigger_io_seen, ua_state_err_seen, ua_state_ok_seen;
    int ua_alert_io_seen, ua_alert_none_seen, ua_flap_seen;
    int ua_port_export_none_seen, ua_check_3000_seen, ua_event_seen;
    int ua_port_export_err_seen;
    int um_exit_seen, um_active_seen, um_disabled_seen, um_unavailable_seen;
    int um_log_unavail_seen, um_no_events_seen, um_touch_missing_seen;
    int um_last_ok_seen, um_last_route_error_seen, um_last_disabled_seen;
    int um_time_2000_seen, um_time_1000_seen;
    int um_probes2_seen, um_probes3_seen;
    int um_trans1_seen, um_trans2_seen;
    int um_errors0_seen, um_errors1_seen;
    int um_recent_seen, um_event_front_err_seen, um_event_dash_err_seen;
    int um_event_front_ok_seen, um_event_dash_ok_seen;
    int um_export_label_seen, um_report_saved_seen, um_export_failed_seen;
    int um_unconfigured_seen;
    int um_reset_label_seen, um_confirm_reset_seen, um_counters_reset_seen;
    int um_reset_failed_seen, um_reset_unavailable_seen;
    int um_probes1_seen, um_trans0_seen;
    int um_flap_warn_seen, um_flap_clear_seen;
    int ut_header_seen, ut_filter_all_seen, ut_filter_dash_seen;
    int ut_filter_front_seen, ut_prev_seen, ut_filter_seen, ut_next_seen;
    int ut_exit_seen, ut_dash_row_seen, ut_dash_err_row_seen;
    int ut_front_row_seen, ut_log_unavail_seen, ut_touch_missing_seen;
    int ut_no_transitions_seen, ut_log_corrupt_seen;
    int ut_export_label_seen, ut_report_saved_seen;
    int ut_export_failed_seen, ut_unconfigured_seen;
    int ut_clear_seen, ut_confirm_seen, ut_clear_failed_seen;
    int ut_stats_unavail_seen, ut_stats_zero_seen;
    unsigned dt_red_clears, dt_green_clears, dt_blue_clears;
    unsigned dt_white_clears, dt_black_clears;
    int ud_green_circles, ud_red_circles, ud_yellow_circles;
    uint8_t eventlog_blob[600];
    size_t eventlog_length;
    int eventlog_read_fail, eventlog_write_fail;
    int eventlog_read_calls, eventlog_write_calls;
    uint32_t idle_now;
    int idle_time_calls;
    int idle_return_stock_calls, idle_return_stock_result;
    uint32_t backup_now;
    int backup_time_calls;
    uint8_t backup_data[128];
    size_t backup_length;
    int backup_present;
    int backup_open_write_calls, backup_write_calls, backup_close_write_calls;
    int backup_open_read_calls, backup_read_calls, backup_close_read_calls;
    int backup_open_write_fail, backup_write_fail;
    int backup_open_read_fail, backup_read_fail;
    size_t backup_read_pos;
    uint8_t backup_prev_data[128];
    size_t backup_prev_length;
    int backup_prev_present;
    int backup_prev_open_write_calls, backup_prev_write_calls;
    int backup_prev_close_write_calls;
    int backup_prev_open_read_calls, backup_prev_read_calls;
    int backup_prev_close_read_calls;
    int backup_prev_open_write_fail, backup_prev_write_fail;
    int backup_prev_open_read_fail, backup_prev_read_fail;
    size_t backup_prev_read_pos;
    int backup_writing_prev, backup_reading_prev;
    uint8_t backup_log_data[600];
    size_t backup_log_length;
    int backup_log_present;
    int backup_log_open_write_calls, backup_log_write_calls;
    int backup_log_close_write_calls;
    int backup_log_open_read_calls, backup_log_read_calls;
    int backup_log_close_read_calls;
    int backup_log_open_write_fail, backup_log_write_fail;
    int backup_log_open_read_fail, backup_log_read_fail;
    size_t backup_log_read_pos;
    int backup_writing_log, backup_reading_log;
    uint8_t backup_status_data[JR_STATUSREPORT407_PACKAGE_SIZE];
    size_t backup_status_length;
    int backup_status_present;
    int backup_status_open_write_calls, backup_status_write_calls;
    int backup_status_close_write_calls;
    int backup_status_open_write_fail, backup_status_write_fail;
    int backup_writing_status;
    uint8_t backup_selftest_data[JR_SELFTESTREPORT407_PACKAGE_SIZE];
    size_t backup_selftest_length;
    int backup_selftest_present;
    int backup_selftest_open_write_calls, backup_selftest_write_calls;
    int backup_selftest_close_write_calls;
    int backup_selftest_open_write_fail, backup_selftest_write_fail;
    int backup_writing_selftest;
    uint8_t backup_usbdiag_data[JR_USBDIAGREPORT407_PACKAGE_SIZE];
    size_t backup_usbdiag_length;
    int backup_usbdiag_present;
    int backup_usbdiag_open_write_calls, backup_usbdiag_write_calls;
    int backup_usbdiag_close_write_calls;
    int backup_usbdiag_open_write_fail, backup_usbdiag_write_fail;
    int backup_writing_usbdiag;
    uint8_t backup_diag_data[JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE];
    size_t backup_diag_length;
    int backup_diag_present;
    int backup_diag_open_write_calls, backup_diag_write_calls;
    int backup_diag_close_write_calls;
    int backup_diag_open_write_fail, backup_diag_write_fail;
    int backup_writing_diag;
    uint8_t backup_displaytest_data[JR_DISPLAYTESTREPORT407_PACKAGE_SIZE];
    size_t backup_displaytest_length;
    int backup_displaytest_present;
    int backup_displaytest_open_write_calls;
    int backup_displaytest_write_calls;
    int backup_displaytest_close_write_calls;
    int backup_displaytest_open_write_fail, backup_displaytest_write_fail;
    int backup_writing_displaytest;
    uint8_t backup_usbmonitor_data[JR_USBMONITORREPORT407_PACKAGE_SIZE];
    size_t backup_usbmonitor_length;
    int backup_usbmonitor_present;
    int backup_usbmonitor_open_write_calls;
    int backup_usbmonitor_write_calls;
    int backup_usbmonitor_close_write_calls;
    int backup_usbmonitor_open_write_fail, backup_usbmonitor_write_fail;
    int backup_writing_usbmonitor;
    uint8_t backup_transition_data[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t backup_transition_length;
    int backup_transition_present;
    int backup_transition_open_write_calls;
    int backup_transition_write_calls;
    int backup_transition_close_write_calls;
    int backup_transition_open_write_fail, backup_transition_write_fail;
    int backup_writing_transition;
    int backup_transition_open_read_calls, backup_transition_read_calls;
    int backup_transition_close_read_calls;
    int backup_transition_open_read_fail, backup_transition_read_fail;
    size_t backup_transition_read_pos;
    int backup_reading_transition;
    uint8_t backup_install_data[2048];
    size_t backup_install_length;
    int backup_install_present;
    int backup_install_open_read_calls, backup_install_read_calls;
    int backup_install_close_read_calls;
    int backup_install_open_read_fail, backup_install_read_fail;
    size_t backup_install_read_pos;
    int backup_reading_install;
    uint8_t backup_install_report_data[JR_INSTALLREPORT407_PACKAGE_SIZE];
    size_t backup_install_report_length;
    int backup_install_report_present;
    int backup_install_report_open_write_calls;
    int backup_install_report_write_calls;
    int backup_install_report_close_write_calls;
    int backup_install_report_open_write_fail;
    int backup_install_report_write_fail;
    int backup_writing_install_report;
    int install_boot_calls, install_boot_result;
    struct jr_assembly407_install_boot_info install_boot;
    int install_action_calls, install_action_last;
    int install_action_result;
    int ir_header_seen, ir_verify_seen, ir_install_seen, ir_restore_seen;
    int ir_confirm_install_seen, ir_confirm_restore_seen;
    int ir_exit_seen, ir_refresh_seen, ir_unconfigured_seen;
    int ir_no_package_seen, ir_action_unavail_seen;
    int ir_touch_missing_seen, ir_ready_seen;
    int ir_boot_trial_seen, ir_trial_seen, ir_last_op_seen;
    int ir_check_failed_seen, ir_action_failed_seen;
    int ir_export_seen, ir_report_saved_seen, ir_export_failed_seen;
    int ir_export_unavailable_seen, ir_state_changed_seen;
    int32_t thermal_temp;
    int thermal_fail;
    uint32_t thermal_now;
    int thermal_read_calls, thermal_time_calls, thermal_shutdown_calls;
    uint32_t display_now;
    int backlight_calls;
    unsigned backlight_value;
    unsigned ambient_level;
    int ambient_fail, ambient_calls;
    uint32_t usb_now;
    unsigned usb_count;
    int usb_count_result, usb_count_calls;
    uint32_t usb_count_advance, usb_read_advance, usb_send_advance;
    int usb_ready_result, usb_ready_calls;
    uint16_t usb_cfg, usb_status;
    int usb_read_fail;
    int usb_pulled, usb_pulls, usb_drains, usb_restores;
    int usb_route_calls, usb_route_fail, usb_route_pending;
    int usb_route_fail_slot[2], usb_route_pending_slot[2];
    int usb_cfg_writes;
    struct rhb_bridge_v1 usb_bridge;
    struct jr_r8_board_hw usb_hw;
    struct jr_r8_board_device usb_board_dev;
};

static struct fake f;
static struct jr_assembly407_ops ops;
static struct jr_front_client client;
static struct jr_front_config front;
static struct jr_assembly407 a;
static uint8_t au_scratch[64];
static uint8_t pcm_scratch[32];
static const uint8_t cert_data[8] = {0x30, 0x82, 0, 1, 'C', 'E', 'R', 'T'};
static int prepare_calls, start_calls, prepare_fail, start_code;
static const void *boot_bridge_seen;

static void record(struct fake *x, int what)
{
    assert(x->order_count < 32);
    x->order[x->order_count++] = what;
}

static int stream_receive(void *ctx, uint8_t *buf, size_t n, int timeout,
                          size_t *used)
{
    assert(ctx == &f && timeout == 25 && used);
    f.stream_read_calls++;
    f.usb_now += f.usb_read_advance;
    if (n < 4) return -1;
    memcpy(buf, "PONG", 4);
    *used = 4;
    return 0;
}

static int stream_send(void *ctx, const uint8_t *data, size_t n, size_t *done)
{
    assert(ctx == &f && done && n == 4 && !memcmp(data, "PING", 4));
    f.stream_send_calls++;
    f.usb_now += f.usb_send_advance;
    *done = n;
    return 1;
}

static int open_phone(void *ctx, unsigned address, int config,
                      struct rhb_phone *phone, struct jr_device_stream *stream)
{
    assert(ctx == &f && phone && stream);
    f.open_phone_calls++;
    if (address != 7 || config != 1 || !f.open_phone_result) return 0;
    phone->vid = 0x05ac;
    phone->pid = 0x12a8;
    phone->bus = 1;
    phone->address = 2;
    phone->mux = 0;
    phone->config = 1;
    strcpy(phone->serial, "ipad-assembly");
    stream->ctx = &f;
    stream->receive = stream_receive;
    stream->send = stream_send;
    return 1;
}

static void close_phone(void *ctx)
{
    assert(ctx == &f);
    f.close_phone_calls++;
}

static int preflight(void *ctx)
{
    assert(ctx == &f);
    return f.preflight_result;
}

static int audio_config(void *ctx, int rate, int channels, int format)
{
    assert(ctx == &f && rate == 48000 && channels == 2 && format == 1);
    f.audio_config_calls++;
    return 1;
}

static void audio_frame(void *ctx, const uint8_t *data, size_t length,
                        uint32_t timestamp)
{
    assert(ctx == &f && length == 2 && !memcmp(data, "AB", 2) &&
           timestamp == 55);
    f.audio_frame_calls++;
}

static void audio_reset(void *ctx)
{
    assert(ctx == &f);
    f.audio_reset_calls++;
}

static void state(void *ctx, unsigned value, const char *reason)
{
    assert(ctx == &f && reason && !strcmp(reason, "carplay"));
    f.state_calls++;
    f.state_value = (int)value;
}

static int display_allowed(void *ctx)
{
    assert(ctx == &f);
    f.display_allowed_calls++;
    return f.display_allow_result;
}

static void display_restore(void *ctx)
{
    assert(ctx == &f);
    f.display_restore_calls++;
    record(&f, 3);
}

static int decode(void *ctx, const uint8_t *au, size_t len, unsigned width,
                  unsigned height, const uint8_t **rgb, unsigned *ow,
                  unsigned *oh)
{
    assert(ctx == &f && au && len && rgb && ow && oh);
    f.decode_calls++;
    if (!f.decode_result) return 0;
    *rgb = f.pixels;
    *ow = width;
    *oh = height;
    return 1;
}

static int present_rgb565(void *ctx, const uint8_t *pixels, unsigned width,
                          unsigned height)
{
    assert(ctx == &f && pixels);
    f.present_calls++;
    f.present_w = width;
    f.present_h = height;
    return 1;
}

static int touch_read(void *ctx, uint16_t *x, uint16_t *y, int *pressed)
{
    assert(ctx == &f && x && y && pressed);
    f.touch_read_calls++;
    if (!f.touch_available) return 0;
    f.touch_available = 0;
    *x = f.touch_x;
    *y = f.touch_y;
    *pressed = f.touch_pressed;
    return 1;
}

static void video_reset(void *ctx)
{
    assert(ctx == &f);
    f.video_reset_calls++;
}

static void video_flush(void *ctx)
{
    assert(ctx == &f);
    f.video_flush_calls++;
}

static int pcm_open(void *ctx, int rate, int channels, int big_endian)
{
    assert(ctx == &f);
    f.pcm_open_calls++;
    f.pcm_rate = (unsigned)rate;
    f.pcm_channels = (unsigned)channels;
    f.pcm_be = big_endian;
    return f.pcm_open_result;
}

static int pcm_write(void *ctx, const uint8_t *pcm, size_t frames,
                     uint32_t timestamp)
{
    assert(ctx == &f && pcm);
    f.pcm_write_calls++;
    size_t bytes = frames * f.pcm_channels * 2;
    assert(bytes <= sizeof f.pcm_last);
    memcpy(f.pcm_last, pcm, bytes);
    f.pcm_last_bytes = bytes;
    f.pcm_last_frames = frames;
    f.pcm_last_ts = timestamp;
    return f.pcm_write_result;
}

static void pcm_close(void *ctx)
{
    assert(ctx == &f);
    f.pcm_close_calls++;
    f.muted_at_close = f.pcm_muted;
    f.gain_at_close = f.pcm_gain;
}

static int pcm_control(void *ctx, int muted, unsigned gain)
{
    assert(ctx == &f);
    f.pcm_control_calls++;
    if (f.pcm_control_fail_remaining > 0) {
        f.pcm_control_fail_remaining--;
        return 0;
    }
    f.pcm_muted = muted ? 1 : 0;
    f.pcm_gain = gain;
    return 1;
}

static int mic_open(void *ctx, int rate, int channels, int big_endian)
{
    assert(ctx == &f);
    f.mic_open_calls++;
    f.mic_rate = (unsigned)rate;
    f.mic_channels = (unsigned)channels;
    f.mic_be = big_endian;
    return f.mic_open_result;
}

static int mic_read(void *ctx, uint8_t *pcm, size_t cap_frames,
                    size_t *frames)
{
    assert(ctx == &f && pcm && frames);
    f.mic_read_calls++;
    if (f.mic_read_result != 1) return 0;
    size_t got = f.mic_give;
    if (got > cap_frames) got = cap_frames;
    size_t bytes = got * f.mic_channels * 2;
    assert(bytes <= f.mic_data_bytes);
    memcpy(pcm, f.mic_data, bytes);
    *frames = got;
    return 1;
}

static void mic_close(void *ctx)
{
    assert(ctx == &f);
    f.mic_close_calls++;
}

static int mic_config(void *ctx, struct jr_media407_mic_config *config)
{
    assert(ctx == &f && config);
    f.mic_config_calls++;
    if (f.mic_config_result != 1) return 0;
    *config = f.mic_cfg;
    return 1;
}

static int ncm_bind(void *ctx, const char *name, const uint8_t mac[6])
{
    assert(ctx == &f && name && !strcmp(name, "ncm0") && mac &&
           (mac[0] & 0x02));
    f.ncm_bind_calls++;
    return 1;
}

static void ncm_unbind(void *ctx, const char *name)
{
    assert(ctx == &f && name);
    f.ncm_unbind_calls++;
}

static void *tcp_listen(void *ctx, const char *host, uint16_t port,
                        uint16_t *bound)
{
    assert(ctx == &f && host && port && bound);
    f.tcp_listen_calls++;
    *bound = port;
    return &f.tokens;
}

static void *tcp_accept(void *ctx, void *listener, int timeout)
{
    assert(ctx == &f && listener == &f.tokens && timeout == 50);
    f.tcp_accept_calls++;
    return &f.tokens;
}

static int tcp_read(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    assert(ctx == &f && handle == &f.tokens && timeout == 25 && n == 4);
    f.tcp_read_calls++;
    memcpy(buf, "DATA", 4);
    return 4;
}

static int tcp_write(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    assert(ctx == &f && handle == &f.tokens && n == 4 &&
           !memcmp(data, "SEND", 4));
    f.tcp_write_calls++;
    return 1;
}

static void tcp_stop(void *ctx, void *handle)
{
    assert(ctx == &f && handle == &f.tokens);
    f.tcp_stop_calls++;
}

static void tcp_close(void *ctx, void *handle)
{
    assert(ctx == &f && handle == &f.tokens);
    f.tcp_close_calls++;
}

static void *udp_bind(void *ctx, uint16_t port, uint16_t *bound)
{
    assert(ctx == &f && port && bound);
    f.udp_bind_calls++;
    *bound = port;
    return &f.tokens;
}

static int udp_recv(void *ctx, void *handle, uint8_t *buf, size_t n,
                    int timeout)
{
    assert(ctx == &f && handle == &f.tokens && timeout >= 0);
    f.udp_recv_calls++;
    if (n < 4) return -1;
    memcpy(buf, "UDPL", 4);
    return 4;
}

static int udp_reply(void *ctx, void *handle, const uint8_t *data, size_t n)
{
    assert(ctx == &f && handle == &f.tokens && data && n);
    f.udp_reply_calls++;
    return 1;
}

static void udp_close(void *ctx, void *handle)
{
    assert(ctx == &f && handle == &f.tokens);
    f.udp_close_calls++;
}

static int signer(void *ctx, const uint8_t digest[32], uint8_t signature[64])
{
    assert(ctx == &f && digest && signature);
    f.signer_calls++;
    for (unsigned i = 0; i < 64; i++) signature[i] = (uint8_t)(i + 1);
    return 1;
}

static int bluetooth_get(void *ctx, struct jr_oem407_bluetooth *out)
{
    assert(ctx == &f && out);
    f.bluetooth_get_calls++;
    if (!f.bluetooth_get_result) return 0;
    out->enabled = f.bt.enabled;
    out->connected = f.bt.connected;
    out->profile = f.bt.profile;
    return 1;
}

static int bluetooth_set(void *ctx, const struct jr_oem407_bluetooth *in)
{
    assert(ctx == &f && in);
    f.bluetooth_set_calls++;
    if (!f.bluetooth_set_result) return 0;
    f.bt.enabled = in->enabled;
    f.bt.connected = in->connected;
    f.bt.profile = in->profile;
    record(&f, 2);
    return 1;
}

static int rear_camera_get(void *ctx, int *active)
{
    assert(ctx == &f && active);
    f.rear_get_calls++;
    if (!f.rear_get_result) return 0;
    *active = f.rear;
    return 1;
}

static int rear_camera_set(void *ctx, int active)
{
    assert(ctx == &f);
    f.rear_set_calls++;
    if (!f.rear_set_result) return 0;
    f.rear = active ? 1 : 0;
    record(&f, 1);
    return 1;
}

static int audio_route_oem(void *ctx)
{
    assert(ctx == &f);
    f.audio_route_calls++;
    f.audio_route_seen_muted = f.pcm_muted;
    f.audio_route_seen_pcm_closed = f.pcm_close_calls;
    f.audio_route_seen_bt_sets = f.bluetooth_set_calls;
    return f.audio_route_result ? 1 : 0;
}

static uint32_t oem_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.oem_time_calls++;
    return f.oem_now;
}

static int button_read(void *ctx)
{
    assert(ctx == &f);
    f.button_read_calls++;
    if (f.button_error) return -1;
    return f.button_raw;
}

static int volume_keys_read(void *ctx)
{
    assert(ctx == &f);
    f.volume_read_calls++;
    if (f.volume_read_error) return -1;
    return f.volume_mask;
}

static int install_boot_info_cb(void *ctx,
                                struct jr_assembly407_install_boot_info *out)
{
    assert(ctx == &f && out);
    f.install_boot_calls++;
    if (!f.install_boot_result) return 0;
    *out = f.install_boot;
    return 1;
}

static int install_action_cb(void *ctx, int action)
{
    assert(ctx == &f);
    f.install_action_calls++;
    f.install_action_last = action;
    return f.install_action_result;
}

static int settings_read(void *ctx, uint8_t *buf, size_t cap, size_t *length)
{
    assert(ctx == &f && buf && length && cap >= JR_SETTINGS407_BLOB_SIZE);
    f.settings_read_calls++;
    if (f.settings_read_fail) return 0;
    if (!f.settings_present) {
        *length = 0;
        return 1;
    }
    size_t copy = f.settings_length < cap ? f.settings_length : cap;
    memcpy(buf, f.settings_data, copy);
    *length = f.settings_length;
    return 1;
}

static int settings_write(void *ctx, const uint8_t *buf, size_t length)
{
    assert(ctx == &f && buf && length == JR_SETTINGS407_BLOB_SIZE);
    f.settings_write_calls++;
    if (f.settings_write_fail) return 0;
    memcpy(f.settings_data, buf, length);
    f.settings_length = length;
    f.settings_present = 1;
    return 1;
}

static void screen_clear(void *ctx, uint32_t color)
{
    assert(ctx == &f);
    f.screen_clear_calls++;
    if (color == JR_DISPLAYTESTSCREEN407_RED) f.dt_red_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_GREEN) f.dt_green_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_BLUE) f.dt_blue_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_WHITE) f.dt_white_clears++;
    else if (color == JR_DISPLAYTESTSCREEN407_BLACK) f.dt_black_clears++;
}

static void screen_fill(void *ctx, int x, int y, int w, int h, uint32_t color)
{
    assert(ctx == &f && w > 0 && h > 0);
    (void)x;
    (void)y;
    f.screen_fill_calls++;
    if (color == JR_CALIBRATION407_ORANGE) f.screen_orange_fills++;
}

static void screen_line(void *ctx, int x1, int y1, int x2, int y2,
                        int thickness, uint32_t color)
{
    assert(ctx == &f && thickness > 0);
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    f.screen_line_calls++;
    if (color == JR_CALIBRATION407_GREEN) f.screen_green_lines++;
}

static void screen_circle(void *ctx, int cx, int cy, int radius, int thickness,
                          int filled, uint32_t color)
{
    assert(ctx == &f && radius > 0);
    (void)cx;
    (void)cy;
    (void)thickness;
    f.screen_circle_calls++;
    if (filled && color == JR_CALIBRATION407_ORANGE)
        f.screen_orange_fills++;
    if (filled && color == JR_USBDIAGSCREEN407_GREEN)
        f.ud_green_circles++;
    else if (filled && color == JR_USBDIAGSCREEN407_RED)
        f.ud_red_circles++;
    else if (filled && color == JR_USBDIAGSCREEN407_YELLOW)
        f.ud_yellow_circles++;
}

static void screen_text(void *ctx, int x, int y, const char *text,
                        uint32_t color, int scale)
{
    assert(ctx == &f && text && scale >= 1 && x >= 0 && y >= 0);
    f.screen_text_calls++;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "TOUCH CALIBRATION")) f.screen_header_seen = 1;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "TOUCH EACH TARGET")) f.screen_hint_seen = 1;
    if (color == JR_CALIBRATION407_WHITE &&
        !strcmp(text, "CALIBRATION SAVED")) f.screen_success_seen = 1;
    if (!strcmp(text, "Hardware Self-Test")) f.selftest_header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.selftest_exit_seen = 1;
    if (!strcmp(text, "RE-RUN")) f.selftest_rerun_seen = 1;
    if (!strcmp(text, "OVERALL: PASS")) f.selftest_pass_seen = 1;
    if (!strcmp(text, "OVERALL: FAIL")) f.selftest_fail_seen = 1;
    if (!strcmp(text, "OVERALL: UNKNOWN")) f.selftest_unknown_seen = 1;
    if (!strcmp(text, "SETTINGS BACKUP")) f.selftest_backup_seen = 1;
    if (!strcmp(text, "Settings Backup")) f.bs_header_seen = 1;
    if (!strcmp(text, "LAST BACKUP")) f.bs_last_seen = 1;
    if (!strcmp(text, "NO BACKUP YET")) f.bs_no_backup_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.bs_unconfigured_seen = 1;
    if (!strcmp(text, "STATUS UNAVAILABLE")) f.bs_unavailable_seen = 1;
    if (!strcmp(text, "BACKUP NOW")) f.bs_backup_button_seen = 1;
    if (!strcmp(text, "RESTORE")) f.bs_restore_button_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.bs_exit_seen = 1;
    if (!strncmp(text, "TIME: ", 6) && strcmp(text, "TIME: --") != 0)
        f.bs_time_seen = 1;
    if (!strcmp(text, "PATH: settings.bak")) f.bs_path_seen = 1;
    if (!strcmp(text, "ok")) f.bs_ok_seen = 1;
    if (!strcmp(text, "usb-file-error")) f.bs_error_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM BACKUP"))
        f.bs_confirm_backup_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESTORE"))
        f.bs_confirm_restore_seen = 1;
    if (!strcmp(text, "BACKUP OK")) f.bs_backup_ok_seen = 1;
    if (!strcmp(text, "BACKUP FAILED")) f.bs_backup_fail_seen = 1;
    if (!strcmp(text, "RESTORE OK")) f.bs_restore_ok_seen = 1;
    if (!strcmp(text, "RESTORE FAILED")) f.bs_restore_fail_seen = 1;
    if (!strcmp(text, "READY")) f.bs_ready_seen = 1;
    if (!strcmp(text, "FACTORY RESET")) f.bs_reset_button_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESET"))
        f.bs_confirm_reset_seen = 1;
    if (!strcmp(text, "RESET OK")) f.bs_reset_ok_seen = 1;
    if (!strcmp(text, "RESET FAILED")) f.bs_reset_fail_seen = 1;
    if (!strcmp(text, "Event Log")) f.es_header_seen = 1;
    if (!strcmp(text, "RECORDS: 9")) f.es_records_seen = 1;
    if (!strcmp(text, "HEALTHY")) f.es_healthy_seen = 1;
    if (!strcmp(text, "EVENT LOG UNAVAILABLE")) f.es_unavailable_seen = 1;
    if (!strcmp(text, "PREV")) f.es_prev_seen = 1;
    if (!strcmp(text, "NEXT")) f.es_next_seen = 1;
    if (!strcmp(text, "#9 LOG EXPORT OK x1")) f.es_export_row_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.es_exit_seen = 1;
    if (!strcmp(text, "NO EVENTS LOGGED")) f.es_no_events_seen = 1;
    if (!strcmp(text, "CLEAR")) f.es_clear_seen = 1;
    if (!strcmp(text, "CONFIRM")) f.es_confirm_seen = 1;
    if (!strcmp(text, "CLEAR FAILED")) f.es_clear_failed_seen = 1;
    if (!strcmp(text, "Device Status")) f.ss_header_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.ss_exit_seen = 1;
    if (!strcmp(text, "REFRESH")) f.ss_refresh_seen = 1;
    if (!strcmp(text, "OVERALL: OK")) f.ss_overall_ok_seen = 1;
    if (!strcmp(text, "OVERALL: WARNING")) f.ss_overall_warning_seen = 1;
    if (!strcmp(text, "OVERALL: ERROR")) f.ss_overall_error_seen = 1;
    if (!strcmp(text, "OVERALL: UNKNOWN")) f.ss_overall_unknown_seen = 1;
    if (!strncmp(text, "UPDATED: ", 9) && strcmp(text, "UPDATED: --") != 0)
        f.ss_updated_seen = 1;
    if (!strcmp(text, "BOOT/RESTORE")) f.ss_boot_seen = 1;
    if (!strcmp(text, "SETTINGS BACKUP")) f.ss_backup_seen = 1;
    if (!strcmp(text, "EVENT LOG")) f.ss_eventlog_seen = 1;
    if (!strcmp(text, "DISPLAY/AUDIO")) f.ss_display_seen = 1;
    if (!strcmp(text, "FRONT/USB")) f.ss_front_seen = 1;
    if (!strcmp(text, "USB DASHBOARD")) f.ss_dashboard_seen = 1;
    if (!strcmp(text, "TRANSITION EXPORT")) f.ss_transition_seen = 1;
    if (!strcmp(text, "ok route error T=2000ms exp=1 err=0 sup=0 "
                      "settings.bak.usbtransitions"))
        f.ss_transition_ok_seen = 1;
    if (!strcmp(text, "usb-file-error route error T=2000ms exp=0 err=1 "
                      "sup=0 settings.bak.usbtransitions"))
        f.ss_transition_error_seen = 1;
    if (!strcmp(text, "ok route error T=2000ms exp=1 err=0 sup=1 "
                      "settings.bak.usbtransitions"))
        f.ss_transition_suppressed_seen = 1;
    if (!strcmp(text, "ok route error T=12000ms exp=1 err=1 sup=0 "
                      "settings.bak.usbtransitions"))
        f.ss_transition_retry_seen = 1;
    if (!strcmp(text, "auto-export disabled"))
        f.ss_transition_disabled_seen = 1;
    if (!strcmp(text, "export not configured"))
        f.ss_transition_unconfigured_seen = 1;
    if (!strcmp(text, "route ok, ready")) f.ss_dashboard_route_ok_seen = 1;
    if (!strcmp(text, "route error")) f.ss_dashboard_route_error_seen = 1;
    if (!strcmp(text, "dashboard unavailable"))
        f.ss_dashboard_unavailable_seen = 1;
    if (!strcmp(text, "r8 callback missing"))
        f.ss_dashboard_callback_seen = 1;
    if (!strcmp(text, "generation mismatch"))
        f.ss_dashboard_generation_seen = 1;
    if (!strcmp(text, "2 records")) f.ss_records2_seen = 1;
    if (!strcmp(text, "3 records")) f.ss_records3_seen = 1;
    if (!strcmp(text, "4 records")) f.ss_records4_seen = 1;
    if (!strcmp(text, "ready")) f.ss_ready_seen = 1;
    if (!strcmp(text, "no phone")) f.ss_no_phone_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) {
        f.ss_export_seen = 1;
        f.ud_export_seen = 1;
    }
    if (!strcmp(text, "REPORT SAVED")) {
        f.ss_report_saved_seen = 1;
        f.selftest_report_saved_seen = 1;
        f.ud_report_saved_seen = 1;
    }
    if (!strcmp(text, "EXPORT FAILED")) {
        f.ss_export_failed_seen = 1;
        f.ud_export_failed_seen = 1;
    }
    if (!strcmp(text, "SAVE REPORT")) f.selftest_save_seen = 1;
    if (!strcmp(text, "SAVE FAILED")) f.selftest_save_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) {
        f.ss_unconfigured_seen = 1;
        f.selftest_unconfigured_seen = 1;
        f.ud_unconfigured_seen = 1;
    }
    if (!strcmp(text, "USB Port Diagnostics")) f.ud_header_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.ud_dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.ud_front_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.ud_exit_seen = 1;
    if (!strcmp(text, "REFRESH")) f.ud_refresh_seen = 1;
    if (!strcmp(text, "LAST CHECK: T=1000ms") ||
        !strcmp(text, "LAST CHECK: T=2000ms")) f.ud_time_seen = 1;
    if (!strcmp(text, "LAST CHECK: --")) f.ud_time_none_seen = 1;
    if (!strcmp(text, "PORT0: OK")) f.ud_route_ok_seen = 1;
    if (!strcmp(text, "PORT0: ERROR")) f.ud_route_error_seen = 1;
    if (!strcmp(text, "PORT0: UNAVAILABLE")) f.ud_route_unavail_seen = 1;
    if (!strcmp(text, "GEN: 11")) f.ud_gen_seen = 1;
    if (!strcmp(text, "GEN: --")) f.ud_gen_none_seen = 1;
    if (!strcmp(text, "READY: YES CFG=0x0440"))
        f.ud_ready_yes_seen = 1;
    if (!strcmp(text, "READY: NO CFG=0x0440"))
        f.ud_ready_no_seen = 1;
    if (!strcmp(text, "READY: --")) f.ud_ready_none_seen = 1;
    if (!strcmp(text, "GUARD: HEALTHY")) f.ud_guard_healthy_seen = 1;
    if (!strcmp(text, "GUARD: UNAVAILABLE"))
        f.ud_guard_unavail_seen = 1;
    if (!strcmp(text, "COUNTERS: ERR=0 RST=0 FLT=0"))
        f.ud_counters_zero_seen = 1;
    if (!strcmp(text, "COUNTERS: --")) f.ud_counters_none_seen = 1;
    if (!strcmp(text, "LAST ERR: none")) f.ud_lasterr_none_seen = 1;
    if (!strcmp(text, "LAST ERR: route error"))
        f.ud_lasterr_route_seen = 1;
    if (!strcmp(text, "LAST ERR: dashboard unavailable"))
        f.ud_lasterr_dash_unavail_seen = 1;
    if (!strcmp(text, "LAST ERR: front unavailable"))
        f.ud_lasterr_front_unavail_seen = 1;
    if (!strcmp(text, "LAST ERR: r8 callback missing"))
        f.ud_lasterr_callback_seen = 1;
    if (!strcmp(text, "Display & Touch Test")) f.dt_header_seen = 1;
    if (!strcmp(text, "LAST TOUCH")) f.dt_last_touch_seen = 1;
    if (!strcmp(text, "NO TOUCH YET")) f.dt_no_touch_seen = 1;
    if (!strcmp(text, "TOUCHES: 0")) f.dt_touches_zero_seen = 1;
    if (!strcmp(text, "TOUCHES: 1")) f.dt_touches_one_seen = 1;
    if (!strcmp(text, "X: 120 Y: 90")) f.dt_coord_seen = 1;
    if (!strcmp(text, "NEXT COLOR")) f.dt_next_color_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.dt_exit_seen = 1;
    if (!strcmp(text, "SAVE REPORT")) f.dt_save_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.dt_report_saved_seen = 1;
    if (!strcmp(text, "SAVE FAILED")) f.dt_save_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.dt_unconfigured_seen = 1;
    if (!strcmp(text, "USB Port Monitor")) f.um_header_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.um_dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.um_front_seen = 1;
    if (!strcmp(text, "REFRESH")) f.um_refresh_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.um_exit_seen = 1;
    if (!strcmp(text, "MONITOR ACTIVE")) f.um_active_seen = 1;
    if (!strcmp(text, "MONITOR DISABLED")) f.um_disabled_seen = 1;
    if (!strcmp(text, "MONITOR UNAVAILABLE")) f.um_unavailable_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.um_log_unavail_seen = 1;
    if (!strcmp(text, "NO RECENT TRANSITIONS")) f.um_no_events_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING"))
        f.um_touch_missing_seen = 1;
    if (!strcmp(text, "LAST: ok")) f.um_last_ok_seen = 1;
    if (!strcmp(text, "LAST: route error"))
        f.um_last_route_error_seen = 1;
    if (!strcmp(text, "LAST: disabled")) f.um_last_disabled_seen = 1;
    if (!strcmp(text, "TIME: 2000ms")) f.um_time_2000_seen = 1;
    if (!strcmp(text, "TIME: 1000ms")) f.um_time_1000_seen = 1;
    if (!strcmp(text, "PROBES: 2")) f.um_probes2_seen = 1;
    if (!strcmp(text, "PROBES: 3")) f.um_probes3_seen = 1;
    if (!strcmp(text, "TRANS: 1")) f.um_trans1_seen = 1;
    if (!strcmp(text, "TRANS: 2")) f.um_trans2_seen = 1;
    if (!strcmp(text, "ERRORS: 0")) f.um_errors0_seen = 1;
    if (!strcmp(text, "ERRORS: 1")) f.um_errors1_seen = 1;
    if (!strcmp(text, "RECENT TRANSITIONS")) f.um_recent_seen = 1;
    if (!strcmp(text, "FRONT: route error T=2000ms"))
        f.um_event_front_err_seen = 1;
    if (!strcmp(text, "DASHBOARD: route error T=3000ms"))
        f.um_event_dash_err_seen = 1;
    if (!strcmp(text, "FRONT: ok T=1000ms"))
        f.um_event_front_ok_seen = 1;
    if (!strcmp(text, "DASHBOARD: ok T=1000ms"))
        f.um_event_dash_ok_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.um_export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.um_report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.um_export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.um_unconfigured_seen = 1;
    if (!strcmp(text, "RESET")) f.um_reset_label_seen = 1;
    if (!strcmp(text, "TAP AGAIN TO CONFIRM RESET"))
        f.um_confirm_reset_seen = 1;
    if (!strcmp(text, "COUNTERS RESET")) f.um_counters_reset_seen = 1;
    if (!strcmp(text, "RESET FAILED")) f.um_reset_failed_seen = 1;
    if (!strcmp(text, "RESET UNAVAILABLE")) f.um_reset_unavailable_seen = 1;
    if (!strcmp(text, "PROBES: 1")) f.um_probes1_seen = 1;
    if (!strcmp(text, "TRANS: 0")) f.um_trans0_seen = 1;
    if (!strcmp(text, "FLAP: 3 T=4000ms")) f.um_flap_warn_seen = 1;
    if (!strcmp(text, "FLAP: --")) f.um_flap_clear_seen = 1;
    if (!strcmp(text, "USB Port Transitions")) f.ut_header_seen = 1;
    if (!strcmp(text, "PREV")) f.ut_prev_seen = 1;
    if (!strcmp(text, "FILTER")) f.ut_filter_seen = 1;
    if (!strcmp(text, "NEXT")) f.ut_next_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.ut_exit_seen = 1;
    if (!strcmp(text, "FILTER: ALL")) f.ut_filter_all_seen = 1;
    if (!strcmp(text, "FILTER: DASHBOARD")) f.ut_filter_dash_seen = 1;
    if (!strcmp(text, "FILTER: FRONT")) f.ut_filter_front_seen = 1;
    if (strstr(text, "DASHBOARD route error"))
        f.ut_dash_err_row_seen = 1;
    if (strstr(text, "DASHBOARD ok")) f.ut_dash_row_seen = 1;
    if (strstr(text, "FRONT ok")) f.ut_front_row_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.ut_log_unavail_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING"))
        f.ut_touch_missing_seen = 1;
    if (!strcmp(text, "NO PORT TRANSITIONS"))
        f.ut_no_transitions_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.ut_log_corrupt_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.ut_export_label_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.ut_report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.ut_export_failed_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.ut_unconfigured_seen = 1;
    if (!strcmp(text, "CLEAR")) f.ut_clear_seen = 1;
    if (!strcmp(text, "CONFIRM")) f.ut_confirm_seen = 1;
    if (!strcmp(text, "CLEAR FAILED")) f.ut_clear_failed_seen = 1;
    if (!strcmp(text, "DASHBOARD: -- EV, -- ERR, LAST --"))
        f.ut_stats_unavail_seen = 1;
    if (!strcmp(text, "DASHBOARD: 0 EV, 0 ERR, LAST --"))
        f.ut_stats_zero_seen = 1;
    if (!strcmp(text, "USB Port Alerts")) f.ua_header_seen = 1;
    if (!strcmp(text, "REFRESH")) f.ua_refresh_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.ua_exit_seen = 1;
    if (!strcmp(text, "DASHBOARD (SLOT 0)")) f.ua_dash_seen = 1;
    if (!strcmp(text, "FRONT (SLOT 1)")) f.ua_front_seen = 1;
    if (!strcmp(text, "ALERTS ACTIVE")) f.ua_active_seen = 1;
    if (!strcmp(text, "NO ACTIVE ALERTS")) f.ua_clear_seen = 1;
    if (!strcmp(text, "MONITOR DISABLED")) f.ua_disabled_seen = 1;
    if (!strcmp(text, "MONITOR UNAVAILABLE")) f.ua_unavail_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING"))
        f.ua_touch_missing_seen = 1;
    if (!strcmp(text, "LOG UNAVAILABLE")) f.ua_log_unavail_seen = 1;
    if (!strcmp(text, "LOG CORRUPT")) f.ua_log_corrupt_seen = 1;
    if (!strcmp(text, "NO RECENT ALERTS")) f.ua_no_alerts_seen = 1;
    if (!strcmp(text, "RECENT ALERTS")) f.ua_recent_seen = 1;
    if (!strcmp(text, "ACTIVE ALERTS: 1")) f.ua_count1_seen = 1;
    if (!strcmp(text, "ACTIVE ALERTS: 0")) f.ua_count0_seen = 1;
    if (!strcmp(text, "EXPORT DISABLED")) f.ua_export_disabled_seen = 1;
    if (!strcmp(text, "NO EXPORT YET")) f.ua_no_export_seen = 1;
    if (!strcmp(text, "LAST EXPORT: ok T=2000ms"))
        f.ua_export_ok_seen = 1;
    if (!strcmp(text, "LAST EXPORT: usb-file-error T=2000ms"))
        f.ua_export_err_seen = 1;
    if (!strcmp(text, "EXPORT: usb-file-error T=2000ms"))
        f.ua_port_export_err_seen = 1;
    if (!strcmp(text, "TRIGGER: io error")) f.ua_trigger_io_seen = 1;
    if (!strcmp(text, "STATE: route error")) f.ua_state_err_seen = 1;
    if (!strcmp(text, "STATE: ok")) f.ua_state_ok_seen = 1;
    if (!strcmp(text, "ALERT: io error")) f.ua_alert_io_seen = 1;
    if (!strcmp(text, "ALERT: --")) f.ua_alert_none_seen = 1;
    if (!strcmp(text, "FLAP: 3 T=4000ms")) f.ua_flap_seen = 1;
    if (!strcmp(text, "EXPORT: --")) f.ua_port_export_none_seen = 1;
    if (!strcmp(text, "CHECK: 3000ms")) f.ua_check_3000_seen = 1;
    if (strstr(text, "FRONT: route error")) f.ua_event_seen = 1;
    if (!strcmp(text, "Install & Recovery")) f.ir_header_seen = 1;
    if (!strcmp(text, "VERIFY PACKAGE")) f.ir_verify_seen = 1;
    if (!strcmp(text, "INSTALL")) f.ir_install_seen = 1;
    if (!strcmp(text, "RESTORE STOCK")) f.ir_restore_seen = 1;
    if (!strcmp(text, "CONFIRM INSTALL"))
        f.ir_confirm_install_seen = 1;
    if (!strcmp(text, "CONFIRM RESTORE"))
        f.ir_confirm_restore_seen = 1;
    if (!strcmp(text, "OEM KEY: EXIT")) f.ir_exit_seen = 1;
    if (!strcmp(text, "REFRESH")) f.ir_refresh_seen = 1;
    if (!strcmp(text, "USB NOT CONFIGURED")) f.ir_unconfigured_seen = 1;
    if (!strcmp(text, "NO PACKAGE")) f.ir_no_package_seen = 1;
    if (!strcmp(text, "ACTION UNAVAILABLE"))
        f.ir_action_unavail_seen = 1;
    if (!strcmp(text, "TOUCH CALLBACK MISSING"))
        f.ir_touch_missing_seen = 1;
    if (!strcmp(text, "FILE VERIFIED")) f.ir_ready_seen = 1;
    if (!strcmp(text, "STATE CHANGED")) f.ir_state_changed_seen = 1;
    if (!strcmp(text, "BOOT: trial slot=1")) f.ir_boot_trial_seen = 1;
    if (strstr(text, "TRIAL: 1/3")) f.ir_trial_seen = 1;
    if (strstr(text, "LAST OP: init: ok")) f.ir_last_op_seen = 1;
    if (!strcmp(text, "CHECK FAILED")) f.ir_check_failed_seen = 1;
    if (!strcmp(text, "ACTION FAILED")) f.ir_action_failed_seen = 1;
    if (!strcmp(text, "EXPORT REPORT")) f.ir_export_seen = 1;
    if (!strcmp(text, "REPORT SAVED")) f.ir_report_saved_seen = 1;
    if (!strcmp(text, "EXPORT FAILED")) f.ir_export_failed_seen = 1;
    if (!strcmp(text, "EXPORT UNAVAILABLE"))
        f.ir_export_unavailable_seen = 1;
}

static int screen_present(void *ctx)
{
    assert(ctx == &f);
    f.screen_present_calls++;
    return 1;
}

static int backup_path_kind(const char *path)
{
    assert(path && (!strcmp(path, "settings.bak") ||
                    !strcmp(path, "settings.bak.prev") ||
                    !strcmp(path, "settings.bak.log") ||
                    !strcmp(path, "settings.bak.status") ||
                    !strcmp(path, "settings.bak.selftest") ||
                    !strcmp(path, "settings.bak.usbdiag") ||
                    !strcmp(path, "settings.bak.displaytest") ||
                    !strcmp(path, "settings.bak.usbmonitor") ||
                    !strcmp(path, "settings.bak.usbtransitions") ||
                    !strcmp(path, "settings.bak.jrm") ||
                    !strcmp(path, "settings.bak.install") ||
                    !strcmp(path, "settings.bak.diag")));
    if (!strcmp(path, "settings.bak.prev")) return 1;
    if (!strcmp(path, "settings.bak.log")) return 2;
    if (!strcmp(path, "settings.bak.status")) return 3;
    if (!strcmp(path, "settings.bak.selftest")) return 4;
    if (!strcmp(path, "settings.bak.usbdiag")) return 5;
    if (!strcmp(path, "settings.bak.diag")) return 6;
    if (!strcmp(path, "settings.bak.displaytest")) return 7;
    if (!strcmp(path, "settings.bak.usbmonitor")) return 8;
    if (!strcmp(path, "settings.bak.usbtransitions")) return 9;
    if (!strcmp(path, "settings.bak.jrm")) return 10;
    if (!strcmp(path, "settings.bak.install")) return 11;
    return 0;
}

static int backup_open_write(void *ctx, const char *path)
{
    assert(ctx == &f && path);
    int kind = backup_path_kind(path);
    f.backup_writing_prev = kind == 1;
    f.backup_writing_log = kind == 2;
    f.backup_writing_status = kind == 3;
    f.backup_writing_selftest = kind == 4;
    f.backup_writing_usbdiag = kind == 5;
    f.backup_writing_diag = kind == 6;
    f.backup_writing_displaytest = kind == 7;
    f.backup_writing_usbmonitor = kind == 8;
    f.backup_writing_transition = kind == 9;
    f.backup_writing_install_report = kind == 11;
    if (kind == 11) {
        f.backup_install_report_open_write_calls++;
        if (f.backup_install_report_open_write_fail) return 0;
        f.backup_install_report_length = 0;
        f.backup_install_report_present = 0;
        return 1;
    }
    if (kind == 9) {
        f.backup_transition_open_write_calls++;
        if (f.backup_transition_open_write_fail) return 0;
        f.backup_transition_length = 0;
        f.backup_transition_present = 0;
        return 1;
    }
    if (kind == 8) {
        f.backup_usbmonitor_open_write_calls++;
        if (f.backup_usbmonitor_open_write_fail) return 0;
        f.backup_usbmonitor_length = 0;
        f.backup_usbmonitor_present = 0;
        return 1;
    }
    if (kind == 7) {
        f.backup_displaytest_open_write_calls++;
        if (f.backup_displaytest_open_write_fail) return 0;
        f.backup_displaytest_length = 0;
        f.backup_displaytest_present = 0;
        return 1;
    }
    if (kind == 6) {
        f.backup_diag_open_write_calls++;
        if (f.backup_diag_open_write_fail) return 0;
        f.backup_diag_length = 0;
        f.backup_diag_present = 0;
        return 1;
    }
    if (kind == 5) {
        f.backup_usbdiag_open_write_calls++;
        if (f.backup_usbdiag_open_write_fail) return 0;
        f.backup_usbdiag_length = 0;
        f.backup_usbdiag_present = 0;
        return 1;
    }
    if (kind == 4) {
        f.backup_selftest_open_write_calls++;
        if (f.backup_selftest_open_write_fail) return 0;
        f.backup_selftest_length = 0;
        f.backup_selftest_present = 0;
        return 1;
    }
    if (kind == 3) {
        f.backup_status_open_write_calls++;
        if (f.backup_status_open_write_fail) return 0;
        f.backup_status_length = 0;
        f.backup_status_present = 0;
        return 1;
    }
    if (kind == 2) {
        f.backup_log_open_write_calls++;
        if (f.backup_log_open_write_fail) return 0;
        f.backup_log_length = 0;
        f.backup_log_present = 0;
        return 1;
    }
    if (kind == 1) {
        f.backup_prev_open_write_calls++;
        if (f.backup_prev_open_write_fail) return 0;
        f.backup_prev_length = 0;
        f.backup_prev_present = 0;
        return 1;
    }
    f.backup_open_write_calls++;
    record(&f, 9);
    if (f.backup_open_write_fail) return 0;
    f.backup_length = 0;
    f.backup_present = 0;
    return 1;
}

static int backup_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data);
    if (f.backup_writing_install_report) {
        f.backup_install_report_write_calls++;
        if (f.backup_install_report_write_fail) return 0;
        assert(length <= sizeof f.backup_install_report_data);
        memcpy(f.backup_install_report_data, data, length);
        f.backup_install_report_length = length;
        f.backup_install_report_present = 1;
        return 1;
    }
    if (f.backup_writing_transition) {
        f.backup_transition_write_calls++;
        if (f.backup_transition_write_fail) return 0;
        assert(length <= sizeof f.backup_transition_data);
        memcpy(f.backup_transition_data, data, length);
        f.backup_transition_length = length;
        f.backup_transition_present = 1;
        return 1;
    }
    if (f.backup_writing_usbmonitor) {
        f.backup_usbmonitor_write_calls++;
        if (f.backup_usbmonitor_write_fail) return 0;
        assert(length <= sizeof f.backup_usbmonitor_data);
        memcpy(f.backup_usbmonitor_data, data, length);
        f.backup_usbmonitor_length = length;
        f.backup_usbmonitor_present = 1;
        return 1;
    }
    if (f.backup_writing_displaytest) {
        f.backup_displaytest_write_calls++;
        if (f.backup_displaytest_write_fail) return 0;
        assert(length <= sizeof f.backup_displaytest_data);
        memcpy(f.backup_displaytest_data, data, length);
        f.backup_displaytest_length = length;
        f.backup_displaytest_present = 1;
        return 1;
    }
    if (f.backup_writing_diag) {
        f.backup_diag_write_calls++;
        if (f.backup_diag_write_fail) return 0;
        assert(length <= sizeof f.backup_diag_data);
        memcpy(f.backup_diag_data, data, length);
        f.backup_diag_length = length;
        f.backup_diag_present = 1;
        return 1;
    }
    if (f.backup_writing_usbdiag) {
        f.backup_usbdiag_write_calls++;
        if (f.backup_usbdiag_write_fail) return 0;
        assert(length <= sizeof f.backup_usbdiag_data);
        memcpy(f.backup_usbdiag_data, data, length);
        f.backup_usbdiag_length = length;
        f.backup_usbdiag_present = 1;
        return 1;
    }
    if (f.backup_writing_selftest) {
        f.backup_selftest_write_calls++;
        if (f.backup_selftest_write_fail) return 0;
        assert(length <= sizeof f.backup_selftest_data);
        memcpy(f.backup_selftest_data, data, length);
        f.backup_selftest_length = length;
        f.backup_selftest_present = 1;
        return 1;
    }
    if (f.backup_writing_status) {
        f.backup_status_write_calls++;
        if (f.backup_status_write_fail) return 0;
        assert(length <= sizeof f.backup_status_data);
        memcpy(f.backup_status_data, data, length);
        f.backup_status_length = length;
        f.backup_status_present = 1;
        return 1;
    }
    if (f.backup_writing_log) {
        f.backup_log_write_calls++;
        if (f.backup_log_write_fail) return 0;
        assert(length <= sizeof f.backup_log_data);
        memcpy(f.backup_log_data, data, length);
        f.backup_log_length = length;
        f.backup_log_present = 1;
        return 1;
    }
    assert(length <= sizeof f.backup_data);
    if (f.backup_writing_prev) {
        f.backup_prev_write_calls++;
        if (f.backup_prev_write_fail) return 0;
        memcpy(f.backup_prev_data, data, length);
        f.backup_prev_length = length;
        f.backup_prev_present = 1;
        return 1;
    }
    f.backup_write_calls++;
    if (f.backup_write_fail) return 0;
    memcpy(f.backup_data, data, length);
    f.backup_length = length;
    f.backup_present = 1;
    return 1;
}

static void backup_close_write(void *ctx)
{
    assert(ctx == &f);
    if (f.backup_writing_install_report)
        f.backup_install_report_close_write_calls++;
    else if (f.backup_writing_transition) f.backup_transition_close_write_calls++;
    else if (f.backup_writing_usbmonitor) f.backup_usbmonitor_close_write_calls++;
    else if (f.backup_writing_displaytest) f.backup_displaytest_close_write_calls++;
    else if (f.backup_writing_diag) f.backup_diag_close_write_calls++;
    else if (f.backup_writing_usbdiag) f.backup_usbdiag_close_write_calls++;
    else if (f.backup_writing_selftest) f.backup_selftest_close_write_calls++;
    else if (f.backup_writing_status) f.backup_status_close_write_calls++;
    else if (f.backup_writing_log) f.backup_log_close_write_calls++;
    else if (f.backup_writing_prev) f.backup_prev_close_write_calls++;
    else f.backup_close_write_calls++;
}

static int backup_open_read(void *ctx, const char *path, size_t *size)
{
    assert(ctx == &f && path && size);
    int kind = backup_path_kind(path);
    f.backup_reading_prev = kind == 1;
    f.backup_reading_log = kind == 2;
    f.backup_reading_transition = kind == 9;
    f.backup_reading_install = kind == 10;
    if (kind == 10) {
        f.backup_install_open_read_calls++;
        if (f.backup_install_open_read_fail ||
            !f.backup_install_present)
            return 0;
        f.backup_install_read_pos = 0;
        *size = f.backup_install_length;
        return 1;
    }
    if (kind == 9) {
        f.backup_transition_open_read_calls++;
        if (f.backup_transition_open_read_fail ||
            !f.backup_transition_present)
            return 0;
        f.backup_transition_read_pos = 0;
        *size = f.backup_transition_length;
        return 1;
    }
    if (kind == 2) {
        f.backup_log_open_read_calls++;
        if (f.backup_log_open_read_fail || !f.backup_log_present)
            return 0;
        f.backup_log_read_pos = 0;
        *size = f.backup_log_length;
        return 1;
    }
    if (kind == 1) {
        f.backup_prev_open_read_calls++;
        if (f.backup_prev_open_read_fail || !f.backup_prev_present)
            return 0;
        f.backup_prev_read_pos = 0;
        *size = f.backup_prev_length;
        return 1;
    }
    f.backup_open_read_calls++;
    if (f.backup_open_read_fail || !f.backup_present) return 0;
    f.backup_read_pos = 0;
    *size = f.backup_length;
    return 1;
}

static int backup_read(void *ctx, uint8_t *buffer, size_t cap, size_t *length)
{
    assert(ctx == &f && buffer && length && cap > 0);
    if (f.backup_reading_install) {
        f.backup_install_read_calls++;
        if (f.backup_install_read_fail) return 0;
        if (f.backup_install_read_pos >= f.backup_install_length) {
            *length = 0;
            return 1;
        }
        size_t remaining = f.backup_install_length -
            f.backup_install_read_pos;
        size_t take = remaining < cap ? remaining : cap;
        memcpy(buffer,
               f.backup_install_data + f.backup_install_read_pos,
               take);
        f.backup_install_read_pos += take;
        *length = take;
        return 1;
    }
    if (f.backup_reading_transition) {
        f.backup_transition_read_calls++;
        if (f.backup_transition_read_fail) return 0;
        if (f.backup_transition_read_pos >= f.backup_transition_length) {
            *length = 0;
            return 1;
        }
        size_t remaining = f.backup_transition_length -
            f.backup_transition_read_pos;
        size_t take = remaining < cap ? remaining : cap;
        memcpy(buffer,
               f.backup_transition_data + f.backup_transition_read_pos,
               take);
        f.backup_transition_read_pos += take;
        *length = take;
        return 1;
    }
    if (f.backup_reading_log) {
        f.backup_log_read_calls++;
        if (f.backup_log_read_fail) return 0;
        if (f.backup_log_read_pos >= f.backup_log_length) {
            *length = 0;
            return 1;
        }
        size_t remaining = f.backup_log_length - f.backup_log_read_pos;
        size_t take = remaining < cap ? remaining : cap;
        memcpy(buffer, f.backup_log_data + f.backup_log_read_pos, take);
        f.backup_log_read_pos += take;
        *length = take;
        return 1;
    }
    if (f.backup_reading_prev) {
        f.backup_prev_read_calls++;
        if (f.backup_prev_read_fail) return 0;
        if (f.backup_prev_read_pos >= f.backup_prev_length) {
            *length = 0;
            return 1;
        }
        size_t remaining = f.backup_prev_length - f.backup_prev_read_pos;
        size_t take = remaining < cap ? remaining : cap;
        memcpy(buffer, f.backup_prev_data + f.backup_prev_read_pos, take);
        f.backup_prev_read_pos += take;
        *length = take;
        return 1;
    }
    f.backup_read_calls++;
    if (f.backup_read_fail) return 0;
    if (f.backup_read_pos >= f.backup_length) {
        *length = 0;
        return 1;
    }
    size_t remaining = f.backup_length - f.backup_read_pos;
    size_t take = remaining < cap ? remaining : cap;
    memcpy(buffer, f.backup_data + f.backup_read_pos, take);
    f.backup_read_pos += take;
    *length = take;
    return 1;
}

static void backup_close_read(void *ctx)
{
    assert(ctx == &f);
    if (f.backup_reading_install)
        f.backup_install_close_read_calls++;
    else if (f.backup_reading_transition)
        f.backup_transition_close_read_calls++;
    else if (f.backup_reading_log) f.backup_log_close_read_calls++;
    else if (f.backup_reading_prev) f.backup_prev_close_read_calls++;
    else f.backup_close_read_calls++;
}

static int thermal_read(void *ctx, int32_t *millic)
{
    assert(ctx == &f && millic);
    f.thermal_read_calls++;
    if (f.thermal_fail) return 0;
    *millic = f.thermal_temp;
    return 1;
}

static uint32_t thermal_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.thermal_time_calls++;
    return f.thermal_now;
}

static void thermal_shutdown(void *ctx)
{
    assert(ctx == &f);
    f.thermal_shutdown_calls++;
    record(&f, 10);
}

static int backlight(void *ctx, unsigned level)
{
    assert(ctx == &f);
    f.backlight_calls++;
    f.backlight_value = level;
    return 1;
}

static uint32_t display_time_ms(void *ctx)
{
    assert(ctx == &f);
    return f.display_now;
}

static uint32_t idle_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.idle_time_calls++;
    return f.idle_now;
}

static uint32_t backup_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.backup_time_calls++;
    return f.backup_now;
}

static int idle_return_stock(void *ctx)
{
    assert(ctx == &f);
    f.idle_return_stock_calls++;
    return f.idle_return_stock_result ? 1 : 0;
}

static struct jr_chain_health selftest_health_data;

static const struct jr_chain_health *selftest_health(void *ctx)
{
    assert(ctx == &f);
    return &selftest_health_data;
}

static int eventlog_read(void *ctx, uint8_t *buffer, size_t cap, size_t *len)
{
    assert(ctx == &f && buffer && len);
    f.eventlog_read_calls++;
    if (f.eventlog_read_fail) return 0;
    size_t copy = f.eventlog_length < cap ? f.eventlog_length : cap;
    if (copy) memcpy(buffer, f.eventlog_blob, copy);
    *len = f.eventlog_length;
    return 1;
}

static int eventlog_write(void *ctx, const uint8_t *data, size_t length)
{
    assert(ctx == &f && data);
    f.eventlog_write_calls++;
    if (f.eventlog_write_fail) return 0;
    if (length > sizeof f.eventlog_blob) return 0;
    memcpy(f.eventlog_blob, data, length);
    f.eventlog_length = length;
    return 1;
}

static uint32_t audio_time_ms(void *ctx)
{
    assert(ctx == &f);
    f.audio_time_calls++;
    return f.audio_now;
}

static int ambient_read(void *ctx, unsigned *level)
{
    assert(ctx == &f && level);
    f.ambient_calls++;
    if (f.ambient_fail) return 0;
    *level = f.ambient_level;
    return 1;
}

static uint32_t usb_time_ms(void *ctx)
{
    assert(ctx == &f);
    return f.usb_now;
}

static int usb_count(void *ctx, unsigned *count)
{
    assert(ctx == &f && count);
    f.usb_count_calls++;
    f.usb_now += f.usb_count_advance;
    if (!f.usb_count_result) return 0;
    *count = f.usb_count;
    return 1;
}

static int usb_ready(void *ctx)
{
    assert(ctx == &f);
    f.usb_ready_calls++;
    return f.usb_ready_result;
}

static int usb_hw_read16(void *ctx, unsigned offset, uint16_t *value)
{
    assert(ctx == &f && value);
    if (f.usb_read_fail) return -1;
    if (offset == JR_R8_BOARD_REG_CFG) {
        *value = f.usb_cfg;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        *value = f.usb_status;
        return 0;
    }
    return -1;
}

static int usb_hw_write16(void *ctx, unsigned offset, uint16_t value)
{
    assert(ctx == &f);
    f.usb_cfg_writes++;
    if (offset == JR_R8_BOARD_REG_CFG) {
        f.usb_cfg = value;
        return 0;
    }
    if (offset == JR_R8_BOARD_REG_STATUS) {
        f.usb_status = value;
        return 0;
    }
    return -1;
}

static int usb_hw_route(void *ctx, uint32_t generation)
{
    assert(ctx == &f);
    f.usb_route_calls++;
    if (f.usb_route_fail) return -1;
    if (f.usb_route_pending) return 0;
    return generation == 11 ? 1 : 0;
}

static int usb_hw_route_slot(void *ctx, unsigned slot, uint32_t generation)
{
    assert(ctx == &f && slot < 2);
    f.usb_route_calls++;
    if (f.usb_route_fail || f.usb_route_fail_slot[slot]) return -1;
    if (f.usb_route_pending || f.usb_route_pending_slot[slot]) return 0;
    return generation == 11 ? 1 : 0;
}

static void setup_usb_board_ops(uint32_t generation)
{
    f.usb_hw.slot_mask = 3;
    ops.usb_time_ms = usb_time_ms;
    ops.usb_count = usb_count;
    ops.usb_ready = usb_ready;
    ops.usb_board = &f.usb_board_dev;
    ops.usb_slot = 0;
    ops.usb_generation = generation;
    ops.usb_stall_ms = 100;
    ops.usb_retry_ms = 50;
    ops.usb_error_limit = 2;
    ops.usb_max_resets = 2;
}

static int usb_hw_ep0(void *ctx, const struct jr_descriptor_set *set,
                      jr_r8_ep0_handler handler)
{
    assert(ctx == &f && set && set->entries && set->count && handler);
    return 1;
}

static int usb_hw_pull_up(void *ctx, int enable)
{
    assert(ctx == &f);
    f.usb_pulls++;
    f.usb_pulled = enable ? 1 : 0;
    return 1;
}

static int usb_hw_drain(void *ctx)
{
    assert(ctx == &f);
    f.usb_drains++;
    return 1;
}

static int usb_hw_restore(void *ctx)
{
    assert(ctx == &f);
    f.usb_restores++;
    f.usb_cfg = JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST;
    f.usb_status = 0;
    return 1;
}

static int admit(void *ctx)
{
    assert(ctx == &f);
    return 1;
}

static int entropy_fn(void *ctx, uint8_t *out, size_t n)
{
    assert(ctx == &f && out && n);
    for (size_t i = 0; i < n; i++) out[i] = (uint8_t)(i + 1);
    return 1;
}

static void *task_create(void *ctx, const char *name, uint32_t (*fn)(void *),
                         void *arg, uint8_t prio, uint32_t stack)
{
    (void)ctx;
    (void)name;
    (void)fn;
    (void)arg;
    (void)prio;
    (void)stack;
    return NULL;
}

static int task_wait(void *ctx, void *task, uint32_t *reason, uint32_t timeout)
{
    (void)ctx;
    (void)task;
    (void)reason;
    (void)timeout;
    return 0;
}

static void task_destroy(void *ctx, void *task)
{
    (void)ctx;
    (void)task;
}

static void *task_current(void *ctx)
{
    (void)ctx;
    return NULL;
}

static void *alloc_mem(void *ctx, size_t size)
{
    (void)ctx;
    (void)size;
    return NULL;
}

static void free_mem(void *ctx, void *p)
{
    (void)ctx;
    (void)p;
}

int jr_native407_prepare(struct jr_native407 *native, j407_native_gate gate,
                         jr_native407_entropy entropy, void *ctx,
                         uint32_t tick_hz)
{
    prepare_calls++;
    assert(native && gate.admit == admit && gate.ctx == &f &&
           entropy == entropy_fn && ctx == &f && tick_hz == 1000);
    if (prepare_fail) return -1;
    return 0;
}

int jr_native407_start(struct jr_native407 *native,
                       const struct jr_boot407 *boot,
                       struct jr_front_client *front_client,
                       const struct jr_front_config *front_config)
{
    start_calls++;
    assert(native && boot && front_client == &client &&
           front_config == &front);
    assert(boot->version == 1 && boot->size == sizeof *boot);
    assert(boot->runtime && boot->runtime->version == 1 &&
           boot->runtime->size == sizeof *boot->runtime);
    assert(boot->runtime->bridge);
    boot_bridge_seen = boot->runtime->bridge;
    assert(boot->runtime->heap &&
           ((uintptr_t)boot->runtime->heap & 15u) == 0 &&
           boot->runtime->heap_size >= 4096u);
    assert(boot->runtime->runtime && boot->runtime->platform &&
           boot->runtime->io);
    assert(boot->tasks && boot->tasks->create == task_create &&
           boot->tasks->wait == task_wait && boot->tasks->current == task_current);
    assert(boot->allocator && boot->allocator->alloc == alloc_mem &&
           boot->allocator->free == free_mem);
    return start_code;
}

static int bt_is(int enabled, int connected, unsigned profile)
{
    return f.bt.enabled == enabled && f.bt.connected == connected &&
        f.bt.profile == profile;
}

static void reset_env(void)
{
    memset(&f, 0, sizeof f);
    memset(&ops, 0, sizeof ops);
    memset(&client, 0, sizeof client);
    memset(&front, 0, sizeof front);
    prepare_calls = start_calls = 0;
    prepare_fail = 0;
    start_code = 0;
    boot_bridge_seen = NULL;
    f.preflight_result = 1;
    f.open_phone_result = 1;
    f.display_allow_result = 1;
    f.decode_result = 1;
    f.pcm_open_result = 1;
    f.pcm_write_result = 1;
    f.mic_open_result = 1;
    f.mic_read_result = 1;
    f.bluetooth_get_result = 1;
    f.bluetooth_set_result = 1;
    f.rear_get_result = 1;
    f.rear_set_result = 1;
    f.bt.enabled = 1;
    f.bt.connected = 1;
    f.bt.profile = 3;
    f.rear = 1;
    f.usb_now = 1000;
    f.usb_count = 1;
    f.usb_count_result = 1;
    f.usb_ready_result = 1;
    f.usb_cfg = JR_R8_BOARD_CFG_CLOCK | JR_R8_BOARD_CFG_HOST;
    memset(&f.usb_bridge, 0, sizeof f.usb_bridge);
    memset(&f.usb_hw, 0, sizeof f.usb_hw);
    f.usb_hw.ctx = &f;
    f.usb_hw.read16 = usb_hw_read16;
    f.usb_hw.write16 = usb_hw_write16;
    f.usb_hw.port0_route = usb_hw_route;
    f.usb_hw.ep0_install = usb_hw_ep0;
    f.usb_hw.pull_up = usb_hw_pull_up;
    f.usb_hw.drain = usb_hw_drain;
    f.usb_hw.host_restore = usb_hw_restore;
    assert(jr_r8_board_init(&f.usb_board_dev, &f.usb_hw, &f.usb_bridge) == 0);

    ops.ctx = &f;
    ops.state_dir = "/tmp/jarmin-assembly";
    ops.width = 640;
    ops.height = 480;
    ops.fps = 30;
    ops.target.radio_release = JR_TARGET407_RADIO_RELEASE;
    ops.target.garmin_version = JR_TARGET407_GARMIN_VERSION;
    ops.open_phone = open_phone;
    ops.close_phone = close_phone;
    ops.preflight = preflight;
    ops.audio_config = audio_config;
    ops.audio_frame = audio_frame;
    ops.audio_reset = audio_reset;
    ops.state = state;
    ops.display_allowed = display_allowed;
    ops.display_restore = display_restore;
    ops.decode = decode;
    ops.present_rgb565 = present_rgb565;
    ops.touch_read = touch_read;
    ops.touch_x_min = 0;
    ops.touch_x_max = 1000;
    ops.touch_y_min = 0;
    ops.touch_y_max = 2000;
    ops.video_reset = video_reset;
    ops.video_flush = video_flush;
    ops.au_scratch = au_scratch;
    ops.au_scratch_size = sizeof au_scratch;
    ops.pcm_open = pcm_open;
    ops.pcm_write = pcm_write;
    ops.pcm_close = pcm_close;
    ops.mic_open = mic_open;
    ops.mic_read = mic_read;
    ops.mic_close = mic_close;
    ops.pcm_control = pcm_control;
    ops.pcm_initial_gain = 800;
    ops.pcm_big_endian = 1;
    ops.pcm_scratch = pcm_scratch;
    ops.pcm_scratch_size = sizeof pcm_scratch;
    ops.mic_rate = 48000;
    ops.mic_channels = 2;
    ops.mic_timestamp = 100;
    ops.net.ctx = &f;
    ops.net.ncm_bind = ncm_bind;
    ops.net.ncm_unbind = ncm_unbind;
    ops.net.tcp_listen = tcp_listen;
    ops.net.tcp_accept = tcp_accept;
    ops.net.tcp_read = tcp_read;
    ops.net.tcp_write = tcp_write;
    ops.net.tcp_stop = tcp_stop;
    ops.net.tcp_close = tcp_close;
    ops.net.udp_bind = udp_bind;
    ops.net.udp_recv = udp_recv;
    ops.net.udp_reply = udp_reply;
    ops.net.udp_close = udp_close;
    ops.certificate = cert_data;
    ops.certificate_length = sizeof cert_data;
    ops.signer = signer;
    ops.signer_ctx = &f;
    ops.bluetooth_get = bluetooth_get;
    ops.bluetooth_set = bluetooth_set;
    ops.rear_camera_get = rear_camera_get;
    ops.rear_camera_set = rear_camera_set;
    ops.boot.tasks.ctx = &f;
    ops.boot.tasks.create = task_create;
    ops.boot.tasks.wait = task_wait;
    ops.boot.tasks.destroy_finished = task_destroy;
    ops.boot.tasks.current = task_current;
    ops.boot.allocator.ctx = &f;
    ops.boot.allocator.alloc = alloc_mem;
    ops.boot.allocator.free = free_mem;
    for (unsigned i = 0; i < JR_BOOT407_RUNTIME_SLOTS; i++)
        ops.boot.runtime_slots[i] = 0x2000u + i * 4u;
    for (unsigned i = 0; i < JR_BOOT407_PLATFORM_SLOTS; i++)
        ops.boot.platform_slots[i] = 0x2100u + i * 4u;
    for (unsigned i = 0; i < JR_BOOT407_IO_SLOTS; i++)
        ops.boot.io_slots[i] = 0x2200u + i * 4u;
    ops.boot.gate.admit = admit;
    ops.boot.gate.ctx = &f;
    ops.boot.entropy = entropy_fn;
    ops.boot.entropy_ctx = &f;
    ops.boot.tick_hz = 1000;
    ops.boot.bridge = NULL;
}

static void expect_error(const struct jr_assembly407_ops *bad, int code,
                         const char *name)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    int r = jr_assembly407_cold_start(&a, bad, &client, &front, &st);
    assert(r == code);
    assert(st.result == code && st.stage == JR_BOOT407_STAGE_NONE &&
           st.stage_name && !strcmp(st.stage_name, name));
    assert(!jr_assembly407_booted(&a));
    assert(prepare_calls == 0 && start_calls == 0);
}

static void test_target_gate(void)
{
    struct jr_boot407_status st;
    reset_env();
    assert(jr_assembly407_target_check(NULL, &ops.target) ==
           JR_ASSEMBLY407_ERR_INPUT);
    assert(jr_assembly407_target_result(NULL) ==
           JR_ASSEMBLY407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_target_status(NULL), "unchecked"));

    /* A 50.01.01 profile/package is rejected before hardware stages. */
    reset_env();
    ops.target.radio_release = 500101;
    ops.target.garmin_version = 407;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(st.result == JR_ASSEMBLY407_ERR_TARGET &&
           st.stage == JR_BOOT407_STAGE_NONE && st.stage_name &&
           !strcmp(st.stage_name, "target-version"));
    assert(!a.active && !a.booted);
    assert(jr_assembly407_target_result(&a) == JR_ASSEMBLY407_ERR_TARGET);
    assert(strstr(jr_assembly407_target_status(&a), "50.01.01"));
    assert(f.open_phone_calls == 0 && f.settings_read_calls == 0 &&
           f.thermal_read_calls == 0 && f.usb_ready_calls == 0 &&
           f.display_allowed_calls == 0);

    /* Garmin 5.11 with the right radio release is rejected too. */
    reset_env();
    ops.target.garmin_version = 511;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(st.stage_name && !strcmp(st.stage_name, "target-version"));
    assert(strstr(jr_assembly407_target_status(&a), "/5.11"));
    assert(!a.active && !a.booted);

    reset_env();
    ops.target.radio_release = 500101;
    ops.target.garmin_version = 511;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(strstr(jr_assembly407_target_status(&a), "50.01.01/5.11"));

    reset_env();
    assert(jr_assembly407_target_check(&a, NULL) ==
           JR_ASSEMBLY407_ERR_TARGET);
    assert(strstr(jr_assembly407_target_status(&a), "input"));

    /* The accepted 50.00.07 / Garmin 4.07 target boots normally. */
    reset_env();
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(st.result == 0 && st.stage == JR_BOOT407_STAGE_READY);
    assert(jr_assembly407_target_result(&a) == 0);
    assert(!strcmp(jr_assembly407_target_status(&a), "50.00.07/4.07"));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_prep_errors(void)
{
    struct jr_boot407_status st;
    reset_env();
    assert(jr_assembly407_cold_start(NULL, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_INPUT);
    assert(st.result == JR_ASSEMBLY407_ERR_INPUT &&
           !strcmp(st.stage_name, "assembly-input"));
    reset_env();
    expect_error(NULL, JR_ASSEMBLY407_ERR_INPUT, "assembly-input");

    reset_env();
    struct jr_assembly407_ops bad = ops;
    bad.certificate = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_IDENTITY, "assembly-identity");
    reset_env();
    bad = ops;
    bad.signer = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_IDENTITY, "assembly-identity");

    reset_env();
    bad = ops;
    bad.net.tcp_listen = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_NET, "assembly-net");

    reset_env();
    bad = ops;
    bad.display_allowed = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.decode = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.present_rgb565 = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.touch_read = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.au_scratch = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.touch_x_max = bad.touch_x_min;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");

    reset_env();
    bad = ops;
    bad.pcm_open = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.mic_read = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.pcm_scratch = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.pcm_control = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.pcm_initial_gain = 0;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.pcm_initial_gain = 1001;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.mic_rate = 7999;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");
    reset_env();
    bad = ops;
    bad.mic_channels = 0;
    expect_error(&bad, JR_ASSEMBLY407_ERR_MEDIA, "assembly-media");

    reset_env();
    bad = ops;
    bad.bluetooth_get = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_OEM, "assembly-oem");
    reset_env();
    bad = ops;
    bad.rear_camera_set = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_OEM, "assembly-oem");

    reset_env();
    bad = ops;
    bad.state_dir = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.state_dir = "";
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.width = 0;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.open_phone = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.close_phone = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.audio_config = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.audio_frame = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");
    reset_env();
    bad = ops;
    bad.audio_reset = NULL;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BRIDGE, "assembly-bridge");

    reset_env();
    bad = ops;
    bad.button_read = button_read;
    bad.button_debounce_ms = 0;
    bad.button_long_ms = 500;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BUTTON, "assembly-button");
    reset_env();
    bad = ops;
    bad.button_read = button_read;
    bad.button_debounce_ms = 30;
    bad.button_long_ms = 30;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BUTTON, "assembly-button");

    reset_env();
    bad = ops;
    bad.settings_read = settings_read;
    expect_error(&bad, JR_ASSEMBLY407_ERR_SETTINGS, "assembly-settings");
    reset_env();
    bad = ops;
    bad.settings_write = settings_write;
    expect_error(&bad, JR_ASSEMBLY407_ERR_SETTINGS, "assembly-settings");

    reset_env();
    bad = ops;
    bad.screen_clear = screen_clear;
    expect_error(&bad, JR_ASSEMBLY407_ERR_CALIBRATION,
                 "assembly-calibration");

    reset_env();
    bad = ops;
    bad.backup_open_write = backup_open_write;
    expect_error(&bad, JR_ASSEMBLY407_ERR_BACKUP, "assembly-backup");

    reset_env();
    bad = ops;
    bad.thermal_read = thermal_read;
    expect_error(&bad, JR_ASSEMBLY407_ERR_THERMAL, "assembly-thermal");
    reset_env();
    bad = ops;
    bad.thermal_read = thermal_read;
    bad.thermal_time_ms = thermal_time_ms;
    bad.thermal_warning_mc = 40000;
    bad.thermal_critical_mc = 70000;
    bad.thermal_hysteresis_mc = 5000;
    bad.thermal_confirm_samples = 2;
    expect_error(&bad, JR_ASSEMBLY407_ERR_THERMAL, "assembly-thermal");
    reset_env();
    bad = ops;
    bad.thermal_read = thermal_read;
    bad.thermal_time_ms = thermal_time_ms;
    bad.thermal_shutdown = thermal_shutdown;
    bad.thermal_warning_mc = 40000;
    bad.thermal_critical_mc = 70000;
    bad.thermal_hysteresis_mc = 5000;
    bad.thermal_confirm_samples = 0;
    expect_error(&bad, JR_ASSEMBLY407_ERR_THERMAL, "assembly-thermal");

    reset_env();
    bad = ops;
    bad.usb_time_ms = usb_time_ms;
    expect_error(&bad, JR_ASSEMBLY407_ERR_USBGUARD,
                 "assembly-usbguard");
    reset_env();
    bad = ops;
    bad.usb_time_ms = usb_time_ms;
    bad.usb_ready = usb_ready;
    bad.usb_board = &f.usb_board_dev;
    bad.usb_slot = 1;
    bad.usb_generation = 11;
    bad.usb_stall_ms = 100;
    bad.usb_retry_ms = 50;
    bad.usb_error_limit = 2;
    bad.usb_max_resets = 2;
    expect_error(&bad, JR_ASSEMBLY407_ERR_USBGUARD,
                 "assembly-usbguard");

    reset_env();
    bad = ops;
    bad.backlight = backlight;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.ambient_read = ambient_read;
    expect_error(&bad, JR_ASSEMBLY407_ERR_DISPLAY, "assembly-display");
    reset_env();
    bad = ops;
    bad.volume_keys_read = volume_keys_read;
    expect_error(&bad, JR_ASSEMBLY407_ERR_VOLKEY, "assembly-volkey");
    reset_env();
    bad = ops;
    bad.settings_read = settings_read;
    bad.settings_write = settings_write;
    bad.volume_keys_read = volume_keys_read;
    bad.volume_debounce_ms = 30;
    bad.volume_step = 200;
    bad.volume_min_gain = 100;
    bad.volume_max_gain = 900;
    /* Settings are required but asynchronous push happens below. */
    assert(jr_assembly407_cold_start(&a, &bad, &client, &front,
                                     &(struct jr_boot407_status){0}) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_boot_failure_and_retry(void)
{
    reset_env();
    prepare_fail = 1;
    struct jr_boot407_status st;
    int r = jr_assembly407_cold_start(&a, &ops, &client, &front, &st);
    assert(r == -12 && st.result == -12 &&
           st.stage == JR_BOOT407_STAGE_PROFILE &&
           !strcmp(st.stage_name, "profile"));
    assert(prepare_calls == 1 && start_calls == 0);
    assert(!jr_assembly407_booted(&a));
    assert(f.close_phone_calls == 0 && f.display_restore_calls == 0);

    prepare_fail = 0;
    start_code = -14;
    r = jr_assembly407_cold_start(&a, &ops, &client, &front, &st);
    assert(r == -14 && st.result == -14 &&
           st.stage == JR_BOOT407_STAGE_FRONT_OPEN &&
           !strcmp(st.stage_name, "front-open"));
    assert(prepare_calls == 2 && start_calls == 1);
    assert(!jr_assembly407_booted(&a));
    assert(f.close_phone_calls == 0 && f.display_restore_calls == 0);

    start_code = 0;
    memset(&st, 0, sizeof st);
    r = jr_assembly407_cold_start(&a, &ops, &client, &front, &st);
    assert(r == 0 && st.result == 0 &&
           st.stage == JR_BOOT407_STAGE_READY &&
           !strcmp(st.stage_name, "ready"));
    assert(prepare_calls == 3 && start_calls == 2);
    assert(jr_assembly407_booted(&a));
    assert(boot_bridge_seen == jr_assembly407_bridge(&a));
    assert(a.boot_device.runtime.bridge == boot_bridge_seen);
    assert(((uintptr_t)a.boot_device.heap & 15u) == 0);

    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_booted(&a));
    assert(f.display_restore_calls == 0 && f.close_phone_calls == 0);
}

static void test_full_session(void)
{
    reset_env();
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_booted(&a));
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base && base == jr_bridge407_bridge(&a.bridge));
    assert(base->version == 2 &&
           base->size == (uint32_t)sizeof(struct rhb_bridge_v2));
    assert(base->ctx == &a.bridge && base->state_dir == ops.state_dir);
    assert(base->width == 640 && base->height == 480 && base->fps == 30);
    assert(base->preflight && base->usb_open && base->usb_read &&
           base->usb_write && base->usb_close && base->ncm_prepare &&
           base->network_mac && base->network_ipv6 && base->mdns_start &&
           base->mdns_stop && base->display_allowed &&
           base->display_restore && base->poll && base->state &&
           base->video_config && base->video_frame && base->video_reset &&
           base->video_flush && base->audio_config && base->audio_frame &&
           base->audio_reset);
    assert(base->net.tcp_listen && base->net.tcp_accept &&
           base->net.tcp_read && base->net.tcp_write &&
           base->net.tcp_stop && base->net.tcp_close &&
           base->net.udp_bind && base->net.udp_recv &&
           base->net.udp_reply && base->net.udp_close);
    assert(base->identity.protocol_major && base->identity.certificate &&
           base->identity.sign_digest);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(v2->media.present_rgb565 && v2->media.open_pcm16 &&
           v2->media.write_pcm16 && v2->media.stop_pcm &&
           v2->media.pcm_big_endian == 1);

    assert(base->preflight(base->ctx) == 1);
    f.preflight_result = 0;
    assert(base->preflight(base->ctx) == 0);
    f.preflight_result = 1;
    base->state(base->ctx, 7, "carplay");
    assert(f.state_calls == 1 && f.state_value == 7);
    assert(base->audio_config(base->ctx, 48000, 2, 1) == 1 &&
           f.audio_config_calls == 1);
    base->audio_frame(base->ctx, (const uint8_t *)"AB", 2, 55);
    base->audio_reset(base->ctx);
    assert(f.audio_frame_calls == 1 && f.audio_reset_calls == 1);

    assert(base->identity.protocol_major(base->identity.ctx) == 3);
    uint8_t cert[8];
    assert(base->identity.certificate(base->identity.ctx, cert, sizeof cert)
           == 8 && !memcmp(cert, cert_data, 8));
    uint8_t digest[32], signature[64];
    memset(digest, 0x5a, sizeof digest);
    assert(base->identity.sign_digest(base->identity.ctx, digest, signature)
           == 1 && f.signer_calls == 1 && signature[0] == 1 &&
           signature[63] == 64);

    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    phone.vid = 0x05ac;
    phone.pid = 0x12a8;
    strcpy(phone.serial, "ipad-assembly");
    struct rhb_ncm ncm;
    memset(&ncm, 0, sizeof ncm);
    assert(base->ncm_prepare(base->ctx, &phone, "ncm0", &ncm) == 1 &&
           f.ncm_bind_calls == 1);
    assert(!strcmp(ncm.ifname, "ncm0") && ncm.mac[0] == '0' &&
           ncm.mac[1] == '2' && !strncmp(ncm.ipv6, "fe80::", 6));
    uint8_t mac[6];
    assert(base->network_mac(base->ctx, "ncm0", mac) == 1 &&
           mac[0] == 0x02);
    char ipv6[80];
    assert(base->network_ipv6(base->ctx, "ncm0", ipv6, sizeof ipv6) == 1 &&
           !strcmp(ipv6, ncm.ipv6));

    const char *records[1] = {"_allplay._tcp"};
    void *mdns = base->mdns_start(base->ctx, "Jarmin", 8080, records, 1);
    assert(mdns && f.udp_bind_calls == 1);
    base->mdns_stop(base->ctx, mdns);
    assert(f.udp_close_calls == 1);
    mdns = base->mdns_start(base->ctx, "Jarmin", 8080, records, 1);
    assert(mdns && f.udp_bind_calls == 2);

    uint16_t bound = 0;
    void *listener = base->net.tcp_listen(base->net.ctx, "0.0.0.0", 8080,
                                          &bound);
    assert(listener && bound == 8080 && f.tcp_listen_calls == 1);
    void *conn = base->net.tcp_accept(base->net.ctx, listener, 50);
    assert(conn && f.tcp_accept_calls == 1);
    uint8_t nbuf[4];
    assert(base->net.tcp_read(base->net.ctx, conn, nbuf, 4, 25) == 4 &&
           !memcmp(nbuf, "DATA", 4) && f.tcp_read_calls == 1);
    assert(base->net.tcp_write(base->net.ctx, conn,
                               (const uint8_t *)"SEND", 4) == 1 &&
           f.tcp_write_calls == 1);
    base->net.tcp_stop(base->net.ctx, conn);
    assert(f.tcp_stop_calls == 1);
    void *udp = base->net.udp_bind(base->net.ctx, 9000, &bound);
    assert(udp && bound == 9000 && f.udp_bind_calls == 3);

    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle && f.open_phone_calls == 1 &&
           phone.vid == 0x05ac && !strcmp(phone.serial, "ipad-assembly"));
    assert(base->usb_write(base->ctx, handle, (const uint8_t *)"PING", 4)
           == 1 && f.stream_send_calls == 1);
    uint8_t rbuf[8];
    assert(base->usb_read(base->ctx, handle, rbuf, 8, 25) == 4 &&
           !memcmp(rbuf, "PONG", 4) && f.stream_read_calls == 1);

    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 0);
    const uint8_t frame_nal[6] = {0, 0, 0, 1, 0x65, 0x88};
    assert(base->video_frame(base->ctx, frame_nal, sizeof frame_nal) == 0);
    struct rhb_event ev;
    memset(&ev, 0, sizeof ev);
    assert(base->poll(base->ctx, &ev, 1) == 0 && f.touch_read_calls == 0);

    assert(base->display_allowed(base->ctx) == 1);
    assert(f.display_allowed_calls == 1 && f.bluetooth_get_calls == 2);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(f.mic_open_calls == 1 && f.mic_rate == 48000 &&
           f.mic_channels == 2 && f.mic_be == 1);
    unsigned char be_wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(f.mic_data, be_wire, sizeof be_wire);
    f.mic_data_bytes = sizeof be_wire;
    f.mic_give = 1;
    int16_t mic_samples[2] = {0, 0};
    size_t got = 0;
    uint32_t mts = 0;
    assert(jr_assembly407_mic_read(&a, mic_samples, 2, &got, &mts) == 1);
    assert(got == 1 && mts == 100 && f.mic_read_calls == 1);
    assert(a.media.mic_highpass_active && a.media.mic_highpass_hz == 120 &&
           a.media.mic_filtered_frames == 1);
    assert(mic_samples[0] == 4588 && mic_samples[1] == -21225);

    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 1);
    assert(base->video_frame(base->ctx, frame_nal, sizeof frame_nal) == 1);
    assert(f.decode_calls == 1 && f.present_calls == 1 &&
           f.present_w == 640 && f.present_h == 480 &&
           a.bridge.video_frames == 1);
    f.touch_available = 1;
    f.touch_x = 250;
    f.touch_y = 500;
    f.touch_pressed = 1;
    assert(base->poll(base->ctx, &ev, 1) == 1 && f.touch_read_calls == 2);
    assert(ev.kind == JR_DISPLAY407_TOUCH_KIND &&
           ev.phase == JR_DISPLAY407_PHASE_DOWN &&
           ev.x == 0.25f && ev.y == 0.25f);

    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(f.pcm_open_calls == 1 && f.pcm_rate == 48000 &&
           f.pcm_channels == 2 && f.pcm_be == 1);
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 1000) == 1);
    assert(f.pcm_write_calls == 1 && f.pcm_last_frames == 1 &&
           f.pcm_last_ts == 1000 && f.pcm_last_bytes == 4);
    assert(!memcmp(f.pcm_last, "\x12\x34\xab\xcd", 4));

    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    base->usb_close(base->ctx, handle);
    assert(f.close_phone_calls == 1 && f.pcm_close_calls == 1 &&
           f.mic_close_calls == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(bt_is(1, 1, 3) && f.bluetooth_set_calls == 1);
    assert(!jr_bridge407_usb_open(&a.bridge));

    f.bt.enabled = 1;
    f.bt.connected = 0;
    f.bt.profile = 2;
    f.rear = 0;
    base->display_restore(base->ctx);
    assert(!jr_bridge407_display_owned(&a.bridge) &&
           !a.display.display_owned);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(bt_is(1, 1, 3) && f.rear == 1 && f.rear_set_calls == 1 &&
           f.bluetooth_set_calls == 2);
    assert(f.display_restore_calls == 1);
    assert(f.video_reset_calls == 1 && f.video_flush_calls >= 1);
    assert(f.pcm_close_calls == 1 && f.mic_close_calls == 1);
    assert(base->video_frame(base->ctx, frame_nal, sizeof frame_nal) == 0);
    assert(base->poll(base->ctx, &ev, 1) == 0);
    assert(jr_assembly407_mic_read(&a, mic_samples, 2, &got, &mts) == 0);

    assert(base->display_allowed(base->ctx) == 1);
    assert(f.mic_open_calls == 2);
    handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle && f.open_phone_calls == 2);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(f.pcm_open_calls == 2);
    int displays = f.display_restore_calls;
    int phone_closes = f.close_phone_calls;
    int udp_closes = f.udp_close_calls;
    int tcp_closes = f.tcp_close_calls;
    int unbinds = f.ncm_unbind_calls;
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_booted(&a));
    assert(f.close_phone_calls == phone_closes + 1);
    assert(f.display_restore_calls == displays + 1);
    assert(f.pcm_close_calls == 2 && f.mic_close_calls == 2);
    assert(f.udp_close_calls == udp_closes + 2);
    assert(f.tcp_close_calls == tcp_closes + 2);
    assert(f.ncm_unbind_calls == unbinds + 1);
    assert(!a.net.handles[0].active && !a.net.handles[1].active &&
           !a.net.handles[2].active);
    assert(bt_is(1, 1, 3) && f.rear == 1);
    int counts[12] = {
        f.display_restore_calls, f.close_phone_calls, f.pcm_close_calls,
        f.mic_close_calls, f.video_reset_calls, f.video_flush_calls,
        f.udp_close_calls, f.tcp_close_calls, f.rear_set_calls,
        f.bluetooth_set_calls, f.state_calls, f.present_calls
    };
    assert(jr_assembly407_shutdown(&a) == 0);
    int after[12] = {
        f.display_restore_calls, f.close_phone_calls, f.pcm_close_calls,
        f.mic_close_calls, f.video_reset_calls, f.video_flush_calls,
        f.udp_close_calls, f.tcp_close_calls, f.rear_set_calls,
        f.bluetooth_set_calls, f.state_calls, f.present_calls
    };
    for (unsigned i = 0; i < 12; i++) assert(counts[i] == after[i]);
    assert(base->preflight(base->ctx) == 0);
    assert(base->display_allowed(base->ctx) == 0);
    assert(base->identity.protocol_major(base->identity.ctx) == 0);
    assert(base->usb_open(base->ctx, 7, 1, &phone) == NULL);
    assert(jr_assembly407_shutdown(NULL) == -1);
    assert(jr_assembly407_bridge(NULL) == NULL);
    assert(jr_assembly407_booted(NULL) == 0);
    assert(jr_assembly407_mic_read(NULL, mic_samples, 2, &got, &mts) == 0);
}

static void test_mic_failure_rollback(void)
{
    reset_env();
    f.mic_open_result = 0;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 0);
    assert(!a.display.display_owned &&
           !jr_bridge407_display_owned(&a.bridge));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.mic_open_calls == 1 && f.display_restore_calls == 1);
    assert(f.rear_set_calls == 1 && f.bluetooth_set_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_boot_only_shutdown(void)
{
    reset_env();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(f.display_restore_calls == 0 && f.close_phone_calls == 0 &&
           f.pcm_close_calls == 0 && f.mic_close_calls == 0 &&
           f.rear_set_calls == 0 && f.bluetooth_set_calls == 0 &&
           f.video_reset_calls == 0 && f.video_flush_calls == 0);
}

static void test_button_integration(void)
{
    reset_env();
    ops.button_read = button_read;
    ops.button_debounce_ms = 30;
    ops.button_long_ms = 500;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    struct jr_button407_event ev[8];
    assert(jr_assembly407_button_poll(&a, ev, 8) == 0);

    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(f.rear == 1);

    /* Short press: debounced press and release before the long threshold;
     * DOWN, SHORT and UP events are emitted and the OEM/rear-camera input
     * toggles without ending the CarPlay session. */
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 100) == 1);
    assert(jr_assembly407_button_update(&a, 129) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 0);
    assert(jr_assembly407_button_update(&a, 130) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 1);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_DOWN &&
           ev[0].time_ms == 130);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 200) == 1);
    assert(jr_assembly407_button_update(&a, 229) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 0);
    assert(jr_assembly407_button_update(&a, 230) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 2);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_SHORT &&
           ev[0].time_ms == 230);
    assert(ev[1].code == JR_BUTTON407_CODE_OEM &&
           ev[1].phase == JR_BUTTON407_PHASE_UP &&
           ev[1].time_ms == 230);
    assert(f.rear == 0 && f.rear_set_calls == 1);
    assert(jr_bridge407_display_owned(&a.bridge) &&
           a.display.display_owned &&
           jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(jr_bridge407_usb_open(&a.bridge) && a.media.pcm_open &&
           a.media.mic_open);
    assert(a.button.presses == 1 && a.button.shorts == 1 &&
           a.button.longs == 0);

    /* Long press: fires once at the hold threshold, ends the CarPlay
     * session, closes the phone/audio and restores display, rear camera and
     * factory Bluetooth through oem407; held repeats and the release edge
     * add no extra long/short action. */
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 1000) == 1);
    assert(jr_assembly407_button_update(&a, 1029) == 1);
    assert(jr_assembly407_button_update(&a, 1030) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 1);
    assert(ev[0].phase == JR_BUTTON407_PHASE_DOWN &&
           ev[0].time_ms == 1030);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    assert(jr_assembly407_button_update(&a, 1100) == 1);
    assert(jr_assembly407_button_update(&a, 1200) == 1);
    assert(jr_assembly407_button_update(&a, 1400) == 1);
    assert(jr_assembly407_button_update(&a, 1529) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 0);
    assert(a.button.longs == 0 && f.display_restore_calls == 0);
    assert(jr_assembly407_button_update(&a, 1530) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 1);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_LONG &&
           ev[0].time_ms == 1530);
    assert(a.button.longs == 1);
    assert(!jr_bridge407_usb_open(&a.bridge) &&
           !jr_bridge407_display_owned(&a.bridge) &&
           !a.display.display_owned);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.media.pcm_open && !a.media.mic_open);
    assert(f.close_phone_calls == 1 && f.pcm_close_calls == 1 &&
           f.mic_close_calls == 1 && f.display_restore_calls == 1);
    assert(f.rear == 1 && f.rear_set_calls == 2);
    assert(bt_is(1, 1, 3) && f.bluetooth_set_calls == 2);

    assert(jr_assembly407_button_update(&a, 1540) == 1);
    assert(jr_assembly407_button_update(&a, 1600) == 1);
    assert(jr_assembly407_button_update(&a, 2000) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 0);
    assert(a.button.longs == 1 && f.rear_set_calls == 2 &&
           f.display_restore_calls == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == 1);
    assert(ev[0].code == JR_BUTTON407_CODE_OEM &&
           ev[0].phase == JR_BUTTON407_PHASE_UP &&
           ev[0].time_ms == 3030);
    assert(a.button.presses == 2 && a.button.shorts == 1 &&
           a.button.longs == 1 && a.button.releases == 2);
    assert(f.rear == 1 && f.rear_set_calls == 2);

    f.button_error = 1;
    assert(jr_assembly407_button_update(&a, 3050) == -1);
    assert(a.button.errors == 1);
    f.button_error = 0;
    assert(jr_assembly407_button_update(&a, 3060) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(f.close_phone_calls == 1 && f.display_restore_calls == 1);
    assert(jr_assembly407_button_update(&a, 3070) == -1);
    assert(jr_assembly407_button_poll(&a, ev, 8) == -1);
}

static void test_audio_pop_suppression(void)
{
    reset_env();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle);
    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(a.media.pcm_open && !a.media.output_muted &&
           a.media.current_gain == 800 && a.media.unmutes == 1 &&
           a.media.mutes == 0 && a.media.backend_errors == 0);
    assert(f.pcm_control_calls == 4 && f.pcm_muted == 0 &&
           f.pcm_gain == 800);
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 1000) == 1);
    assert(f.pcm_write_calls == 1);

    /* Sudden disconnect: output fades and mutes before the sink closes. */
    base->usb_close(base->ctx, handle);
    assert(!a.media.pcm_open && f.pcm_close_calls == 1);
    assert(f.muted_at_close == 1 && f.gain_at_close == 800);
    assert(a.media.mutes == 1 && a.media.unmutes == 1 &&
           a.media.output_muted && a.media.current_gain == 800 &&
           a.media.backend_errors == 0);
    assert(f.pcm_control_calls == 8 && f.pcm_muted == 1 &&
           f.pcm_gain == 800);
    assert(!a.media.mic_open);

    /* CarPlay re-entry unmutes at the initial gain without replaying the
     * old packet, and the RTP stream restarts cleanly. */
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(f.pcm_write_calls == 1);
    assert(a.media.unmutes == 2 && a.media.mutes == 1 &&
           a.media.backend_errors == 0 && f.pcm_control_calls == 12 &&
           f.pcm_muted == 0 && f.pcm_gain == 800);
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 0) == 1);
    assert(f.pcm_write_calls == 2 && f.pcm_last_ts == 0);

    /* Backend failure during the fade/mute still closes the output muted
     * at the initial gain, and OEM return closes output/microphone. */
    f.pcm_control_fail_remaining = 1;
    base->display_restore(base->ctx);
    assert(!a.media.pcm_open && f.pcm_close_calls == 2);
    assert(f.muted_at_close == 1 && f.gain_at_close == 800);
    assert(a.media.mutes == 2 && a.media.backend_errors == 1 &&
           a.media.output_muted && a.media.current_gain == 800);
    assert(!a.media.mic_open && f.mic_close_calls >= 1);
    assert(!jr_bridge407_display_owned(&a.bridge) &&
           jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.display_restore_calls >= 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_settings_persistence(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid == 0 &&
           a.settings.corrupt == 0);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->pcm_channels == JR_SETTINGS407_DEFAULT_CHANNELS &&
           d->pcm_big_endian == 0);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.display.touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX);
    assert(a.media.pcm_big_endian == 0 &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE &&
           a.media.default_channels == JR_SETTINGS407_DEFAULT_CHANNELS);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(v2->media.pcm_big_endian == 0);

    assert(jr_assembly407_set_touch_settings(&a, 0, 1000, 0, 2000,
                                             0, 1, 0) == 1);
    assert(f.settings_present &&
           f.settings_length == JR_SETTINGS407_BLOB_SIZE &&
           f.settings_write_calls == 1 && a.settings.writes == 1);
    assert(a.display.touch_x_min == 0 && a.display.touch_x_max == 1000 &&
           a.display.touch_y_max == 2000 && a.display.invert_x == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    assert(a.settings.writes == 2 && f.settings_write_calls == 2);
    assert(a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1);
    assert(v2->media.pcm_big_endian == 1);

    assert(base->display_allowed(base->ctx) == 1);
    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 1);
    f.touch_available = 1;
    f.touch_x = 250;
    f.touch_y = 500;
    f.touch_pressed = 1;
    struct rhb_event ev;
    memset(&ev, 0, sizeof ev);
    assert(base->poll(base->ctx, &ev, 1) == 1);
    assert(ev.x == 0.75f && ev.y == 0.25f);

    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(jr_media407_open_pcm16(&a.media, 0, 0) == 1);
    assert(f.pcm_rate == 44100 && f.pcm_channels == 1 && f.pcm_be == 1);
    assert(jr_media407_write_pcm16(&a.media, pcm, 2, 0) == 1);
    assert(f.pcm_last_bytes == 4 &&
           !memcmp(f.pcm_last, "\x12\x34\xab\xcd", 4));
    jr_media407_stop_pcm(&a.media);

    int writes = f.settings_write_calls;
    assert(jr_assembly407_set_touch_settings(&a, 0, 0, 0, 2000,
                                             0, 0, 0) == 0);
    assert(f.settings_write_calls == writes && a.settings.rejected == 1 &&
           a.display.touch_x_max == 1000 && a.display.invert_x == 1);

    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid &&
           a.settings.corrupt == 0 && a.settings.rejected == 0);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 1000 && d->invert_x == 1 &&
           d->pcm_big_endian == 1 && d->pcm_rate == 44100 &&
           d->pcm_channels == 1);
    assert(a.display.touch_x_max == 1000 && a.display.invert_x == 1);
    assert(a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1);
    base = jr_assembly407_bridge(&a);
    v2 = (const struct rhb_bridge_v2 *)base;
    assert(v2->media.pcm_big_endian == 1);

    f.settings_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && !a.settings.loaded_valid &&
           a.settings.corrupt == 1);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.display.invert_x == 0);
    assert(a.media.pcm_big_endian == 0 &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE &&
           a.media.default_channels == JR_SETTINGS407_DEFAULT_CHANNELS);
    base = jr_assembly407_bridge(&a);
    v2 = (const struct rhb_bridge_v2 *)base;
    assert(v2->media.pcm_big_endian == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_settings(NULL) == NULL);
    assert(jr_assembly407_set_touch_settings(NULL, 0, 1, 0, 1,
                                             0, 0, 0) == 0);
    assert(jr_assembly407_set_audio_settings(NULL, 0, 48000, 2) == 0);
}

static void test_touch_calibration_screen(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.screen_clear = screen_clear;
    ops.screen_fill = screen_fill;
    ops.screen_line = screen_line;
    ops.screen_circle = screen_circle;
    ops.screen_text = screen_text;
    ops.screen_present = screen_present;
    ops.calibration_timeout_ms = 1000;
    ops.calibration_success_ms = 200;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.calibration_enabled && a.settings_enabled);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_IDLE);
    assert(jr_assembly407_touch_calibration_update(&a, 0) == 0);
    assert(jr_assembly407_touch_calibration_start(&a, 100) == 1);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_ACTIVE);
    assert(jr_assembly407_touch_calibration_running(&a));
    assert(f.screen_clear_calls == 1 && f.screen_header_seen &&
           f.screen_hint_seen && f.screen_present_calls == 1);
    assert(f.screen_circle_calls == 8 && f.screen_orange_fills >= 1);

    const uint16_t xs[4] = {100, 900, 110, 890};
    const uint16_t ys[4] = {200, 210, 1800, 1790};
    for (unsigned i = 0; i < 3; i++) {
        f.touch_available = 1;
        f.touch_x = xs[i];
        f.touch_y = ys[i];
        f.touch_pressed = 1;
        assert(jr_assembly407_touch_calibration_update(
            &a, 200 + i * 10) == 1);
        f.touch_available = 1;
        f.touch_x = xs[i];
        f.touch_y = ys[i];
        f.touch_pressed = 0;
        assert(jr_assembly407_touch_calibration_update(
            &a, 205 + i * 10) == 1);
        assert(jr_assembly407_touch_calibration_state(&a) ==
               JR_CALIBRATION407_ACTIVE);
    }
    f.touch_available = 1;
    f.touch_x = xs[3];
    f.touch_y = ys[3];
    f.touch_pressed = 1;
    assert(jr_assembly407_touch_calibration_update(&a, 300) == 1);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_SUCCESS);
    assert(jr_assembly407_touch_calibration_result(&a) ==
           JR_CALIBRATION407_RESULT_SAVED);
    assert(jr_assembly407_touch_calibration_running(&a));
    assert(f.settings_write_calls == 1 && f.settings_present &&
           f.screen_success_seen && f.screen_green_lines >= 2);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 105 && d->touch_x_max == 895 &&
           d->touch_y_min == 205 && d->touch_y_max == 1795 &&
           d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0);
    assert(a.display.touch_x_min == 105 && a.display.touch_x_max == 895 &&
           a.display.touch_y_min == 205 && a.display.touch_y_max == 1795);
    assert(jr_assembly407_touch_calibration_update(&a, 499) == 1);
    assert(jr_assembly407_touch_calibration_update(&a, 500) == 0);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_DONE);
    assert(!jr_assembly407_touch_calibration_running(&a));
    assert(jr_assembly407_touch_calibration_result(&a) ==
           JR_CALIBRATION407_RESULT_SAVED);

    int clears = f.screen_clear_calls;
    assert(jr_assembly407_touch_calibration_start(&a, 1000) == 1);
    assert(f.screen_clear_calls == clears + 1);
    assert(jr_assembly407_touch_calibration_update(&a, 1999) == 1);
    assert(jr_assembly407_touch_calibration_update(&a, 2000) == 0);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_DONE);
    assert(jr_assembly407_touch_calibration_result(&a) ==
           JR_CALIBRATION407_RESULT_FALLBACK);
    assert(f.settings_write_calls == 2);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 0 &&
           d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->touch_y_min == 0 &&
           d->touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX &&
           d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.display.touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_touch_calibration_start(NULL, 0) == 0);
    assert(jr_assembly407_touch_calibration_update(NULL, 0) == -1);
    assert(jr_assembly407_touch_calibration_running(NULL) == 0);
    assert(jr_assembly407_touch_calibration_state(NULL) ==
           JR_CALIBRATION407_IDLE);
    assert(jr_assembly407_touch_calibration_result(NULL) ==
           JR_CALIBRATION407_RESULT_NONE);
}

static void test_usb_settings_backup_restore(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.backup_enabled && a.settings_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 0, 48000, 2) == 1);
    struct jr_media407_mic_config mic = {
        .gate_threshold = 100,
        .target_level = 5000,
        .limiter_threshold = 22000,
        .agc_attack_ms = 5,
        .agc_release_ms = 150,
        .gate_attack_ms = 5,
        .gate_release_ms = 100,
        .min_gain_q8 = 128,
        .max_gain_q8 = 1024,
        .highpass_hz = 160
    };
    assert(jr_assembly407_set_mic_config(&a, &mic) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_present &&
           f.backup_length == JR_SETTINGS407_BLOB_SIZE &&
           f.backup_open_write_calls == 1 && f.backup_write_calls == 1 &&
           f.backup_close_write_calls == 1);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK &&
           !strcmp(jr_assembly407_backup_message(&a), "ok"));
    uint8_t valid[JR_SETTINGS407_BLOB_SIZE];
    memcpy(valid, f.backup_data, sizeof valid);

    assert(jr_assembly407_set_touch_settings(&a, 0, 500, 0, 800,
                                             1, 1, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    assert(a.display.touch_x_max == 500 && a.display.swap_xy == 1 &&
           a.display.invert_x == 1);
    assert(a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1);
    int writes = f.settings_write_calls;

    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK &&
           !strcmp(jr_assembly407_backup_message(&a), "ok"));
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->touch_y_min == 200 && d->touch_y_max == 2000 &&
           d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0 &&
           d->pcm_big_endian == 0 && d->pcm_rate == 48000 &&
           d->pcm_channels == 2 && d->mic.highpass_hz == 160 &&
           d->mic.gate_threshold == 100);
    assert(a.display.touch_x_max == 1000 && a.display.swap_xy == 0 &&
           a.display.invert_x == 0);
    assert(a.media.pcm_big_endian == 0 && a.media.default_rate == 48000 &&
           a.media.default_channels == 2 &&
           a.media.mic_cfg.highpass_hz == 160 &&
           a.media.mic_cfg.gate_threshold == 100);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(v2->media.pcm_big_endian == 0);
    assert(f.settings_write_calls == writes + 1);

    assert(jr_assembly407_set_touch_settings(&a, 0, 500, 0, 800,
                                             1, 1, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    struct jr_media407_mic_config mic2 = mic;
    mic2.highpass_hz = 220;
    assert(jr_assembly407_set_mic_config(&a, &mic2) == 1);
    writes = f.settings_write_calls;

    memcpy(f.backup_data, valid, sizeof valid);
    f.backup_length = JR_SETTINGS407_BLOB_SIZE;
    f.backup_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_ERR_CHECKSUM &&
           !strcmp(jr_assembly407_backup_message(&a),
                   "backup-checksum-mismatch"));
    assert(f.settings_write_calls == writes);
    assert(a.display.touch_x_max == 500 && a.display.invert_x == 1 &&
           a.media.default_rate == 44100 && a.media.default_channels == 1);
    assert(a.settings.rejected == 0);

    memcpy(f.backup_data, valid, sizeof valid);
    f.backup_length = 20;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_INCOMPLETE);
    assert(!strcmp(jr_assembly407_backup_message(&a),
                   "backup-incomplete"));
    assert(f.settings_write_calls == writes);
    assert(a.display.touch_x_max == 500 && a.media.default_rate == 44100);

    f.backup_present = 0;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(!strcmp(jr_assembly407_backup_message(&a), "usb-file-error"));
    assert(f.settings_write_calls == writes);

    memcpy(f.backup_data, valid, sizeof valid);
    f.backup_length = JR_SETTINGS407_BLOB_SIZE;
    f.backup_present = 1;
    f.settings_write_fail = 1;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_SAVE);
    assert(!strcmp(jr_assembly407_backup_message(&a), "apply-failed"));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 500 && d->swap_xy == 1 &&
           d->pcm_big_endian == 1 && d->pcm_rate == 44100);
    assert(a.display.touch_x_max == 500 && a.display.invert_x == 1 &&
           a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1);
    f.settings_write_fail = 0;

    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 1000 && d->pcm_rate == 48000 &&
           d->mic.highpass_hz == 160 &&
           a.display.touch_x_max == 1000 && a.media.default_rate == 48000 &&
           a.media.mic_cfg.highpass_hz == 160);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_backup_settings(NULL, "settings.bak") ==
           JR_BACKUP407_ERR_INPUT);
    assert(jr_assembly407_restore_settings(NULL, "settings.bak") ==
           JR_BACKUP407_ERR_INPUT);
    assert(jr_assembly407_backup_result(NULL) == JR_BACKUP407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_backup_message(NULL), "invalid-input"));
}

static void test_backup_previous_fallback(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    uint8_t blob_a[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&a.settings, blob_a, sizeof blob_a) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_present && !f.backup_prev_present &&
           f.backup_open_write_calls == 1 &&
           f.backup_prev_open_write_calls == 0);

    /* Healthy replacement keeps the previous valid backup alongside the new
     * main backup and restores the new main backup normally. */
    assert(jr_assembly407_set_touch_settings(&a, 0, 500, 0, 800,
                                             1, 1, 0) == 1);
    assert(jr_assembly407_set_audio_output(&a, 600, 0) == 1);
    uint8_t blob_b[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&a.settings, blob_b, sizeof blob_b) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_prev_present &&
           f.backup_prev_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.backup_prev_data, blob_a, sizeof blob_a));
    assert(f.backup_present &&
           f.backup_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.backup_data, blob_b, sizeof blob_b));
    assert(f.backup_prev_open_write_calls == 1 &&
           f.backup_prev_write_calls == 1 &&
           f.backup_prev_close_write_calls == 1);
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK &&
           !strcmp(jr_assembly407_backup_message(&a), "ok"));
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 0 && d->touch_x_max == 500 &&
           d->swap_xy == 1 && d->invert_x == 1 && d->output_gain == 600 &&
           !d->output_muted);
    assert(a.display.touch_x_min == 0 && a.display.touch_x_max == 500 &&
           a.display.swap_xy == 1 && a.display.invert_x == 1 &&
           a.media.initial_gain == 600 && !a.media.output_configured_muted);

    /* A corrupt main backup falls back to the validated previous backup and
     * reports the specific recovery message. */
    f.backup_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_backup_result(&a) ==
           JR_BACKUP407_RESTORED_PREVIOUS &&
           !strcmp(jr_assembly407_backup_message(&a),
                   "restored-previous-backup"));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->touch_y_min == 200 && d->touch_y_max == 2000 &&
           d->swap_xy == 0 && d->invert_x == 1 && d->invert_y == 0 &&
           d->output_gain == 420 && d->output_muted == 1);
    assert(a.display.touch_x_min == 100 && a.display.touch_x_max == 1000 &&
           a.display.swap_xy == 0 && a.display.invert_x == 1 &&
           a.media.initial_gain == 420 && a.media.output_configured_muted);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Without a previous backup the main checksum error is reported. */
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 700, 1700, 300, 2300,
                                             0, 0, 1) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_present && !f.backup_prev_present);
    f.backup_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_ERR_CHECKSUM &&
           !strcmp(jr_assembly407_backup_message(&a),
                   "backup-checksum-mismatch"));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 700 && d->touch_x_max == 1700 &&
           d->touch_y_min == 300 && d->touch_y_max == 2300 &&
           d->invert_y == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void setup_boot_restore_ops(void)
{
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
}

static void test_boot_restore_settings(void)
{
    reset_env();
    setup_boot_restore_ops();
    struct jr_boot407_status st;
    uint8_t valid_blob[JR_SETTINGS407_BLOB_SIZE];

    /* Empty device storage and no backup file: boot continues with defaults
     * and reports that no backup was found. */
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_booted(&a));
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_NOT_FOUND);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a), "no-backup"));
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           !d->output_muted);
    assert(!f.settings_present && f.settings_write_calls == 0);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE);

    /* Create a valid versioned USB backup from non-default settings. */
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    assert(jr_assembly407_set_display_settings(&a, 800, 150, 1200, 3000,
                                               150, 750) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    memcpy(valid_blob, f.backup_data, sizeof valid_blob);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Corrupt device storage is replaced transactionally from the backup and
     * persisted back to device settings storage. */
    f.settings_present = 1;
    f.settings_length = JR_SETTINGS407_BLOB_SIZE;
    memset(f.settings_data, 0xaa, sizeof f.settings_data);
    f.settings_write_calls = 0;
    int backup_writes = f.backup_open_write_calls;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_APPLIED);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a), "ok"));
    assert(a.settings.loaded_valid);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->touch_y_min == 200 && d->touch_y_max == 2000 &&
           d->swap_xy == 0 && d->invert_x == 1 && d->invert_y == 0 &&
           d->pcm_big_endian == 1 && d->pcm_rate == 44100 &&
           d->pcm_channels == 1 && d->output_gain == 420 &&
           d->output_muted == 1 && d->backlight_normal == 800 &&
           d->backlight_dim == 150 && d->idle_dim_ms == 1200 &&
           d->idle_off_ms == 3000 && d->ambient_min == 150 &&
           d->ambient_max == 750);
    assert(a.display.touch_x_min == 100 && a.display.touch_x_max == 1000 &&
           a.display.invert_x == 1 && a.display.backlight_normal == 800 &&
           a.display.idle_dim_ms == 1200 && a.display.ambient_max == 750);
    assert(a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1 && a.media.initial_gain == 420 &&
           a.media.output_configured_muted);
    assert(f.settings_present && f.settings_write_calls == 1 &&
           f.settings_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.settings_data, valid_blob, sizeof valid_blob));
    assert(f.backup_open_write_calls == backup_writes);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Empty device storage is also restored from the same backup. */
    f.settings_present = 0;
    f.settings_length = 0;
    memset(f.settings_data, 0, sizeof f.settings_data);
    f.settings_write_calls = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_APPLIED);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a), "ok"));
    assert(a.settings.loaded_valid);
    assert(f.settings_present && f.settings_write_calls == 1 &&
           f.settings_length == JR_SETTINGS407_BLOB_SIZE &&
           !memcmp(f.settings_data, valid_blob, sizeof valid_blob));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 1000 && d->pcm_rate == 44100 &&
           d->output_gain == 420);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Valid device storage skips the USB backup read entirely. */
    int reads = f.backup_open_read_calls;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a), "not-needed"));
    assert(f.backup_open_read_calls == reads);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 1000 && d->pcm_rate == 44100 &&
           d->output_gain == 420);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Corrupt backup: boot continues with safe defaults and reports the
     * specific validation message without saving defaults over storage. */
    reset_env();
    setup_boot_restore_ops();
    memcpy(f.backup_data, valid_blob, sizeof valid_blob);
    f.backup_length = JR_SETTINGS407_BLOB_SIZE;
    f.backup_present = 1;
    f.backup_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_INVALID);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a),
                   "backup-checksum-mismatch"));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN);
    assert(!f.settings_present && f.settings_write_calls == 0);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE &&
           a.media.initial_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Backup path not configured: no backup read and defaults remain. */
    reset_env();
    setup_boot_restore_ops();
    ops.backup_path = NULL;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_DISABLED);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a),
                   "backup-unconfigured"));
    assert(f.backup_open_read_calls == 0 && !f.settings_present);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Failed settings save during restore rolls back and keeps the defaults
     * while reporting the failure. */
    reset_env();
    setup_boot_restore_ops();
    memcpy(f.backup_data, valid_blob, sizeof valid_blob);
    f.backup_length = JR_SETTINGS407_BLOB_SIZE;
    f.backup_present = 1;
    f.settings_write_fail = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_FAILED);
    assert(!strcmp(jr_assembly407_boot_restore_message(&a),
                   "apply-failed"));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN);
    assert(!f.settings_present && f.settings_write_calls == 1);
    assert(a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE);
    f.settings_write_fail = 0;
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_boot_restore_state(NULL) ==
           JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED);
    assert(!strcmp(jr_assembly407_boot_restore_message(NULL), "not-needed"));
}

static void test_thermal_safe_shutdown(void)
{
    reset_env();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.thermal_enabled);
    assert(jr_assembly407_thermal_update(&a) == 0);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_NORMAL);
    assert(jr_assembly407_thermal_fault(&a) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    ops.thermal_read = thermal_read;
    ops.thermal_time_ms = thermal_time_ms;
    ops.thermal_shutdown = thermal_shutdown;
    ops.thermal_warning_mc = 40000;
    ops.thermal_critical_mc = 70000;
    ops.thermal_hysteresis_mc = 5000;
    ops.thermal_confirm_samples = 2;
    ops.thermal_interval_ms = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.thermal_enabled);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(!f.pcm_muted && f.pcm_close_calls == 0);

    /* Warning crossing stays operational until confirmed. */
    f.thermal_temp = 45000;
    f.thermal_now = 100;
    assert(jr_assembly407_thermal_update(&a) == 1);
    f.thermal_now = 200;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_WARNING);
    assert(jr_bridge407_usb_open(&a.bridge) && a.media.pcm_open &&
           f.thermal_shutdown_calls == 0);

    /* Critical: fade/mute audio, end CarPlay, restore OEM and signal. */
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.thermal_temp = 70000;
    f.thermal_now = 300;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_WARNING);
    f.thermal_now = 400;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_CRITICAL);
    assert(f.pcm_muted == 1 && f.muted_at_close == 1);
    assert(!jr_bridge407_usb_open(&a.bridge) &&
           !jr_bridge407_display_owned(&a.bridge) &&
           !a.display.display_owned);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.media.pcm_open && !a.media.mic_open);
    assert(f.close_phone_calls == 1 && f.pcm_close_calls == 1 &&
           f.mic_close_calls == 1 && f.display_restore_calls == 1);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(f.thermal_shutdown_calls == 1 && a.thermal.shutdowns == 1);

    /* The critical action and shutdown signal are single-shot. */
    f.thermal_now = 500;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(f.thermal_shutdown_calls == 1 && f.close_phone_calls == 1 &&
           f.display_restore_calls == 1);

    /* Sensor failure stays critical, flags a fault and never re-signals. */
    f.thermal_fail = 1;
    f.thermal_now = 600;
    assert(jr_assembly407_thermal_update(&a) ==
           JR_THERMAL407_ERR_SENSOR);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_CRITICAL);
    assert(jr_assembly407_thermal_fault(&a) == 1);
    assert(a.thermal.sensor_errors == 1 && f.thermal_shutdown_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_thermal_update(&a) == JR_THERMAL407_ERR_INPUT);
    assert(jr_assembly407_thermal_state(NULL) == JR_THERMAL407_NORMAL);
    assert(jr_assembly407_thermal_fault(NULL) == 0);
}

static void setup_thermal_backup_ops(void)
{
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.thermal_read = thermal_read;
    ops.thermal_time_ms = thermal_time_ms;
    ops.thermal_shutdown = thermal_shutdown;
    ops.thermal_warning_mc = 40000;
    ops.thermal_critical_mc = 70000;
    ops.thermal_hysteresis_mc = 5000;
    ops.thermal_confirm_samples = 2;
    ops.thermal_interval_ms = 0;
}

static void test_thermal_auto_backup(void)
{
    reset_env();
    setup_thermal_backup_ops();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.backup_enabled && a.thermal_enabled);
    assert(jr_assembly407_set_audio_output(&a, 350, 1) == 1);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.thermal_temp = 70000;
    f.thermal_now = 100;
    assert(jr_assembly407_thermal_update(&a) == 1);
    f.thermal_now = 200;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_CRITICAL);
    assert(f.thermal_shutdown_calls == 1 && a.thermal.shutdowns == 1);
    assert(f.backup_open_write_calls == 1 && f.backup_write_calls == 1 &&
           f.backup_close_write_calls == 1 && f.backup_present &&
           f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    assert(f.order_count >= 2 &&
           f.order[f.order_count - 2] == 9 &&
           f.order[f.order_count - 1] == 10);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM &&
           f.rear == 1 && bt_is(1, 1, 3) && f.display_restore_calls == 1);
    uint8_t expected[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&a.settings, expected, sizeof expected) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(!memcmp(f.backup_data, expected, sizeof expected));
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK);

    f.thermal_now = 300;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_CRITICAL);
    assert(f.thermal_shutdown_calls == 1 && f.backup_open_write_calls == 1 &&
           f.backup_write_calls == 1 && f.backup_close_write_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Write failure still restores OEM and emits the safe-shutdown signal. */
    reset_env();
    setup_thermal_backup_ops();
    f.backup_write_fail = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.thermal_temp = 70000;
    f.thermal_now = 100;
    assert(jr_assembly407_thermal_update(&a) == 1);
    f.thermal_now = 200;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(jr_assembly407_thermal_state(&a) == JR_THERMAL407_CRITICAL);
    assert(f.thermal_shutdown_calls == 1 && a.thermal.shutdowns == 1);
    assert(f.backup_open_write_calls == 1 && f.backup_write_calls == 1 &&
           f.backup_close_write_calls == 1 && !f.backup_present);
    assert(f.order_count >= 2 &&
           f.order[f.order_count - 2] == 9 &&
           f.order[f.order_count - 1] == 10);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM &&
           f.rear == 1 && bt_is(1, 1, 3) && f.display_restore_calls == 1);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_ERR_FILE &&
           !strcmp(jr_assembly407_backup_message(&a), "usb-file-error"));
    f.thermal_now = 300;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(f.thermal_shutdown_calls == 1 && f.backup_open_write_calls == 1 &&
           f.backup_write_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing path: no backup write while shutdown and OEM restore continue. */
    reset_env();
    setup_thermal_backup_ops();
    ops.backup_path = NULL;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.backup_enabled && a.thermal_enabled);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.thermal_temp = 70000;
    f.thermal_now = 100;
    assert(jr_assembly407_thermal_update(&a) == 1);
    f.thermal_now = 200;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(f.thermal_shutdown_calls == 1 && a.thermal.shutdowns == 1);
    assert(f.backup_open_write_calls == 0 && f.backup_write_calls == 0 &&
           f.backup_close_write_calls == 0 && !f.backup_present);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM && f.rear == 1 &&
           bt_is(1, 1, 3) && f.display_restore_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing backup callbacks: path alone causes no write either. */
    reset_env();
    setup_thermal_backup_ops();
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && a.thermal_enabled);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.thermal_temp = 70000;
    f.thermal_now = 100;
    assert(jr_assembly407_thermal_update(&a) == 1);
    f.thermal_now = 200;
    assert(jr_assembly407_thermal_update(&a) == 1);
    assert(f.thermal_shutdown_calls == 1 && a.thermal.shutdowns == 1);
    assert(f.backup_open_write_calls == 0 && f.backup_write_calls == 0 &&
           f.backup_close_write_calls == 0 && !f.backup_present);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM && f.rear == 1 &&
           bt_is(1, 1, 3) && f.display_restore_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void setup_auto_backup_ops(void)
{
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.backup_time_ms = backup_time_ms;
    ops.backup_delay_ms = 500;
    ops.backlight = backlight;
    ops.display_time_ms = display_time_ms;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 200;
    ops.idle_dim_ms = 1000;
    ops.idle_off_ms = 2500;
    ops.ambient_read = ambient_read;
    ops.ambient_min = 200;
    ops.ambient_max = 900;
    ops.screen_clear = screen_clear;
    ops.screen_fill = screen_fill;
    ops.screen_line = screen_line;
    ops.screen_circle = screen_circle;
    ops.screen_text = screen_text;
    ops.screen_present = screen_present;
    ops.calibration_timeout_ms = 1000;
    ops.calibration_success_ms = 200;
}

static void test_auto_settings_backup(void)
{
    reset_env();
    setup_auto_backup_ops();
    f.backup_now = 100;
    f.ambient_level = 500;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.backup_enabled && a.autobackup_enabled);
    assert(jr_autobackup407_enabled(&a.autobackup));

    /* Successive valid changes coalesce into one delayed USB backup. */
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    assert(a.autobackup.pending);
    f.backup_now = 200;
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    f.backup_now = 300;
    struct jr_media407_mic_config mic = {
        .gate_threshold = 100,
        .target_level = 5000,
        .limiter_threshold = 22000,
        .agc_attack_ms = 5,
        .agc_release_ms = 150,
        .gate_attack_ms = 5,
        .gate_release_ms = 100,
        .min_gain_q8 = 128,
        .max_gain_q8 = 1024,
        .highpass_hz = 160
    };
    assert(jr_assembly407_set_mic_config(&a, &mic) == 1);
    f.backup_now = 400;
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    f.backup_now = 450;
    assert(jr_assembly407_set_display_settings(&a, 800, 150, 1200, 3000,
                                               150, 750) == 1);
    assert(a.display.backlight_normal == 800 &&
           a.display.backlight_dim == 150 && a.display.idle_dim_ms == 1200 &&
           a.display.idle_off_ms == 3000 && a.display.ambient_min == 150 &&
           a.display.ambient_max == 750);
    assert(f.backup_open_write_calls == 0 && f.backup_write_calls == 0);
    f.backup_now = 949;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_open_write_calls == 0);
    f.backup_now = 950;
    assert(jr_assembly407_button_update(&a, 950) == 0);
    assert(f.backup_open_write_calls == 1 && f.backup_write_calls == 1 &&
           f.backup_close_write_calls == 1 && f.backup_present &&
           f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    assert(!a.autobackup.pending && a.autobackup.writes == 1 &&
           a.autobackup.scheduled == 1 && a.autobackup.changes == 5);
    uint8_t expected[JR_SETTINGS407_BLOB_SIZE];
    assert(jr_settings407_export(&a.settings, expected, sizeof expected) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(!memcmp(f.backup_data, expected, sizeof expected));
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK);

    /* The generated backup restores to the same settings. */
    f.backup_now = 1000;
    assert(jr_assembly407_set_touch_settings(&a, 0, 500, 0, 800,
                                             1, 1, 0) == 1);
    assert(jr_assembly407_set_audio_output(&a, 600, 0) == 1);
    assert(a.autobackup.pending);
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 100 && d->touch_x_max == 1000 &&
           d->touch_y_min == 200 && d->touch_y_max == 2000 &&
           d->invert_x == 1 && d->pcm_big_endian == 1 && d->pcm_rate == 44100 &&
           d->output_gain == 420 && d->output_muted == 1 &&
           d->mic.highpass_hz == 160 && d->backlight_normal == 800 &&
           d->backlight_dim == 150 && d->idle_dim_ms == 1200 &&
           d->idle_off_ms == 3000 && d->ambient_min == 150 &&
           d->ambient_max == 750);
    assert(a.display.swap_xy == 0 && a.display.invert_x == 1 &&
           a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.output_configured_muted && a.display.backlight_normal == 800);
    assert(!a.autobackup.pending);
    f.backup_now = 2000;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_open_write_calls == 1 && f.backup_write_calls == 1);

    /* Unchanged exported content and a revert before the deadline do not
     * create duplicate backups. */
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    assert(!a.autobackup.pending && a.autobackup.skipped >= 1);
    f.backup_now = 3000;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_write_calls == 1);
    assert(jr_assembly407_set_audio_output(&a, 430, 1) == 1);
    assert(a.autobackup.pending);
    f.backup_now = 3100;
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    assert(!a.autobackup.pending);
    f.backup_now = 4000;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_write_calls == 1);

    /* Calibration saves touch settings and schedules an automatic backup. */
    f.backup_now = 5000;
    assert(jr_assembly407_touch_calibration_start(&a, 100) == 1);
    const uint16_t xs[4] = {100, 900, 110, 890};
    const uint16_t ys[4] = {200, 210, 1800, 1790};
    for (unsigned i = 0; i < 3; i++) {
        f.touch_available = 1;
        f.touch_x = xs[i];
        f.touch_y = ys[i];
        f.touch_pressed = 1;
        assert(jr_assembly407_touch_calibration_update(
            &a, 200 + i * 10) == 1);
        f.touch_available = 1;
        f.touch_x = xs[i];
        f.touch_y = ys[i];
        f.touch_pressed = 0;
        assert(jr_assembly407_touch_calibration_update(
            &a, 205 + i * 10) == 1);
    }
    f.touch_available = 1;
    f.touch_x = xs[3];
    f.touch_y = ys[3];
    f.touch_pressed = 1;
    assert(jr_assembly407_touch_calibration_update(&a, 300) == 1);
    assert(jr_assembly407_touch_calibration_result(&a) ==
           JR_CALIBRATION407_RESULT_SAVED);
    assert(a.autobackup.pending && f.backup_write_calls == 1);
    assert(jr_assembly407_touch_calibration_update(&a, 500) == 0);
    f.backup_now = 5500;
    assert(jr_assembly407_backup_update(&a) == 1);
    assert(f.backup_open_write_calls == 2 && f.backup_write_calls == 2 &&
           f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    assert(jr_settings407_export(&a.settings, expected, sizeof expected) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(!memcmp(f.backup_data, expected, sizeof expected));

    /* USB write failure does not break settings/UI or later OEM return. */
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    int backlight_calls = f.backlight_calls;
    assert(base->display_allowed(base->ctx) == 1);
    f.backup_now = 6000;
    assert(jr_assembly407_set_display_settings(&a, 700, 140, 1100, 2800,
                                               160, 740) == 1);
    assert(a.display.backlight_normal == 700 &&
           a.display.backlight_dim == 140 && a.display.idle_dim_ms == 1100 &&
           a.display.idle_off_ms == 2800 && a.display.ambient_min == 160 &&
           a.display.ambient_max == 740);
    assert(f.backlight_calls >= backlight_calls);
    f.backup_now = 6500;
    f.backup_write_fail = 1;
    assert(jr_assembly407_backup_update(&a) == -1);
    assert(f.backup_open_write_calls == 3 && f.backup_write_calls == 3 &&
           f.backup_close_write_calls == 3 && !f.backup_present);
    assert(a.autobackup.errors == 1 && a.autobackup.writes == 2 &&
           !a.autobackup.pending);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_ERR_FILE &&
           !strcmp(jr_assembly407_backup_message(&a), "usb-file-error"));
    f.backup_now = 7000;
    assert(jr_assembly407_backup_update(&a) == 0 &&
           f.backup_write_calls == 3);
    d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal == 700 && d->backlight_dim == 140 &&
           d->idle_dim_ms == 1100 && d->idle_off_ms == 2800 &&
           a.display.backlight_normal == 700 &&
           f.backlight_calls >= backlight_calls);
    f.backup_write_fail = 0;
    assert(jr_assembly407_set_audio_output(&a, 500, 0) == 1);
    f.backup_now = 7500;
    assert(jr_assembly407_backup_update(&a) == 1);
    assert(f.backup_open_write_calls == 4 && f.backup_write_calls == 4 &&
           f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    assert(jr_settings407_export(&a.settings, expected, sizeof expected) ==
           JR_SETTINGS407_BLOB_SIZE);
    assert(!memcmp(f.backup_data, expected, sizeof expected));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM && !a.display.display_owned);
    assert(jr_assembly407_backup_update(&a) == -1);
    assert(jr_assembly407_backup_update(NULL) == -1);

    /* Missing path or missing backup callbacks causes no automatic write. */
    reset_env();
    setup_auto_backup_ops();
    ops.backup_path = NULL;
    f.backup_now = 100;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.backup_enabled && !a.autobackup_enabled);
    assert(jr_assembly407_set_audio_output(&a, 350, 1) == 1);
    f.backup_now = 1000;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_open_write_calls == 0 && f.backup_write_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_auto_backup_ops();
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    f.backup_now = 100;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.autobackup_enabled);
    assert(jr_assembly407_set_audio_output(&a, 350, 1) == 1);
    f.backup_now = 1000;
    assert(jr_assembly407_backup_update(&a) == 0);
    assert(f.backup_open_write_calls == 0 && f.backup_write_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Without any clock callback the pending backup flushes on update. */
    reset_env();
    setup_auto_backup_ops();
    ops.backup_time_ms = NULL;
    ops.display_time_ms = NULL;
    ops.backlight = NULL;
    ops.backlight_normal = 0;
    ops.backlight_dim = 0;
    ops.idle_dim_ms = 0;
    ops.idle_off_ms = 0;
    ops.ambient_read = NULL;
    ops.ambient_min = 0;
    ops.ambient_max = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.autobackup_enabled);
    assert(jr_assembly407_set_audio_output(&a, 350, 1) == 1);
    assert(a.autobackup.pending);
    assert(jr_assembly407_backup_update(&a) == 1);
    assert(f.backup_open_write_calls == 1 && f.backup_write_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_usb_guard_recovery(void)
{
    reset_env();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.usbguard_enabled);
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_IDLE);
    unsigned count = 0;
    assert(jr_assembly407_usb_guard_count(&a, &count) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    ops.usb_time_ms = usb_time_ms;
    ops.usb_count = usb_count;
    ops.usb_ready = usb_ready;
    ops.usb_board = &f.usb_board_dev;
    ops.usb_slot = 1;
    ops.usb_generation = 11;
    ops.usb_stall_ms = 100;
    ops.usb_retry_ms = 50;
    ops.usb_error_limit = 2;
    ops.usb_max_resets = 2;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbguard_enabled);
    assert(f.usb_board_dev.board.acquire(&f.usb_board_dev, 1, 11) == 0);
    assert(f.usb_board_dev.board.arm(&f.usb_board_dev) == 0);
    assert(f.usb_board_dev.owned && f.usb_pulled);

    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle && f.open_phone_calls == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(jr_assembly407_usb_guard_count(&a, &count) == 1 &&
           count == 1 && f.usb_count_calls == 1);
    uint8_t buf[4];
    assert(base->usb_read(base->ctx, handle, buf, 4, 25) == 4 &&
           !memcmp(buf, "PONG", 4));
    assert(jr_assembly407_usb_guard_state(&a) ==
           JR_USBGUARD407_HEALTHY);
    assert(jr_assembly407_usb_guard_update(&a) == 1);

    /* A stalled read callback triggers the link guard. */
    f.usb_read_advance = 101;
    assert(base->usb_read(base->ctx, handle, buf, 4, 25) == -1);
    f.usb_read_advance = 0;
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_FAULT);
    assert(a.usbguard.stalls == 1 && a.usbguard.faults == 1);

    int closes = f.close_phone_calls;
    int displays = f.display_restore_calls;
    int pcm_closes = f.pcm_close_calls;
    int mic_closes = f.mic_close_calls;
    int pulls = f.usb_pulls;
    int drains = f.usb_drains;
    int restores = f.usb_restores;
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) ==
           JR_USBGUARD407_WAIT_READY);
    assert(f.usb_pulls == pulls + 2 && f.usb_pulled &&
           f.usb_drains == drains + 1 && f.usb_restores == restores + 1);
    assert(f.close_phone_calls == closes + 1 &&
           f.pcm_close_calls == pcm_closes + 1 &&
           f.mic_close_calls == mic_closes + 1 &&
           f.display_restore_calls == displays + 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(a.usbguard.board_resets == 1 && a.usbguard.resets == 1);
    assert(f.open_phone_calls == 1);

    assert(jr_assembly407_usb_guard_update(&a) == 1);
    assert(jr_assembly407_usb_guard_state(&a) ==
           JR_USBGUARD407_HEALTHY);
    assert(f.usb_ready_calls >= 1 && f.open_phone_calls == 2);
    assert(jr_bridge407_usb_open(&a.bridge));
    assert(base->usb_read(base->ctx, handle, buf, 4, 25) == 4 &&
           !memcmp(buf, "PONG", 4));
    assert(base->display_allowed(base->ctx) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_usb_guard_update(&a) == -1);
    assert(jr_assembly407_usb_guard_count(&a, &count) == 0);
    assert(jr_assembly407_usb_guard_state(NULL) == JR_USBGUARD407_IDLE);
}

static void test_usb_guard_clean_detach(void)
{
    reset_env();
    ops.usb_time_ms = usb_time_ms;
    ops.usb_count = usb_count;
    ops.usb_ready = usb_ready;
    ops.usb_board = &f.usb_board_dev;
    ops.usb_slot = 1;
    ops.usb_generation = 11;
    ops.usb_stall_ms = 100;
    ops.usb_retry_ms = 50;
    ops.usb_error_limit = 2;
    ops.usb_max_resets = 3;
    f.usb_ready_result = 1;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(f.usb_board_dev.board.acquire(&f.usb_board_dev, 1, 11) == 0);
    assert(f.usb_board_dev.board.arm(&f.usb_board_dev) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle && f.open_phone_calls == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    unsigned gen1 = jr_usbguard407_generation(&a.usbguard);
    assert(gen1 > 0);

    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    int closes = f.close_phone_calls;
    int displays = f.display_restore_calls;
    int pcm_closes = f.pcm_close_calls;
    int mic_closes = f.mic_close_calls;
    int pulls = f.usb_pulls;
    int drains = f.usb_drains;
    int restores = f.usb_restores;

    /* Clean phone detach: bridge session closes and OEM state is restored. */
    f.usb_ready_result = 0;
    f.usb_now += 10;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_DETACHED);
    assert(a.usbguard.detaches == 1);
    assert(f.close_phone_calls == closes + 1 &&
           f.pcm_close_calls == pcm_closes + 1 &&
           f.mic_close_calls == mic_closes + 1 &&
           f.display_restore_calls == displays + 1);
    assert(!jr_bridge407_usb_open(&a.bridge));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(f.usb_pulls == pulls && f.usb_drains == drains &&
           f.usb_restores == restores);
    assert(jr_usbguard407_generation(&a.usbguard) == gen1);
    assert(f.open_phone_calls == 1);

    f.usb_now += 50;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_DETACHED);
    assert(f.open_phone_calls == 1);

    /* Re-entry starts a fresh stream generation without replaying old data. */
    f.usb_ready_result = 1;
    f.usb_now += 50;
    assert(jr_assembly407_usb_guard_update(&a) == 1);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_HEALTHY);
    assert(f.open_phone_calls == 2 && a.usbguard.reconnects == 1 &&
           a.usbguard.sessions_opened == 1);
    assert(jr_usbguard407_generation(&a.usbguard) > gen1);
    assert(jr_bridge407_usb_open(&a.bridge));
    assert(f.usb_pulls == pulls && f.usb_drains == drains &&
           f.usb_restores == restores);
    uint8_t buf[4];
    assert(base->usb_read(base->ctx, handle, buf, 4, 25) == 4 &&
           !memcmp(buf, "PONG", 4));
    assert(base->display_allowed(base->ctx) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);

    /* Long disconnect waits are bounded and stop in the failed state. */
    f.usb_ready_result = 0;
    f.usb_now += 10;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_DETACHED);
    assert(a.usbguard.detaches == 2);
    int opens = f.open_phone_calls;
    int closes2 = f.close_phone_calls;
    f.usb_now += 200;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_FAILED);
    assert(a.usbguard.detach_failures == 1);
    f.usb_now += 1000;
    assert(jr_assembly407_usb_guard_update(&a) == 0);
    assert(jr_assembly407_usb_guard_state(&a) == JR_USBGUARD407_FAILED);
    assert(f.open_phone_calls == opens && f.close_phone_calls == closes2);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_mic_processing_wiring(void)
{
    reset_env();
    ops.mic_config = mic_config;
    f.mic_config_result = 1;
    f.mic_cfg.gate_threshold = 100;
    f.mic_cfg.target_level = 8000;
    f.mic_cfg.limiter_threshold = 12000;
    f.mic_cfg.agc_attack_ms = 1;
    f.mic_cfg.agc_release_ms = 1;
    f.mic_cfg.gate_attack_ms = 1;
    f.mic_cfg.gate_release_ms = 1;
    f.mic_cfg.min_gain_q8 = 512;
    f.mic_cfg.max_gain_q8 = 512;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.mic_config_calls == 1 && a.media.mic_processing);
    assert(a.media.mic_cfg.gate_threshold == 100 &&
           a.media.mic_cfg.min_gain_q8 == 512 &&
           a.media.mic_cfg.max_gain_q8 == 512);

    const unsigned char wire[4] = {0x03, 0xE8, 0xFC, 0x18};
    memcpy(f.mic_data, wire, sizeof wire);
    f.mic_data_bytes = sizeof wire;
    f.mic_give = 1;
    int16_t out[2] = {0, 0};
    size_t got = 0;
    uint32_t ts = 0;
    assert(jr_assembly407_mic_read(&a, out, 2, &got, &ts) == 1);
    assert(got == 1 && ts == 100 && out[0] == 2000 && out[1] == -2000);

    base->display_restore(base->ctx);
    assert(!a.media.mic_open && !a.media.mic_processing);
    assert(a.media.mic_agc_gain_q8 == 256 &&
           a.media.mic_gate_gain_q8 == 256 &&
           a.media.mic_agc_attack_shift == 0 &&
           a.media.mic_gate_release_shift == 0);
    assert(!a.media.mic_highpass_active &&
           a.media.mic_highpass_hz == 0 &&
           a.media.mic_highpass_alpha_q14 == 0);
    for (unsigned i = 0; i < 8; i++)
        assert(a.media.mic_hp_x1[i] == 0 && a.media.mic_hp_y1[i] == 0);

    f.mic_cfg.gate_threshold = -1;
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.mic_config_calls == 2 && a.media.mic_config_errors == 1);
    assert(a.media.mic_cfg.gate_threshold == 300 &&
           a.media.mic_cfg.target_level == 6000 &&
           a.media.mic_cfg.limiter_threshold == 24000);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_mic_highpass_wiring(void)
{
    reset_env();
    ops.mic_config = mic_config;
    f.mic_config_result = 1;
    f.mic_cfg.gate_threshold = 0;
    f.mic_cfg.target_level = 6000;
    f.mic_cfg.limiter_threshold = 32767;
    f.mic_cfg.agc_attack_ms = 1;
    f.mic_cfg.agc_release_ms = 1;
    f.mic_cfg.gate_attack_ms = 1;
    f.mic_cfg.gate_release_ms = 1;
    f.mic_cfg.min_gain_q8 = 256;
    f.mic_cfg.max_gain_q8 = 256;
    f.mic_cfg.highpass_hz = 120;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.mic_config_calls == 1 && a.media.mic_processing);
    assert(a.media.mic_highpass_active && a.media.mic_highpass_hz == 120 &&
           a.media.mic_highpass_alpha_q14 == 16133u);

    const unsigned char wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(f.mic_data, wire, sizeof wire);
    f.mic_data_bytes = sizeof wire;
    f.mic_give = 1;
    int16_t out[2] = {0, 0};
    size_t got = 0;
    uint32_t ts = 0;
    assert(jr_assembly407_mic_read(&a, out, 2, &got, &ts) == 1);
    assert(got == 1 && ts == 100 && out[0] == 4588 && out[1] == -21225);
    assert(a.media.mic_filtered_frames == 1 &&
           a.media.mic_filter_clipped_frames == 0);

    base->display_restore(base->ctx);
    assert(!a.media.mic_open && !a.media.mic_processing &&
           !a.media.mic_highpass_active &&
           a.media.mic_highpass_hz == 0 &&
           a.media.mic_highpass_alpha_q14 == 0);
    for (unsigned i = 0; i < 8; i++)
        assert(a.media.mic_hp_x1[i] == 0 && a.media.mic_hp_y1[i] == 0);
    assert(a.media.mic_filtered_frames == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_mic_settings_persistence(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    struct jr_media407_mic_config def;
    jr_media407_default_mic_config(&def);
    assert(d && d->mic.gate_threshold == def.gate_threshold &&
           d->mic.target_level == def.target_level &&
           d->mic.limiter_threshold == def.limiter_threshold &&
           d->mic.agc_attack_ms == def.agc_attack_ms &&
           d->mic.agc_release_ms == def.agc_release_ms &&
           d->mic.gate_attack_ms == def.gate_attack_ms &&
           d->mic.gate_release_ms == def.gate_release_ms &&
           d->mic.min_gain_q8 == def.min_gain_q8 &&
           d->mic.max_gain_q8 == def.max_gain_q8 &&
           d->mic.highpass_hz == def.highpass_hz);
    assert(a.media.mic_cfg.highpass_hz == def.highpass_hz &&
           a.media.mic_cfg.gate_threshold == def.gate_threshold);

    struct jr_media407_mic_config cfg = {
        .gate_threshold = 100,
        .target_level = 5000,
        .limiter_threshold = 22000,
        .agc_attack_ms = 2,
        .agc_release_ms = 20,
        .gate_attack_ms = 3,
        .gate_release_ms = 30,
        .min_gain_q8 = 128,
        .max_gain_q8 = 1024,
        .highpass_hz = 200
    };
    struct jr_media407_mic_config custom = cfg;
    assert(jr_assembly407_set_mic_config(&a, &cfg) == 1);
    assert(f.settings_write_calls == 1 && a.settings.writes == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->mic.gate_threshold == 100 &&
           d->mic.target_level == 5000 &&
           d->mic.limiter_threshold == 22000 &&
           d->mic.agc_attack_ms == 2 && d->mic.agc_release_ms == 20 &&
           d->mic.gate_attack_ms == 3 && d->mic.gate_release_ms == 30 &&
           d->mic.min_gain_q8 == 128 && d->mic.max_gain_q8 == 1024 &&
           d->mic.highpass_hz == 200);
    assert(a.media.mic_cfg.gate_threshold == 100 &&
           a.media.mic_cfg.target_level == 5000 &&
           a.media.mic_cfg.limiter_threshold == 22000 &&
           a.media.mic_cfg.agc_attack_ms == 2 &&
           a.media.mic_cfg.agc_release_ms == 20 &&
           a.media.mic_cfg.gate_attack_ms == 3 &&
           a.media.mic_cfg.gate_release_ms == 30 &&
           a.media.mic_cfg.min_gain_q8 == 128 &&
           a.media.mic_cfg.max_gain_q8 == 1024 &&
           a.media.mic_cfg.highpass_hz == 200);

    int writes = f.settings_write_calls;
    cfg.highpass_hz = 10;
    assert(jr_assembly407_set_mic_config(&a, &cfg) == 0);
    assert(f.settings_write_calls == writes && a.settings.rejected == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->mic.highpass_hz == 200 &&
           a.media.mic_cfg.highpass_hz == 200);
    cfg = custom;
    cfg.target_level = cfg.limiter_threshold;
    assert(jr_assembly407_set_mic_config(&a, &cfg) == 0);
    assert(f.settings_write_calls == writes && a.settings.rejected == 2 &&
           a.media.mic_cfg.target_level == 5000);
    assert(jr_assembly407_set_mic_config(NULL, &cfg) == 0);
    assert(jr_assembly407_set_mic_config(&a, NULL) == 0);

    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid);
    d = jr_assembly407_settings(&a);
    assert(d && d->mic.gate_threshold == 100 &&
           d->mic.highpass_hz == 200 &&
           a.media.mic_cfg.gate_threshold == 100 &&
           a.media.mic_cfg.highpass_hz == 200);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(a.media.mic_processing && a.media.mic_highpass_active &&
           a.media.mic_highpass_hz == 200 &&
           a.media.mic_cfg.min_gain_q8 == 128 &&
           a.media.mic_cfg.max_gain_q8 == 1024);
    const unsigned char wire[4] = {0x12, 0x34, 0xab, 0xcd};
    memcpy(f.mic_data, wire, sizeof wire);
    f.mic_data_bytes = sizeof wire;
    f.mic_give = 1;
    int16_t out[2] = {0, 0};
    size_t got = 0;
    uint32_t ts = 0;
    assert(jr_assembly407_mic_read(&a, out, 2, &got, &ts) == 1);
    assert(got == 1 && ts == 100 && a.media.mic_filtered_frames == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    cfg = custom;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_mic_config(&a, &cfg) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_output_settings_persistence(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           d->output_muted == JR_SETTINGS407_DEFAULT_OUTPUT_MUTED);
    assert(a.media.initial_gain == 800 &&
           !a.media.output_configured_muted);

    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(!f.pcm_muted && f.pcm_gain == 800);

    assert(jr_assembly407_set_audio_output(&a, 350, 1) == 1);
    assert(a.settings.writes == 1 && f.settings_write_calls == 1 &&
           f.settings_present);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 350 && d->output_muted == 1);
    assert(a.media.initial_gain == 350 &&
           a.media.output_configured_muted);
    assert(f.pcm_muted == 1 && f.pcm_gain == 350);

    int writes = f.settings_write_calls;
    assert(jr_assembly407_set_audio_output(&a, 0, 0) == 0);
    assert(jr_assembly407_set_audio_output(&a, 1001, 0) == 0);
    assert(jr_assembly407_set_audio_output(&a, 500, 2) == 0);
    assert(f.settings_write_calls == writes && a.settings.rejected == 3);
    assert(a.media.initial_gain == 350 &&
           a.media.output_configured_muted && f.pcm_muted == 1 &&
           f.pcm_gain == 350);

    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 350 && d->output_muted == 1);
    assert(a.media.initial_gain == 350 &&
           a.media.output_configured_muted);
    base = jr_assembly407_bridge(&a);
    v2 = (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(a.media.pcm_open && a.media.output_muted &&
           f.pcm_muted == 1 && f.pcm_gain == 350);

    assert(jr_assembly407_set_audio_output(&a, 600, 0) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 600 && d->output_muted == 0);
    assert(!a.media.output_configured_muted && !a.media.output_muted &&
           !f.pcm_muted && f.pcm_gain == 600);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_set_audio_output(NULL, 500, 0) == 0);
    assert(jr_assembly407_set_audio_output(&a, 500, 0) == 0);

    reset_env();
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_audio_output(&a, 500, 0) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_display_idle_sleep(void)
{
    reset_env();
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.display.idle_enabled);
    assert(jr_assembly407_display_idle_update(&a) == 0);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    ops.backlight = backlight;
    ops.display_time_ms = display_time_ms;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 200;
    ops.idle_dim_ms = 1000;
    ops.idle_off_ms = 2500;
    ops.button_read = button_read;
    ops.button_debounce_ms = 30;
    ops.button_long_ms = 500;
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.screen_clear = screen_clear;
    ops.screen_fill = screen_fill;
    ops.screen_line = screen_line;
    ops.screen_circle = screen_circle;
    ops.screen_text = screen_text;
    ops.screen_present = screen_present;
    ops.calibration_timeout_ms = 1000;
    ops.calibration_success_ms = 200;
    f.display_now = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.display.idle_enabled && a.calibration_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 1000, 0, 2000,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_display_idle_update(&a) == 1);

    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.backlight_calls == 1 && f.backlight_value == 1000);
    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 1);
    f.display_now = 1000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_DIMMED);
    assert(f.backlight_value == 200);
    f.display_now = 2500;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_OFF);
    assert(f.backlight_value == 0);

    /* Waking touch is delivered as a normal CarPlay touch event. */
    f.touch_available = 1;
    f.touch_x = 250;
    f.touch_y = 500;
    f.touch_pressed = 1;
    struct rhb_event ev;
    memset(&ev, 0, sizeof ev);
    assert(base->poll(base->ctx, &ev, 1) == 1);
    assert(ev.kind == JR_DISPLAY407_TOUCH_KIND &&
           ev.phase == JR_DISPLAY407_PHASE_DOWN &&
           ev.x == 0.25f && ev.y == 0.25f);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_value == 1000);

    /* A physical key press wakes immediately. */
    f.display_now = 6000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_OFF);
    f.display_now = 7000;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 7000) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_value == 1000);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 7030) == 1);
    assert(jr_assembly407_button_update(&a, 7060) == 1);

    /* Calibration inhibits sleep for its whole run. */
    f.display_now = 8000;
    assert(jr_assembly407_touch_calibration_start(&a, 8000) == 1);
    assert(a.display.idle_inhibited);
    int writes = f.backlight_calls;
    f.display_now = 20000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_calls == writes);
    assert(jr_assembly407_touch_calibration_update(&a, 9000) == 0);
    assert(jr_assembly407_touch_calibration_state(&a) ==
           JR_CALIBRATION407_DONE);
    assert(!a.display.idle_inhibited);
    f.display_now = 21000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_DIMMED);

    /* Returning to OEM restores the initial brightness. */
    f.display_now = 22500;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_OFF);
    base->display_restore(base->ctx);
    assert(!a.display.display_owned);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_value == 1000);
    writes = f.backlight_calls;
    f.display_now = 90000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_calls == writes);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_display_idle_update(&a) == -1);
    assert(jr_assembly407_display_idle_state(NULL) ==
           JR_DISPLAY407_IDLE_AWAKE);
}

static void test_video_stall_recovery(void)
{
    reset_env();
    ops.display_time_ms = display_time_ms;
    ops.video_stall_ms = 100;
    ops.video_recovery_limit = 2;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.display.video_stall_enabled);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 1);
    assert(jr_assembly407_video_stall_update(&a) == 0);
    f.display_now = 1099;
    assert(jr_assembly407_video_stall_update(&a) == 0);
    int resets = f.video_reset_calls;
    int flushes = f.video_flush_calls;
    f.display_now = 1100;
    assert(jr_assembly407_video_stall_update(&a) == 1);
    assert(f.video_reset_calls == resets + 1 &&
           f.video_flush_calls == flushes + 1);
    assert(a.display.video_stalled &&
           a.display.video_stall_attempts == 1 &&
           a.display.video_stalls == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY &&
           a.bridge.display_owned && a.display.display_owned);
    const uint8_t frame_nal[6] = {0, 0, 0, 1, 0x65, 0x88};
    f.display_now = 1150;
    assert(base->video_frame(base->ctx, frame_nal, sizeof frame_nal) == 1);
    assert(f.decode_calls == 1 && f.present_calls == 1 &&
           jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(!a.display.video_stalled &&
           a.display.video_stall_attempts == 0 &&
           a.display.video_recoveries == 1);

    f.display_now = 1249;
    assert(jr_assembly407_video_stall_update(&a) == 0);
    f.display_now = 1250;
    assert(jr_assembly407_video_stall_update(&a) == 1);
    assert(a.display.video_stalls == 2 &&
           a.display.video_stall_attempts == 1);
    f.display_now = 1350;
    assert(jr_assembly407_video_stall_update(&a) == 1);
    assert(a.display.video_stall_attempts == 2);
    resets = f.video_reset_calls;
    flushes = f.video_flush_calls;
    f.display_now = 2000;
    assert(jr_assembly407_video_stall_update(&a) == 0);
    assert(f.video_reset_calls == resets &&
           f.video_flush_calls == flushes);

    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.display.display_owned && !a.display.video_stalled &&
           a.display.video_stall_attempts == 0 &&
           !a.display.video_stall_watch);
    resets = f.video_reset_calls;
    flushes = f.video_flush_calls;
    f.display_now = 5000;
    assert(jr_assembly407_video_stall_update(&a) == 0);
    assert(f.video_reset_calls == resets &&
           f.video_flush_calls == flushes);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_video_stall_update(NULL) == -1);

    reset_env();
    ops.video_stall_ms = 100;
    ops.video_recovery_limit = 2;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.display.video_stall_enabled);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->video_config(base->ctx, 640, 480, 30, NULL, 0) == 1);
    f.display_now = 99999;
    assert(jr_assembly407_video_stall_update(&a) == 0);
    assert(f.video_reset_calls == 0 && f.video_flush_calls == 0);
    assert(base->video_frame(base->ctx, frame_nal, sizeof frame_nal) == 1);
    assert(f.decode_calls == 1 && f.present_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_audio_stall_recovery(void)
{
    reset_env();
    ops.audio_time_ms = audio_time_ms;
    ops.audio_stall_ms = 100;
    ops.audio_recovery_limit = 2;
    f.audio_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.media.audio_stall_enabled);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(a.media.audio_stall_watch && !a.media.audio_stalled &&
           a.media.audio_last_ms == 1000);
    assert(f.pcm_open_calls == 1 && !f.pcm_muted &&
           f.pcm_control_calls == 4);
    assert(jr_assembly407_audio_stall_update(&a) == 0);
    f.audio_now = 1099;
    assert(jr_assembly407_audio_stall_update(&a) == 0);
    int resets = f.audio_reset_calls;
    int controls = f.pcm_control_calls;
    f.audio_now = 1100;
    assert(jr_assembly407_audio_stall_update(&a) == 1);
    assert(f.audio_reset_calls == resets + 1 &&
           f.pcm_control_calls == controls + 8);
    assert(a.media.audio_stalled &&
           a.media.audio_stall_attempts == 1 &&
           a.media.audio_stalls == 1);
    assert(!f.pcm_muted && f.pcm_gain == 800 &&
           jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY &&
           a.bridge.display_owned);
    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 0) == 1);
    assert(f.pcm_write_calls == 1 && !a.media.audio_stalled &&
           a.media.audio_stall_attempts == 0 &&
           a.media.audio_recoveries == 1 &&
           a.media.audio_last_ms == 1100);

    f.audio_now = 1200;
    assert(jr_assembly407_audio_stall_update(&a) == 1);
    assert(a.media.audio_stalls == 2 &&
           a.media.audio_stall_attempts == 1);
    f.audio_now = 1300;
    assert(jr_assembly407_audio_stall_update(&a) == 1);
    assert(a.media.audio_stall_attempts == 2);
    resets = f.audio_reset_calls;
    controls = f.pcm_control_calls;
    f.audio_now = 2000;
    assert(jr_assembly407_audio_stall_update(&a) == 0);
    assert(f.audio_reset_calls == resets &&
           f.pcm_control_calls == controls);

    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.media.pcm_open && !a.media.audio_stalled &&
           a.media.audio_stall_attempts == 0 &&
           !a.media.audio_stall_watch && a.media.audio_last_ms == 0);
    resets = f.audio_reset_calls;
    controls = f.pcm_control_calls;
    f.audio_now = 5000;
    assert(jr_assembly407_audio_stall_update(&a) == 0);
    assert(f.audio_reset_calls == resets &&
           f.pcm_control_calls == controls);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_audio_stall_update(NULL) == -1);

    reset_env();
    ops.audio_stall_ms = 100;
    ops.audio_recovery_limit = 2;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.media.audio_stall_enabled);
    base = jr_assembly407_bridge(&a);
    v2 = (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    f.audio_now = 99999;
    assert(jr_assembly407_audio_stall_update(&a) == 0);
    assert(f.audio_reset_calls == 0 && f.pcm_control_calls == 4);
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 0) == 1);
    assert(f.pcm_write_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_audio_route_handoff(void)
{
    reset_env();
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 1;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(!f.pcm_muted);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    base->display_restore(base->ctx);
    assert(f.audio_route_calls == 1);
    assert(f.audio_route_seen_muted == 1);
    assert(f.audio_route_seen_pcm_closed == 1);
    assert(f.audio_route_seen_bt_sets == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(f.display_restore_calls == 1);
    assert(jr_oem407_return_oem(&a.oem) == 0);
    assert(f.audio_route_calls == 1);
    base->display_restore(base->ctx);
    assert(f.audio_route_calls == 1);

    /* A route failure still restores display, rear camera and BT. */
    reset_env();
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    base->display_restore(base->ctx);
    assert(f.audio_route_calls == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(a.oem.audio_route_errors == 1 && a.oem.audio_routes == 0);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(f.display_restore_calls == 1);
    f.audio_route_result = 1;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.audio_route_calls == 2 && a.oem.audio_routes == 1);
    assert(f.display_restore_calls == 2);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* A BT restore failure still restores display and rear camera. */
    reset_env();
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.bluetooth_set_result = 0;
    base->display_restore(base->ctx);
    assert(f.audio_route_calls == 1 && a.oem.audio_routes == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(f.rear == 1 && !bt_is(1, 1, 3));
    assert(f.display_restore_calls == 1);
    f.bluetooth_set_result = 1;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.audio_route_calls == 2 && a.oem.audio_routes == 2);
    assert(bt_is(1, 1, 3));
    assert(f.display_restore_calls == 2);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_oem_audio_retry(void)
{
    reset_env();
    ops.audio_route_oem = audio_route_oem;
    ops.oem_time_ms = oem_time_ms;
    ops.oem_retry_ms = 100;
    ops.oem_retry_limit = 3;
    f.audio_route_result = 0;
    f.oem_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(f.audio_route_calls == 1 && a.oem.audio_route_errors == 1 &&
           a.oem.audio_routes == 0);
    assert(a.oem.audio_retry_pending && !a.oem.audio_retry_exhausted &&
           a.oem.audio_retry_due_ms == 1100 &&
           a.oem.audio_retry_attempts == 0);
    assert(f.rear == 1 && f.rear_set_calls == 1 &&
           f.display_restore_calls == 1 && bt_is(1, 1, 3));

    assert(jr_assembly407_oem_audio_retry_update(&a) == 0);
    assert(f.audio_route_calls == 1 && a.oem.audio_retries == 0);
    f.oem_now = 1099;
    assert(jr_assembly407_oem_audio_retry_update(&a) == 0);
    assert(f.audio_route_calls == 1);
    f.audio_route_result = 1;
    f.oem_now = 1100;
    assert(jr_assembly407_oem_audio_retry_update(&a) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.audio_route_calls == 2 && a.oem.audio_routes == 1 &&
           a.oem.audio_retry_successes == 1);
    assert(!a.oem.audio_retry_pending && !a.oem.audio_retry_exhausted &&
           a.oem.audio_retry_attempts == 0 && a.oem.audio_retry_due_ms == 0);
    assert(f.rear == 1 && f.rear_set_calls == 1 &&
           f.display_restore_calls == 1 && bt_is(1, 1, 3));
    int routes = f.audio_route_calls;
    int bt_sets = f.bluetooth_set_calls;
    f.oem_now = 5000;
    assert(jr_assembly407_oem_audio_retry_update(&a) == 1);
    assert(f.audio_route_calls == routes && f.bluetooth_set_calls == bt_sets &&
           f.rear_set_calls == 1 && f.display_restore_calls == 1);

    /* Persistent failure stops at the configured cap and stays fallback. */
    reset_env();
    ops.audio_route_oem = audio_route_oem;
    ops.oem_time_ms = oem_time_ms;
    ops.oem_retry_ms = 100;
    ops.oem_retry_limit = 3;
    f.audio_route_result = 0;
    f.oem_now = 2000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(f.audio_route_calls == 1 && a.oem.audio_route_errors == 1);
    assert(f.rear == 1 && f.rear_set_calls == 1 &&
           f.display_restore_calls == 1 && bt_is(1, 1, 3));
    for (unsigned i = 0; i < 3; i++) {
        f.oem_now = 2100 + i * 100;
        assert(jr_assembly407_oem_audio_retry_update(&a) == 0);
        assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
        assert(f.audio_route_calls == 2 + (int)i);
        assert(a.oem.audio_retry_attempts == i + 1 &&
               a.oem.audio_retries == i + 1 &&
               a.oem.audio_retry_failures == i + 1);
        assert(f.rear_set_calls == 1 && f.display_restore_calls == 1);
    }
    assert(a.oem.audio_retry_exhausted && !a.oem.audio_retry_pending &&
           a.oem.audio_retry_due_ms == 0 &&
           a.oem.audio_retry_attempts == 3);
    routes = f.audio_route_calls;
    bt_sets = f.bluetooth_set_calls;
    f.oem_now = 10000;
    assert(jr_assembly407_oem_audio_retry_update(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK &&
           f.audio_route_calls == routes &&
           f.bluetooth_set_calls == bt_sets &&
           f.rear_set_calls == 1 && f.display_restore_calls == 1);

    /* After the cap, a fresh session runs a new bounded retry cycle. */
    f.audio_route_result = 1;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.oem.audio_retry_pending && !a.oem.audio_retry_exhausted &&
           a.oem.audio_retry_attempts == 0);
    assert(base->display_allowed(base->ctx) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    f.audio_route_result = 0;
    f.oem_now = 20000;
    routes = f.audio_route_calls;
    bt_sets = f.bluetooth_set_calls;
    base->display_restore(base->ctx);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(a.oem.audio_retry_pending && a.oem.audio_retry_due_ms == 20100 &&
           a.oem.audio_retry_attempts == 0);
    f.audio_route_result = 1;
    f.oem_now = 20100;
    assert(jr_assembly407_oem_audio_retry_update(&a) == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.audio_route_calls == routes + 2 &&
           f.bluetooth_set_calls == bt_sets + 2 &&
           !a.oem.audio_retry_pending &&
           a.oem.audio_retry_attempts == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_oem_audio_retry_update(NULL) == -1);
}

static void test_ambient_backlight(void)
{
    reset_env();
    ops.backlight = backlight;
    ops.display_time_ms = display_time_ms;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 250;
    ops.idle_dim_ms = 1000;
    ops.idle_off_ms = 2500;
    ops.ambient_read = ambient_read;
    ops.ambient_min = 200;
    ops.ambient_max = 900;
    f.display_now = 0;
    f.ambient_level = 0;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.display.idle_enabled && a.display.ambient_enabled);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.backlight_value == 200 && f.ambient_calls >= 1);

    f.ambient_level = 500;
    f.display_now = 100;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(f.backlight_value == 550);
    f.ambient_level = 2000;
    f.display_now = 200;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(f.backlight_value == 1000 && a.display.ambient_errors == 1);
    f.ambient_fail = 1;
    f.ambient_level = 500;
    f.display_now = 300;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(f.backlight_value == 1000 && a.display.ambient_errors == 2);
    f.ambient_fail = 0;

    f.ambient_level = 0;
    f.display_now = 400;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(f.backlight_value == 200);
    assert(jr_assembly407_set_ambient_range(&a, 100, 400) == 1);
    assert(f.backlight_value == 100);
    assert(jr_assembly407_set_ambient_range(&a, 0, 400) == 0);
    assert(jr_assembly407_set_ambient_range(&a, 500, 400) == 0);
    assert(a.display.ambient_min == 100 && a.display.ambient_max == 400);
    f.ambient_level = 1000;
    f.display_now = 500;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(f.backlight_value == 400);

    f.display_now = 1000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_DIMMED);
    assert(f.backlight_value == 250);
    f.display_now = 2500;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) == JR_DISPLAY407_IDLE_OFF);
    assert(f.backlight_value == 0);

    f.ambient_level = 500;
    base->display_restore(base->ctx);
    assert(!a.display.display_owned);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(f.backlight_value == 250);
    f.display_now = 90000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_AWAKE);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_set_ambient_range(&a, 100, 400) == 0);
    assert(jr_assembly407_set_ambient_range(NULL, 100, 400) == 0);
}

static void test_display_settings_persistence(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backlight = backlight;
    ops.display_time_ms = display_time_ms;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 300;
    ops.idle_dim_ms = 5000;
    ops.idle_off_ms = 10000;
    ops.ambient_read = ambient_read;
    ops.ambient_min = 100;
    ops.ambient_max = 700;
    f.display_now = 0;
    f.ambient_level = 500;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.backup_enabled);
    assert(a.display.idle_enabled && a.display.ambient_enabled);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal ==
                JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           d->backlight_dim == JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           d->idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           d->idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           d->ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           d->ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    assert(a.display.backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           a.display.backlight_dim ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           a.display.idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           a.display.idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           a.display.ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           a.display.ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.backlight_value == 550 && f.ambient_calls >= 1);

    int writes = f.settings_write_calls;
    assert(jr_assembly407_set_display_settings(&a, 0, 100, 1000, 2000,
                                               100, 500) == 0);
    assert(jr_assembly407_set_display_settings(&a, 1000, 1000, 1000, 2000,
                                               100, 500) == 0);
    assert(jr_assembly407_set_display_settings(&a, 1000, 100, 1000, 1000,
                                               100, 500) == 0);
    assert(f.settings_write_calls == writes && a.settings.rejected == 3);
    assert(a.display.backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           a.display.backlight_dim ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           a.display.idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           a.display.idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           f.backlight_value == 550);

    assert(jr_assembly407_set_display_settings(&a, 900, 150, 1200, 3000,
                                               150, 750) == 1);
    assert(f.settings_write_calls == writes + 1 && f.settings_present &&
           f.settings_length == JR_SETTINGS407_BLOB_SIZE &&
           a.settings.writes == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal == 900 && d->backlight_dim == 150 &&
           d->idle_dim_ms == 1200 && d->idle_off_ms == 3000 &&
           d->ambient_min == 150 && d->ambient_max == 750);
    assert(a.display.backlight_normal == 900 &&
           a.display.backlight_dim == 150 &&
           a.display.idle_dim_ms == 1200 &&
           a.display.idle_off_ms == 3000 && a.display.ambient_min == 150 &&
           a.display.ambient_max == 750 && f.backlight_value == 450);

    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE);

    assert(jr_assembly407_set_display_settings(&a, 800, 100, 2000, 5000,
                                               100, 500) == 1);
    assert(a.display.backlight_normal == 800 &&
           a.display.backlight_dim == 100 &&
           a.display.idle_dim_ms == 2000 &&
           a.display.idle_off_ms == 5000 && a.display.ambient_min == 100 &&
           a.display.ambient_max == 500 && f.backlight_value == 300);

    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal == 900 && d->backlight_dim == 150 &&
           d->idle_dim_ms == 1200 && d->idle_off_ms == 3000 &&
           d->ambient_min == 150 && d->ambient_max == 750);
    assert(a.display.backlight_normal == 900 &&
           a.display.backlight_dim == 150 &&
           a.display.idle_dim_ms == 1200 &&
           a.display.idle_off_ms == 3000 && a.display.ambient_min == 150 &&
           a.display.ambient_max == 750 && f.backlight_value == 450);

    f.display_now = 1200;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) ==
           JR_DISPLAY407_IDLE_DIMMED);
    assert(f.backlight_value == 150);
    f.display_now = 3000;
    assert(jr_assembly407_display_idle_update(&a) == 1);
    assert(jr_assembly407_display_idle_state(&a) == JR_DISPLAY407_IDLE_OFF);
    assert(f.backlight_value == 0);

    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid &&
           a.settings.corrupt == 0 && a.settings.rejected == 0);
    d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal == 900 && d->backlight_dim == 150 &&
           d->idle_dim_ms == 1200 && d->idle_off_ms == 3000 &&
           d->ambient_min == 150 && d->ambient_max == 750);
    assert(a.display.backlight_normal == 900 &&
           a.display.backlight_dim == 150 &&
           a.display.idle_dim_ms == 1200 &&
           a.display.idle_off_ms == 3000 && a.display.ambient_min == 150 &&
           a.display.ambient_max == 750);
    base = jr_assembly407_bridge(&a);
    f.ambient_level = 500;
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.backlight_value == 450);

    f.settings_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && !a.settings.loaded_valid &&
           a.settings.corrupt == 1 && a.settings.rejected == 0);
    d = jr_assembly407_settings(&a);
    assert(d && d->backlight_normal ==
                JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           d->backlight_dim == JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           d->idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           d->idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           d->ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           d->ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    assert(a.display.backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           a.display.backlight_dim ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           a.display.idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           a.display.idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           a.display.ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           a.display.ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    base = jr_assembly407_bridge(&a);
    f.ambient_level = 500;
    assert(base->display_allowed(base->ctx) == 1);
    assert(f.backlight_value == 550);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_set_display_settings(NULL, 1000, 200, 1000, 2500,
                                               200, 900) == 0);
    assert(jr_assembly407_set_display_settings(&a, 1000, 200, 1000, 2500,
                                               200, 900) == 0);
}

static void test_volume_keys_persistence(void)
{
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.volume_keys_read = volume_keys_read;
    ops.volume_debounce_ms = 30;
    ops.volume_step = 200;
    ops.volume_min_gain = 100;
    ops.volume_max_gain = 900;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.volkeys_enabled && a.settings_enabled);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 800 && d->output_muted == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(!f.pcm_muted && f.pcm_gain == 800);

    assert(jr_assembly407_volume_keys_update(&a, 100) == 1);
    f.volume_mask = JR_VOLKEY407_UP;
    assert(jr_assembly407_volume_keys_update(&a, 110) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 139) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 140) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 200) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 300) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 900 && d->output_muted == 0);
    assert(f.settings_write_calls == 1 && a.volkeys.applied == 1 &&
           a.media.initial_gain == 900 && f.pcm_gain == 900);
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 310) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 339) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 340) == 1);

    f.volume_mask = JR_VOLKEY407_UP;
    assert(jr_assembly407_volume_keys_update(&a, 400) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 429) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 430) == 1);
    assert(f.settings_write_calls == 1 && a.volkeys.clamped == 1);
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 440) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 469) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 470) == 1);

    f.volume_mask = JR_VOLKEY407_DOWN;
    assert(jr_assembly407_volume_keys_update(&a, 500) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 529) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 530) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 700 && f.settings_write_calls == 2 &&
           a.media.initial_gain == 700 && f.pcm_gain == 700);
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 540) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 569) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 570) == 1);

    f.volume_mask = JR_VOLKEY407_MUTE;
    assert(jr_assembly407_volume_keys_update(&a, 600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 630) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 1 && f.settings_write_calls == 3 &&
           a.media.output_configured_muted && f.pcm_muted == 1 &&
           f.pcm_gain == 700);
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 640) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 669) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 670) == 1);

    f.volume_read_error = 1;
    assert(jr_assembly407_volume_keys_update(&a, 680) == -1);
    assert(a.volkeys.errors == 1 && f.settings_write_calls == 3);
    f.volume_read_error = 0;

    assert(jr_assembly407_shutdown(&a) == 0);
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.settings.loaded_valid);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 700 && d->output_muted == 1);
    assert(a.media.initial_gain == 700 &&
           a.media.output_configured_muted);
    base = jr_assembly407_bridge(&a);
    v2 = (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(f.pcm_muted == 1 && f.pcm_gain == 700);
    f.volume_mask = JR_VOLKEY407_DOWN;
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 500 && d->output_muted == 1 &&
           a.media.initial_gain == 500);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_volume_keys_update(NULL, 0) == -1);
    assert(jr_assembly407_volume_keys_update(&a, 0) == -1);

    reset_env();
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.volkeys_enabled);
    assert(jr_assembly407_volume_keys_update(&a, 0) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

struct auth_file_fixture {
    int missing_key;
    unsigned calls;
};

static const uint8_t auth_test_cert[36] = {
    0x30, 0x22, 0x30, 0x0e, 0x02, 0x01, 0x02, 0x02, 0x01, 0x01,
    0x30, 0x06, 0x06, 0x04, 0x2a, 0x86, 0x48, 0xce, 0x30, 0x0a,
    0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x02,
    0x03, 0x04, 0x00, 0xaa, 0xbb, 0xcc
};
static const char auth_test_key_hex[] =
    "C9AFA9D845BA75166B5C215767B1D6934E50C3DB36E89B127B8A622B120F6721\n";

static int auth_file_read(void *ctx, const char *path, uint8_t *buffer,
                          size_t cap, size_t *length)
{
    struct auth_file_fixture *f = ctx;
    f->calls++;
    if (strcmp(path, "project/identity/cert.der") == 0) {
        if (cap < sizeof auth_test_cert) return -2;
        for (size_t i = 0; i < sizeof auth_test_cert; i++)
            buffer[i] = auth_test_cert[i];
        *length = sizeof auth_test_cert;
        return 1;
    }
    if (strcmp(path, "/usb/identity/apple-key.hex") == 0) {
        if (f->missing_key) return 0;
        size_t n = strlen(auth_test_key_hex);
        if (cap < n) return -2;
        for (size_t i = 0; i < n; i++) buffer[i] =
            (uint8_t)auth_test_key_hex[i];
        *length = n;
        return 1;
    }
    return 0;
}

static void test_identity_files(void)
{
    reset_env();
    struct auth_file_fixture files = {0, 0};
    struct jr_apple_auth407_ops file_ops = {&files, auth_file_read};
    ops.identity_files = &file_ops;
    ops.identity_certificate_path = "project/identity/cert.der";
    ops.identity_key_path = "/usb/identity/apple-key.hex";
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_identity_loaded(&a) == 1 &&
           jr_assembly407_identity_error(&a) == JR_APPLE_AUTH407_OK);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base && base->identity.certificate && base->identity.sign_digest);
    uint8_t cert[36];
    assert(base->identity.certificate(base->identity.ctx, cert, sizeof cert)
           == sizeof cert && memcmp(cert, auth_test_cert, sizeof cert) == 0);
    uint8_t digest[32], signature[64];
    for (unsigned i = 0; i < 32; i++) digest[i] = (uint8_t)(i + 1);
    assert(base->identity.sign_digest(base->identity.ctx, digest, signature)
           == 1 && f.signer_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing Apple key no longer prevents OEM boot: the assembly boots with
     * no authorized identity, identity callbacks report unavailable and OEM
     * display/USB/rear-camera state is untouched. */
    reset_env();
    files.calls = 0;
    files.missing_key = 1;
    ops.identity_files = &file_ops;
    ops.identity_certificate_path = "project/identity/cert.der";
    ops.identity_key_path = "/usb/identity/apple-key.hex";
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(st.result == 0 && st.stage == JR_BOOT407_STAGE_READY);
    assert(jr_assembly407_booted(&a));
    assert(!jr_assembly407_identity_loaded(&a) &&
           jr_assembly407_identity_error(&a) ==
               JR_APPLE_AUTH407_ERR_KEY_MISSING);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM &&
           !jr_bridge407_display_owned(&a.bridge) &&
           f.display_allowed_calls == 0 && f.rear_set_calls == 0 &&
           f.bluetooth_set_calls == 0 && f.pcm_open_calls == 0);
    base = jr_assembly407_bridge(&a);
    assert(base && base->identity.protocol_major &&
           base->identity.certificate && base->identity.sign_digest);
    assert(base->identity.protocol_major(base->identity.ctx) == 0);
    assert(base->identity.certificate(base->identity.ctx, cert, sizeof cert)
           == 0);
    assert(base->identity.sign_digest(base->identity.ctx, digest, signature)
           == 0);

    /* Read-only probe reports the missing key, then the valid files after the
     * key appears, without starting CarPlay or changing active identity/OEM
     * state and without touching USB or display ownership. */
    struct jr_assembly407_identity_diagnostic diag;
    assert(jr_assembly407_identity_probe(NULL, &diag) == 0);
    assert(jr_assembly407_identity_probe(&a, NULL) == 0);
    unsigned reads = files.calls;
    int prepares = prepare_calls, starts = start_calls;
    int cfg_writes = f.usb_cfg_writes, pulls = f.usb_pulls;
    int drains = f.usb_drains, restores = f.usb_restores;
    assert(jr_assembly407_identity_probe(&a, &diag) == 1);
    assert(diag.configured && !diag.loaded &&
           diag.error == JR_APPLE_AUTH407_ERR_KEY_MISSING &&
           diag.protocol_major == 0 && diag.certificate_length == 0);
    assert(files.calls > reads);
    assert(jr_assembly407_identity_probe(&a, &diag) == 1);
    files.missing_key = 0;
    reads = files.calls;
    assert(jr_assembly407_identity_probe(&a, &diag) == 1);
    assert(diag.configured && diag.loaded &&
           diag.error == JR_APPLE_AUTH407_OK &&
           diag.protocol_major == 3 &&
           diag.certificate_length == sizeof auth_test_cert);
    assert(files.calls > reads);
    assert(prepare_calls == prepares && start_calls == starts);
    assert(f.usb_cfg_writes == cfg_writes && f.usb_pulls == pulls &&
           f.usb_drains == drains && f.usb_restores == restores);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM &&
           !jr_bridge407_display_owned(&a.bridge));
    assert(!jr_assembly407_identity_loaded(&a) &&
           jr_assembly407_identity_error(&a) ==
               JR_APPLE_AUTH407_ERR_KEY_MISSING);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* With both files present the restarted assembly loads the identity. */
    reset_env();
    ops.identity_files = &file_ops;
    ops.identity_certificate_path = "project/identity/cert.der";
    ops.identity_key_path = "/usb/identity/apple-key.hex";
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_identity_loaded(&a) == 1 &&
           jr_assembly407_identity_error(&a) == JR_APPLE_AUTH407_OK);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Raw certificate/signer mode still rejects missing identity fields and
     * reports that the file probe is not configured. */
    reset_env();
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    memset(&diag, 0xff, sizeof diag);
    assert(jr_assembly407_identity_probe(&a, &diag) == 0);
    assert(diag.configured == 0 && diag.loaded == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_selftest_screen(void)
{
    reset_env();
    memset(&selftest_health_data, 0, sizeof selftest_health_data);
    selftest_health_data.route = JR_FRONT_CARPLAY;
    selftest_health_data.route_reason = "none";
    selftest_health_data.auth_state = JR_CHAIN_AUTH_VERIFIED;
    selftest_health_data.authenticated = 1;
    selftest_health_data.pnd_state = 2;
    selftest_health_data.startup_result = 0;
    selftest_health_data.startup_stage = "jr_front_open";
    selftest_health_data.heap_aligned = 1;
    selftest_health_data.heap_ok = 1;
    selftest_health_data.heap_size = 0x1800;
    ops.chain_health = selftest_health;
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.screen_clear = screen_clear;
    ops.screen_fill = screen_fill;
    ops.screen_line = screen_line;
    ops.screen_circle = screen_circle;
    ops.screen_text = screen_text;
    ops.screen_present = screen_present;
    ops.calibration_timeout_ms = 1000;
    ops.calibration_success_ms = 200;
    ops.display_time_ms = display_time_ms;
    ops.backlight = backlight;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 200;
    ops.idle_dim_ms = 1000;
    ops.idle_off_ms = 2500;
    ops.button_read = button_read;
    ops.button_debounce_ms = 30;
    ops.button_long_ms = 500;
    ops.volume_keys_read = volume_keys_read;
    ops.volume_debounce_ms = 30;
    ops.volume_step = 100;
    ops.volume_min_gain = 100;
    ops.volume_max_gain = 900;
    setup_usb_board_ops(11);
    f.display_now = 1000;
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.selftest_enabled && a.button_enabled && a.volkeys_enabled &&
           a.settings_enabled && a.calibration_enabled);
    assert(!jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_selftest_update(&a) == 0);
    assert(jr_assembly407_selftest_close(&a) == 0);

    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(jr_assembly407_selftest_running(&a));
    assert(a.display.idle_inhibited);
    assert(a.selftest.refreshes == 1 && a.selftest.renders == 1);
    assert(a.selftest.row_checked_ms[0] == 1000);
    assert(f.selftest_header_seen && f.selftest_exit_seen &&
           f.selftest_rerun_seen && f.selftest_unknown_seen);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_BOOT] ==
           JR_SELFTEST407_PASS);
    assert(strstr(a.selftest.row_reason[JR_SELFTEST407_ROW_BOOT],
                  "50.00.07/4.07"));
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB] ==
           JR_SELFTEST407_PASS);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_PASS);
    assert(!strcmp(a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
                   "slot0 route ok"));
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_AUTH] ==
           JR_SELFTEST407_PASS);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_PND] ==
           JR_SELFTEST407_PASS);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_DISPLAY] ==
           JR_SELFTEST407_PASS);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_AUDIO] ==
           JR_SELFTEST407_UNKNOWN);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_NETWORK] ==
           JR_SELFTEST407_UNKNOWN);
    assert(a.selftest.overall_status == JR_SELFTEST407_UNKNOWN);

    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    struct rhb_ncm ncm;
    memset(&ncm, 0, sizeof ncm);
    assert(base->ncm_prepare(base->ctx, &phone, "ncm0", &ncm) == 1);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    assert(a.media.pcm_open && a.media.mic_open);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    f.display_now = 2000;
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(!a.display.idle_inhibited);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.overall_status == JR_SELFTEST407_PASS);
    assert(a.selftest.error_count == 0);
    assert(a.selftest.row_checked_ms[0] == 2000);
    assert(f.selftest_pass_seen);

    /* Touch RE-RUN refreshes the rows and timestamp. */
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480, 0, 0, 0)
           == 1);
    int button_x = a.selftest.rerun_x + a.selftest.rerun_w / 2;
    int button_y = a.selftest.rerun_y + a.selftest.rerun_h / 2;
    assert(button_x > 0 && button_y > 0);
    selftest_health_data.error_count = 1;
    selftest_health_data.errors[0].code = -1;
    selftest_health_data.errors[0].source = "front";
    selftest_health_data.errors[0].reason = "auth-timeout";
    f.display_now = 2500;
    unsigned renders = a.selftest.renders;
    unsigned reruns = a.selftest.reruns;
    f.touch_available = 1;
    f.touch_x = (uint16_t)button_x;
    f.touch_y = (uint16_t)button_y;
    f.touch_pressed = 1;
    assert(jr_assembly407_selftest_update(&a) == 1);
    assert(a.selftest.reruns == reruns + 1);
    assert(a.selftest.renders == renders + 1);
    assert(a.selftest.row_checked_ms[0] == 2500);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_ERRORS] ==
           JR_SELFTEST407_FAIL);
    assert(a.selftest.overall_status == JR_SELFTEST407_FAIL);
    assert(f.selftest_fail_seen);
    f.touch_available = 1;
    f.touch_x = (uint16_t)button_x;
    f.touch_y = (uint16_t)button_y;
    f.touch_pressed = 0;
    assert(jr_assembly407_selftest_update(&a) == 1);
    assert(a.selftest.touch_down == 0);

    /* Front and PND rows follow the chain health report. */
    selftest_health_data.route = JR_FRONT_STOCK;
    selftest_health_data.route_reason = "auth-timeout";
    selftest_health_data.auth_state = JR_CHAIN_AUTH_NONE;
    selftest_health_data.authenticated = 0;
    selftest_health_data.pnd_state = 0;
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB] ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(a.selftest.row_reason[JR_SELFTEST407_ROW_USB],
                   "auth-timeout"));
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_AUTH] ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(a.selftest.row_reason[JR_SELFTEST407_ROW_AUTH],
                   "auth-timeout"));
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_PND] ==
           JR_SELFTEST407_UNKNOWN);

    /* OEM short press closes the self-test without toggling the rear camera
     * or ending the active session or its OEM restore path. */
    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int restores = f.display_restore_calls;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_selftest_running(&a));
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(f.display_restore_calls == restores);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(jr_bridge407_usb_open(&a.bridge));

    /* OEM long press while open closes it and still restores OEM. */
    assert(jr_assembly407_selftest_open(&a) == 1);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 4000) == 1);
    assert(jr_assembly407_button_update(&a, 4029) == 1);
    assert(jr_assembly407_button_update(&a, 4030) == 1);
    assert(jr_assembly407_button_update(&a, 4400) == 1);
    assert(jr_assembly407_button_update(&a, 4529) == 1);
    assert(jr_assembly407_button_update(&a, 4530) == 1);
    assert(!jr_assembly407_selftest_running(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.display.display_owned && f.rear == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 4600) == 1);
    assert(jr_assembly407_button_update(&a, 4629) == 1);
    assert(jr_assembly407_button_update(&a, 4630) == 1);

    /* Holding OEM + volume-up opens the screen without toggling the rear
     * camera or long-pressing the session during the combo. */
    int rear_combo = f.rear;
    int rear_combo_sets = f.rear_set_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_UP;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_selftest_running(&a));
    assert(a.combo_suppress);
    assert(jr_assembly407_button_update(&a, 5500) == 1);
    assert(jr_assembly407_button_update(&a, 5530) == 1);
    assert(jr_assembly407_selftest_running(&a));
    assert(f.rear == rear_combo && f.rear_set_calls == rear_combo_sets);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_selftest_running(&a));
    assert(f.rear == rear_combo && f.rear_set_calls == rear_combo_sets);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!a.selftest.open && !a.display.idle_inhibited);

    reset_env();
    ops.selftest_combo_ms = 100;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_SELFTEST);
    assert(st.stage_name && !strcmp(st.stage_name, "assembly-selftest"));
    assert(!jr_assembly407_selftest_open(NULL) &&
           jr_assembly407_selftest_update(NULL) == -1 &&
           jr_assembly407_selftest_close(NULL) == 0);
}

static void setup_backup_screen_ops(void)
{
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.backup_screen_timeout_ms = 1000;
    ops.screen_clear = screen_clear;
    ops.screen_fill = screen_fill;
    ops.screen_line = screen_line;
    ops.screen_circle = screen_circle;
    ops.screen_text = screen_text;
    ops.screen_present = screen_present;
    ops.calibration_timeout_ms = 1000;
    ops.calibration_success_ms = 200;
    ops.display_time_ms = display_time_ms;
    ops.backlight = backlight;
    ops.backlight_normal = 1000;
    ops.backlight_dim = 200;
    ops.idle_dim_ms = 1000;
    ops.idle_off_ms = 2500;
    ops.button_read = button_read;
    ops.button_debounce_ms = 30;
    ops.button_long_ms = 500;
    ops.volume_keys_read = volume_keys_read;
    ops.volume_debounce_ms = 30;
    ops.volume_step = 100;
    ops.volume_min_gain = 100;
    ops.volume_max_gain = 900;
}

static void test_selftest_backup_status(void)
{
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(f.selftest_backup_seen);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_UNKNOWN);
    const char *reason =
        a.selftest.row_reason[JR_SELFTEST407_ROW_BACKUP];
    assert(strstr(reason, "no backup") && strstr(reason, "settings.bak"));

    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_PASS);
    reason = a.selftest.row_reason[JR_SELFTEST407_ROW_BACKUP];
    assert(strstr(reason, "ok") && strstr(reason, "T=1000ms") &&
           strstr(reason, "settings.bak"));

    f.backup_write_fail = 1;
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_FAIL);
    reason = a.selftest.row_reason[JR_SELFTEST407_ROW_BACKUP];
    assert(strstr(reason, "usb-file-error") &&
           strstr(reason, "T=1000ms") && strstr(reason, "settings.bak"));
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_ERRORS] ==
           JR_SELFTEST407_FAIL);
    assert(a.selftest.overall_status == JR_SELFTEST407_FAIL);
    f.backup_write_fail = 0;
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void selftest_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_selftest_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_selftest_update(&a) == 1);
}

static void test_selftest_report_export(void)
{
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.selftest_enabled && a.selftestreport_enabled &&
           a.selftestreport.active && a.backup_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(f.selftest_save_seen && f.selftest_rerun_seen);
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_READY);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_PASS);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "slot0 route ok"));
    int sx = a.selftest.save_x + a.selftest.save_w / 2;
    int sy = a.selftest.save_y + a.selftest.save_h / 2;
    int rx = a.selftest.rerun_x + a.selftest.rerun_w / 2;
    int ry = a.selftest.rerun_y + a.selftest.rerun_h / 2;
    assert(sx > 0 && sy > 0 && rx > sx && ry > 0);
    unsigned events = jr_assembly407_eventlog_count(&a);
    selftest_screen_tap(sx, sy);
    assert(a.selftestreport.exports == 1 &&
           a.selftestreport.errors == 0);
    assert(f.backup_selftest_open_write_calls == 1 &&
           f.backup_selftest_write_calls == 1 &&
           f.backup_selftest_close_write_calls == 1 &&
           f.backup_selftest_present);
    assert(f.backup_selftest_length ==
           JR_SELFTESTREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_selftest_data;
    assert(blob[0] == 'J' && blob[1] == 'S' && blob[2] == 'T' &&
           blob[3] == '1');
    assert(blob[4] == JR_SELFTESTREPORT407_VERSION);
    assert(blob[5] == JR_SELFTEST407_ROWS);
    assert(blob[6] == JR_SELFTEST407_REASON_MAX);
    assert(blob[7] == 1);
    assert(blob[8] == (1000 & 0xff) && blob[9] == ((1000 >> 8) & 0xff) &&
           blob[10] == 0 && blob[11] == 0);
    const uint8_t *body = blob + JR_SELFTESTREPORT407_HEADER_SIZE;
    assert(body[0] == (uint8_t)a.selftest.overall_status);
    assert(body[1] == (uint8_t)(a.selftest.error_count & 0xff) &&
           body[2] == (uint8_t)((a.selftest.error_count >> 8) & 0xff) &&
           body[3] == 0 && body[4] == 0);
    assert(body[5] == (uint8_t)a.selftest.row_status[
               JR_SELFTEST407_ROW_USB_DASHBOARD]);
    assert(!strcmp((const char *)(body + 6),
                   a.selftest.row_reason[
                       JR_SELFTEST407_ROW_USB_DASHBOARD]));
    const uint8_t *rows = body + JR_SELFTESTREPORT407_BODY_FIXED_SIZE;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        const uint8_t *entry =
            rows + row * JR_SELFTESTREPORT407_ROW_SIZE;
        assert(entry[0] == (uint8_t)a.selftest.row_status[row]);
        uint32_t time = (uint32_t)entry[1] |
            ((uint32_t)entry[2] << 8) | ((uint32_t)entry[3] << 16) |
            ((uint32_t)entry[4] << 24);
        assert(time == a.selftest.row_checked_ms[row]);
        assert(!strcmp((const char *)(entry + 5),
                       a.selftest.row_reason[row]));
    }
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_SAVE_OK);
    assert(f.selftest_report_saved_seen);
    assert(jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows_log[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK &&
           rows_log[count - 1].code == 0);

    /* A USB open failure is shown on screen and logged; refresh and close
     * still work. */
    unsigned refreshes = a.selftest.refreshes;
    f.backup_selftest_open_write_fail = 1;
    selftest_screen_tap(sx, sy);
    assert(a.selftestreport.exports == 1 &&
           a.selftestreport.errors == 1);
    assert(f.backup_selftest_open_write_calls == 2 &&
           f.backup_selftest_write_calls == 1 &&
           f.backup_selftest_close_write_calls == 1);
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_SAVE_FAILED);
    assert(f.selftest_save_failed_seen);
    assert(jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code ==
               JR_SELFTESTREPORT407_ERR_FILE &&
           rows_log[count - 1].repeat == 1);
    selftest_screen_tap(rx, ry);
    assert(a.selftest.refreshes == refreshes + 1);
    assert(jr_assembly407_selftest_running(&a));

    /* A USB write failure closes the file, reports failure and keeps the
     * screen usable and OEM return intact. */
    f.backup_selftest_open_write_fail = 0;
    f.backup_selftest_write_fail = 1;
    selftest_screen_tap(sx, sy);
    assert(a.selftestreport.exports == 1 &&
           a.selftestreport.errors == 2);
    assert(f.backup_selftest_open_write_calls == 3 &&
           f.backup_selftest_write_calls == 2 &&
           f.backup_selftest_close_write_calls == 2);
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_SAVE_FAILED);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code ==
               JR_SELFTESTREPORT407_ERR_FILE &&
           rows_log[count - 1].repeat == 2);
    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_selftest_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path gives a clear screen message and logs the failure. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.selftest_enabled && !a.selftestreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    sx = a.selftest.save_x + a.selftest.save_w / 2;
    sy = a.selftest.save_y + a.selftest.save_h / 2;
    selftest_screen_tap(sx, sy);
    assert(a.selftest.save_attempts == 1 &&
           a.selftest.save_unavailable == 1 &&
           a.selftest.save_errors == 0);
    assert(f.selftest_unconfigured_seen);
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(f.backup_selftest_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code ==
               JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB file callbacks also show the clear unconfigured message. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.selftest_enabled && !a.backup_enabled &&
           !a.selftestreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_selftest_open(&a) == 1);
    sx = a.selftest.save_x + a.selftest.save_w / 2;
    sy = a.selftest.save_y + a.selftest.save_h / 2;
    selftest_screen_tap(sx, sy);
    assert(a.selftest.save_attempts == 1 &&
           a.selftest.save_unavailable == 1 &&
           f.selftest_unconfigured_seen);
    assert(jr_selftest407_feedback(&a.selftest) ==
           JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(jr_assembly407_selftest_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void backup_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_backup_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_backup_screen_update(&a) == 1);
}

static void test_backup_screen(void)
{
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.backupscreen_enabled && a.selftest_enabled &&
           a.settings_enabled && a.backup_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->display_allowed(base->ctx) == 1);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle != NULL);
    assert(jr_assembly407_backup_screen_open(&a) == 1);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(f.bs_header_seen && f.bs_last_seen && f.bs_no_backup_seen &&
           f.bs_backup_button_seen && f.bs_restore_button_seen &&
           f.bs_exit_seen && f.bs_path_seen && f.bs_ready_seen);

    int bx = a.backupscreen.backup_x + a.backupscreen.backup_w / 2;
    int by = a.backupscreen.backup_y + a.backupscreen.backup_h / 2;
    int rx = a.backupscreen.restore_x + a.backupscreen.restore_w / 2;
    int ry = a.backupscreen.restore_y + a.backupscreen.restore_h / 2;
    assert(!f.backup_present && f.backup_open_write_calls == 0);
    backup_screen_tap(bx, by);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_BACKUP);
    assert(f.bs_confirm_backup_seen && f.backup_open_write_calls == 0);
    backup_screen_tap(bx, by);
    assert(f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE &&
           f.backup_open_write_calls == 1 && f.bs_backup_ok_seen &&
           f.bs_ok_seen && f.bs_time_seen && f.bs_path_seen);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(a.backupscreen.pending_action == JR_BACKUPSCREEN407_ACTION_NONE);

    assert(jr_assembly407_set_audio_output(&a, 500, 1) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 500 && d->output_muted == 1);
    backup_screen_tap(rx, ry);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_RESTORE &&
           f.bs_confirm_restore_seen);
    backup_screen_tap(rx, ry);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == 800 && d->output_muted == 0);
    assert(f.bs_restore_ok_seen &&
           a.backupscreen.feedback == JR_BACKUPSCREEN407_RESTORE_OK);
    assert(jr_assembly407_backup_screen_running(&a));

    f.backup_write_fail = 1;
    backup_screen_tap(bx, by);
    backup_screen_tap(bx, by);
    assert(f.bs_backup_fail_seen && f.bs_error_seen);
    assert(a.backupscreen.feedback == JR_BACKUPSCREEN407_BACKUP_FAILED);
    assert(jr_assembly407_backup_screen_running(&a));
    f.backup_write_fail = 0;

    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int restores = f.display_restore_calls;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(!a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(f.display_restore_calls == restores);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_CARPLAY);
    assert(jr_bridge407_usb_open(&a.bridge));

    /* Timeout closes the screen and releases idle inhibition. */
    assert(jr_assembly407_backup_screen_open(&a) == 1);
    f.display_now = 1999;
    assert(jr_assembly407_backup_screen_update(&a) == 1);
    f.display_now = 2000;
    assert(jr_assembly407_backup_screen_update(&a) == 0);
    assert(!jr_assembly407_backup_screen_running(&a) &&
           !a.display.idle_inhibited && a.backupscreen.timeouts == 1);

    /* OEM long press while open closes the screen and restores OEM. */
    f.display_now = 2000;
    assert(jr_assembly407_backup_screen_open(&a) == 1);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 4000) == 1);
    assert(jr_assembly407_button_update(&a, 4029) == 1);
    assert(jr_assembly407_button_update(&a, 4030) == 1);
    assert(jr_assembly407_button_update(&a, 4400) == 1);
    assert(jr_assembly407_button_update(&a, 4529) == 1);
    assert(jr_assembly407_button_update(&a, 4530) == 1);
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!a.display.display_owned && f.rear == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 4600) == 1);
    assert(jr_assembly407_button_update(&a, 4629) == 1);
    assert(jr_assembly407_button_update(&a, 4630) == 1);

    assert(jr_assembly407_backup_screen_open(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_backup_screen_running(&a) &&
           !a.display.idle_inhibited);

    /* Holding OEM + volume-down opens the screen without toggling the rear
     * camera; releasing the keys leaves it open until exit. */
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    int rear_combo = f.rear;
    int rear_combo_sets = f.rear_set_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_DOWN;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(a.backup_combo_suppress);
    assert(jr_assembly407_button_update(&a, 5500) == 1);
    assert(jr_assembly407_button_update(&a, 5530) == 1);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(f.rear == rear_combo && f.rear_set_calls == rear_combo_sets);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(jr_assembly407_backup_screen_close(&a) == 1);
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Without screen callbacks the screen stays disabled. */
    reset_env();
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backupscreen_enabled);
    assert(!jr_assembly407_backup_screen_open(&a));
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(jr_assembly407_backup_screen_update(&a) == -1);
    assert(jr_assembly407_backup_screen_close(&a) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void setup_eventlog_backup_ops(void)
{
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
}

static void test_eventlog_backup_restore(void)
{
    reset_env();
    setup_eventlog_backup_ops();
    struct jr_boot407_status st;
    struct jr_eventlog407_record rows[16];
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && jr_assembly407_eventlog_count(&a) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_eventlog_count(&a) == 1);
    int count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 1 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[0].code == 0 && rows[0].timestamp == 0 &&
           rows[0].flags == 0);

    /* Identical write errors are coalesced until the outcome changes. */
    f.backup_write_fail = 1;
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    int errors = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(errors == 2 &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_ERROR &&
           rows[1].code == JR_BACKUP407_ERR_FILE);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_FILE);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    f.backup_write_fail = 0;
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_eventlog_count(&a) == 3);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 3 &&
           rows[2].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[2].code == 0);

    /* Successful restore is logged; corrupt packages log invalid and do not
     * flood on repeated attempts. */
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 4 &&
           rows[3].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK &&
           rows[3].code == 0);
    f.backup_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    f.backup_prev_data[JR_SETTINGS407_BLOB_SIZE - 1] ^= 0x80;
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_assembly407_eventlog_count(&a) == 5);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 5 &&
           rows[4].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_INVALID &&
           rows[4].code == JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_assembly407_restore_settings(&a, "settings.bak") ==
           JR_BACKUP407_ERR_CHECKSUM);
    assert(jr_assembly407_eventlog_count(&a) == 5);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* With a platform clock, boot restore failures and automatic backup
     * successes are logged with timestamps, and successful boot restore logs
     * its own restore event. */
    reset_env();
    setup_eventlog_backup_ops();
    ops.display_time_ms = display_time_ms;
    ops.backup_path = "settings.bak";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_eventlog_count(&a) == 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 1 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[0].code == JR_BACKUP407_ERR_FILE &&
           rows[0].timestamp == 1000 &&
           rows[0].flags == JR_EVENTLOG407_FLAG_TIME);
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    f.display_now = 2000;
    assert(jr_assembly407_backup_update(&a) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 3);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 3 &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[1].code == 0 && rows[1].timestamp == 2000 &&
           rows[2].type == JR_EVENTLOG407_EVENT_LOG_EXPORT_OK &&
           rows[2].code == 0 && rows[2].timestamp == 2000);
    assert(f.backup_log_present &&
           f.backup_log_length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
               2 * JR_EVENTLOG407_RECORD_SIZE);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(f.backup_log_length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
           3 * JR_EVENTLOG407_RECORD_SIZE);
    f.settings_present = 0;
    f.settings_length = 0;
    memset(f.settings_data, 0, sizeof f.settings_data);
    f.settings_write_calls = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings.loaded_valid);
    assert(jr_assembly407_eventlog_count(&a) == 5);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 5 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[2].type == JR_EVENTLOG407_EVENT_LOG_EXPORT_OK &&
           rows[3].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_OK &&
           rows[3].code == 0 && rows[3].timestamp == 2000 &&
           rows[4].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK &&
           rows[4].code == 0 && rows[4].timestamp == 2000 &&
           rows[4].flags == JR_EVENTLOG407_FLAG_TIME);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_eventlog_usb_export_restore(void)
{
    reset_env();
    setup_eventlog_backup_ops();
    ops.backup_path = "settings.bak";
    struct jr_boot407_status st;
    struct jr_eventlog407_record rows[16];
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.eventlogusb_enabled);
    assert(jr_assembly407_eventlog_usb_result(&a) == JR_EVENTLOGUSB407_OK);
    assert(!strcmp(jr_assembly407_eventlog_usb_message(&a), "ok"));
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 3);

    assert(jr_assembly407_eventlog_export(&a) == JR_EVENTLOGUSB407_OK);
    assert(jr_assembly407_eventlog_usb_result(&a) == JR_EVENTLOGUSB407_OK);
    assert(!strcmp(jr_assembly407_eventlog_usb_message(&a), "ok"));
    assert(f.backup_log_present &&
           f.backup_log_length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
               3 * JR_EVENTLOG407_RECORD_SIZE);
    assert(f.backup_log_open_write_calls == 1 &&
           f.backup_log_write_calls == 1 &&
           f.backup_log_close_write_calls == 1);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    int count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 4 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[3].type == JR_EVENTLOG407_EVENT_LOG_EXPORT_OK &&
           rows[3].code == 0);
    uint8_t package[600];
    size_t package_length = f.backup_log_length;
    memcpy(package, f.backup_log_data, package_length);

    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    assert(jr_assembly407_eventlog_restore(&a) == JR_EVENTLOGUSB407_OK);
    assert(jr_assembly407_eventlog_usb_result(&a) == JR_EVENTLOGUSB407_OK);
    assert(f.backup_log_open_read_calls == 1 &&
           f.backup_log_read_calls >= 1 &&
           f.backup_log_close_read_calls == 1);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 4 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[1].code == 2 &&
           rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[2].code == 1 &&
           rows[3].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_OK &&
           rows[3].code == 0);

    f.backup_log_data[package_length - 1] ^= 0x40;
    assert(jr_assembly407_eventlog_restore(&a) ==
           JR_EVENTLOGUSB407_ERR_CHECKSUM);
    assert(jr_assembly407_eventlog_usb_result(&a) ==
           JR_EVENTLOGUSB407_ERR_CHECKSUM);
    assert(!strcmp(jr_assembly407_eventlog_usb_message(&a),
                   "eventlog-checksum-mismatch"));
    assert(jr_assembly407_eventlog_count(&a) == 5);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 5 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[2].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[3].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_OK &&
           rows[4].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID &&
           rows[4].code == JR_EVENTLOGUSB407_ERR_CHECKSUM);
    assert(jr_assembly407_eventlog_restore(&a) ==
           JR_EVENTLOGUSB407_ERR_CHECKSUM);
    assert(jr_assembly407_eventlog_count(&a) == 5);

    memcpy(f.backup_log_data, package, package_length);
    f.backup_log_data[4] = JR_EVENTLOG407_PACKAGE_VERSION + 1;
    assert(jr_assembly407_eventlog_restore(&a) ==
           JR_EVENTLOGUSB407_ERR_VERSION);
    assert(!strcmp(jr_assembly407_eventlog_usb_message(&a),
                   "eventlog-version-mismatch"));
    assert(jr_assembly407_eventlog_count(&a) == 6);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 6 &&
           rows[5].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID &&
           rows[5].code == JR_EVENTLOGUSB407_ERR_VERSION);

    f.backup_log_present = 0;
    assert(jr_assembly407_eventlog_restore(&a) == JR_EVENTLOGUSB407_ERR_FILE);
    assert(!strcmp(jr_assembly407_eventlog_usb_message(&a),
                   "usb-file-error"));
    assert(jr_assembly407_eventlog_count(&a) == 7);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 7 &&
           rows[6].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR &&
           rows[6].code == JR_EVENTLOGUSB407_ERR_FILE);

    /* Event-log export failure never stops settings backup. */
    f.backup_log_open_write_fail = 1;
    int log_writes = f.backup_log_open_write_calls;
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_backup_result(&a) == JR_BACKUP407_OK);
    assert(f.backup_present && f.backup_length == JR_SETTINGS407_BLOB_SIZE);
    assert(f.backup_log_open_write_calls == log_writes + 1);
    assert(jr_assembly407_eventlog_count(&a) == 9);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 9 &&
           rows[7].type == JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK &&
           rows[7].code == 0 &&
           rows[8].type == JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR &&
           rows[8].code == JR_EVENTLOGUSB407_ERR_FILE);

    /* Event-log export failure never stops OEM return during shutdown. */
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!jr_assembly407_booted(&a));
    count = jr_eventlog407_snapshot(&a.eventlog, rows, 16);
    assert(count >= 9);
    assert(rows[count - 1].type ==
           JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR);
    assert(rows[count - 1].code == JR_EVENTLOGUSB407_ERR_FILE);

    /* Corrupt or missing log packages do not stop boot settings restore. */
    reset_env();
    setup_eventlog_backup_ops();
    ops.backup_path = "settings.bak";
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 100, 1000, 200, 2000,
                                             0, 1, 0) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    uint8_t settings_backup[JR_SETTINGS407_BLOB_SIZE];
    memcpy(settings_backup, f.backup_data, sizeof settings_backup);
    uint8_t log_package[600];
    size_t log_length = f.backup_log_length;
    memcpy(log_package, f.backup_log_data, log_length);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_eventlog_backup_ops();
    ops.backup_path = "settings.bak";
    memcpy(f.backup_data, settings_backup, sizeof settings_backup);
    f.backup_length = sizeof settings_backup;
    f.backup_present = 1;
    memcpy(f.backup_log_data, log_package, log_length);
    f.backup_log_length = log_length;
    f.backup_log_present = 1;
    f.backup_log_data[log_length - 1] ^= 0x40;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_APPLIED);
    assert(a.settings.loaded_valid);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 2 &&
           rows[0].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID &&
           rows[0].code == JR_EVENTLOGUSB407_ERR_CHECKSUM &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK &&
           rows[1].code == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_eventlog_backup_ops();
    ops.backup_path = "settings.bak";
    memcpy(f.backup_data, settings_backup, sizeof settings_backup);
    f.backup_length = sizeof settings_backup;
    f.backup_present = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_boot_restore_state(&a) ==
           JR_ASSEMBLY407_BOOT_RESTORE_APPLIED);
    assert(a.settings.loaded_valid);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 2 &&
           rows[0].type == JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR &&
           rows[0].code == JR_EVENTLOGUSB407_ERR_FILE &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK &&
           rows[1].code == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void eventlog_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
}

static void test_eventlog_screen(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.eventlog_screen_timeout_ms = 5000;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.eventlogscreen_enabled &&
           a.backupscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 7) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_PND_ERROR, -5) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_LOG_EXPORT_OK, 0) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 9);

    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(a.eventlogscreen.count == 9 &&
           a.eventlogscreen.page_count == 2 && a.eventlogscreen.page == 0 &&
           a.eventlogscreen.available && !a.eventlogscreen.corrupt);
    assert(f.es_header_seen && f.es_records_seen && f.es_healthy_seen &&
           f.es_exit_seen && f.es_prev_seen && f.es_next_seen &&
           f.es_export_row_seen);
    assert(jr_assembly407_backup_screen_open(&a) == 0);

    int nx = a.eventlogscreen.next_x + a.eventlogscreen.next_w / 2;
    int ny = a.eventlogscreen.next_y + a.eventlogscreen.next_h / 2;
    int px = a.eventlogscreen.prev_x + a.eventlogscreen.prev_w / 2;
    int py = a.eventlogscreen.prev_y + a.eventlogscreen.prev_h / 2;
    eventlog_screen_tap(nx, ny);
    assert(a.eventlogscreen.page == 1 &&
           a.eventlogscreen.page_changes == 1);
    eventlog_screen_tap(px, py);
    assert(a.eventlogscreen.page == 0 &&
           a.eventlogscreen.page_changes == 2);

    /* Volume keys page while open without changing the output gain. */
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    f.volume_mask = JR_VOLKEY407_DOWN;
    assert(jr_assembly407_volume_keys_update(&a, 1500) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted);
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
    f.display_now = 1029;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
    assert(a.eventlogscreen.page == 0);
    f.display_now = 1030;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
    assert(a.eventlogscreen.page == 1 &&
           a.eventlogscreen.key_events == 1 &&
           a.eventlogscreen.page_changes == 3);
    f.volume_mask = 0;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);

    /* OEM short press only closes the screen. */
    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int restores = f.display_restore_calls;
    int oem_stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_eventlog_screen_running(&a));
    assert(!a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(f.display_restore_calls == restores);
    assert(jr_oem407_stage(&a.oem) == oem_stage);

    /* Timeout closes the screen and releases idle inhibition. */
    f.display_now = 10000;
    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    f.display_now = 14999;
    assert(jr_assembly407_eventlog_screen_update(&a) == 1);
    f.display_now = 15000;
    assert(jr_assembly407_eventlog_screen_update(&a) == 0);
    assert(!jr_assembly407_eventlog_screen_running(&a) &&
           !a.display.idle_inhibited && a.eventlogscreen.timeouts == 1);

    /* Shutdown while open closes the screen cleanly. */
    f.display_now = 15000;
    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a) &&
           a.display.idle_inhibited);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_eventlog_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));

    /* Without a configured event log the screen shows a clear message. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled && a.eventlogscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    assert(f.es_unavailable_seen);
    assert(!a.eventlogscreen.available && a.eventlogscreen.count == 0);
    assert(jr_assembly407_eventlog_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_factory_reset(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.settings_enabled && a.backupscreen_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    assert(jr_assembly407_set_display_settings(&a, 800, 150, 1200, 3000,
                                               150, 750) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 640 && d->pcm_big_endian == 1 &&
           d->pcm_rate == 44100 && d->pcm_channels == 1 &&
           d->output_gain == 420 && d->output_muted == 1 &&
           d->backlight_normal == 800 && d->idle_dim_ms == 1200);

    assert(jr_assembly407_backup_screen_open(&a) == 1);
    assert(f.bs_reset_button_seen);
    int qx = a.backupscreen.reset_x + a.backupscreen.reset_w / 2;
    int qy = a.backupscreen.reset_y + a.backupscreen.reset_h / 2;
    int writes = f.settings_write_calls;

    /* First tap arms the two-stage confirmation; outside tap cancels. */
    backup_screen_tap(qx, qy);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_RESET);
    assert(f.bs_confirm_reset_seen && f.settings_write_calls == writes);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 640 && d->output_gain == 420);
    backup_screen_tap((int)a.backupscreen.width / 2,
                      a.backupscreen.backup_y + 2);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_NONE);
    assert(jr_assembly407_backup_screen_open(&a) == 1);

    /* Confirmed reset applies safe defaults and saves them. */
    backup_screen_tap(qx, qy);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_RESET &&
           f.settings_write_calls == writes);
    backup_screen_tap(qx, qy);
    assert(a.backupscreen.pending_action ==
           JR_BACKUPSCREEN407_ACTION_NONE);
    assert(a.backupscreen.feedback == JR_BACKUPSCREEN407_RESET_OK);
    assert(f.bs_reset_ok_seen && a.backupscreen.reset_attempts == 1 &&
           a.backupscreen.reset_ok == 1);
    assert(f.settings_write_calls == writes + 1 && f.settings_present &&
           f.settings_length == JR_SETTINGS407_BLOB_SIZE);
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_min == 0 &&
           d->touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           d->touch_y_min == 0 &&
           d->touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX &&
           d->swap_xy == 0 && d->invert_x == 0 && d->invert_y == 0 &&
           d->pcm_big_endian == 0 &&
           d->pcm_rate == JR_SETTINGS407_DEFAULT_RATE &&
           d->pcm_channels == JR_SETTINGS407_DEFAULT_CHANNELS &&
           d->output_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           d->output_muted == JR_SETTINGS407_DEFAULT_OUTPUT_MUTED &&
           d->backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           d->backlight_dim == JR_SETTINGS407_DEFAULT_BACKLIGHT_DIM &&
           d->idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           d->idle_off_ms == JR_SETTINGS407_DEFAULT_IDLE_OFF_MS &&
           d->ambient_min == JR_SETTINGS407_DEFAULT_AMBIENT_MIN &&
           d->ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    assert(a.display.touch_x_min == 0 &&
           a.display.touch_x_max == JR_SETTINGS407_DEFAULT_X_MAX &&
           a.display.touch_y_max == JR_SETTINGS407_DEFAULT_Y_MAX &&
           a.display.backlight_normal ==
               JR_SETTINGS407_DEFAULT_BACKLIGHT_NORMAL &&
           a.display.idle_dim_ms == JR_SETTINGS407_DEFAULT_IDLE_DIM_MS &&
           a.display.ambient_max == JR_SETTINGS407_DEFAULT_AMBIENT_MAX);
    assert(a.media.pcm_big_endian == 0 &&
           a.media.default_rate == JR_SETTINGS407_DEFAULT_RATE &&
           a.media.default_channels == JR_SETTINGS407_DEFAULT_CHANNELS &&
           a.media.initial_gain == JR_SETTINGS407_DEFAULT_OUTPUT_GAIN &&
           !a.media.output_configured_muted);
    struct jr_eventlog407_record rows[16];
    int count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 2 &&
           rows[0].type == JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR &&
           rows[1].type == JR_EVENTLOG407_EVENT_SETTINGS_RESET_OK &&
           rows[1].code == 0);

    /* OEM short press closes the screen without touching the rear camera. */
    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_backup_screen_running(&a));
    assert(!a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);

    /* A settings write error keeps current settings, display and audio. */
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_set_audio_settings(&a, 1, 44100, 1) == 1);
    assert(jr_assembly407_set_audio_output(&a, 420, 1) == 1);
    assert(jr_assembly407_set_display_settings(&a, 800, 150, 1200, 3000,
                                               150, 750) == 1);
    uint8_t before_blob[JR_SETTINGS407_BLOB_SIZE];
    memcpy(before_blob, f.settings_data, sizeof before_blob);
    size_t before_length = f.settings_length;
    writes = f.settings_write_calls;
    f.settings_write_fail = 1;
    assert(jr_assembly407_backup_screen_open(&a) == 1);
    qx = a.backupscreen.reset_x + a.backupscreen.reset_w / 2;
    qy = a.backupscreen.reset_y + a.backupscreen.reset_h / 2;
    backup_screen_tap(qx, qy);
    backup_screen_tap(qx, qy);
    assert(a.backupscreen.feedback == JR_BACKUPSCREEN407_RESET_FAILED);
    assert(f.bs_reset_fail_seen && a.backupscreen.reset_attempts == 2 &&
           a.backupscreen.reset_ok == 1);
    assert(f.settings_write_calls == writes + 1);
    assert(f.settings_present && f.settings_length == before_length &&
           !memcmp(f.settings_data, before_blob, sizeof before_blob));
    d = jr_assembly407_settings(&a);
    assert(d && d->touch_x_max == 640 && d->pcm_big_endian == 1 &&
           d->pcm_rate == 44100 && d->pcm_channels == 1 &&
           d->output_gain == 420 && d->output_muted == 1 &&
           d->backlight_normal == 800 && d->idle_dim_ms == 1200 &&
           d->ambient_max == 750);
    assert(a.display.touch_x_max == 640 && a.display.swap_xy == 0 &&
           a.display.backlight_normal == 800 &&
           a.display.idle_dim_ms == 1200 &&
           a.display.ambient_max == 750);
    assert(a.media.pcm_big_endian == 1 && a.media.default_rate == 44100 &&
           a.media.default_channels == 1 && a.media.initial_gain == 420 &&
           a.media.output_configured_muted);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 3 &&
           rows[2].type == JR_EVENTLOG407_EVENT_SETTINGS_RESET_ERROR &&
           rows[2].code == JR_ASSEMBLY407_ERR_SETTINGS);
    assert(jr_assembly407_backup_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_backup_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!jr_assembly407_reset_settings(NULL));
    f.settings_write_fail = 0;
}

static void test_eventlog_screen_clear(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.eventlog_screen_timeout_ms = 5000;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.eventlogscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_PND_ERROR, -5) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 3);
    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    assert(a.eventlogscreen.count == 3 && a.eventlogscreen.page_count == 1);
    assert(f.es_clear_seen);

    int cx = a.eventlogscreen.clear_x + a.eventlogscreen.clear_w / 2;
    int cy = a.eventlogscreen.clear_y + a.eventlogscreen.clear_h / 2;
    eventlog_screen_tap(cx, cy);
    assert(a.eventlogscreen.clear_pending &&
           jr_assembly407_eventlog_count(&a) == 3);
    assert(f.es_confirm_seen);
    eventlog_screen_tap((int)a.eventlogscreen.width / 2,
                        (int)a.eventlogscreen.height / 2);
    assert(!a.eventlogscreen.clear_pending &&
           jr_assembly407_eventlog_count(&a) == 3 &&
           a.eventlogscreen.count == 3);

    cx = a.eventlogscreen.clear_x + a.eventlogscreen.clear_w / 2;
    cy = a.eventlogscreen.clear_y + a.eventlogscreen.clear_h / 2;
    eventlog_screen_tap(cx, cy);
    assert(a.eventlogscreen.clear_pending);
    eventlog_screen_tap(cx, cy);
    assert(!a.eventlogscreen.clear_pending &&
           a.eventlogscreen.clear_attempts == 1 &&
           a.eventlogscreen.clear_ok == 1 &&
           a.eventlogscreen.clear_errors == 0 &&
           !a.eventlogscreen.clear_failed);
    assert(jr_assembly407_eventlog_count(&a) == 0);
    struct jr_eventlog407_record rows[16];
    assert(jr_assembly407_eventlog_snapshot(&a, rows, 16) == 0);
    assert(a.eventlogscreen.count == 0 && a.eventlogscreen.available &&
           !a.eventlogscreen.corrupt);
    assert(f.es_no_events_seen);
    assert(f.eventlog_length == JR_EVENTLOG407_HEADER_SIZE +
           JR_EVENTLOG407_DEFAULT_RECORDS * JR_EVENTLOG407_RECORD_SIZE);
    assert(f.eventlog_blob[8] == 0 && f.eventlog_blob[9] == 0);
    assert(jr_assembly407_eventlog_screen_running(&a));

    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    assert(jr_assembly407_eventlog_screen_close(&a) == 1);
    assert(jr_assembly407_eventlog_screen_open(&a) == 1);
    assert(a.eventlogscreen.count == 2);

    f.eventlog_write_fail = 1;
    cx = a.eventlogscreen.clear_x + a.eventlogscreen.clear_w / 2;
    cy = a.eventlogscreen.clear_y + a.eventlogscreen.clear_h / 2;
    eventlog_screen_tap(cx, cy);
    assert(a.eventlogscreen.clear_pending);
    eventlog_screen_tap(cx, cy);
    assert(!a.eventlogscreen.clear_pending &&
           a.eventlogscreen.clear_attempts == 2 &&
           a.eventlogscreen.clear_ok == 1 &&
           a.eventlogscreen.clear_errors == 1 &&
           a.eventlogscreen.clear_failed);
    assert(jr_assembly407_eventlog_count(&a) == 2);
    assert(a.eventlogscreen.count == 2 && a.eventlogscreen.page_count == 1);
    assert(f.es_clear_failed_seen);
    assert(jr_assembly407_eventlog_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_eventlog_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    f.eventlog_write_fail = 0;
}

static void test_eventlog_screen_shortcut(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlogscreen_enabled && a.backupscreen_enabled &&
           a.selftest_enabled && a.button_enabled && a.volkeys_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 0);
    int writes = f.settings_write_calls;

    /* OEM + mute opens Event Log without toggling mute or long-pressing. */
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_MUTE;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_eventlog_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 0 &&
           f.settings_write_calls == writes);
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    assert(a.eventlog_combo_suppress);
    assert(jr_assembly407_button_update(&a, 5500) == 1);
    assert(jr_assembly407_button_update(&a, 5530) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 0 &&
           f.settings_write_calls == writes);

    /* Release leaves the screen open; the next OEM short press closes it. */
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    assert(!a.eventlog_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 0 &&
           f.settings_write_calls == writes);

    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 6000) == 1);
    assert(jr_assembly407_button_update(&a, 6029) == 1);
    assert(jr_assembly407_button_update(&a, 6030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 6100) == 1);
    assert(jr_assembly407_button_update(&a, 6129) == 1);
    assert(jr_assembly407_button_update(&a, 6130) == 1);
    assert(!jr_assembly407_eventlog_screen_running(&a));
    assert(!a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(jr_oem407_stage(&a.oem) == stage);

    /* Mute alone still toggles normally when OEM is not held. */
    f.volume_mask = JR_VOLKEY407_MUTE;
    assert(jr_assembly407_volume_keys_update(&a, 7000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 7029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 7030) == 1);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 1 &&
           f.settings_write_calls == writes + 1);
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 7100) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 7129) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 7130) == 1);

    /* The combo also leaves an already muted state unchanged. */
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_MUTE;
    assert(jr_assembly407_button_update(&a, 8000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8000) == 1);
    assert(jr_assembly407_button_update(&a, 8029) == 1);
    assert(jr_assembly407_button_update(&a, 8030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8030) == 1);
    assert(jr_assembly407_button_update(&a, 8100) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 1 &&
           f.settings_write_calls == writes + 1);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 8600) == 1);
    assert(jr_assembly407_button_update(&a, 8629) == 1);
    assert(jr_assembly407_button_update(&a, 8630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8630) == 1);
    assert(jr_assembly407_eventlog_screen_running(&a));
    assert(!a.eventlog_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_muted == 1 &&
           f.settings_write_calls == writes + 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_eventlog_screen_running(&a) &&
           !jr_assembly407_backup_screen_running(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void status_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_status_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_status_screen_update(&a) == 1);
}

static void test_status_screen(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled && a.settings_enabled &&
           a.backup_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    assert(jr_assembly407_eventlog_count(&a) == 3);

    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(jr_assembly407_status_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(f.ss_header_seen && f.ss_exit_seen && f.ss_refresh_seen);
    assert(f.ss_boot_seen && f.ss_backup_seen && f.ss_eventlog_seen &&
           f.ss_display_seen && f.ss_front_seen && f.ss_dashboard_seen);
    assert(f.ss_dashboard_unavailable_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "dashboard unavailable"));
    assert(f.ss_overall_warning_seen && f.ss_updated_seen);
    assert(f.ss_records3_seen && f.ss_ready_seen && f.ss_no_phone_seen);
    assert(a.statusscreen.overall == JR_STATUSSCREEN407_WARN);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_BOOT] ==
           JR_STATUSSCREEN407_WARN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_BOOT],
                   "no backup"));
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_BACKUP] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_BACKUP],
                   "ok"));
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_EVENTLOG] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_EVENTLOG],
                   "3 records"));
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO],
        "ready"));
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(jr_assembly407_backup_screen_open(&a) == 0);
    assert(jr_assembly407_eventlog_screen_open(&a) == 0);
    assert(jr_assembly407_selftest_open(&a) == 0);

    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.statusscreen.refreshes == 2 && f.ss_records4_seen);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_EVENTLOG],
                   "4 records"));

    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_status_screen_running(&a));
    assert(!a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(jr_oem407_stage(&a.oem) == stage);

    f.display_now = 10000;
    assert(jr_assembly407_status_screen_open(&a) == 1);
    f.display_now = 14999;
    assert(jr_assembly407_status_screen_update(&a) == 1);
    f.display_now = 15000;
    assert(jr_assembly407_status_screen_update(&a) == 0);
    assert(!jr_assembly407_status_screen_running(&a) &&
           !a.display.idle_inhibited && a.statusscreen.timeouts == 1);

    f.display_now = 15000;
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_status_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!jr_assembly407_status_screen_open(NULL) &&
           jr_assembly407_status_screen_update(NULL) == -1 &&
           jr_assembly407_status_screen_close(NULL) == 0 &&
           !jr_assembly407_status_screen_running(NULL));
}

static void test_status_screen_dashboard_card(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Healthy slot 0 dashboard probe and REFRESH transitions to route error
     * and back without changing USB ownership or OEM state. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(jr_assembly407_status_screen_running(&a) &&
           a.display.idle_inhibited);
    assert(f.ss_dashboard_seen && f.ss_dashboard_route_ok_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "route ok, ready"));
    assert(f.usb_route_calls == 1 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;

    f.usb_route_fail = 1;
    status_screen_tap(rx, ry);
    assert(a.statusscreen.refreshes == 2);
    assert(f.ss_dashboard_route_error_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "route error"));
    assert(a.statusscreen.overall == JR_STATUSSCREEN407_ERROR);
    assert(f.usb_route_calls == 2 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    f.usb_route_fail = 0;
    status_screen_tap(rx, ry);
    assert(a.statusscreen.refreshes == 3);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "route ok, ready"));
    assert(f.usb_route_calls == 3 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned);
    assert(jr_assembly407_status_screen_close(&a) == 1);
    assert(!a.display.idle_inhibited);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_status_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing board: clear unavailable message and yellow level. */
    reset_env();
    setup_backup_screen_ops();
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_dashboard_unavailable_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "dashboard unavailable"));
    rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "dashboard unavailable"));
    assert(jr_assembly407_status_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing R8 callback: explicit callback-missing message, read-only. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.status_screen_timeout_ms = 5000;
    f.usb_hw.port0_route = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_dashboard_callback_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "r8 callback missing"));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 && f.usb_drains == 0 &&
           f.usb_restores == 0 && !f.usb_board_dev.owned);
    assert(jr_assembly407_status_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Generation mismatch: clear red message, no USB role changes. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    f.usb_board_dev.owned = 1;
    f.usb_board_dev.slot = 0;
    f.usb_board_dev.generation = 12;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_dashboard_generation_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "generation mismatch"));
    assert(f.usb_route_calls == 0 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(f.usb_board_dev.owned && f.usb_board_dev.slot == 0 &&
           f.usb_board_dev.generation == 12);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_status_screen_dashboard_monitor(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* With the periodic monitor active the USB DASHBOARD card shows the last
     * result, check time and transition/error counters; REFRESH still performs
     * a read-only probe and updates them without changing USB role or OEM. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_port_monitor_state(&a, 0) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[0].probes == 1 &&
           a.port_monitor[0].transitions == 1 &&
           a.port_monitor[0].healthy == 1 &&
           a.port_monitor[0].have_sample &&
           a.port_monitor[0].last_ms == 1000);
    assert(f.usb_route_calls == 2);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.port_monitor[0].probes == 2 &&
           a.port_monitor[0].transitions == 1 &&
           a.port_monitor[0].healthy == 1 &&
           a.port_monitor[0].last_ms == 1000);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "ok T=1000ms tr=1 e=0"));
    assert(f.usb_route_calls == 4 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[0].probes == 3 &&
           a.port_monitor[0].transitions == 1 &&
           a.port_monitor[0].healthy == 1);
    assert(f.usb_route_calls == 6);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "ok T=1000ms tr=1 e=0"));

    /* Route error transition is shown red with its counters and check time. */
    f.usb_route_fail = 1;
    f.display_now = 2000;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.port_monitor[0].probes == 4 &&
           a.port_monitor[0].transitions == 2 &&
           a.port_monitor[0].route_errors == 1 &&
           a.port_monitor[0].last_ms == 2000);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "route error T=2000ms tr=2 e=1"));
    assert(f.usb_route_calls == 8 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Repeated identical state: probe count rises, counters do not. */
    status_screen_tap(rx, ry);
    assert(a.port_monitor[0].probes == 5 &&
           a.port_monitor[0].transitions == 2 &&
           a.port_monitor[0].route_errors == 1);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "route error T=2000ms tr=2 e=1"));
    assert(f.usb_route_calls == 10);

    /* Recovery keeps the error counter and updates result/time. */
    f.usb_route_fail = 0;
    f.display_now = 3000;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[0].probes == 6 &&
           a.port_monitor[0].transitions == 3 &&
           a.port_monitor[0].healthy == 2 &&
           a.port_monitor[0].route_errors == 1 &&
           a.port_monitor[0].last_ms == 3000);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "ok T=3000ms tr=3 e=1"));
    assert(f.usb_route_calls == 12 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing platform clock keeps the monitor disabled and the card on the
     * previous live-probe behaviour. */
    reset_env();
    setup_backup_screen_ops();
    ops.display_time_ms = NULL;
    ops.backlight = NULL;
    ops.backlight_normal = 0;
    ops.backlight_dim = 0;
    ops.idle_dim_ms = 0;
    ops.idle_off_ms = 0;
    ops.ambient_read = NULL;
    ops.ambient_min = 0;
    ops.ambient_max = 0;
    ops.dashboard_monitor_ms = 1000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.port_monitor[0].probes == 0 &&
           a.port_monitor[0].transitions == 0);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_USB_DASHBOARD] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_USB_DASHBOARD],
        "dashboard unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_status_screen_front_monitor(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* With the periodic monitor active the FRONT/USB card shows the slot 1
     * last result, check time and transition/error counters; REFRESH performs
     * a read-only probe without changing USB role or OEM state. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].state == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[1].probes == 1 &&
           a.port_monitor[1].transitions == 1 &&
           a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].have_sample &&
           a.port_monitor[1].last_ms == 1000);
    assert(f.usb_route_calls == 2);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.port_monitor[1].probes == 2 &&
           a.port_monitor[1].transitions == 1 &&
           a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].last_ms == 1000);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "ok T=1000ms tr=1 e=0"));
    assert(f.usb_route_calls == 4 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[1].probes == 3 &&
           a.port_monitor[1].transitions == 1 &&
           a.port_monitor[1].healthy == 1);
    assert(f.usb_route_calls == 6);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "ok T=1000ms tr=1 e=0"));

    /* Front route error is shown red with its counters and check time while
     * the dashboard port remains healthy. */
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[1].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.port_monitor[1].probes == 4 &&
           a.port_monitor[1].transitions == 2 &&
           a.port_monitor[1].route_errors == 1 &&
           a.port_monitor[1].last_ms == 2000);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[0].transitions == 1 &&
           a.port_monitor[0].route_errors == 0);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "route error T=2000ms tr=2 e=1"));
    assert(f.usb_route_calls == 8 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Repeated identical state: probe count rises, counters do not. */
    status_screen_tap(rx, ry);
    assert(a.port_monitor[1].probes == 5 &&
           a.port_monitor[1].transitions == 2 &&
           a.port_monitor[1].route_errors == 1);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "route error T=2000ms tr=2 e=1"));
    assert(f.usb_route_calls == 10);

    /* Recovery keeps the error counter and updates result/time. */
    f.usb_route_fail_slot[1] = 0;
    f.display_now = 3000;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[1].state ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[1].probes == 6 &&
           a.port_monitor[1].transitions == 3 &&
           a.port_monitor[1].healthy == 2 &&
           a.port_monitor[1].route_errors == 1 &&
           a.port_monitor[1].last_ms == 3000);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "ok T=3000ms tr=3 e=1"));
    assert(f.usb_route_calls == 12 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Monitor disabled: the FRONT/USB card keeps its existing live status
     * behaviour and the front monitor counters stay untouched. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.dashboard_monitor_ms = 0;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    f.usb_route_calls = 0;
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.port_monitor[1].probes == 0 &&
           a.port_monitor[1].transitions == 0);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "no phone"));
    assert(f.usb_route_calls == 1 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.port_monitor[1].probes == 0 &&
           a.port_monitor[1].transitions == 0);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "no phone"));
    assert(f.usb_route_calls == 2);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing platform clock also keeps the monitor disabled and preserves
     * the existing FRONT/USB card behaviour. */
    reset_env();
    setup_backup_screen_ops();
    ops.display_time_ms = NULL;
    ops.backlight = NULL;
    ops.backlight_normal = 0;
    ops.backlight_dim = 0;
    ops.idle_dim_ms = 0;
    ops.idle_off_ms = 0;
    ops.ambient_read = NULL;
    ops.ambient_min = 0;
    ops.ambient_max = 0;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.port_monitor[1].probes == 0 &&
           a.port_monitor[1].transitions == 0);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_FRONT_USB] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_FRONT_USB],
                   "no phone"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_status_screen_transition_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Successful auto-export is shown on the Device Status card and in the
     * exported status report; REFRESH updates the suppression counter, and
     * USB role and OEM state stay untouched. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && a.usbtransitionreport_enabled &&
           a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_export_valid &&
           a.transition_auto_exports == 1 &&
           a.transition_auto_errors == 0 &&
           a.transition_auto_result == JR_USBTRANSITIONREPORT407_OK &&
           a.transition_auto_trigger ==
               JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR &&
           a.transition_auto_export_ms == 2000);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_transition_seen && f.ss_transition_ok_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "ok route error T=2000ms exp=1 err=0 sup=0 "
        "settings.bak.usbtransitions"));
    int ex = a.statusscreen.export_x + a.statusscreen.export_w / 2;
    int ey = a.statusscreen.export_y + a.statusscreen.export_h / 2;
    status_screen_tap(ex, ey);
    assert(a.statusreport.exports == 1 && a.statusreport.errors == 0);
    assert(f.backup_status_present &&
           f.backup_status_length == JR_STATUSREPORT407_PACKAGE_SIZE);
    const uint8_t *entry = f.backup_status_data +
        JR_STATUSREPORT407_HEADER_SIZE + 4 +
        JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT *
            JR_STATUSREPORT407_CARD_SIZE;
    assert(entry[0] == (uint8_t)JR_STATUSSCREEN407_OK);
    assert(!strcmp((const char *)(entry + 1),
                   "ok route error T=2000ms exp=1 err=0 sup=0 "
                   "settings.bak.usbtransitions"));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* A suppressed trigger only increments the suppression counter; REFRESH
     * shows the updated counter while the last attempt stays unchanged. */
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_suppressed == 1 &&
           a.transition_auto_exports == 1 &&
           a.transition_auto_errors == 0 &&
           a.transition_auto_export_ms == 2000);
    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(f.ss_transition_suppressed_seen);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "ok route error T=2000ms exp=1 err=0 sup=1 "
        "settings.bak.usbtransitions"));
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* USB write failure is shown red with the file result; a later retry
     * after the suppression window updates the card back to OK via REFRESH. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 20000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.backup_transition_write_fail = 1;
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 1 &&
           a.transition_auto_result == JR_USBTRANSITIONREPORT407_ERR_FILE &&
           a.transition_auto_trigger ==
               JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR &&
           a.transition_auto_export_ms == 2000);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_transition_error_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "usb-file-error route error T=2000ms exp=0 err=1 sup=0 "
        "settings.bak.usbtransitions"));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    f.backup_transition_write_fail = 0;
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000 + JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_errors == 1 &&
           a.transition_auto_result == JR_USBTRANSITIONREPORT407_OK &&
           a.transition_auto_export_ms ==
               2000u + JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS);
    rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(f.ss_transition_retry_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "ok route error T=12000ms exp=1 err=1 sup=0 "
        "settings.bak.usbtransitions"));
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Disabled monitor shows a safe yellow value and clear message. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 0;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled && a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_transition_disabled_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "auto-export disabled"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path keeps the card on a safe not-configured message. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && !a.usbtransitionreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_transition_unconfigured_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "export not configured"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup callbacks show the same safe message. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.dashboard_monitor_ms = 1000;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && !a.backup_enabled &&
           !a.usbtransitionreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_transition_unconfigured_seen);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(
        a.statusscreen.detail[JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT],
        "export not configured"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_status_report_export(void)
{
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    struct jr_boot407_status st;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled && a.statusreport_enabled &&
           a.backup_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(f.ss_export_seen && f.ss_refresh_seen);
    assert(jr_statusscreen407_feedback(&a.statusscreen) ==
           JR_STATUSSCREEN407_FEEDBACK_READY);
    int ex = a.statusscreen.export_x + a.statusscreen.export_w / 2;
    int ey = a.statusscreen.export_y + a.statusscreen.export_h / 2;
    unsigned events = jr_assembly407_eventlog_count(&a);
    status_screen_tap(ex, ey);
    assert(a.statusreport.exports == 1 && a.statusreport.errors == 0);
    assert(f.backup_status_open_write_calls == 1 &&
           f.backup_status_write_calls == 1 &&
           f.backup_status_close_write_calls == 1 &&
           f.backup_status_present);
    assert(f.backup_status_length == JR_STATUSREPORT407_PACKAGE_SIZE);
    assert(f.backup_status_data[0] == 'J' &&
           f.backup_status_data[1] == 'S' &&
           f.backup_status_data[2] == 'R' &&
           f.backup_status_data[3] == '1' &&
           f.backup_status_data[4] == JR_STATUSREPORT407_VERSION);
    assert(f.backup_status_data[7] == 1);
    assert(f.backup_status_data[8] == (1000 & 0xff) &&
           f.backup_status_data[9] == ((1000 >> 8) & 0xff));
    assert(f.backup_status_data[JR_STATUSREPORT407_HEADER_SIZE] ==
           (uint8_t)a.statusscreen.overall);
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        const uint8_t *entry = f.backup_status_data +
            JR_STATUSREPORT407_HEADER_SIZE + 4 +
            card * JR_STATUSREPORT407_CARD_SIZE;
        assert(entry[0] == (uint8_t)a.statusscreen.level[card]);
        assert(!strcmp((const char *)(entry + 1),
                       a.statusscreen.detail[card]));
    }
    assert(jr_statusscreen407_feedback(&a.statusscreen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.ss_report_saved_seen);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_STATUS_REPORT_OK &&
           rows[count - 1].code == 0);

    /* A USB open failure is shown on screen and logged; refresh still works. */
    int overall_before = a.statusscreen.overall;
    int eventlog_level = a.statusscreen.level[JR_STATUSSCREEN407_CARD_EVENTLOG];
    f.backup_status_open_write_fail = 1;
    status_screen_tap(ex, ey);
    assert(a.statusreport.exports == 1 && a.statusreport.errors == 1);
    assert(f.backup_status_open_write_calls == 2 &&
           f.backup_status_write_calls == 1 &&
           f.backup_status_close_write_calls == 1);
    assert(jr_statusscreen407_feedback(&a.statusscreen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.ss_export_failed_seen);
    assert(jr_assembly407_status_screen_running(&a));
    assert(a.statusscreen.overall == overall_before &&
           a.statusscreen.level[JR_STATUSSCREEN407_CARD_EVENTLOG] ==
               eventlog_level);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR &&
           rows[count - 1].code == JR_STATUSREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    unsigned refreshes = a.statusscreen.refreshes;
    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    status_screen_tap(rx, ry);
    assert(a.statusscreen.refreshes == refreshes + 1);
    assert(jr_assembly407_status_screen_running(&a));

    /* A USB write failure closes the file, reports failure and keeps the
     * screen usable and OEM return intact. */
    f.backup_status_open_write_fail = 0;
    f.backup_status_write_fail = 1;
    status_screen_tap(ex, ey);
    assert(a.statusreport.exports == 1 && a.statusreport.errors == 2);
    assert(f.backup_status_open_write_calls == 3 &&
           f.backup_status_write_calls == 2 &&
           f.backup_status_close_write_calls == 2);
    assert(jr_statusscreen407_feedback(&a.statusscreen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR &&
           rows[count - 1].code == JR_STATUSREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    int rear_before = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_status_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear_before && f.rear_set_calls == rear_sets);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path gives a clear screen message and logs the failure. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled && !a.statusreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    ex = a.statusscreen.export_x + a.statusscreen.export_w / 2;
    ey = a.statusscreen.export_y + a.statusscreen.export_h / 2;
    status_screen_tap(ex, ey);
    assert(a.statusscreen.export_attempts == 1 &&
           a.statusscreen.export_unavailable == 1 &&
           a.statusscreen.export_errors == 0);
    assert(f.ss_unconfigured_seen);
    assert(jr_statusscreen407_feedback(&a.statusscreen) ==
           JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.backup_status_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR &&
           rows[count - 1].code == JR_STATUSREPORT407_ERR_INPUT);
    assert(jr_assembly407_status_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB file callbacks also show the clear unconfigured message. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled && !a.backup_enabled &&
           !a.statusreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    ex = a.statusscreen.export_x + a.statusscreen.export_w / 2;
    ey = a.statusscreen.export_y + a.statusscreen.export_h / 2;
    status_screen_tap(ex, ey);
    assert(a.statusscreen.export_unavailable == 1 && f.ss_unconfigured_seen);
    assert(jr_assembly407_status_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_eventlog_integration(void)
{
    reset_env();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.display_time_ms = display_time_ms;
    f.display_now = 500;
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.eventlog.max_records ==
           JR_EVENTLOG407_DEFAULT_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == 0);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->display_allowed(base->ctx) == 1);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle != NULL);
    assert(jr_assembly407_eventlog_count(&a) == 1);
    struct jr_eventlog407_record rows[16];
    int count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 1 &&
           rows[0].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[0].code == 7 && rows[0].timestamp == 500 &&
           rows[0].flags == JR_EVENTLOG407_FLAG_TIME);
    base->state(base->ctx, 7, "carplay");
    base->state(base->ctx, 7, "carplay");
    assert(jr_assembly407_eventlog_count(&a) == 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 2 &&
           rows[1].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[1].code == 7 && rows[1].repeat == 2);
    base->usb_close(base->ctx, handle);
    assert(jr_assembly407_eventlog_count(&a) == 3);
    assert(jr_assembly407_shutdown(&a) == 0);
    count = jr_eventlog407_snapshot(&a.eventlog, rows, 16);
    assert(count == 4 &&
           rows[2].type == JR_EVENTLOG407_EVENT_IPHONE_DISCONNECT &&
           rows[2].code == 7 &&
           rows[3].type == JR_EVENTLOG407_EVENT_OEM_RETURN);
    assert(f.eventlog_length == JR_EVENTLOG407_HEADER_SIZE +
           JR_EVENTLOG407_DEFAULT_RECORDS * JR_EVENTLOG407_RECORD_SIZE);

    /* Chain-health transitions record route/auth/PND/startup errors once. */
    reset_env();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.chain_health = selftest_health;
    memset(&selftest_health_data, 0, sizeof selftest_health_data);
    selftest_health_data.startup_result = -16;
    selftest_health_data.heap_ok = 0;
    selftest_health_data.route = JR_FRONT_CARPLAY;
    selftest_health_data.auth_state = JR_CHAIN_AUTH_VERIFIED;
    selftest_health_data.authenticated = 1;
    selftest_health_data.error_count = 1;
    selftest_health_data.errors[0].source = "pnd";
    selftest_health_data.errors[0].code = -3;
    selftest_health_data.errors[0].reason = "short-drain";
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_eventlog_sync(&a) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    int seen_startup = 0, seen_route = 0, seen_auth = 0, seen_pnd = 0;
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    for (int i = 0; i < count; i++) {
        if (rows[i].type == JR_EVENTLOG407_EVENT_STARTUP_ERROR &&
            rows[i].code == -16) seen_startup = 1;
        if (rows[i].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
            rows[i].code == JR_FRONT_CARPLAY) seen_route = 1;
        if (rows[i].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
            rows[i].code == JR_CHAIN_AUTH_VERIFIED) seen_auth = 1;
        if (rows[i].type == JR_EVENTLOG407_EVENT_PND_ERROR &&
            rows[i].code == -3) seen_pnd = 1;
    }
    assert(seen_startup && seen_route && seen_auth && seen_pnd);
    assert(jr_assembly407_eventlog_sync(&a) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 4);
    selftest_health_data.startup_result = 0;
    selftest_health_data.heap_ok = 1;
    selftest_health_data.route = JR_FRONT_STOCK;
    selftest_health_data.auth_state = JR_CHAIN_AUTH_NONE;
    selftest_health_data.authenticated = 0;
    selftest_health_data.error_count = 0;
    assert(jr_assembly407_eventlog_sync(&a) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 6);
    count = jr_assembly407_eventlog_snapshot(&a, rows, 16);
    assert(count == 6 &&
           rows[4].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[4].code == JR_FRONT_STOCK &&
           rows[5].type == JR_EVENTLOG407_EVENT_AUTH_RESULT &&
           rows[5].code == JR_CHAIN_AUTH_NONE);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 5) == 1);
    assert(jr_assembly407_eventlog_count(&a) == 7);
    f.eventlog_write_fail = 1;
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_STARTUP_ERROR, -99) == 0);
    assert(a.eventlog.write_errors == 1 && a.eventlog.dirty);
    f.eventlog_write_fail = 0;
    assert(jr_assembly407_eventlog_flush(&a) == 1);
    assert(!a.eventlog.dirty);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* A failed cold start is logged before shutdown. */
    reset_env();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    start_code = -12;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == -12);
    count = jr_eventlog407_snapshot(&a.eventlog, rows, 16);
    assert(count == 1 &&
           rows[0].type == JR_EVENTLOG407_EVENT_STARTUP_ERROR &&
           rows[0].code == -12);
    assert(jr_assembly407_eventlog_snapshot(&a, rows, 16) == -1);
    assert(jr_assembly407_eventlog_record(NULL,
        JR_EVENTLOG407_EVENT_OEM_RETURN, 0) == 0);
    assert(jr_assembly407_eventlog_sync(NULL) == -1);

    reset_env();
    ops.eventlog_read = eventlog_read;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_EVENTLOG);
    assert(st.stage_name && !strcmp(st.stage_name, "assembly-eventlog"));
}

static void test_idle_watchdog(void)
{
    /* No platform clock callback: watchdog disabled, old behavior intact. */
    reset_env();
    ops.idle_timeout_ms = 1000;
    ops.idle_retry_ms = 200;
    ops.idle_recovery_limit = 2;
    ops.idle_return_stock = idle_return_stock;
    f.idle_return_stock_result = 1;
    f.idle_now = 0;
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.idle_enabled &&
           jr_assembly407_idle_state(&a) == JR_IDLE407_DISABLED);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.idle_now = 50000;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.idle_return_stock_calls == 0);
    assert(a.display.display_owned);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    ops.idle_time_ms = idle_time_ms;
    ops.idle_timeout_ms = 0;
    ops.idle_recovery_limit = 2;
    memset(&st, 0, sizeof st);
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) ==
           JR_ASSEMBLY407_ERR_IDLE);
    assert(st.stage_name && !strcmp(st.stage_name, "assembly-idle"));

    /* Idle timeout fades/mutes audio, restores OEM/stock and stops. */
    reset_env();
    ops.idle_time_ms = idle_time_ms;
    ops.idle_timeout_ms = 1000;
    ops.idle_retry_ms = 200;
    ops.idle_recovery_limit = 2;
    ops.idle_return_stock = idle_return_stock;
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 1;
    f.idle_return_stock_result = 1;
    f.idle_now = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.idle_enabled &&
           jr_assembly407_idle_state(&a) == JR_IDLE407_STOPPED);
    base = jr_assembly407_bridge(&a);
    const struct rhb_bridge_v2 *v2 =
        (const struct rhb_bridge_v2 *)base;
    assert(base->display_allowed(base->ctx) == 1);
    assert(jr_assembly407_idle_state(&a) == JR_IDLE407_WATCHING);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    assert(v2->media.open_pcm16(v2->media.ctx, 48000, 2) == 1);
    f.idle_now = 500;
    const int16_t pcm[2] = {(int16_t)0x1234, (int16_t)0xabcd};
    assert(v2->media.write_pcm16(v2->media.ctx, pcm, 1, 1000) == 1);
    assert(a.idle.last_activity_ms == 500);
    f.idle_now = 1499;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.idle_return_stock_calls == 0);
    f.idle_now = 1500;
    struct rhb_event ev;
    memset(&ev, 0, sizeof ev);
    f.touch_available = 1;
    f.touch_x = 250;
    f.touch_y = 500;
    f.touch_pressed = 1;
    assert(base->poll(base->ctx, &ev, 1) == 1);
    assert(a.idle.last_activity_ms == 1500);
    f.idle_now = 2499;
    assert(jr_assembly407_idle_update(&a) == 0);
    f.bt.enabled = 0;
    f.bt.connected = 0;
    f.bt.profile = 0;
    f.rear = 0;
    int route_calls = f.audio_route_calls;
    int pcm_closes = f.pcm_close_calls;
    int display_restores = f.display_restore_calls;
    f.idle_now = 2500;
    assert(jr_assembly407_idle_update(&a) == 1);
    assert(a.idle.state == JR_IDLE407_STOPPED && a.idle.timeouts == 1 &&
           a.idle.recoveries == 1 && a.idle.failures == 0);
    assert(jr_assembly407_idle_state(&a) == JR_IDLE407_STOPPED);
    assert(f.idle_return_stock_calls == 1);
    assert(f.audio_route_calls == route_calls + 1 &&
           f.audio_route_seen_muted == 1 &&
           f.audio_route_seen_pcm_closed > pcm_closes);
    assert(f.pcm_close_calls == pcm_closes + 1 &&
           f.mic_close_calls >= 1 && f.muted_at_close == 1);
    assert(!a.media.pcm_open && !a.media.mic_open);
    assert(!a.display.display_owned &&
           !jr_bridge407_display_owned(&a.bridge) &&
           !jr_bridge407_usb_open(&a.bridge));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.display_restore_calls == display_restores + 1);
    assert(f.rear == 1 && bt_is(1, 1, 3));
    f.idle_now = 9000;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.idle_return_stock_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Route recovery errors retry at a bounded interval and stop at limit. */
    reset_env();
    ops.idle_time_ms = idle_time_ms;
    ops.idle_timeout_ms = 1000;
    ops.idle_retry_ms = 200;
    ops.idle_recovery_limit = 2;
    ops.idle_return_stock = idle_return_stock;
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 0;
    f.idle_return_stock_result = 1;
    f.idle_now = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.idle_now = 1000;
    assert(jr_assembly407_idle_update(&a) == -1);
    assert(a.idle.state == JR_IDLE407_RETRY_WAIT && a.idle.attempts == 1 &&
           a.idle.failures == 1 && a.idle.timeouts == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_FALLBACK);
    assert(f.audio_route_calls == 1 && f.idle_return_stock_calls == 1);
    assert(f.rear == 1 && bt_is(1, 1, 3) &&
           !a.display.display_owned && f.display_restore_calls >= 1);
    f.idle_now = 1199;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.audio_route_calls == 1);
    f.idle_now = 1200;
    assert(jr_assembly407_idle_update(&a) == -1);
    assert(a.idle.state == JR_IDLE407_FAILED && a.idle.attempts == 2 &&
           a.idle.failures == 2 && a.idle.exhausted == 1);
    assert(f.audio_route_calls == 2 && f.idle_return_stock_calls == 2);
    f.idle_now = 5000;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.audio_route_calls == 2 && f.idle_return_stock_calls == 2);

    /* A valid iPhone event clears the counter and allows a fresh attempt. */
    f.audio_route_result = 1;
    base->state(base->ctx, 7, "carplay");
    assert(a.idle.state == JR_IDLE407_WATCHING && a.idle.attempts == 0);
    f.idle_now = 6000;
    assert(jr_assembly407_idle_update(&a) == 1);
    assert(a.idle.state == JR_IDLE407_STOPPED && a.idle.recoveries == 1);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(f.audio_route_calls == 3 && f.idle_return_stock_calls == 3);
    assert(jr_assembly407_idle_update(&a) == 0);

    /* Manual/error clear resets retry state and disconnect stops watching. */
    reset_env();
    ops.idle_time_ms = idle_time_ms;
    ops.idle_timeout_ms = 1000;
    ops.idle_retry_ms = 200;
    ops.idle_recovery_limit = 2;
    ops.idle_return_stock = idle_return_stock;
    ops.audio_route_oem = audio_route_oem;
    f.audio_route_result = 0;
    f.idle_return_stock_result = 1;
    f.idle_now = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.idle_now = 1000;
    assert(jr_assembly407_idle_update(&a) == -1);
    assert(a.idle.state == JR_IDLE407_RETRY_WAIT);
    assert(jr_assembly407_idle_stop(&a) == 1);
    assert(a.idle.state == JR_IDLE407_STOPPED && a.idle.attempts == 0);
    f.idle_now = 2000;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(f.audio_route_calls == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    ops.idle_time_ms = idle_time_ms;
    ops.idle_timeout_ms = 1000;
    ops.idle_retry_ms = 200;
    ops.idle_recovery_limit = 2;
    f.idle_now = 0;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    base = jr_assembly407_bridge(&a);
    assert(base->display_allowed(base->ctx) == 1);
    void *handle = base->usb_open(base->ctx, 7, 1, &phone);
    assert(handle != NULL);
    assert(jr_assembly407_idle_state(&a) == JR_IDLE407_WATCHING);
    base->usb_close(base->ctx, handle);
    assert(jr_assembly407_idle_state(&a) == JR_IDLE407_STOPPED &&
           a.idle.attempts == 0);
    f.idle_now = 2000;
    assert(jr_assembly407_idle_update(&a) == 0);
    assert(jr_assembly407_idle_update(NULL) == -1);
    assert(jr_assembly407_idle_state(NULL) == JR_IDLE407_DISABLED);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_selftest_dashboard_probe(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* No R8 board configured: explicit unavailable message. */
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "dashboard unavailable"));
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Healthy slot 0 route and readiness: read-only pass, no USB role or
     * OEM restore side effects. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    unsigned pulls = (unsigned)f.usb_pulls;
    unsigned drains = (unsigned)f.usb_drains;
    unsigned restores = (unsigned)f.usb_restores;
    int rear = f.rear;
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_PASS);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "slot0 route ok"));
    assert(f.usb_route_calls == 1);
    assert(f.usb_cfg_writes == 0 && (unsigned)f.usb_pulls == pulls &&
           (unsigned)f.usb_drains == drains &&
           (unsigned)f.usb_restores == restores);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(jr_assembly407_selftest_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(f.rear == rear && jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* PORT0 route error is reported as a failure without changing role. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    f.usb_route_fail = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "route error"));
    assert(a.selftest.overall_status == JR_SELFTEST407_FAIL);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 && f.usb_drains == 0 &&
           f.usb_restores == 0 && !f.usb_board_dev.owned);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Route not yet confirmed is reported as pending/unknown. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    f.usb_route_pending = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "route pending"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing R8 route/read callback gives an explicit unavailable reason. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "r8 callback missing"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* An active attachment with a different generation is a mismatch. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    f.usb_board_dev.owned = 1;
    f.usb_board_dev.slot = 0;
    f.usb_board_dev.generation = 12;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    f.usb_route_calls = 0;
    assert(jr_assembly407_selftest_open(&a) == 1);
    assert(a.selftest.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(
        a.selftest.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
        "generation mismatch"));
    assert(f.usb_route_calls == 0 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_selftest_headless_snapshot(void)
{
    struct jr_boot407_status st;
    struct jr_assembly407_selftest_snapshot snap;
    memset(&st, 0, sizeof st);

    /* Headless snapshot with fake hardware: same rows and read-only dashboard
     * probe as the on-screen self-test without opening/rendering the LCD. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.chain_health = selftest_health;
    memset(&selftest_health_data, 0, sizeof selftest_health_data);
    selftest_health_data.route = JR_FRONT_CARPLAY;
    selftest_health_data.route_reason = "none";
    selftest_health_data.auth_state = JR_CHAIN_AUTH_VERIFIED;
    selftest_health_data.authenticated = 1;
    selftest_health_data.pnd_state = 2;
    selftest_health_data.startup_result = 0;
    selftest_health_data.startup_stage = "jr_front_open";
    selftest_health_data.heap_aligned = 1;
    selftest_health_data.heap_ok = 1;
    selftest_health_data.heap_size = 0x1800;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.selftest_enabled);
    assert(jr_assembly407_backup_settings(&a, "settings.bak") ==
           JR_BACKUP407_OK);
    int clears = f.screen_clear_calls;
    int presents = f.screen_present_calls;
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    unsigned pulls = (unsigned)f.usb_pulls;
    unsigned drains = (unsigned)f.usb_drains;
    unsigned restores = (unsigned)f.usb_restores;
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    assert(jr_assembly407_selftest_last(&a) == NULL);
    assert(jr_assembly407_selftest_snapshot(&a, &snap) == 1);
    assert(!jr_assembly407_selftest_running(&a));
    assert(a.selftest.renders == 0);
    assert(f.screen_clear_calls == clears &&
           f.screen_present_calls == presents);
    assert(snap.overall_status == JR_SELFTEST407_UNKNOWN);
    assert(snap.error_count == 0);
    assert(snap.dashboard_status == JR_SELFTEST407_PASS);
    assert(!strcmp(snap.dashboard_reason, "slot0 route ok"));
    assert(snap.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_PASS);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_USB_DASHBOARD],
                   "slot0 route ok"));
    assert(snap.row_status[JR_SELFTEST407_ROW_BOOT] ==
           JR_SELFTEST407_PASS);
    assert(strstr(snap.row_reason[JR_SELFTEST407_ROW_BOOT],
                  "50.00.07/4.07"));
    assert(snap.row_status[JR_SELFTEST407_ROW_USB] ==
           JR_SELFTEST407_PASS);
    assert(snap.row_status[JR_SELFTEST407_ROW_AUTH] ==
           JR_SELFTEST407_PASS);
    assert(snap.row_status[JR_SELFTEST407_ROW_PND] ==
           JR_SELFTEST407_PASS);
    assert(snap.row_status[JR_SELFTEST407_ROW_DISPLAY] ==
           JR_SELFTEST407_PASS);
    assert(snap.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_PASS);
    assert(snap.row_status[JR_SELFTEST407_ROW_ERRORS] ==
           JR_SELFTEST407_PASS);
    assert(snap.have_time == 1 && snap.checked_ms == 1000);
    assert(f.usb_route_calls == 1);
    assert(f.usb_cfg_writes == 0 && (unsigned)f.usb_pulls == pulls &&
           (unsigned)f.usb_drains == drains &&
           (unsigned)f.usb_restores == restores);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    const struct jr_assembly407_selftest_snapshot *last =
        jr_assembly407_selftest_last(&a);
    assert(last && last->overall_status == snap.overall_status &&
           last->error_count == snap.error_count &&
           last->dashboard_status == snap.dashboard_status &&
           !strcmp(last->dashboard_reason, snap.dashboard_reason));
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        assert(last->row_status[row] == snap.row_status[row]);
        assert(!strcmp(last->row_reason[row], snap.row_reason[row]));
    }
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* No screen callbacks: headless still works and reports the missing
     * display section with its unavailable rows. */
    reset_env();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.selftest_enabled);
    assert(jr_assembly407_selftest_snapshot(&a, &snap) == 1);
    assert(snap.row_status[JR_SELFTEST407_ROW_DISPLAY] ==
           JR_SELFTEST407_FAIL);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_DISPLAY],
                   "no screen"));
    assert(snap.row_status[JR_SELFTEST407_ROW_AUTH] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_AUTH], "no health"));
    assert(snap.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_BACKUP],
                   "backup not configured"));
    assert(snap.dashboard_status == JR_SELFTEST407_PASS);
    assert(!strcmp(snap.dashboard_reason, "slot0 route ok"));
    assert(snap.overall_status == JR_SELFTEST407_FAIL);
    assert(snap.error_count >= 1);
    assert(snap.row_status[JR_SELFTEST407_ROW_ERRORS] ==
           JR_SELFTEST407_FAIL);
    assert(f.screen_clear_calls == 0 && f.screen_present_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Dashboard route error is reported read-only from the headless API. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.chain_health = selftest_health;
    memset(&selftest_health_data, 0, sizeof selftest_health_data);
    selftest_health_data.route = JR_FRONT_CARPLAY;
    selftest_health_data.route_reason = "none";
    selftest_health_data.auth_state = JR_CHAIN_AUTH_VERIFIED;
    selftest_health_data.authenticated = 1;
    selftest_health_data.pnd_state = 2;
    selftest_health_data.heap_ok = 1;
    selftest_health_data.heap_aligned = 1;
    selftest_health_data.startup_result = 0;
    f.display_now = 1000;
    f.usb_route_fail = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_selftest_snapshot(&a, &snap) == 1);
    assert(snap.dashboard_status == JR_SELFTEST407_FAIL);
    assert(!strcmp(snap.dashboard_reason, "route error"));
    assert(snap.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_FAIL);
    assert(snap.overall_status == JR_SELFTEST407_FAIL);
    assert(snap.error_count >= 1);
    assert(snap.row_status[JR_SELFTEST407_ROW_ERRORS] ==
           JR_SELFTEST407_FAIL);
    assert(f.usb_route_calls == 1 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Unavailable sections keep their explicit messages and the API handles
     * invalid/inactive input with unavailable rows. */
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_selftest_snapshot(&a, &snap) == 1);
    assert(snap.dashboard_status == JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(snap.dashboard_reason, "dashboard unavailable"));
    assert(snap.row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_UNKNOWN);
    assert(snap.row_status[JR_SELFTEST407_ROW_AUTH] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_AUTH], "no health"));
    assert(snap.row_status[JR_SELFTEST407_ROW_PND] ==
           JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(snap.row_reason[JR_SELFTEST407_ROW_PND], "no health"));
    assert(snap.row_status[JR_SELFTEST407_ROW_BACKUP] ==
           JR_SELFTEST407_UNKNOWN);
    assert(strstr(snap.row_reason[JR_SELFTEST407_ROW_BACKUP], "no backup"));
    assert(snap.row_status[JR_SELFTEST407_ROW_DISPLAY] ==
           JR_SELFTEST407_PASS);
    assert(snap.overall_status == JR_SELFTEST407_UNKNOWN);
    assert(snap.error_count == 0);
    struct jr_assembly407_selftest_snapshot empty;
    assert(jr_assembly407_selftest_snapshot(NULL, &empty) == 0);
    assert(empty.overall_status == JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(empty.row_reason[0], "unavailable"));
    assert(jr_assembly407_selftest_snapshot(&a, NULL) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_selftest_snapshot(&a, &empty) == 0);
    assert(empty.overall_status == JR_SELFTEST407_UNKNOWN);
    assert(!strcmp(empty.row_reason[0], "unavailable"));
    assert(!strcmp(empty.dashboard_reason, "unavailable"));
}

static void usbdiag_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_usbdiag_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_usbdiag_screen_update(&a) == 1);
}

static void test_usbdiag_screen(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Healthy ports and guard: both cards render read-only probe data and the
     * screen does not change USB ownership or OEM state. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbdiagscreen_enabled && a.selftest_enabled &&
           a.statusscreen_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->display_allowed(base->ctx) == 1);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(f.ud_header_seen && f.ud_dash_seen && f.ud_front_seen &&
           f.ud_exit_seen && f.ud_refresh_seen);
    assert(f.ud_time_seen && f.ud_route_ok_seen && f.ud_gen_seen &&
           f.ud_ready_yes_seen);
    assert(f.ud_guard_healthy_seen && f.ud_counters_zero_seen &&
           f.ud_lasterr_none_seen);
    assert(f.ud_green_circles >= 2 && f.ud_red_circles == 0 &&
           f.ud_yellow_circles == 0);
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const struct jr_usbdiag407_port *p = &a.usbdiagscreen.ports[slot];
        assert(p->available && p->level == JR_USBDIAG407_OK);
        assert(p->route == JR_USBDIAG407_ROUTE_OK && p->ready);
        assert(p->have_cfg && p->cfg == 0x0440);
        assert(p->slot == slot && p->generation == 11);
        assert(p->guard_enabled &&
               p->guard_state == JR_USBGUARD407_HEALTHY);
        assert(!strcmp(p->guard_name, "HEALTHY"));
        assert(p->guard_errors == 0 && p->guard_resets == 0 &&
               p->guard_faults == 0);
        assert(!strcmp(p->last_error, "none"));
    }
    assert(f.usb_route_calls == 2);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 && f.usb_drains == 0 &&
           f.usb_restores == 0);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_backup_screen_open(&a) == 0);
    assert(jr_assembly407_eventlog_screen_open(&a) == 0);
    assert(jr_assembly407_status_screen_open(&a) == 0);
    assert(jr_assembly407_selftest_open(&a) == 0);

    int rx = a.usbdiagscreen.refresh_x + a.usbdiagscreen.refresh_w / 2;
    int ry = a.usbdiagscreen.refresh_y + a.usbdiagscreen.refresh_h / 2;
    assert(rx > 0 && ry > 0);
    f.display_now = 2000;
    usbdiag_screen_tap(rx, ry);
    assert(a.usbdiagscreen.refreshes == 2 &&
           a.usbdiagscreen.last_refresh_ms == 2000 && f.ud_time_seen);
    assert(f.usb_route_calls == 4);
    f.display_now = 5999;
    assert(jr_assembly407_usbdiag_screen_update(&a) == 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    f.display_now = 6000;
    assert(jr_assembly407_usbdiag_screen_update(&a) == 0);
    assert(!jr_assembly407_usbdiag_screen_running(&a) &&
           !a.display.idle_inhibited && a.usbdiagscreen.timeouts == 1);

    /* OEM short press closes only the screen; shutdown still restores OEM. */
    f.display_now = 7000;
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbdiag_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_usbdiag_screen_running(&a) &&
           !a.display.idle_inhibited && !jr_assembly407_booted(&a));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* PORT0 route error is shown red with the route error message and stays
     * read-only. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    f.usb_route_fail = 1;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(f.ud_route_error_seen && f.ud_ready_no_seen &&
           f.ud_lasterr_route_seen);
    assert(f.ud_red_circles >= 2);
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const struct jr_usbdiag407_port *p = &a.usbdiagscreen.ports[slot];
        assert(p->available && p->level == JR_USBDIAG407_ERROR);
        assert(p->route == JR_USBDIAG407_ROUTE_ERROR && !p->ready);
        assert(!strcmp(p->last_error, "route error"));
    }
    assert(f.usb_route_calls == 2 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* No R8 board: both cards show explicit unavailable messages. */
    reset_env();
    setup_backup_screen_ops();
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(f.ud_route_unavail_seen && f.ud_gen_none_seen &&
           f.ud_ready_none_seen && f.ud_guard_unavail_seen &&
           f.ud_counters_none_seen);
    assert(f.ud_lasterr_dash_unavail_seen &&
           f.ud_lasterr_front_unavail_seen);
    assert(f.ud_yellow_circles >= 2);
    assert(!strcmp(a.usbdiagscreen.ports[0].last_error,
                   "dashboard unavailable"));
    assert(!strcmp(a.usbdiagscreen.ports[1].last_error,
                   "front unavailable"));
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_usbdiag_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing R8 callback gives a clear message while the screen stays
     * usable. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.usbdiag_screen_timeout_ms = 5000;
    f.usb_hw.port0_route = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(f.ud_route_unavail_seen && f.ud_lasterr_callback_seen);
    assert(!strcmp(a.usbdiagscreen.ports[0].last_error,
                   "r8 callback missing"));
    assert(!strcmp(a.usbdiagscreen.ports[1].last_error,
                   "r8 callback missing"));
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* OEM + both volume keys opens USB diagnostics without changing audio
     * settings and interferes with no other screen; OEM short press closes. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbdiagscreen_enabled && a.button_enabled &&
           a.volkeys_enabled && a.settings_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    int writes = f.settings_write_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_DOWN;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(a.usbdiag_combo_suppress);
    assert(jr_assembly407_button_update(&a, 5500) == 1);
    assert(jr_assembly407_button_update(&a, 5530) == 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(!a.usbdiag_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 6000) == 1);
    assert(jr_assembly407_button_update(&a, 6029) == 1);
    assert(jr_assembly407_button_update(&a, 6030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 6100) == 1);
    assert(jr_assembly407_button_update(&a, 6129) == 1);
    assert(jr_assembly407_button_update(&a, 6130) == 1);
    assert(!jr_assembly407_usbdiag_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_usbdiag_screen_open(NULL) &&
           jr_assembly407_usbdiag_screen_update(NULL) == -1 &&
           jr_assembly407_usbdiag_screen_close(NULL) == 0 &&
           !jr_assembly407_usbdiag_screen_running(NULL));
}

static void test_usbdiag_report_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* EXPORT REPORT writes a versioned CRC32 snapshot of both ports next to
     * the backup path, shows feedback and logs the event without touching USB
     * ownership or OEM state. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbdiagscreen_enabled && a.usbdiagreport_enabled &&
           a.eventlog_enabled && a.backup_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    assert(f.ud_export_seen && f.ud_refresh_seen && f.ud_exit_seen);
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_READY);
    int ex = a.usbdiagscreen.export_x + a.usbdiagscreen.export_w / 2;
    int ey = a.usbdiagscreen.export_y + a.usbdiagscreen.export_h / 2;
    int rx = a.usbdiagscreen.refresh_x + a.usbdiagscreen.refresh_w / 2;
    int ry = a.usbdiagscreen.refresh_y + a.usbdiagscreen.refresh_h / 2;
    unsigned events = jr_assembly407_eventlog_count(&a);
    int route_calls = f.usb_route_calls;
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    usbdiag_screen_tap(ex, ey);
    assert(a.usbdiagreport.exports == 1 && a.usbdiagreport.errors == 0);
    assert(f.backup_usbdiag_open_write_calls == 1 &&
           f.backup_usbdiag_write_calls == 1 &&
           f.backup_usbdiag_close_write_calls == 1 &&
           f.backup_usbdiag_present);
    assert(f.backup_usbdiag_length ==
           JR_USBDIAGREPORT407_PACKAGE_SIZE);
    assert(f.backup_usbdiag_data[0] == 'J' &&
           f.backup_usbdiag_data[1] == 'U' &&
           f.backup_usbdiag_data[2] == 'D' &&
           f.backup_usbdiag_data[3] == '1' &&
           f.backup_usbdiag_data[4] == JR_USBDIAGREPORT407_VERSION);
    assert(f.backup_usbdiag_data[5] == JR_USBDIAGSCREEN407_PORTS);
    assert(f.backup_usbdiag_data[6] == JR_USBDIAGSCREEN407_NAME_MAX);
    assert(f.backup_usbdiag_data[7] == 1);
    assert(f.backup_usbdiag_data[8] == (1000 & 0xff) &&
           f.backup_usbdiag_data[9] == ((1000 >> 8) & 0xff));
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const uint8_t *entry = f.backup_usbdiag_data +
            JR_USBDIAGREPORT407_HEADER_SIZE +
            slot * JR_USBDIAGREPORT407_PORT_SIZE;
        assert(entry[0] == slot && entry[1] == 1 &&
               entry[2] == JR_USBDIAG407_OK &&
               entry[3] == JR_USBDIAG407_ROUTE_OK && entry[4] == 1 &&
               entry[5] == 1 && entry[6] == 1 &&
               entry[7] == JR_USBGUARD407_HEALTHY);
        assert((entry[8] | (entry[9] << 8)) == 0x0440);
        uint32_t gen = (uint32_t)entry[10] | ((uint32_t)entry[11] << 8) |
            ((uint32_t)entry[12] << 16) | ((uint32_t)entry[13] << 24);
        assert(gen == 11);
        assert(!strcmp((const char *)(entry + 26), "HEALTHY"));
        assert(!strcmp((const char *)(entry + 26 +
                                      JR_USBDIAGSCREEN407_NAME_MAX),
                       "none"));
    }
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_OK);
    assert(f.ud_report_saved_seen);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(f.usb_route_calls == route_calls && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBDIAG_REPORT_OK &&
           rows[count - 1].code == 0);

    /* USB open failure is shown on screen and logged; REFRESH, closing and
     * OEM return still work. */
    f.backup_usbdiag_open_write_fail = 1;
    usbdiag_screen_tap(ex, ey);
    assert(a.usbdiagreport.exports == 1 && a.usbdiagreport.errors == 1);
    assert(f.backup_usbdiag_open_write_calls == 2 &&
           f.backup_usbdiag_write_calls == 1 &&
           f.backup_usbdiag_close_write_calls == 1);
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_FAILED);
    assert(f.ud_export_failed_seen);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR &&
           rows[count - 1].code == JR_USBDIAGREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    unsigned refreshes = a.usbdiagscreen.refreshes;
    usbdiag_screen_tap(rx, ry);
    assert(a.usbdiagscreen.refreshes == refreshes + 1);
    assert(jr_assembly407_usbdiag_screen_running(&a));

    /* USB write failure closes the file and logs once more with the same
     * repeat; the screen keeps working and OEM short press still closes. */
    f.backup_usbdiag_open_write_fail = 0;
    f.backup_usbdiag_write_fail = 1;
    usbdiag_screen_tap(ex, ey);
    assert(a.usbdiagreport.exports == 1 && a.usbdiagreport.errors == 2);
    assert(f.backup_usbdiag_open_write_calls == 3 &&
           f.backup_usbdiag_write_calls == 2 &&
           f.backup_usbdiag_close_write_calls == 2);
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_FAILED);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR &&
           rows[count - 1].code == JR_USBDIAGREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    f.backup_usbdiag_write_fail = 0;
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbdiag_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path gives a clear screen message and logs failure. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbdiagscreen_enabled && !a.usbdiagreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    ex = a.usbdiagscreen.export_x + a.usbdiagscreen.export_w / 2;
    ey = a.usbdiagscreen.export_y + a.usbdiagscreen.export_h / 2;
    usbdiag_screen_tap(ex, ey);
    assert(a.usbdiagscreen.export_attempts == 1 &&
           a.usbdiagscreen.export_unavailable == 1 &&
           a.usbdiagscreen.export_errors == 0);
    assert(f.ud_unconfigured_seen);
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.backup_usbdiag_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR &&
           rows[count - 1].code == JR_USBDIAGREPORT407_ERR_INPUT);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB file callbacks also show the unconfigured message. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.usbdiag_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbdiagscreen_enabled && !a.backup_enabled &&
           !a.usbdiagreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 1);
    ex = a.usbdiagscreen.export_x + a.usbdiagscreen.export_w / 2;
    ey = a.usbdiagscreen.export_y + a.usbdiagscreen.export_h / 2;
    usbdiag_screen_tap(ex, ey);
    assert(a.usbdiagscreen.export_attempts == 1 &&
           a.usbdiagscreen.export_unavailable == 1 &&
           a.usbdiagscreen.export_errors == 0);
    assert(jr_usbdiag407_feedback(&a.usbdiagscreen) ==
           JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(jr_assembly407_usbdiag_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void displaytest_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_displaytest_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_displaytest_screen_update(&a) == 1);
}

static void test_displaytest_screen(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Full-screen display and touch test: colour cycling, last-touch marker
     * and count, NEXT COLOR button, timeout, OEM close and OEM return intact. */
    reset_env();
    setup_backup_screen_ops();
    ops.displaytest_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.displaytestscreen_enabled && a.button_enabled &&
           a.volkeys_enabled && a.settings_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(!strcmp(jr_assembly407_displaytest_message(&a), "ready"));
    assert(jr_assembly407_displaytest_screen_open(&a) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(f.dt_header_seen && f.dt_last_touch_seen && f.dt_no_touch_seen &&
           f.dt_touches_zero_seen && f.dt_next_color_seen &&
           f.dt_exit_seen);
    assert(a.displaytestscreen.color == 0 &&
           jr_displaytest407_color(&a.displaytestscreen) == 0);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 0);
    assert(f.dt_red_clears >= 1 && f.dt_green_clears == 0 &&
           f.dt_blue_clears == 0 && f.dt_white_clears == 0 &&
           f.dt_black_clears == 0);
    assert(jr_assembly407_status_screen_open(&a) == 0);
    assert(jr_assembly407_usbdiag_screen_open(&a) == 0);

    displaytest_screen_tap(120, 90);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 1);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 1);
    uint16_t tx = 0, ty = 0;
    assert(jr_displaytest407_last_touch(&a.displaytestscreen, &tx, &ty));
    assert(tx == 120 && ty == 90);
    assert(f.dt_green_clears >= 1 && f.dt_coord_seen &&
           f.dt_touches_one_seen);

    displaytest_screen_tap(400, 300);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 2);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 2);
    assert(f.dt_blue_clears == 1);
    displaytest_screen_tap(10, 10);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 3);
    assert(f.dt_white_clears == 1);
    displaytest_screen_tap(20, 20);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 4);
    assert(f.dt_black_clears == 1);
    displaytest_screen_tap(30, 30);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 0);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 5);

    int bx = a.displaytestscreen.next_x + a.displaytestscreen.next_w / 2;
    int by = a.displaytestscreen.next_y + a.displaytestscreen.next_h / 2;
    assert(bx > 0 && by > 0);
    displaytest_screen_tap(bx, by);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 1);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 6);
    assert(f.dt_green_clears >= 2 && jr_assembly407_displaytest_screen_running(&a));

    f.display_now = 5999;
    assert(jr_assembly407_displaytest_screen_update(&a) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    f.display_now = 6000;
    assert(jr_assembly407_displaytest_screen_update(&a) == 0);
    assert(!jr_assembly407_displaytest_screen_running(&a) &&
           !a.display.idle_inhibited && a.displaytestscreen.timeouts == 1);

    /* OEM short press closes only the screen; shutdown still restores OEM. */
    f.display_now = 7000;
    assert(jr_assembly407_displaytest_screen_open(&a) == 1);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_displaytest_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!strcmp(jr_assembly407_displaytest_message(&a), "disabled"));

    /* Holding OEM + all volume keys opens the screen without changing audio
     * settings or opening another combo screen. */
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.displaytestscreen_enabled && a.button_enabled &&
           a.volkeys_enabled && a.settings_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    int writes = f.settings_write_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_MASK_ALL;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_displaytest_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    assert(!jr_assembly407_usbdiag_screen_running(&a));
    assert(!jr_assembly407_eventlog_screen_running(&a));
    assert(!jr_assembly407_status_screen_running(&a));
    assert(a.displaytest_combo_suppress);
    assert(jr_assembly407_button_update(&a, 5500) == 1);
    assert(jr_assembly407_button_update(&a, 5530) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    assert(!a.displaytest_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 6000) == 1);
    assert(jr_assembly407_button_update(&a, 6029) == 1);
    assert(jr_assembly407_button_update(&a, 6030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 6100) == 1);
    assert(jr_assembly407_button_update(&a, 6129) == 1);
    assert(jr_assembly407_button_update(&a, 6130) == 1);
    assert(!jr_assembly407_displaytest_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing screen callbacks report the clear message and open returns 0. */
    reset_env();
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.displaytestscreen_enabled);
    assert(!strcmp(jr_assembly407_displaytest_message(&a),
                   "display unavailable"));
    assert(jr_assembly407_displaytest_screen_open(&a) == 0);
    assert(!jr_assembly407_displaytest_screen_running(&a));
    assert(jr_assembly407_displaytest_screen_update(&a) == -1);
    assert(jr_assembly407_shutdown(&a) == 0);

    assert(jr_assembly407_displaytest_screen_open(NULL) == 0);
    assert(jr_assembly407_displaytest_screen_update(NULL) == -1);
    assert(jr_assembly407_displaytest_screen_close(NULL) == 0);
    assert(!jr_assembly407_displaytest_screen_running(NULL));
    assert(!strcmp(jr_assembly407_displaytest_message(NULL), "disabled"));
}

static void test_selftest_headless_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Headless self-test export without screen callbacks: fresh snapshot is
     * collected, written next to backup_path as a versioned CRC32 package and
     * logged without changing OEM state. */
    reset_env();
    setup_usb_board_ops(11);
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.display_time_ms = display_time_ms;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.selftest_enabled && a.selftestreport_enabled &&
           a.backup_enabled && a.eventlog_enabled);
    assert(jr_assembly407_selftest_export_result(&a) ==
           JR_SELFTESTREPORT407_OK);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a), "ok"));
    unsigned events = jr_assembly407_eventlog_count(&a);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_selftest_export(&a) == 1);
    assert(a.selftestreport.exports == 1 && a.selftestreport.errors == 0);
    assert(f.backup_selftest_open_write_calls == 1 &&
           f.backup_selftest_write_calls == 1 &&
           f.backup_selftest_close_write_calls == 1 &&
           f.backup_selftest_present);
    assert(f.backup_selftest_length == JR_SELFTESTREPORT407_PACKAGE_SIZE);
    const struct jr_assembly407_selftest_snapshot *snap =
        jr_assembly407_selftest_last(&a);
    assert(snap && snap->have_time && snap->checked_ms == 1000);
    assert(snap->row_status[JR_SELFTEST407_ROW_USB_DASHBOARD] ==
           JR_SELFTEST407_PASS);
    assert(!strcmp(snap->dashboard_reason, "slot0 route ok"));
    const uint8_t *blob = f.backup_selftest_data;
    assert(blob[0] == 'J' && blob[1] == 'S' && blob[2] == 'T' &&
           blob[3] == '1');
    assert(blob[4] == JR_SELFTESTREPORT407_VERSION);
    assert(blob[5] == JR_SELFTEST407_ROWS);
    assert(blob[6] == JR_SELFTEST407_REASON_MAX);
    assert(blob[7] == 1);
    assert(blob[8] == (1000 & 0xff) && blob[9] == ((1000 >> 8) & 0xff) &&
           blob[10] == 0 && blob[11] == 0);
    const uint8_t *body = blob + JR_SELFTESTREPORT407_HEADER_SIZE;
    assert(body[0] == (uint8_t)snap->overall_status);
    assert(body[1] == (uint8_t)(snap->error_count & 0xff) &&
           body[2] == (uint8_t)((snap->error_count >> 8) & 0xff) &&
           body[3] == 0 && body[4] == 0);
    assert(body[5] == (uint8_t)snap->dashboard_status);
    assert(!strcmp((const char *)(body + 6), snap->dashboard_reason));
    const uint8_t *rows = body + JR_SELFTESTREPORT407_BODY_FIXED_SIZE;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        const uint8_t *entry =
            rows + row * JR_SELFTESTREPORT407_ROW_SIZE;
        assert(entry[0] == (uint8_t)snap->row_status[row]);
        uint32_t time = (uint32_t)entry[1] |
            ((uint32_t)entry[2] << 8) | ((uint32_t)entry[3] << 16) |
            ((uint32_t)entry[4] << 24);
        assert(time == snap->checked_ms);
        assert(!strcmp((const char *)(entry + 5),
                       snap->row_reason[row]));
    }
    assert(jr_assembly407_selftest_export_result(&a) ==
           JR_SELFTESTREPORT407_OK);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a), "ok"));
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows_log[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK &&
           rows_log[count - 1].code == 0);

    /* USB open failure is reported clearly and logged. */
    f.backup_selftest_open_write_fail = 1;
    assert(jr_assembly407_selftest_export(&a) == 0);
    assert(a.selftestreport.exports == 1 && a.selftestreport.errors == 1);
    assert(f.backup_selftest_open_write_calls == 2 &&
           f.backup_selftest_write_calls == 1 &&
           f.backup_selftest_close_write_calls == 1);
    assert(jr_assembly407_selftest_export_result(&a) ==
           JR_SELFTESTREPORT407_ERR_FILE);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a),
                   "usb-file-error"));
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code == JR_SELFTESTREPORT407_ERR_FILE &&
           rows_log[count - 1].repeat == 1);

    /* USB write failure closes the file and repeats the same error entry. */
    f.backup_selftest_open_write_fail = 0;
    f.backup_selftest_write_fail = 1;
    assert(jr_assembly407_selftest_export(&a) == 0);
    assert(a.selftestreport.exports == 1 && a.selftestreport.errors == 2);
    assert(f.backup_selftest_open_write_calls == 3 &&
           f.backup_selftest_write_calls == 2 &&
           f.backup_selftest_close_write_calls == 2);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a),
                   "usb-file-error"));
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code == JR_SELFTESTREPORT407_ERR_FILE &&
           rows_log[count - 1].repeat == 2);
    f.backup_selftest_write_fail = 0;
    assert(jr_assembly407_selftest_export(&a) == 1);
    assert(a.selftestreport.exports == 2 && a.selftestreport.errors == 2);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a), "ok"));
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a), "disabled"));

    /* Missing backup path: clear message, log entry, no write. */
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "";
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.selftestreport_enabled);
    assert(jr_assembly407_selftest_export_result(&a) ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a),
                   "usb not configured"));
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_selftest_export(&a) == -1);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a),
                   "usb not configured"));
    assert(f.backup_selftest_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows_log,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows_log[count - 1].type ==
               JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR &&
           rows_log[count - 1].code == JR_SELFTESTREPORT407_ERR_INPUT);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB file callbacks: clear message, no write, OEM intact. */
    reset_env();
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_path = NULL;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.selftestreport_enabled);
    events = jr_assembly407_eventlog_count(&a);
    int oem_stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_selftest_export(&a) == -1);
    assert(!strcmp(jr_assembly407_selftest_export_message(&a),
                   "usb not configured"));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    assert(jr_oem407_stage(&a.oem) == oem_stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    assert(jr_assembly407_selftest_export(NULL) == -1);
    assert(jr_assembly407_selftest_export_result(NULL) ==
           JR_SELFTESTREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_selftest_export_message(NULL),
                   "disabled"));
}

static uint32_t diag_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t diag_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void test_displaytest_report_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* SAVE REPORT writes the current display/touch test result as a versioned
     * CRC32 package next to backup_path, shows feedback, logs the event and
     * leaves colour cycling, closing and OEM return working. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.displaytest_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.displaytestscreen_enabled && a.displaytestreport_enabled &&
           a.eventlog_enabled && a.backup_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_displaytest_screen_open(&a) == 1);
    assert(f.dt_save_label_seen && f.dt_next_color_seen);
    displaytest_screen_tap(120, 90);
    displaytest_screen_tap(240, 120);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 2);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 2);
    int sx = a.displaytestscreen.save_x + a.displaytestscreen.save_w / 2;
    int sy = a.displaytestscreen.save_y + a.displaytestscreen.save_h / 2;
    assert(sx > 0 && sy > 0);
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.display_now = 1500;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestreport.exports == 1 &&
           a.displaytestreport.errors == 0);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_OK);
    assert(f.dt_report_saved_seen);
    assert(a.displaytestscreen.save_attempts == 1 &&
           a.displaytestscreen.save_ok == 1 &&
           a.displaytestscreen.save_errors == 0 &&
           a.displaytestscreen.save_unavailable == 0);
    assert(f.backup_displaytest_open_write_calls == 1 &&
           f.backup_displaytest_write_calls == 1 &&
           f.backup_displaytest_close_write_calls == 1 &&
           f.backup_displaytest_present);
    assert(f.backup_displaytest_length ==
           JR_DISPLAYTESTREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_displaytest_data;
    assert(blob[0] == 'J' && blob[1] == 'D' && blob[2] == 'T' &&
           blob[3] == '1');
    assert(blob[4] == JR_DISPLAYTESTREPORT407_VERSION);
    assert(blob[5] == JR_DISPLAYTESTSCREEN407_COLORS);
    assert(blob[6] == JR_DISPLAYTESTREPORT407_BODY_SIZE);
    assert(blob[7] == 1);
    assert(diag_u32(blob + 8) == 1500);
    const uint8_t *body = blob + JR_DISPLAYTESTREPORT407_HEADER_SIZE;
    assert(body[0] == 2 && body[1] == 1 && body[2] == 0 && body[3] == 1);
    assert(diag_u16(body + 4) == 240);
    assert(diag_u16(body + 6) == 120);
    assert(diag_u32(body + 8) == 2u);
    assert(diag_u32(body + 12) == 5000u);
    assert(diag_u32(body + 16) == 500u);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 2);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 2);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_OK &&
           rows[count - 1].code == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* USB open/write failures show the clear feedback, log the error and do
     * not stop colour cycling. */
    f.backup_displaytest_open_write_fail = 1;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestreport.exports == 1 &&
           a.displaytestreport.errors == 1);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_FAILED);
    assert(f.dt_save_failed_seen);
    assert(a.displaytestscreen.save_attempts == 2 &&
           a.displaytestscreen.save_errors == 1);
    assert(f.backup_displaytest_open_write_calls == 2 &&
           f.backup_displaytest_write_calls == 1 &&
           f.backup_displaytest_close_write_calls == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR &&
           rows[count - 1].code == JR_DISPLAYTESTREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    displaytest_screen_tap(50, 50);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 3);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 3);
    assert(jr_assembly407_displaytest_screen_running(&a));

    f.backup_displaytest_open_write_fail = 0;
    f.backup_displaytest_write_fail = 1;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestreport.exports == 1 &&
           a.displaytestreport.errors == 2);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_FAILED);
    assert(f.backup_displaytest_open_write_calls == 3 &&
           f.backup_displaytest_write_calls == 2 &&
           f.backup_displaytest_close_write_calls == 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR &&
           rows[count - 1].code == JR_DISPLAYTESTREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    f.backup_displaytest_write_fail = 0;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestreport.exports == 2 &&
           a.displaytestreport.errors == 2);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_OK);
    assert(f.backup_displaytest_open_write_calls == 4 &&
           f.backup_displaytest_write_calls == 3 &&
           f.backup_displaytest_close_write_calls == 3);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 3);

    /* USB errors did not stop OEM exit closing the screen or OEM return. */
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_displaytest_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path: clear on-screen message, no write, failure
     * logged, colour cycling and closing still work. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.displaytest_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.displaytestscreen_enabled && !a.displaytestreport_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_displaytest_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    sx = a.displaytestscreen.save_x + a.displaytestscreen.save_w / 2;
    sy = a.displaytestscreen.save_y + a.displaytestscreen.save_h / 2;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestscreen.save_attempts == 1 &&
           a.displaytestscreen.save_unavailable == 1 &&
           a.displaytestscreen.save_ok == 0 &&
           a.displaytestscreen.save_errors == 0);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(f.dt_unconfigured_seen);
    assert(f.backup_displaytest_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR &&
           rows[count - 1].code == JR_DISPLAYTESTREPORT407_ERR_INPUT);
    displaytest_screen_tap(10, 10);
    assert(jr_displaytest407_color(&a.displaytestscreen) == 1);
    assert(jr_displaytest407_touches(&a.displaytestscreen) == 1);
    assert(jr_assembly407_displaytest_screen_running(&a));
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing USB file callbacks: clear message, no write, OEM intact. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.displaytest_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.displaytestreport_enabled &&
           a.displaytestscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_displaytest_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    sx = a.displaytestscreen.save_x + a.displaytestscreen.save_w / 2;
    sy = a.displaytestscreen.save_y + a.displaytestscreen.save_h / 2;
    displaytest_screen_tap(sx, sy);
    assert(a.displaytestscreen.save_attempts == 1 &&
           a.displaytestscreen.save_unavailable == 1);
    assert(jr_displaytest407_feedback(&a.displaytestscreen) ==
           JR_DISPLAYTEST407_FEEDBACK_SAVE_UNAVAILABLE);
    assert(f.dt_unconfigured_seen);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR &&
           rows[count - 1].code == JR_DISPLAYTESTREPORT407_ERR_INPUT);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_diag_bundle_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Full diagnostic bundle: status report, headless self-test snapshot,
     * both-port USB diagnostics report and event log snapshot in one
     * versioned CRC32 package, logged in the event log without changing USB
     * role/ownership or OEM state. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 2000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.diagbundle_enabled && a.eventlog_enabled && a.backup_enabled);
    const struct rhb_bridge_v1 *base = jr_assembly407_bridge(&a);
    struct rhb_phone phone;
    memset(&phone, 0, sizeof phone);
    assert(base->usb_open(base->ctx, 7, 1, &phone) != NULL);
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int cfg_writes = f.usb_cfg_writes;
    int pulls = f.usb_pulls;
    int drains = f.usb_drains;
    int restores = f.usb_restores;
    int owned = f.usb_board_dev.owned;
    uint32_t generation = f.usb_board_dev.generation;
    assert(jr_assembly407_diag_export(&a) == 1);
    assert(a.diagbundle.exports == 1 && a.diagbundle.errors == 0);
    assert(jr_assembly407_diag_export_result(&a) == JR_DIAGBUNDLE407_OK);
    assert(!strcmp(jr_assembly407_diag_export_message(&a), "ok"));
    assert(f.backup_diag_open_write_calls == 1 &&
           f.backup_diag_write_calls == 1 &&
           f.backup_diag_close_write_calls == 1 &&
           f.backup_diag_present);
    assert(f.backup_diag_length > JR_DIAGBUNDLE407_HEADER_SIZE +
           JR_DIAGBUNDLE407_SECTIONS *
               JR_DIAGBUNDLE407_SECTION_DESC_SIZE &&
           f.backup_diag_length <= JR_DIAGBUNDLE407_MAX_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_diag_data;
    assert(blob[0] == 'J' && blob[1] == 'D' && blob[2] == 'B' &&
           blob[3] == '1');
    assert(blob[4] == JR_DIAGBUNDLE407_VERSION);
    assert(blob[5] == JR_DIAGBUNDLE407_SECTIONS);
    assert(blob[6] == JR_DIAGBUNDLE407_HEADER_SIZE);
    assert(blob[7] == 1);
    assert(diag_u32(blob + 8) == 2000);
    assert(jr_diagbundle407_validate(blob, f.backup_diag_length) ==
           JR_DIAGBUNDLE407_OK);
    size_t offset = JR_DIAGBUNDLE407_HEADER_SIZE +
        JR_DIAGBUNDLE407_SECTIONS * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
    int seen_status = 0, seen_selftest = 0, seen_usbdiag = 0;
    int seen_eventlog = 0, seen_transitions = 0;
    struct jr_usbtransitionreport407_data transitions_pkg;
    for (unsigned i = 0; i < JR_DIAGBUNDLE407_SECTIONS; i++) {
        const uint8_t *desc = blob + JR_DIAGBUNDLE407_HEADER_SIZE +
            i * JR_DIAGBUNDLE407_SECTION_DESC_SIZE;
        uint32_t length = diag_u32(desc + 4);
        const uint8_t *payload = blob + offset;
        if (desc[0] == JR_DIAGBUNDLE407_SECTION_STATUS) {
            seen_status = 1;
            assert(length == JR_STATUSREPORT407_PACKAGE_SIZE);
            assert(payload[0] == 'J' && payload[1] == 'S' &&
                   payload[2] == 'R' && payload[3] == '1');
            assert(payload[4] == JR_STATUSREPORT407_VERSION);
        } else if (desc[0] == JR_DIAGBUNDLE407_SECTION_SELFTEST) {
            seen_selftest = 1;
            assert(length == JR_SELFTESTREPORT407_PACKAGE_SIZE);
            assert(payload[0] == 'J' && payload[1] == 'S' &&
                   payload[2] == 'T' && payload[3] == '1');
            assert(payload[4] == JR_SELFTESTREPORT407_VERSION);
        } else if (desc[0] == JR_DIAGBUNDLE407_SECTION_USBDIAG) {
            seen_usbdiag = 1;
            assert(length == JR_USBDIAGREPORT407_PACKAGE_SIZE);
            assert(payload[0] == 'J' && payload[1] == 'U' &&
                   payload[2] == 'D' && payload[3] == '1');
            assert(payload[4] == JR_USBDIAGREPORT407_VERSION);
            assert(payload[JR_USBDIAGREPORT407_HEADER_SIZE] == 0);
            assert(payload[JR_USBDIAGREPORT407_HEADER_SIZE +
                           JR_USBDIAGREPORT407_PORT_SIZE] == 1);
        } else if (desc[0] == JR_DIAGBUNDLE407_SECTION_TRANSITIONS) {
            seen_transitions = 1;
            assert(length == JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
            assert(payload[0] == 'J' && payload[1] == 'U' &&
                   payload[2] == 'T' && payload[3] == '1');
            assert(payload[4] == JR_USBTRANSITIONREPORT407_VERSION);
            assert(payload[5] == JR_USBTRANSITIONSCREEN407_FILTER_ALL);
            assert(jr_usbtransitionreport407_decode(payload, length,
                                                    &transitions_pkg) ==
                   JR_USBTRANSITIONREPORT407_OK);
            assert(transitions_pkg.event_count <=
                   JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
        } else if (desc[0] == JR_DIAGBUNDLE407_SECTION_EVENTLOG) {
            seen_eventlog = 1;
            assert(length >= JR_EVENTLOG407_PACKAGE_HEADER_SIZE);
            assert(payload[0] == 'J' && payload[1] == 'E' &&
                   payload[2] == 'X' && payload[3] == '1');
            assert(payload[4] == JR_EVENTLOG407_PACKAGE_VERSION);
            unsigned records = (unsigned)payload[6] |
                ((unsigned)payload[7] << 8);
            assert(length == JR_EVENTLOG407_PACKAGE_HEADER_SIZE +
                   records * JR_EVENTLOG407_RECORD_SIZE);
        } else {
            assert(0);
        }
        offset += length;
    }
    assert(seen_status && seen_selftest && seen_usbdiag && seen_eventlog &&
           seen_transitions);
    assert(offset == f.backup_diag_length);
    assert(f.usb_cfg_writes == cfg_writes && f.usb_pulls == pulls &&
           f.usb_drains == drains && f.usb_restores == restores);
    assert(f.usb_board_dev.owned == owned &&
           f.usb_board_dev.generation == generation);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DIAG_BUNDLE_OK &&
           rows[count - 1].code == 0);

    /* USB open/write failures return the clear file-error message, log the
     * error and leave USB/OEM untouched. */
    f.backup_diag_open_write_fail = 1;
    assert(jr_assembly407_diag_export(&a) == 0);
    assert(a.diagbundle.exports == 1 && a.diagbundle.errors == 1);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_FILE);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "usb-file-error"));
    assert(f.backup_diag_open_write_calls == 2 &&
           f.backup_diag_write_calls == 1 &&
           f.backup_diag_close_write_calls == 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR &&
           rows[count - 1].code == JR_DIAGBUNDLE407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    f.backup_diag_open_write_fail = 0;
    f.backup_diag_write_fail = 1;
    assert(jr_assembly407_diag_export(&a) == 0);
    assert(a.diagbundle.exports == 1 && a.diagbundle.errors == 2);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_FILE);
    assert(f.backup_diag_open_write_calls == 3 &&
           f.backup_diag_write_calls == 2 &&
           f.backup_diag_close_write_calls == 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR &&
           rows[count - 1].code == JR_DIAGBUNDLE407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    f.backup_diag_write_fail = 0;
    assert(jr_assembly407_diag_export(&a) == 1);
    assert(a.diagbundle.exports == 2 && a.diagbundle.errors == 2);
    assert(f.usb_cfg_writes == cfg_writes && f.usb_pulls == pulls &&
           f.usb_drains == drains && f.usb_restores == restores);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_diag_export_message(&a), "disabled"));

    /* Missing event log section is reported as missing-section and nothing
     * is written to USB. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.display_now = 2000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.diagbundle_enabled && !a.eventlog_enabled);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    cfg_writes = f.usb_cfg_writes;
    pulls = f.usb_pulls;
    drains = f.usb_drains;
    restores = f.usb_restores;
    assert(jr_assembly407_diag_export(&a) == -1);
    assert(a.diagbundle.exports == 0 && a.diagbundle.errors == 1);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_SECTION);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "missing-section"));
    assert(f.backup_diag_open_write_calls == 0);
    assert(f.usb_cfg_writes == cfg_writes && f.usb_pulls == pulls &&
           f.usb_drains == drains && f.usb_restores == restores);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path: clear message, no write, failure logged. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    f.display_now = 2000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.diagbundle_enabled && a.eventlog_enabled);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "usb not configured"));
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_diag_export(&a) == -1);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "usb not configured"));
    assert(f.backup_diag_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR &&
           rows[count - 1].code == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing USB file callbacks: clear message, no write, OEM intact. */
    reset_env();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = NULL;
    f.display_now = 2000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.diagbundle_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_diag_export_result(&a) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "usb not configured"));
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    assert(jr_assembly407_diag_export(&a) == -1);
    assert(!strcmp(jr_assembly407_diag_export_message(&a),
                   "usb not configured"));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR &&
           rows[count - 1].code == JR_DIAGBUNDLE407_ERR_INPUT);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    assert(jr_assembly407_diag_export(NULL) == -1);
    assert(jr_assembly407_diag_export_result(NULL) ==
           JR_DIAGBUNDLE407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_diag_export_message(NULL), "disabled"));
}

static void usbmonitor_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_usbmonitor_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_usbmonitor_screen_update(&a) == 1);
}

static void usbalerts_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_alerts_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_alerts_screen_update(&a) == 1);
}

static void usbalerts_clear_seen(void)
{
    f.ua_header_seen = f.ua_refresh_seen = f.ua_exit_seen = 0;
    f.ua_dash_seen = f.ua_front_seen = f.ua_active_seen = 0;
    f.ua_clear_seen = f.ua_disabled_seen = f.ua_unavail_seen = 0;
    f.ua_touch_missing_seen = f.ua_log_unavail_seen = 0;
    f.ua_log_corrupt_seen = f.ua_no_alerts_seen = f.ua_recent_seen = 0;
    f.ua_count1_seen = f.ua_count0_seen = f.ua_export_disabled_seen = 0;
    f.ua_no_export_seen = f.ua_export_ok_seen = f.ua_export_err_seen = 0;
    f.ua_trigger_io_seen = f.ua_state_err_seen = f.ua_state_ok_seen = 0;
    f.ua_alert_io_seen = f.ua_alert_none_seen = f.ua_flap_seen = 0;
    f.ua_port_export_none_seen = f.ua_check_3000_seen = 0;
    f.ua_event_seen = f.ua_port_export_err_seen = 0;
}

static void test_usbalerts_screen(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Active route error with a successful automatic history export: both
     * port cards, the summary and the recent alert list render, REFRESH
     * re-reads the read-only monitor and the OEM key closes the screen. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usalerts_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usalertscreen_enabled && a.dashboard_monitor_enabled &&
           a.eventlog_enabled && a.usbtransitionreport_enabled);
    assert(!strcmp(jr_assembly407_alerts_message(&a), "ready"));
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_result == JR_USBTRANSITIONREPORT407_OK &&
           a.transition_auto_trigger ==
               JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR);
    assert(a.port_monitor[1].export_valid &&
           a.port_monitor[1].export_ms == 2000 &&
           a.port_monitor[1].export_result ==
               JR_USBTRANSITIONREPORT407_OK &&
           a.port_monitor[1].export_trigger ==
               JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR &&
           !a.port_monitor[0].export_valid);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    usbalerts_clear_seen();
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    assert(jr_assembly407_alerts_screen_running(&a) &&
           a.display.idle_inhibited);
    assert(f.ua_header_seen && f.ua_dash_seen && f.ua_front_seen &&
           f.ua_refresh_seen && f.ua_exit_seen && f.ua_active_seen &&
           f.ua_recent_seen);
    assert(f.ua_count1_seen && f.ua_export_ok_seen && f.ua_state_err_seen &&
           f.ua_state_ok_seen);
    assert(f.ua_event_seen && f.ua_port_export_none_seen &&
           f.ua_alert_none_seen);
    assert(a.usalertscreen.snapshot.monitor_enabled &&
           a.usalertscreen.snapshot.log_available &&
           a.usalertscreen.snapshot.export_valid &&
           a.usalertscreen.snapshot.active_alerts == 1 &&
           a.usalertscreen.snapshot.ports[1].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.usalertscreen.snapshot.ports[1].alerts == 1 &&
           a.usalertscreen.snapshot.ports[1].export_valid &&
           a.usalertscreen.snapshot.alert_count >= 1);
    assert(f.usb_route_calls == 0 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    int rx = a.usalertscreen.refresh_x +
        a.usalertscreen.refresh_w / 2;
    int ry = a.usalertscreen.refresh_y +
        a.usalertscreen.refresh_h / 2;
    assert(rx > 0 && ry > 0);

    /* REFRESH probes read-only and shows the recovered, alert-free state. */
    f.usb_route_fail_slot[1] = 0;
    f.display_now = 3000;
    usbalerts_clear_seen();
    usbalerts_screen_tap(rx, ry);
    assert(a.usalertscreen.refreshes == 2 && f.usb_route_calls == 2);
    assert(f.ua_header_seen && f.ua_clear_seen && f.ua_count0_seen &&
           f.ua_check_3000_seen && f.ua_state_ok_seen);
    assert(a.usalertscreen.snapshot.ports[1].state ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.usalertscreen.snapshot.active_alerts == 0);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 && f.usb_drains == 0 &&
           f.usb_restores == 0 && !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_alerts_screen_running(&a));

    f.display_now = 6999;
    assert(jr_assembly407_alerts_screen_update(&a) == 1);
    f.display_now = 7000;
    assert(jr_assembly407_alerts_screen_update(&a) == 0);
    assert(!jr_assembly407_alerts_screen_running(&a) &&
           !a.display.idle_inhibited && a.usalertscreen.timeouts == 1);

    /* Reopen then OEM short press closes only the screen; OEM state and the
     * rear camera are untouched and shutdown returns to OEM. */
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_alerts_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!strcmp(jr_assembly407_alerts_message(&a), "disabled"));

    /* A failing USB write shows the red file-error result on the triggering
     * port card and in the summary while monitoring keeps running. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usalerts_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.backup_transition_write_fail = 1;
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_errors == 1 &&
           a.transition_auto_result ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(a.port_monitor[0].export_valid &&
           a.port_monitor[0].export_result ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    stage = jr_oem407_stage(&a.oem);
    f.usb_route_calls = 0;
    usbalerts_clear_seen();
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    assert(f.ua_export_err_seen && f.ua_port_export_err_seen &&
           f.ua_count1_seen && f.ua_active_seen);
    assert(a.usalertscreen.snapshot.export_result ==
               JR_USBTRANSITIONREPORT407_ERR_FILE &&
           a.usalertscreen.snapshot.ports[0].export_result ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(f.usb_route_calls == 0 && f.rear == rear &&
           jr_oem407_stage(&a.oem) == stage);
    f.backup_transition_write_fail = 0;
    rx = a.usalertscreen.refresh_x + a.usalertscreen.refresh_w / 2;
    ry = a.usalertscreen.refresh_y + a.usalertscreen.refresh_h / 2;
    usbalerts_screen_tap(rx, ry);
    assert(a.usalertscreen.refreshes == 2 &&
           jr_assembly407_alerts_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Monitor disabled but history export configured: explicit disabled
     * status with no export yet and no active alerts. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 0;
    ops.usalerts_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usalertscreen_enabled && !a.dashboard_monitor_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    usbalerts_clear_seen();
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    assert(f.ua_disabled_seen && f.ua_no_export_seen && f.ua_count0_seen);
    assert(!a.usalertscreen.snapshot.monitor_enabled &&
           a.usalertscreen.snapshot.export_enabled &&
           !a.usalertscreen.snapshot.export_valid &&
           a.usalertscreen.snapshot.active_alerts == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing event log: explicit message while both port cards still render. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.dashboard_monitor_ms = 1000;
    ops.usalerts_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usalertscreen_enabled && !a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    usbalerts_clear_seen();
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    assert(f.ua_log_unavail_seen && f.ua_dash_seen && f.ua_front_seen &&
           f.ua_no_export_seen);
    assert(!a.usalertscreen.snapshot.log_available);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing touch callback: the screen reports it and stays read-only. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usalerts_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usalertscreen_enabled);
    a.usalertscreen_ops.touch_read = NULL;
    assert(!strcmp(jr_assembly407_alerts_message(&a),
                   "touch callback missing"));
    usbalerts_clear_seen();
    assert(jr_assembly407_alerts_screen_open(&a) == 1);
    assert(f.ua_touch_missing_seen && f.ua_header_seen);
    assert(a.usalertscreen.touch_errors == 0 &&
           a.usalertscreen.touch_events == 0);
    assert(jr_assembly407_alerts_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Holding both volume keys without the OEM key opens the alerts screen
     * without changing audio settings or opening another combo screen. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usalerts_screen_timeout_ms = 20000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usalertscreen_enabled && a.button_enabled &&
           a.volkeys_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    int writes = f.settings_write_calls;
    f.button_raw = 0;
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_DOWN;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_alerts_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5100) == 1);
    assert(jr_assembly407_alerts_screen_running(&a));
    assert(a.usalerts_combo_suppress);
    assert(!jr_assembly407_selftest_running(&a) &&
           !jr_assembly407_eventlog_screen_running(&a) &&
           !jr_assembly407_usbdiag_screen_running(&a) &&
           !jr_assembly407_displaytest_screen_running(&a) &&
           !jr_assembly407_status_screen_running(&a) &&
           !jr_assembly407_usbmonitor_screen_running(&a) &&
           !jr_assembly407_usbtransitions_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);

    /* Releasing the keys clears the combo without closing the screen; a
     * second hold reopens only after the screen is closed. */
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_alerts_screen_running(&a) &&
           !a.usalerts_combo_suppress);
    assert(jr_assembly407_alerts_screen_close(&a) == 1);
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_DOWN;
    assert(jr_assembly407_volume_keys_update(&a, 6000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 6100) == 1);
    assert(jr_assembly407_alerts_screen_running(&a));
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 7000) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    assert(jr_assembly407_alerts_screen_open(NULL) == 0);
    assert(jr_assembly407_alerts_screen_close(NULL) == 0);
    assert(jr_assembly407_alerts_screen_update(NULL) == -1);
    assert(jr_assembly407_alerts_screen_running(NULL) == 0);
    assert(jr_assembly407_alerts_screen_refresh(NULL) == 0);
    assert(!strcmp(jr_assembly407_alerts_message(NULL), "disabled"));
}

static void test_usbmonitor_screen(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Active periodic monitor: both port cards, recent transition events,
     * REFRESH, timeout, OEM close and OEM state all work read-only. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && a.dashboard_monitor_enabled &&
           a.eventlog_enabled);
    assert(!strcmp(jr_assembly407_usbmonitor_message(&a), "ready"));
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(jr_assembly407_usbmonitor_screen_running(&a) &&
           a.display.idle_inhibited);
    assert(f.um_header_seen && f.um_dash_seen && f.um_front_seen &&
           f.um_refresh_seen && f.um_exit_seen && f.um_active_seen &&
           f.um_recent_seen);
    assert(f.um_last_ok_seen && f.um_last_route_error_seen);
    assert(f.um_time_2000_seen && f.um_probes2_seen &&
           f.um_trans1_seen && f.um_trans2_seen &&
           f.um_errors0_seen && f.um_errors1_seen);
    assert(f.um_event_front_err_seen && f.um_event_front_ok_seen &&
           f.um_event_dash_ok_seen);
    assert(a.usbmonitorscreen.snapshot.monitor_enabled &&
           a.usbmonitorscreen.snapshot.log_available &&
           a.usbmonitorscreen.snapshot.ports[0].state ==
               JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.usbmonitorscreen.snapshot.ports[1].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(f.usb_route_calls == 0 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    int rx = a.usbmonitorscreen.refresh_x +
        a.usbmonitorscreen.refresh_w / 2;
    int ry = a.usbmonitorscreen.refresh_y +
        a.usbmonitorscreen.refresh_h / 2;
    assert(rx > 0 && ry > 0);

    /* REFRESH triggers the due read-only periodic update and redraws. */
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 3000;
    f.um_probes3_seen = 0;
    f.um_event_dash_err_seen = 0;
    usbmonitor_screen_tap(rx, ry);
    assert(a.usbmonitorscreen.refreshes == 2);
    assert(f.usb_route_calls == 2);
    assert(f.um_probes3_seen && f.um_event_dash_err_seen);
    assert(a.usbmonitorscreen.snapshot.ports[0].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.usbmonitorscreen.snapshot.ports[0].errors == 1);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 && f.usb_drains == 0 &&
           f.usb_restores == 0 && !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    f.usb_route_fail_slot[0] = 0;
    f.usb_route_fail_slot[1] = 0;
    f.display_now = 4000;
    usbmonitor_screen_tap(rx, ry);
    assert(a.usbmonitorscreen.refreshes == 3 &&
           f.usb_route_calls == 4);
    assert(a.usbmonitorscreen.snapshot.ports[0].state ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.usbmonitorscreen.snapshot.ports[1].state ==
               JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(jr_assembly407_usbmonitor_screen_running(&a));

    f.display_now = 6999;
    assert(jr_assembly407_usbmonitor_screen_update(&a) == 1);
    f.display_now = 7000;
    assert(jr_assembly407_usbmonitor_screen_update(&a) == 0);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited && a.usbmonitorscreen.timeouts == 1);

    /* Reopen then OEM short press closes only the screen; shutdown restores
     * OEM normally. */
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(!strcmp(jr_assembly407_usbmonitor_message(&a), "disabled"));

    /* Missing event log shows a clear message while monitor data renders. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && !a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(f.um_log_unavail_seen && f.um_active_seen &&
           f.um_last_ok_seen && f.um_header_seen);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Monitor disabled shows explicit disabled message and disabled cards. */
    reset_env();
    setup_backup_screen_ops();
    ops.dashboard_monitor_ms = 0;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && !a.dashboard_monitor_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(f.um_disabled_seen && f.um_last_disabled_seen);
    assert(a.port_monitor[0].probes == 0 &&
           a.port_monitor[1].probes == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing screen callbacks report clearly. */
    reset_env();
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.usbmonitorscreen_enabled);
    assert(!strcmp(jr_assembly407_usbmonitor_message(&a),
                   "display unavailable"));
    assert(!jr_assembly407_usbmonitor_screen_open(&a));
    assert(jr_assembly407_usbmonitor_screen_update(&a) == -1);
    assert(!jr_assembly407_usbmonitor_screen_close(&a));
    assert(!jr_assembly407_usbmonitor_screen_running(&a));
    assert(!strcmp(jr_assembly407_usbmonitor_message(NULL), "disabled"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Holding OEM + volume-up + mute opens the monitor screen without
     * changing audio settings or opening another combo screen. */
    reset_env();
    setup_backup_screen_ops();
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && a.button_enabled &&
           a.volkeys_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    int writes = f.settings_write_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_MUTE;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    assert(a.usbmonitor_combo_suppress);
    assert(!jr_assembly407_selftest_running(&a) &&
           !jr_assembly407_eventlog_screen_running(&a) &&
           !jr_assembly407_usbdiag_screen_running(&a) &&
           !jr_assembly407_displaytest_screen_running(&a) &&
           !jr_assembly407_status_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    assert(!a.usbmonitor_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 6000) == 1);
    assert(jr_assembly407_button_update(&a, 6029) == 1);
    assert(jr_assembly407_button_update(&a, 6030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 6100) == 1);
    assert(jr_assembly407_button_update(&a, 6129) == 1);
    assert(jr_assembly407_button_update(&a, 6130) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbmonitor_report_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* EXPORT REPORT writes the live monitor snapshot (both port cards and
     * the recent transition list) as a versioned CRC32 package next to
     * backup_path, shows feedback, logs the event and leaves REFRESH,
     * closing and OEM return working. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && a.usbmonitorreport_enabled &&
           a.dashboard_monitor_enabled && a.eventlog_enabled &&
           a.backup_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(f.um_export_label_seen);
    int ex = a.usbmonitorscreen.export_x + a.usbmonitorscreen.export_w / 2;
    int ey = a.usbmonitorscreen.export_y + a.usbmonitorscreen.export_h / 2;
    int rx = a.usbmonitorscreen.refresh_x +
        a.usbmonitorscreen.refresh_w / 2;
    int ry = a.usbmonitorscreen.refresh_y +
        a.usbmonitorscreen.refresh_h / 2;
    assert(ex > 0 && ey > 0 && rx > ex && ry > 0);
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    unsigned refreshes = a.usbmonitorscreen.refreshes;
    int route_calls = f.usb_route_calls;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorreport.exports == 1 &&
           a.usbmonitorreport.errors == 0);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.um_report_saved_seen);
    assert(a.usbmonitorscreen.export_attempts == 1 &&
           a.usbmonitorscreen.export_ok == 1 &&
           a.usbmonitorscreen.export_errors == 0 &&
           a.usbmonitorscreen.export_unavailable == 0);
    assert(f.backup_usbmonitor_open_write_calls == 1 &&
           f.backup_usbmonitor_write_calls == 1 &&
           f.backup_usbmonitor_close_write_calls == 1 &&
           f.backup_usbmonitor_present);
    assert(f.backup_usbmonitor_length ==
           JR_USBMONITORREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_usbmonitor_data;
    const struct jr_usbmonitorscreen407_snapshot *snap =
        &a.usbmonitorscreen.snapshot;
    assert(blob[0] == 'J' && blob[1] == 'U' && blob[2] == 'M' &&
           blob[3] == '1');
    assert(blob[4] == JR_USBMONITORREPORT407_VERSION);
    assert(blob[5] == JR_USBMONITORSCREEN407_PORTS);
    assert(blob[6] == JR_USBMONITORSCREEN407_MAX_EVENTS);
    assert(blob[7] == 0x0B);
    assert(diag_u32(blob + 8) == 2000);
    const uint8_t *body = blob + JR_USBMONITORREPORT407_HEADER_SIZE;
    assert(diag_u32(body) == snap->event_count && snap->event_count >= 1);
    const uint8_t *entry = body + JR_USBMONITORREPORT407_EVENT_COUNT_SIZE;
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        const struct jr_usbmonitorscreen407_port *p = &snap->ports[slot];
        assert(entry[0] == slot &&
               entry[1] == (p->have_sample ? 1 : 0) &&
               entry[2] == (uint8_t)p->state);
        assert(diag_u32(entry + 4) == p->last_ms);
        assert(diag_u32(entry + 8) == p->probes);
        assert(diag_u32(entry + 12) == p->transitions);
        assert(diag_u32(entry + 16) == p->errors);
        entry += JR_USBMONITORREPORT407_PORT_SIZE;
    }
    for (unsigned i = 0; i < snap->event_count; i++) {
        const struct jr_usbmonitorscreen407_event *ev = &snap->events[i];
        assert(entry[0] == (uint8_t)ev->port &&
               entry[1] == (uint8_t)ev->state &&
               entry[2] == (ev->have_time ? 1 : 0));
        assert(diag_u32(entry + 4) == ev->timestamp &&
               diag_u32(entry + 8) == ev->repeat);
        entry += JR_USBMONITORREPORT407_EVENT_SIZE;
    }
    assert(snap->ports[0].state == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           snap->ports[1].state == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           snap->ports[1].errors == 1);
    assert(a.usbmonitorscreen.refreshes == refreshes &&
           f.usb_route_calls == route_calls);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_OK &&
           rows[count - 1].code == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* USB open/write failures show the clear feedback, log the error and
     * do not stop REFRESH. */
    f.backup_usbmonitor_open_write_fail = 1;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorreport.exports == 1 &&
           a.usbmonitorreport.errors == 1);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.um_export_failed_seen);
    assert(a.usbmonitorscreen.export_attempts == 2 &&
           a.usbmonitorscreen.export_errors == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR &&
           rows[count - 1].code == JR_USBMONITORREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    f.backup_usbmonitor_open_write_fail = 0;
    f.backup_usbmonitor_write_fail = 1;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorreport.exports == 1 &&
           a.usbmonitorreport.errors == 2);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR &&
           rows[count - 1].code == JR_USBMONITORREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    f.backup_usbmonitor_write_fail = 0;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorreport.exports == 2 &&
           a.usbmonitorreport.errors == 2);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK);

    /* REFRESH keeps working after USB errors and OEM exit still closes the
     * screen without changing OEM/audio state. */
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 3000;
    usbmonitor_screen_tap(rx, ry);
    assert(a.usbmonitorscreen.refreshes == refreshes + 1);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path: clear on-screen message, no write, failure
     * logged, REFRESH and closing still work. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && !a.usbmonitorreport_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    ex = a.usbmonitorscreen.export_x + a.usbmonitorscreen.export_w / 2;
    ey = a.usbmonitorscreen.export_y + a.usbmonitorscreen.export_h / 2;
    rx = a.usbmonitorscreen.refresh_x + a.usbmonitorscreen.refresh_w / 2;
    ry = a.usbmonitorscreen.refresh_y + a.usbmonitorscreen.refresh_h / 2;
    f.um_unconfigured_seen = 0;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorscreen.export_attempts == 1 &&
           a.usbmonitorscreen.export_unavailable == 1 &&
           a.usbmonitorscreen.export_ok == 0 &&
           a.usbmonitorscreen.export_errors == 0);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.um_unconfigured_seen);
    assert(f.backup_usbmonitor_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR &&
           rows[count - 1].code == JR_USBMONITORREPORT407_ERR_INPUT);
    refreshes = a.usbmonitorscreen.refreshes;
    usbmonitor_screen_tap(rx, ry);
    assert(a.usbmonitorscreen.refreshes == refreshes + 1);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing USB file callbacks: clear message, no write, OEM intact. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.usbmonitorreport_enabled &&
           a.usbmonitorscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    ex = a.usbmonitorscreen.export_x + a.usbmonitorscreen.export_w / 2;
    ey = a.usbmonitorscreen.export_y + a.usbmonitorscreen.export_h / 2;
    f.um_unconfigured_seen = 0;
    usbmonitor_screen_tap(ex, ey);
    assert(a.usbmonitorscreen.export_attempts == 1 &&
           a.usbmonitorscreen.export_unavailable == 1);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.um_unconfigured_seen);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR &&
           rows[count - 1].code == JR_USBMONITORREPORT407_ERR_INPUT);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbmonitor_reset_counters(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* RESET needs a second tap; confirming zeroes both ports' counters while
     * keeping the last result/time and leaving the USB role, OEM state and
     * event-log record coherent. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && a.dashboard_monitor_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(f.um_reset_label_seen);
    int sx = a.usbmonitorscreen.reset_x + a.usbmonitorscreen.reset_w / 2;
    int sy = a.usbmonitorscreen.reset_y + a.usbmonitorscreen.reset_h / 2;
    int rx = a.usbmonitorscreen.refresh_x +
        a.usbmonitorscreen.refresh_w / 2;
    int ry = a.usbmonitorscreen.refresh_y +
        a.usbmonitorscreen.refresh_h / 2;
    assert(sx > 0 && sy > 0 && rx > sx && ry > 0);
    assert(a.port_monitor[0].probes >= 1 &&
           a.port_monitor[1].probes >= 1 &&
           a.port_monitor[1].route_errors >= 1);
    struct jr_assembly407_port_monitor p0_before = a.port_monitor[0];
    struct jr_assembly407_port_monitor p1_before = a.port_monitor[1];
    struct jr_usbmonitorscreen407_snapshot snap_before =
        a.usbmonitorscreen.snapshot;
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int route_calls = f.usb_route_calls;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* First tap arms; a tap elsewhere cancels with no change or event. */
    usbmonitor_screen_tap(sx, sy);
    assert(a.usbmonitorscreen.reset_pending);
    assert(f.um_confirm_reset_seen);
    assert(a.port_monitor[0].probes == p0_before.probes &&
           a.port_monitor[1].probes == p1_before.probes &&
           a.port_monitor[1].route_errors == p1_before.route_errors);
    assert(jr_assembly407_eventlog_count(&a) == events);
    usbmonitor_screen_tap(320, 200);
    assert(!a.usbmonitorscreen.reset_pending);
    assert(a.port_monitor[0].probes == p0_before.probes &&
           a.port_monitor[1].probes == p1_before.probes &&
           a.port_monitor[1].route_errors == p1_before.route_errors);
    assert(jr_assembly407_eventlog_count(&a) == events);

    unsigned renders = a.usbmonitorscreen.renders;
    usbmonitor_screen_tap(sx, sy);
    usbmonitor_screen_tap(sx, sy);
    assert(a.usbmonitorscreen.reset_attempts == 1 &&
           a.usbmonitorscreen.reset_ok == 1 &&
           a.usbmonitorscreen.reset_errors == 0 &&
           a.usbmonitorscreen.reset_unavailable == 0);
    assert(a.usbmonitorscreen.renders == renders + 2);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK);
    assert(f.um_counters_reset_seen);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        const struct jr_assembly407_port_monitor *m = &a.port_monitor[port];
        const struct jr_assembly407_port_monitor *b =
            port == 0 ? &p0_before : &p1_before;
        assert(m->probes == 0 && m->transitions == 0 &&
               m->healthy == 0 && m->pending == 0 &&
               m->route_errors == 0 && m->generation_mismatches == 0 &&
               m->not_ready == 0 && m->io_errors == 0 &&
               m->unavailable == 0);
        assert(m->state == b->state && m->last_result == b->last_result &&
               m->have_sample == b->have_sample &&
               m->last_ms == b->last_ms &&
               !strcmp(m->reason, b->reason));
        const struct jr_usbmonitorscreen407_port *sp =
            &a.usbmonitorscreen.snapshot.ports[port];
        assert(sp->probes == 0 && sp->transitions == 0 && sp->errors == 0);
        assert(sp->state == snap_before.ports[port].state &&
               sp->have_sample == snap_before.ports[port].have_sample &&
               sp->last_ms == snap_before.ports[port].last_ms);
    }
    assert(a.usbmonitorscreen.snapshot.event_count ==
           snap_before.event_count);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_RESET_OK &&
           rows[count - 1].code == 0);
    assert(f.usb_route_calls == route_calls &&
           f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_usbmonitor_screen_running(&a));

    /* Next periodic monitor counts from scratch; REFRESH shows the fresh
     * probe/transition/error rows while keeping the last result/time. */
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].probes == 1 && a.port_monitor[1].probes == 1);
    assert(a.port_monitor[0].transitions == 0 &&
           a.port_monitor[1].transitions == 0);
    assert(a.port_monitor[0].route_errors == 0 &&
           a.port_monitor[1].route_errors == 0 &&
           a.port_monitor[0].io_errors == 0 &&
           a.port_monitor[1].io_errors == 0 &&
           a.port_monitor[0].not_ready == 0 &&
           a.port_monitor[1].not_ready == 0);
    f.um_probes1_seen = 0;
    f.um_trans0_seen = 0;
    usbmonitor_screen_tap(rx, ry);
    assert(f.um_probes1_seen && f.um_trans0_seen);
    assert(a.usbmonitorscreen.snapshot.ports[0].probes == 1 &&
           a.usbmonitorscreen.snapshot.ports[1].probes == 1 &&
           a.usbmonitorscreen.snapshot.ports[0].transitions == 0 &&
           a.usbmonitorscreen.snapshot.ports[0].errors == 0);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].probes == 2 &&
           a.port_monitor[0].transitions == 1 &&
           a.port_monitor[0].route_errors == 1);

    /* OEM exit still closes the screen and shutdown restores OEM. */
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 4000) == 1);
    assert(jr_assembly407_button_update(&a, 4029) == 1);
    assert(jr_assembly407_button_update(&a, 4030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 4100) == 1);
    assert(jr_assembly407_button_update(&a, 4129) == 1);
    assert(jr_assembly407_button_update(&a, 4130) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Monitor disabled: RESET reports failure, logs the error and leaves the
     * screen and OEM untouched. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 0;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbmonitorscreen_enabled && !a.dashboard_monitor_enabled &&
           a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    sx = a.usbmonitorscreen.reset_x + a.usbmonitorscreen.reset_w / 2;
    sy = a.usbmonitorscreen.reset_y + a.usbmonitorscreen.reset_h / 2;
    usbmonitor_screen_tap(sx, sy);
    usbmonitor_screen_tap(sx, sy);
    assert(a.usbmonitorscreen.reset_attempts == 1 &&
           a.usbmonitorscreen.reset_errors == 1 &&
           a.usbmonitorscreen.reset_ok == 0);
    assert(jr_usbmonitorscreen407_feedback(&a.usbmonitorscreen) ==
           JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED);
    assert(f.um_reset_failed_seen);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBMONITOR_RESET_ERROR &&
           rows[count - 1].code == JR_ASSEMBLY407_ERR_INPUT);
    assert(jr_assembly407_usbmonitor_screen_running(&a));
    assert(jr_assembly407_port_monitor_reset(&a) == 0);
    assert(jr_assembly407_port_monitor_reset(NULL) == 0);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbmonitor_flap_detection(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Repeated healthy/error switches within the configured window raise a
     * flapping warning with count/time in the port status and live monitor
     * screen and log a dedicated event once per episode. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 5000;
    ops.port_monitor_flap_count = 3;
    ops.usbmonitor_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.port_monitor[0].flap_count == 0 &&
           !a.port_monitor[0].flapping);
    assert(!jr_assembly407_port_monitor_flapping(&a, 0) &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 0);

    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.port_monitor[0].flap_count == 1 &&
           a.port_monitor[0].flap_last_ms == 2000 &&
           !a.port_monitor[0].flapping);
    assert(!jr_assembly407_port_monitor_flapping(&a, 0) &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 1 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 2000);

    f.usb_route_fail_slot[0] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.port_monitor[0].flap_count == 2 &&
           a.port_monitor[0].flap_last_ms == 3000 &&
           !a.port_monitor[0].flapping);
    assert(a.port_monitor[1].flapping == 0 &&
           a.port_monitor[1].flap_count == 0);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    int flaps = 0;
    for (int i = 0; i < count; i++)
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP ||
            rows[i].type == JR_EVENTLOG407_EVENT_FRONT_FLAP)
            flaps++;
    assert(flaps == 0);

    f.usb_route_fail_slot[0] = 1;
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.port_monitor[0].flap_count == 3 &&
           a.port_monitor[0].flap_last_ms == 4000 &&
           a.port_monitor[0].flapping);
    assert(jr_assembly407_port_monitor_flapping(&a, 0) == 1 &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 3 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 4000);
    assert(!jr_assembly407_port_monitor_flapping(&a, 1) &&
           jr_assembly407_port_monitor_flap_count(&a, 1) == 0);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count >= 2 &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 2].code == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP &&
           rows[count - 1].code == 3 && rows[count - 1].repeat == 1);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    f.um_flap_warn_seen = 0;
    f.um_flap_clear_seen = 0;
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(a.usbmonitorscreen.snapshot.ports[0].flapping &&
           a.usbmonitorscreen.snapshot.ports[0].flap_count == 3 &&
           a.usbmonitorscreen.snapshot.ports[0].flap_last_ms == 4000);
    assert(!a.usbmonitorscreen.snapshot.ports[1].flapping &&
           a.usbmonitorscreen.snapshot.ports[1].flap_count == 0);
    assert(f.um_flap_warn_seen && f.um_flap_clear_seen);
    assert(jr_assembly407_usbmonitor_screen_close(&a) == 1);

    /* Another switch in the same window increases the counter without a
     * duplicate flap event; a whole quiet window clears warning and count. */
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 5000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].healthy > 0 &&
           a.port_monitor[0].flap_count == 4 &&
           a.port_monitor[0].flap_last_ms == 5000 &&
           a.port_monitor[0].flapping);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    flaps = 0;
    for (int i = 0; i < count; i++)
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP ||
            rows[i].type == JR_EVENTLOG407_EVENT_FRONT_FLAP)
            flaps++;
    assert(flaps == 1);

    f.display_now = 6000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].flapping &&
           a.port_monitor[0].flap_count == 4 &&
           a.port_monitor[0].flap_last_ms == 5000);
    f.display_now = 7000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(!a.port_monitor[0].flapping &&
           a.port_monitor[0].flap_count == 0 &&
           a.port_monitor[0].flap_last_ms == 0);
    assert(!jr_assembly407_port_monitor_flapping(&a, 0) &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 0);
    f.um_flap_warn_seen = 0;
    f.um_flap_clear_seen = 0;
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 1);
    assert(!a.usbmonitorscreen.snapshot.ports[0].flapping &&
           a.usbmonitorscreen.snapshot.ports[0].flap_count == 0);
    assert(!f.um_flap_warn_seen && f.um_flap_clear_seen);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 7000) == 1);
    assert(jr_assembly407_button_update(&a, 7029) == 1);
    assert(jr_assembly407_button_update(&a, 7030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 7100) == 1);
    assert(jr_assembly407_button_update(&a, 7129) == 1);
    assert(jr_assembly407_button_update(&a, 7130) == 1);
    assert(!jr_assembly407_usbmonitor_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* No false alarm: switches spread over longer than the window reset the
     * counter at window end and never reach the threshold. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 2000;
    ops.port_monitor_flap_count = 3;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].flap_count == 1 &&
           !a.port_monitor[1].flapping);
    f.usb_route_fail_slot[1] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].flap_count == 2 &&
           !a.port_monitor[1].flapping);
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].flap_count == 1 &&
           a.port_monitor[1].flap_last_ms == 4000 &&
           !a.port_monitor[1].flapping);
    assert(!jr_assembly407_port_monitor_flapping(&a, 1) &&
           jr_assembly407_port_monitor_flap_count(&a, 1) == 1);
    f.usb_route_fail_slot[1] = 0;
    f.display_now = 5000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].flap_count == 2 &&
           !a.port_monitor[1].flapping);
    f.display_now = 7000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].flap_count == 0 &&
           a.port_monitor[1].flap_last_ms == 0 &&
           !a.port_monitor[1].flapping);
    assert(a.port_monitor[0].flap_count == 0 &&
           !a.port_monitor[0].flapping);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    flaps = 0;
    for (int i = 0; i < count; i++)
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP ||
            rows[i].type == JR_EVENTLOG407_EVENT_FRONT_FLAP)
            flaps++;
    assert(flaps == 0);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing configuration leaves the existing monitor behaviour intact:
     * transitions still count/log, no flap state or flap event appears. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 5000;
    ops.port_monitor_flap_count = 0;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    for (int i = 0; i < 4; i++) {
        f.usb_route_fail_slot[0] = (i % 2) == 0;
        f.display_now = (uint32_t)(2000 + i * 1000);
        assert(jr_assembly407_dashboard_update(&a) == 1);
    }
    assert(a.port_monitor[0].transitions == 5 &&
           a.port_monitor[0].state == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.port_monitor[0].flapping == 0 &&
           a.port_monitor[0].flap_count == 0 &&
           a.port_monitor[0].flap_last_ms == 0);
    assert(jr_assembly407_port_monitor_flapping(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 0);
    assert(jr_assembly407_port_monitor_flapping(NULL, 0) == 0 &&
           jr_assembly407_port_monitor_flap_count(NULL, 0) == 0 &&
           jr_assembly407_port_monitor_flap_last_ms(NULL, 0) == 0);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    flaps = 0;
    int port_events = 0;
    for (int i = 0; i < count; i++) {
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP ||
            rows[i].type == JR_EVENTLOG407_EVENT_FRONT_FLAP)
            flaps++;
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT)
            port_events++;
    }
    assert(flaps == 0 && port_events >= 4);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing platform clock keeps the monitor disabled without crash,
     * probes or flap state. */
    reset_env();
    setup_backup_screen_ops();
    ops.display_time_ms = NULL;
    ops.backlight = NULL;
    ops.backlight_normal = 0;
    ops.backlight_dim = 0;
    ops.idle_dim_ms = 0;
    ops.idle_off_ms = 0;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 5000;
    ops.port_monitor_flap_count = 3;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled);
    assert(jr_assembly407_dashboard_update(&a) == 0);
    assert(a.port_monitor[0].probes == 0 &&
           a.port_monitor[0].flapping == 0 &&
           a.port_monitor[0].flap_count == 0 &&
           a.port_monitor[0].flap_last_ms == 0);
    assert(jr_assembly407_port_monitor_flapping(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_count(&a, 0) == 0 &&
           jr_assembly407_port_monitor_flap_last_ms(&a, 0) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void usbtransition_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_usbtransitions_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_usbtransitions_screen_update(&a) == 1);
}

static void test_usbtransition_screen(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* The USB Port Transitions screen lists port events from the event log
     * with paging and ALL/DASHBOARD/FRONT filtering, closes on OEM/timeout
     * and blocks other screens while open. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && a.eventlog_enabled);
    assert(!strcmp(jr_assembly407_usbtransitions_message(&a), "ready"));
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    unsigned events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_IO_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_PENDING) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_UNAVAILABLE) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 9);

    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(jr_assembly407_usbtransitions_screen_running(&a));
    assert(a.display.idle_inhibited);
    assert(a.usbtransitionscreen.available &&
           !a.usbtransitionscreen.corrupt &&
           a.usbtransitionscreen.shown_count == 8 &&
           a.usbtransitionscreen.page_count == 2 &&
           a.usbtransitionscreen.page == 0 &&
           a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_ALL);
    assert(f.ut_header_seen && f.ut_exit_seen && f.ut_prev_seen &&
           f.ut_filter_seen && f.ut_next_seen && f.ut_filter_all_seen);
    assert(f.ut_dash_row_seen && f.ut_dash_err_row_seen &&
           f.ut_front_row_seen);
    assert(a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .total == 4 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .errors == 2 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .have_time &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .last_ms == 1000);
    assert(a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .total == 4 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .errors == 1 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .have_time &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .last_ms == 1000);
    assert(jr_assembly407_backup_screen_open(&a) == 0);
    assert(jr_assembly407_eventlog_screen_open(&a) == 0);
    assert(jr_assembly407_usbmonitor_screen_open(&a) == 0);

    int px = a.usbtransitionscreen.prev_x +
        a.usbtransitionscreen.prev_w / 2;
    int py = a.usbtransitionscreen.prev_y +
        a.usbtransitionscreen.prev_h / 2;
    int nx = a.usbtransitionscreen.next_x +
        a.usbtransitionscreen.next_w / 2;
    int ny = a.usbtransitionscreen.next_y +
        a.usbtransitionscreen.next_h / 2;
    int fx = a.usbtransitionscreen.filter_x +
        a.usbtransitionscreen.filter_w / 2;
    int fy = a.usbtransitionscreen.filter_y +
        a.usbtransitionscreen.filter_h / 2;
    assert(px > 0 && py > 0 && nx > px && fx > px && fy > 0);
    usbtransition_screen_tap(px, py);
    assert(a.usbtransitionscreen.page == 0 &&
           a.usbtransitionscreen.page_changes == 0);
    usbtransition_screen_tap(nx, ny);
    assert(a.usbtransitionscreen.page == 1 &&
           a.usbtransitionscreen.page_changes == 1);
    usbtransition_screen_tap(nx, ny);
    assert(a.usbtransitionscreen.page == 1 &&
           a.usbtransitionscreen.page_changes == 1);
    usbtransition_screen_tap(px, py);
    assert(a.usbtransitionscreen.page == 0 &&
           a.usbtransitionscreen.page_changes == 2);

    f.ut_filter_dash_seen = 0;
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           a.usbtransitionscreen.shown_count == 4 &&
           a.usbtransitionscreen.page_count == 1 &&
           a.usbtransitionscreen.page == 0 &&
           a.usbtransitionscreen.filter_changes == 1);
    assert(f.ut_filter_dash_seen);
    assert(a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .total == 4 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .total == 4);
    f.ut_filter_front_seen = 0;
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_FRONT &&
           a.usbtransitionscreen.shown_count == 4 &&
           a.usbtransitionscreen.page_count == 1 &&
           a.usbtransitionscreen.filter_changes == 2);
    assert(f.ut_filter_front_seen);
    f.ut_filter_all_seen = 0;
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_ALL &&
           a.usbtransitionscreen.shown_count == 8 &&
           a.usbtransitionscreen.page_count == 2 &&
           a.usbtransitionscreen.filter_changes == 3);
    assert(f.ut_filter_all_seen);

    /* OEM short press closes only the screen; OEM state and rear camera are
     * untouched. */
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Timeout closes the screen. */
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    f.display_now = 6000;
    assert(jr_assembly407_usbtransitions_screen_update(&a) == 0);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           a.usbtransitionscreen.timeouts == 1 &&
           !a.display.idle_inhibited);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* No event log configured shows LOG UNAVAILABLE; event log without port
     * events shows NO PORT TRANSITIONS. */
    reset_env();
    setup_backup_screen_ops();
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && !a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(f.ut_log_unavail_seen && !a.usbtransitionscreen.available &&
           a.usbtransitionscreen.shown_count == 0);
    assert(f.ut_stats_unavail_seen &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .total == 0 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .total == 0);
    assert(jr_assembly407_usbtransitions_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(f.ut_no_transitions_seen &&
           a.usbtransitionscreen.available &&
           a.usbtransitionscreen.shown_count == 0);
    assert(f.ut_stats_zero_seen &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD]
               .total == 0 &&
           a.usbtransitionscreen
               .stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT]
               .total == 0);
    assert(jr_assembly407_usbtransitions_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing screen callbacks report clearly. */
    reset_env();
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.usbtransitionscreen_enabled);
    assert(!strcmp(jr_assembly407_usbtransitions_message(&a),
                   "display unavailable"));
    assert(!jr_assembly407_usbtransitions_screen_open(&a));
    assert(jr_assembly407_usbtransitions_screen_update(&a) == -1);
    assert(!jr_assembly407_usbtransitions_screen_close(&a));
    assert(!jr_assembly407_usbtransitions_screen_running(&a));
    assert(!strcmp(jr_assembly407_usbtransitions_message(NULL), "disabled"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Holding OEM + volume-down + mute opens the screen without changing
     * audio settings or opening another combo screen; releasing leaves it
     * open and the next OEM short press closes it. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && a.button_enabled &&
           a.volkeys_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    const struct jr_settings407_data *d = jr_assembly407_settings(&a);
    assert(d);
    unsigned gain = d->output_gain;
    int muted = d->output_muted;
    int writes = f.settings_write_calls;
    f.button_raw = 1;
    f.volume_mask = JR_VOLKEY407_DOWN | JR_VOLKEY407_MUTE;
    assert(jr_assembly407_button_update(&a, 5000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(jr_assembly407_button_update(&a, 5029) == 1);
    assert(jr_assembly407_button_update(&a, 5030) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5030) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a));
    assert(jr_assembly407_button_update(&a, 5100) == 1);
    assert(jr_assembly407_usbtransitions_screen_running(&a));
    assert(a.usbtransition_combo_suppress);
    assert(!jr_assembly407_backup_screen_running(&a) &&
           !jr_assembly407_eventlog_screen_running(&a) &&
           !jr_assembly407_usbdiag_screen_running(&a) &&
           !jr_assembly407_displaytest_screen_running(&a) &&
           !jr_assembly407_usbmonitor_screen_running(&a) &&
           !jr_assembly407_status_screen_running(&a));
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    f.button_raw = 0;
    f.volume_mask = 0;
    assert(jr_assembly407_button_update(&a, 5600) == 1);
    assert(jr_assembly407_button_update(&a, 5629) == 1);
    assert(jr_assembly407_button_update(&a, 5630) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5600) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5629) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5630) == 1);
    assert(jr_assembly407_usbtransitions_screen_running(&a));
    assert(!a.usbtransition_combo_suppress);
    d = jr_assembly407_settings(&a);
    assert(d && d->output_gain == gain && d->output_muted == muted &&
           f.settings_write_calls == writes);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    stage = jr_oem407_stage(&a.oem);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 6000) == 1);
    assert(jr_assembly407_button_update(&a, 6029) == 1);
    assert(jr_assembly407_button_update(&a, 6030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 6100) == 1);
    assert(jr_assembly407_button_update(&a, 6129) == 1);
    assert(jr_assembly407_button_update(&a, 6130) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbtransition_report_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* EXPORT REPORT writes the displayed port events with the active filter
     * as a versioned CRC32 package, shows feedback, logs the result and
     * leaves paging/filter/OEM/USB behaviour untouched. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled &&
           a.usbtransitionreport_enabled && a.eventlog_enabled &&
           a.backup_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_PENDING) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_IO_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_UNAVAILABLE) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count >= 9 &&
           rows[count - 9].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 9].code ==
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
           rows[count - 8].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 7].type ==
               JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[count - 6].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 6].code == JR_EVENTLOG407_DASHBOARD_HEALTHY &&
           rows[count - 4].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 4].code == JR_EVENTLOG407_DASHBOARD_IO_ERROR &&
           rows[count - 2].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 2].code == JR_EVENTLOG407_DASHBOARD_HEALTHY &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT);
    struct jr_eventlog407_record expected[4];
    expected[0] = rows[count - 9];
    expected[1] = rows[count - 6];
    expected[2] = rows[count - 4];
    expected[3] = rows[count - 2];

    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(a.usbtransitionscreen.shown_count == 8 &&
           a.usbtransitionscreen.page_count == 2);
    assert(f.ut_export_label_seen);
    int ex = a.usbtransitionscreen.export_x +
        a.usbtransitionscreen.export_w / 2;
    int ey = a.usbtransitionscreen.export_y +
        a.usbtransitionscreen.export_h / 2;
    int fx = a.usbtransitionscreen.filter_x +
        a.usbtransitionscreen.filter_w / 2;
    int fy = a.usbtransitionscreen.filter_y +
        a.usbtransitionscreen.filter_h / 2;
    int nx = a.usbtransitionscreen.next_x +
        a.usbtransitionscreen.next_w / 2;
    int ny = a.usbtransitionscreen.next_y +
        a.usbtransitionscreen.next_h / 2;
    assert(ex > 0 && ey > 0 && fx > 0 && fy > 0 && nx > 0 && ny > 0);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           a.usbtransitionscreen.shown_count == 4 &&
           a.usbtransitionscreen.page_count == 1 &&
           a.usbtransitionscreen.filter_changes == 1);
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.ut_report_saved_seen = 0;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionreport.exports == 1 &&
           a.usbtransitionreport.errors == 0);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK);
    assert(f.ut_report_saved_seen);
    assert(a.usbtransitionscreen.export_attempts == 1 &&
           a.usbtransitionscreen.export_ok == 1 &&
           a.usbtransitionscreen.export_errors == 0 &&
           a.usbtransitionscreen.export_unavailable == 0);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           a.usbtransitionscreen.page == 0 &&
           a.usbtransitionscreen.shown_count == 4);
    assert(f.backup_transition_open_write_calls == 1 &&
           f.backup_transition_write_calls == 1 &&
           f.backup_transition_close_write_calls == 1 &&
           f.backup_transition_present);
    assert(f.backup_transition_length ==
           JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_transition_data;
    assert(blob[0] == 'J' && blob[1] == 'U' && blob[2] == 'T' &&
           blob[3] == '1');
    assert(blob[4] == JR_USBTRANSITIONREPORT407_VERSION);
    assert(blob[5] == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD);
    assert(blob[6] == JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
    assert(blob[7] == 0x01);
    assert(diag_u32(blob + 8) == 1000);
    const uint8_t *body =
        blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    assert(diag_u32(body) == 4u);
    const uint8_t *entry =
        body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    for (unsigned i = 0; i < 4; i++) {
        assert(diag_u32(entry) == expected[i].sequence);
        int have_time = (expected[i].flags & JR_EVENTLOG407_FLAG_TIME) ?
            1 : 0;
        assert(entry[8] == (have_time ? 1 : 0));
        assert(diag_u32(entry + 4) ==
               (have_time ? expected[i].timestamp : 0));
        assert(entry[9] == expected[i].type);
        assert((int)diag_u32(entry + 10) == expected[i].code);
        assert(diag_u32(entry + 14) == expected[i].repeat);
        entry += JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    }
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK &&
           rows[count - 1].code == 0);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_usbtransitions_screen_running(&a));

    /* USB open/write failures show feedback and log errors without stopping
     * filter, paging or closing. */
    f.backup_transition_open_write_fail = 1;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionreport.exports == 1 &&
           a.usbtransitionreport.errors == 1);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED);
    assert(f.ut_export_failed_seen);
    assert(a.usbtransitionscreen.export_attempts == 2 &&
           a.usbtransitionscreen.export_errors == 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR &&
           rows[count - 1].code == JR_USBTRANSITIONREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    f.backup_transition_open_write_fail = 0;
    f.backup_transition_write_fail = 1;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionreport.exports == 1 &&
           a.usbtransitionreport.errors == 2);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR &&
           rows[count - 1].code == JR_USBTRANSITIONREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 2);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_FRONT &&
           a.usbtransitionscreen.shown_count == 4);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_ALL &&
           a.usbtransitionscreen.page_count == 2);
    usbtransition_screen_tap(nx, ny);
    assert(a.usbtransitionscreen.page == 1 &&
           jr_assembly407_usbtransitions_screen_running(&a));
    f.backup_transition_write_fail = 0;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionreport.exports == 2 &&
           a.usbtransitionreport.errors == 2);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path: clear on-screen message, no write, failure logged,
     * filter and closing still work. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled &&
           !a.usbtransitionreport_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    ex = a.usbtransitionscreen.export_x +
        a.usbtransitionscreen.export_w / 2;
    ey = a.usbtransitionscreen.export_y +
        a.usbtransitionscreen.export_h / 2;
    fx = a.usbtransitionscreen.filter_x +
        a.usbtransitionscreen.filter_w / 2;
    fy = a.usbtransitionscreen.filter_y +
        a.usbtransitionscreen.filter_h / 2;
    f.ut_unconfigured_seen = 0;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionscreen.export_attempts == 1 &&
           a.usbtransitionscreen.export_unavailable == 1 &&
           a.usbtransitionscreen.export_ok == 0 &&
           a.usbtransitionscreen.export_errors == 0);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.ut_unconfigured_seen);
    assert(f.backup_transition_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR &&
           rows[count - 1].code == JR_USBTRANSITIONREPORT407_ERR_INPUT);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
           JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD);
    assert(jr_assembly407_usbtransitions_screen_running(&a));
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing USB file callbacks: clear message, no write, OEM intact. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.usbtransitionreport_enabled &&
           a.usbtransitionscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    ex = a.usbtransitionscreen.export_x +
        a.usbtransitionscreen.export_w / 2;
    ey = a.usbtransitionscreen.export_y +
        a.usbtransitionscreen.export_h / 2;
    f.ut_unconfigured_seen = 0;
    usbtransition_screen_tap(ex, ey);
    assert(a.usbtransitionscreen.export_attempts == 1 &&
           a.usbtransitionscreen.export_unavailable == 1);
    assert(jr_usbtransitionscreen407_feedback(&a.usbtransitionscreen) ==
           JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE);
    assert(f.ut_unconfigured_seen);
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR &&
           rows[count - 1].code == JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbtransition_clear(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* CLEAR asks for confirmation, cancels untouched and then removes only
     * dashboard/front port events, persists the rest and shows NO PORT
     * TRANSITIONS while logging the outcome. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    unsigned events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_IO_ERROR) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 5);

    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(a.usbtransitionscreen.available &&
           a.usbtransitionscreen.count == events + 5 &&
           a.usbtransitionscreen.shown_count == 3);
    assert(f.ut_clear_seen);
    int cx = a.usbtransitionscreen.clear_x +
        a.usbtransitionscreen.clear_w / 2;
    int cy = a.usbtransitionscreen.clear_y +
        a.usbtransitionscreen.clear_h / 2;
    int fx = a.usbtransitionscreen.filter_x +
        a.usbtransitionscreen.filter_w / 2;
    int fy = a.usbtransitionscreen.filter_y +
        a.usbtransitionscreen.filter_h / 2;
    assert(cx > 0 && cy > 0 && fx > 0 && fy > 0 &&
           a.usbtransitionscreen.clear_x > a.usbtransitionscreen.export_x);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;

    /* First tap arms confirmation; cancelling changes nothing. */
    f.ut_confirm_seen = 0;
    usbtransition_screen_tap(cx, cy);
    assert(a.usbtransitionscreen.clear_pending && f.ut_confirm_seen &&
           jr_assembly407_eventlog_count(&a) == events + 5 &&
           a.usbtransitionscreen.count == events + 5 &&
           a.usbtransitionscreen.shown_count == 3);
    usbtransition_screen_tap((int)a.usbtransitionscreen.width / 2,
                             (int)a.usbtransitionscreen.height / 2);
    assert(!a.usbtransitionscreen.clear_pending &&
           jr_assembly407_eventlog_count(&a) == events + 5 &&
           a.usbtransitionscreen.count == events + 5 &&
           a.usbtransitionscreen.shown_count == 3 &&
           a.usbtransitionscreen.clear_attempts == 0);

    /* Confirmed clear removes only port events, keeps order and persists. */
    f.ut_no_transitions_seen = 0;
    cx = a.usbtransitionscreen.clear_x +
        a.usbtransitionscreen.clear_w / 2;
    cy = a.usbtransitionscreen.clear_y +
        a.usbtransitionscreen.clear_h / 2;
    usbtransition_screen_tap(cx, cy);
    assert(a.usbtransitionscreen.clear_pending);
    usbtransition_screen_tap(cx, cy);
    assert(!a.usbtransitionscreen.clear_pending &&
           !a.usbtransitionscreen.clear_failed &&
           a.usbtransitionscreen.clear_attempts == 1 &&
           a.usbtransitionscreen.clear_ok == 1 &&
           a.usbtransitionscreen.clear_errors == 0 &&
           a.usbtransitionscreen.ports_cleared);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 3);
    assert(rows[count - 3].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_OK &&
           rows[count - 1].code == 0);
    for (int i = 0; i < count; i++)
        assert(rows[i].type != JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
               rows[i].type != JR_EVENTLOG407_EVENT_FRONT_PORT);
    assert(f.eventlog_length == JR_EVENTLOG407_HEADER_SIZE +
           JR_EVENTLOG407_DEFAULT_RECORDS * JR_EVENTLOG407_RECORD_SIZE);
    unsigned blob_count =
        (unsigned)f.eventlog_blob[8] | ((unsigned)f.eventlog_blob[9] << 8);
    assert(blob_count == events + 3);
    for (unsigned i = 0; i < blob_count; i++) {
        unsigned type = f.eventlog_blob[JR_EVENTLOG407_HEADER_SIZE +
            i * JR_EVENTLOG407_RECORD_SIZE + 12];
        assert(type != JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
               type != JR_EVENTLOG407_EVENT_FRONT_PORT);
    }
    assert(a.usbtransitionscreen.count == (unsigned)count &&
           a.usbtransitionscreen.shown_count == 0 &&
           a.usbtransitionscreen.available &&
           !a.usbtransitionscreen.corrupt);
    assert(f.ut_no_transitions_seen);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           a.usbtransitionscreen.shown_count == 0 &&
           jr_assembly407_usbtransitions_screen_running(&a));
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Write failure keeps the port events and display rows, shows CLEAR
     * FAILED and logs the error; paging/filter/close still work and a later
     * clear succeeds. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.usbtransitions_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionscreen_enabled && a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_FRONT_PORT,
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 0) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    assert(jr_assembly407_usbtransitions_screen_open(&a) == 1);
    assert(a.usbtransitionscreen.shown_count == 1);
    cx = a.usbtransitionscreen.clear_x +
        a.usbtransitionscreen.clear_w / 2;
    cy = a.usbtransitionscreen.clear_y +
        a.usbtransitionscreen.clear_h / 2;
    fx = a.usbtransitionscreen.filter_x +
        a.usbtransitionscreen.filter_w / 2;
    fy = a.usbtransitionscreen.filter_y +
        a.usbtransitionscreen.filter_h / 2;
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    f.eventlog_write_fail = 1;
    f.ut_clear_failed_seen = 0;
    usbtransition_screen_tap(cx, cy);
    usbtransition_screen_tap(cx, cy);
    assert(!a.usbtransitionscreen.clear_pending &&
           a.usbtransitionscreen.clear_failed &&
           a.usbtransitionscreen.clear_attempts == 1 &&
           a.usbtransitionscreen.clear_ok == 0 &&
           a.usbtransitionscreen.clear_errors == 1);
    assert(f.ut_clear_failed_seen);
    assert(a.usbtransitionscreen.count == events + 2 &&
           a.usbtransitionscreen.shown_count == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 3 &&
           rows[count - 3].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 2].type ==
               JR_EVENTLOG407_EVENT_IPHONE_CONNECT &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_ERROR &&
           rows[count - 1].code == -1);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD &&
           a.usbtransitionscreen.shown_count == 0);
    usbtransition_screen_tap(fx, fy);
    assert(a.usbtransitionscreen.filter ==
               JR_USBTRANSITIONSCREEN407_FILTER_FRONT &&
           a.usbtransitionscreen.shown_count == 1 &&
           jr_assembly407_usbtransitions_screen_running(&a));
    f.eventlog_write_fail = 0;
    f.ut_no_transitions_seen = 0;
    usbtransition_screen_tap(cx, cy);
    assert(a.usbtransitionscreen.clear_pending &&
           !a.usbtransitionscreen.clear_failed);
    usbtransition_screen_tap(cx, cy);
    assert(!a.usbtransitionscreen.clear_pending &&
           !a.usbtransitionscreen.clear_failed &&
           a.usbtransitionscreen.clear_attempts == 2 &&
           a.usbtransitionscreen.clear_ok == 1 &&
           a.usbtransitionscreen.clear_errors == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    assert(a.usbtransitionscreen.count == events + 3 &&
           a.usbtransitionscreen.shown_count == 0 &&
           f.ut_no_transitions_seen);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 4000) == 1);
    assert(jr_assembly407_button_update(&a, 4029) == 1);
    assert(jr_assembly407_button_update(&a, 4030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 4100) == 1);
    assert(jr_assembly407_button_update(&a, 4129) == 1);
    assert(jr_assembly407_button_update(&a, 4130) == 1);
    assert(!jr_assembly407_usbtransitions_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void test_usbtransition_auto_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    unsigned events = 0;

    /* Route error triggers an automatic versioned CRC32 export of the port
     * history, logs the result, throttles repeated triggers and leaves the
     * monitor, USB role and OEM state untouched. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 0;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.dashboard_monitor_enabled && a.usbtransitionreport_enabled &&
           a.eventlog_enabled);
    events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 0 &&
           a.transition_auto_suppressed == 0 &&
           f.backup_transition_open_write_calls == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);

    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_errors == 0);
    assert(f.backup_transition_open_write_calls == 1 &&
           f.backup_transition_write_calls == 1 &&
           f.backup_transition_close_write_calls == 1 &&
           f.backup_transition_present);
    assert(f.backup_transition_length ==
           JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_transition_data;
    assert(blob[0] == 'J' && blob[1] == 'U' && blob[2] == 'T' &&
           blob[3] == '1');
    assert(blob[4] == JR_USBTRANSITIONREPORT407_VERSION);
    assert(blob[5] == JR_USBTRANSITIONSCREEN407_FILTER_ALL);
    assert(blob[6] == JR_USBTRANSITIONSCREEN407_MAX_RECORDS);
    assert(blob[7] == 0x01);
    assert(diag_u32(blob + 8) == 2000);
    const uint8_t *body =
        blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    assert(diag_u32(body) == 3u);
    const uint8_t *entry =
        body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    assert(entry[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)diag_u32(entry + 10) ==
               JR_EVENTLOG407_DASHBOARD_HEALTHY);
    entry += JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    assert(entry[9] == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           (int)diag_u32(entry + 10) ==
               JR_EVENTLOG407_DASHBOARD_HEALTHY);
    entry += JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    assert(entry[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)diag_u32(entry + 10) ==
               JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
           diag_u32(entry + 4) == 2000);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 4 &&
           count == (int)events + 4 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK &&
           rows[count - 1].code == 0);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Another entry within the short window is suppressed without an extra
     * write or report event. */
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_suppressed == 1 &&
           f.backup_transition_open_write_calls == 1 &&
           f.backup_transition_write_calls == 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 6 &&
           count == (int)events + 6 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* IO error also triggers the automatic export with the history. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_read_fail = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 5);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 5 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_DASHBOARD_IO_ERROR);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_IO_ERROR &&
           a.port_monitor[1].state ==
               JR_ASSEMBLY407_DASHBOARD_IO_ERROR &&
           a.port_monitor[0].io_errors == 1 &&
           a.port_monitor[1].io_errors == 1);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_suppressed == 1 &&
           f.backup_transition_open_write_calls == 1 &&
           f.backup_transition_write_calls == 1);
    blob = f.backup_transition_data;
    assert(blob[5] == JR_USBTRANSITIONSCREEN407_FILTER_ALL &&
           blob[7] == 0x01 && diag_u32(blob + 8) == 2000);
    body = blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    assert(diag_u32(body) == 3u);
    entry = body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE;
    entry += 2 * JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    assert(entry[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)diag_u32(entry + 10) ==
               JR_ASSEMBLY407_DASHBOARD_IO_ERROR);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* A flapping warning alone (recovery after error) also triggers an
     * export once the suppression window has elapsed, and the logged flap
     * event precedes the export result event. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.port_monitor_flap_ms = 20000;
    ops.port_monitor_flap_count = 2;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_exports == 1 &&
           a.port_monitor[0].flap_count == 1 &&
           !a.port_monitor[0].flapping);
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 2000 + JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           a.port_monitor[0].flap_count == 2 &&
           a.port_monitor[0].flapping);
    assert(a.transition_auto_exports == 2 &&
           f.backup_transition_open_write_calls == 2 &&
           f.backup_transition_write_calls == 2);
    blob = f.backup_transition_data;
    assert(diag_u32(blob + 8) ==
           2000u + JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS);
    body = blob + JR_USBTRANSITIONREPORT407_HEADER_SIZE;
    assert(diag_u32(body) == 4u);
    entry = body + JR_USBTRANSITIONREPORT407_EVENT_COUNT_SIZE +
        JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    entry += 2 * JR_USBTRANSITIONREPORT407_EVENT_SIZE;
    assert(entry[9] == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           (int)diag_u32(entry + 10) ==
               JR_EVENTLOG407_DASHBOARD_HEALTHY);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 7 &&
           count == (int)events + 7 &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_DASHBOARD_FLAP &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* USB write failure logs an error and does not stop monitoring, USB
     * state or OEM return; a later trigger after the window succeeds. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.backup_transition_write_fail = 1;
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 1 &&
           f.backup_transition_open_write_calls == 1 &&
           f.backup_transition_write_calls == 1 &&
           f.backup_transition_close_write_calls == 1);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 4 &&
           count == (int)events + 4 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR &&
           rows[count - 1].code ==
               JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    f.backup_transition_write_fail = 0;
    f.usb_route_fail_slot[0] = 0;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000 + JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.transition_auto_exports == 1 &&
           a.transition_auto_errors == 1 &&
           f.backup_transition_open_write_calls == 2 &&
           f.backup_transition_write_calls == 2 &&
           f.backup_transition_present);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 7 &&
           count == (int)events + 7 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Disabled monitoring performs no probe, export or report event. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 0;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(!a.dashboard_monitor_enabled &&
           a.usbtransitionreport_enabled);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 0);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 0 &&
           f.backup_transition_open_write_calls == 0 &&
           jr_assembly407_eventlog_count(&a) == events);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path: no automatic export or write, monitoring, USB
     * role and OEM return still work. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.dashboard_monitor_ms = 1000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(a.dashboard_monitor_enabled &&
           !a.usbtransitionreport_enabled);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.port_monitor[0].probes == 2);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 0 &&
           f.backup_transition_open_write_calls == 0 &&
           f.backup_transition_write_calls == 0);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 3 &&
           count == (int)events + 3 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup callbacks: same safe disabled behaviour. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    ops.dashboard_monitor_ms = 1000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(a.dashboard_monitor_enabled && !a.backup_enabled &&
           !a.usbtransitionreport_enabled);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].state ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR &&
           a.port_monitor[0].probes == 2);
    assert(a.transition_auto_exports == 0 &&
           a.transition_auto_errors == 0 &&
           f.backup_transition_open_write_calls == 0);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(jr_assembly407_eventlog_count(&a) == events + 3 &&
           count == (int)events + 3 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static void fake_set_transition_package(const uint8_t *blob, size_t length)
{
    assert(length <= sizeof f.backup_transition_data);
    memcpy(f.backup_transition_data, blob, length);
    f.backup_transition_length = length;
    f.backup_transition_present = 1;
    f.backup_transition_read_pos = 0;
}

static int count_snapshot_type(const struct jr_eventlog407_record *rows,
                               int count, unsigned type)
{
    int n = 0;
    for (int i = 0; i < count; i++)
        if (rows[i].type == type) n++;
    return n;
}

static void test_usbtransitions_restore(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* Valid restore replaces only port events with the package events, keeps
     * other events, persists the merged log, logs the result and leaves USB
     * role and OEM state untouched. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.usbtransitionreport_enabled && a.eventlog_enabled);
    unsigned events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_IPHONE_CONNECT, 7) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_DASHBOARD_PORT,
        JR_EVENTLOG407_DASHBOARD_HEALTHY) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_ROUTE_CHANGE, 2) == 1);
    assert(jr_assembly407_eventlog_record(&a,
        JR_EVENTLOG407_EVENT_AUTH_RESULT, 1) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 4);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;

    struct jr_usbtransitionreport407_data data;
    memset(&data, 0, sizeof data);
    data.filter = JR_USBTRANSITIONSCREEN407_FILTER_ALL;
    data.checked_ms = 4321;
    data.have_time = 1;
    data.event_count = 2;
    data.events[0].sequence = 10;
    data.events[0].timestamp = 3000;
    data.events[0].have_time = 1;
    data.events[0].type = JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    data.events[0].code = JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR;
    data.events[0].repeat = 2;
    data.events[1].sequence = 20;
    data.events[1].timestamp = 6000;
    data.events[1].have_time = 1;
    data.events[1].type = JR_EVENTLOG407_EVENT_FRONT_PORT;
    data.events[1].code = JR_EVENTLOG407_DASHBOARD_HEALTHY;
    data.events[1].repeat = 1;
    uint8_t package[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    size_t package_length = 0;
    assert(jr_usbtransitionreport407_encode(&data, package,
                                            sizeof package,
                                            &package_length) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(package_length == JR_USBTRANSITIONREPORT407_PACKAGE_SIZE);
    fake_set_transition_package(package, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(jr_assembly407_usbtransitions_restore_result(&a) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "ok"));
    assert(f.backup_transition_open_read_calls == 1 &&
           f.backup_transition_read_calls >= 1 &&
           f.backup_transition_close_read_calls == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 6);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 6);
    for (int i = 1; i < count; i++)
        assert(rows[i - 1].sequence < rows[i].sequence);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_OK &&
           rows[count - 1].code == 0);
    assert(count_snapshot_type(rows, count,
                               JR_EVENTLOG407_EVENT_DASHBOARD_PORT) == 1 &&
           count_snapshot_type(rows, count,
                               JR_EVENTLOG407_EVENT_FRONT_PORT) == 1);
    int restored_dash = 0, restored_front = 0, nonports = 0;
    for (int i = 0; i < count; i++) {
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT) {
            assert(rows[i].sequence == 10 &&
                   rows[i].code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
                   rows[i].timestamp == 3000 && rows[i].repeat == 2 &&
                   (rows[i].flags & JR_EVENTLOG407_FLAG_TIME));
            restored_dash = 1;
        } else if (rows[i].type == JR_EVENTLOG407_EVENT_FRONT_PORT) {
            assert(rows[i].sequence == 20 &&
                   rows[i].code == JR_EVENTLOG407_DASHBOARD_HEALTHY &&
                   rows[i].timestamp == 6000 && rows[i].repeat == 1 &&
                   (rows[i].flags & JR_EVENTLOG407_FLAG_TIME));
            restored_front = 1;
        } else if (rows[i].type == JR_EVENTLOG407_EVENT_IPHONE_CONNECT ||
                   rows[i].type == JR_EVENTLOG407_EVENT_ROUTE_CHANGE ||
                   rows[i].type == JR_EVENTLOG407_EVENT_AUTH_RESULT) {
            nonports++;
        }
    }
    assert(restored_dash && restored_front && nonports == 3);
    assert(f.eventlog_length >= JR_EVENTLOG407_HEADER_SIZE &&
           ((unsigned)f.eventlog_blob[8] |
            ((unsigned)f.eventlog_blob[9] << 8)) ==
               (unsigned)count);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Invalid packages are rejected with specific messages and leave the
     * restored port history untouched. */
    uint8_t bad[JR_USBTRANSITIONREPORT407_PACKAGE_SIZE];
    memcpy(bad, package, package_length);
    fake_set_transition_package(bad, package_length - 1);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_SIZE);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "transition-size-error"));
    f.backup_transition_open_read_fail = 1;
    fake_set_transition_package(package, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_FILE);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "usb-file-error"));
    f.backup_transition_open_read_fail = 0;
    fake_set_transition_package(package, package_length);
    f.backup_transition_read_fail = 1;
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_FILE);
    f.backup_transition_read_fail = 0;
    fake_set_transition_package(package, package_length);
    f.backup_transition_length = package_length + 1;
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_SIZE);
    memcpy(bad, package, package_length);
    bad[0] = 'K';
    fake_set_transition_package(bad, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_MAGIC);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "transition-magic-mismatch"));
    memcpy(bad, package, package_length);
    bad[4] = JR_USBTRANSITIONREPORT407_VERSION + 1;
    fake_set_transition_package(bad, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_VERSION);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "transition-version-mismatch"));
    memcpy(bad, package, package_length);
    bad[package_length - 1] ^= 0x40;
    fake_set_transition_package(bad, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_CHECKSUM);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "transition-checksum-mismatch"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR &&
           rows[count - 1].code ==
               JR_USBTRANSITIONREPORT407_ERR_CHECKSUM);
    int still_dash = 0, still_front = 0;
    for (int i = 0; i < count; i++) {
        if (rows[i].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT)
            still_dash = rows[i].sequence == 10 &&
                rows[i].code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR &&
                rows[i].repeat == 2;
        if (rows[i].type == JR_EVENTLOG407_EVENT_FRONT_PORT)
            still_front = rows[i].sequence == 20 &&
                rows[i].code == JR_EVENTLOG407_DASHBOARD_HEALTHY;
    }
    assert(still_dash && still_front);

    /* Event-log storage failure returns a storage error and the later valid
     * restore still succeeds; USB and OEM state remain unchanged. */
    fake_set_transition_package(package, package_length);
    f.eventlog_write_fail = 1;
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_STORAGE);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "transition-storage-error"));
    f.eventlog_write_fail = 0;
    fake_set_transition_package(package, package_length);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_OK);
    assert(jr_assembly407_usbtransitions_restore_result(&a) ==
           JR_USBTRANSITIONREPORT407_OK &&
           !strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "ok"));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing backup path reports the clear message, logs the error result
     * and leaves USB and OEM state intact. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.usbtransitionreport_enabled && a.eventlog_enabled);
    events = jr_assembly407_eventlog_count(&a);
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_assembly407_usbtransitions_restore_result(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "usb not configured"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR &&
           rows[count - 1].code ==
               JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           !f.usb_board_dev.owned &&
           jr_oem407_stage(&a.oem) == stage &&
           f.rear == rear && f.rear_set_calls == rear_sets);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB file callbacks report the clear message and log result. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.backup_path = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.backup_enabled && !a.usbtransitionreport_enabled);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "usb not configured"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing event log reports that explicitly; inactive calls are safe. */
    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled && a.usbtransitionreport_enabled);
    assert(jr_assembly407_usbtransitions_restore(&a) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(&a),
                   "event log unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_usbtransitions_restore(NULL) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(jr_assembly407_usbtransitions_restore_result(NULL) ==
           JR_USBTRANSITIONREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_usbtransitions_restore_message(NULL),
                   "disabled"));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

enum {
    INSTALL_TEST_JARM_SIZE = 300,
    INSTALL_TEST_CPU0_SIZE = 256,
    INSTALL_TEST_GCD_SIZE = 512,
    INSTALL_TEST_PACKAGE_MAX = 2048
};

static uint8_t install_test_pkg[INSTALL_TEST_PACKAGE_MAX];

static uint32_t install_test_crc32(const uint8_t *p, size_t n)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    return crc ^ 0xffffffffu;
}

static void install_test_put_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void install_test_put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static size_t make_install_check_package(uint32_t garmin, uint32_t radio)
{
    uint8_t jarm[INSTALL_TEST_JARM_SIZE];
    uint8_t cpu0[INSTALL_TEST_CPU0_SIZE];
    uint8_t gcd[INSTALL_TEST_GCD_SIZE];
    for (size_t i = 0; i < sizeof jarm; i++)
        jarm[i] = (uint8_t)(i * 7u + 3u);
    for (size_t i = 0; i < sizeof cpu0; i++)
        cpu0[i] = (uint8_t)(i * 3u + 1u);
    for (size_t i = 0; i < sizeof gcd; i++)
        gcd[i] = (uint8_t)(i * 5u + 7u);
    size_t jarm_off = JR_INSTALL407_HEADER_SIZE;
    size_t cpu0_off = (jarm_off + sizeof jarm + 3u) & ~(size_t)3u;
    size_t gcd_off = (cpu0_off + sizeof cpu0 + 3u) & ~(size_t)3u;
    size_t total = gcd_off + sizeof gcd;
    assert(total <= sizeof install_test_pkg);
    memset(install_test_pkg, 0, total);
    uint8_t *h = install_test_pkg;
    install_test_put_le32(h + 0, JR_INSTALL407_MAGIC);
    install_test_put_le16(h + 4, 1);
    install_test_put_le16(h + 6, (uint16_t)JR_INSTALL407_HEADER_SIZE);
    install_test_put_le32(h + 8, 1420);
    install_test_put_le32(h + 12, garmin);
    install_test_put_le32(h + 16, radio);
    install_test_put_le32(h + 20, 7);
    install_test_put_le32(h + 24, 0x80100000u);
    install_test_put_le32(h + 28, 0x80100010u);
    install_test_put_le32(h + 32, (uint32_t)sizeof jarm);
    install_test_put_le32(h + 36,
                          install_test_crc32(jarm, sizeof jarm));
    install_test_put_le32(h + 40, (uint32_t)jarm_off);
    install_test_put_le32(h + 44, (uint32_t)sizeof cpu0);
    install_test_put_le32(h + 48,
                          install_test_crc32(cpu0, sizeof cpu0));
    install_test_put_le32(h + 52, (uint32_t)cpu0_off);
    install_test_put_le32(h + 56, (uint32_t)sizeof gcd);
    install_test_put_le32(h + 60, install_test_crc32(gcd, sizeof gcd));
    install_test_put_le32(h + 64, (uint32_t)gcd_off);
    install_test_put_le32(h + 68, (uint32_t)total);
    install_test_put_le32(h + 72, 0);
    install_test_put_le32(h + 72,
        install_test_crc32(h, JR_INSTALL407_HEADER_SIZE));
    memcpy(install_test_pkg + jarm_off, jarm, sizeof jarm);
    memcpy(install_test_pkg + cpu0_off, cpu0, sizeof cpu0);
    memcpy(install_test_pkg + gcd_off, gcd, sizeof gcd);
    return total;
}

static void fake_set_install_package(const uint8_t *blob, size_t length)
{
    assert(length <= sizeof f.backup_install_data);
    memcpy(f.backup_install_data, blob, length);
    f.backup_install_length = length;
    f.backup_install_present = 1;
    f.backup_install_read_pos = 0;
}

static void setup_install_check_ops(void)
{
    ops.settings_read = settings_read;
    ops.settings_write = settings_write;
    ops.backup_open_write = backup_open_write;
    ops.backup_write = backup_write;
    ops.backup_close_write = backup_close_write;
    ops.backup_open_read = backup_open_read;
    ops.backup_read = backup_read;
    ops.backup_close_read = backup_close_read;
    ops.backup_path = "settings.bak";
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
}

static void test_install_check(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* Headless pre-install check reads "<backup_path>.jrm" through the USB
     * read callbacks, validates the package without flashing and records the
     * ready result in status and the event log without touching USB role or
     * OEM state. */
    reset_env();
    setup_install_check_ops();
    setup_usb_board_ops(11);
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && !a.statusscreen_enabled &&
           !a.eventlogscreen_enabled && !a.usbdiagscreen_enabled &&
           !a.displaytestscreen_enabled && !a.usbmonitorscreen_enabled &&
           !a.usbtransitionscreen_enabled && !a.usalertscreen_enabled &&
           !a.backupscreen_enabled);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_NOT_RUN);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "not-checked"));
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int backup_writes = f.backup_write_calls;
    size_t len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(!strcmp(jr_assembly407_install_check_message(&a), "ready"));
    assert(f.backup_install_open_read_calls == 1 &&
           f.backup_install_read_calls >= 1 &&
           f.backup_install_close_read_calls == 1);
    assert(f.backup_write_calls == backup_writes);
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_OK &&
           rows[count - 1].code == 0);
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Version pair mismatch, payload CRC mismatch, corrupt header CRC, bad
     * magic, incomplete or truncated package and extra trailing bytes each
     * report their specific result and message. */
    len = make_install_check_package(511, 500101);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "version-mismatch"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);

    len = make_install_check_package(407, 500007);
    install_test_pkg[JR_INSTALL407_HEADER_SIZE + 5] ^= 0x01;
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "checksum-mismatch"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM);

    len = make_install_check_package(407, 500007);
    install_test_pkg[8] ^= 0x01;
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "invalid-package"));

    len = make_install_check_package(407, 500007);
    install_test_pkg[0] = 'K';
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "invalid-package"));

    len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len - 10);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "incomplete-package"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE);

    fake_set_install_package(install_test_pkg, 100);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE);
    fake_set_install_package(install_test_pkg, len + 4);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "invalid-package"));

    /* USB file errors and a missing package file report the USB error result
     * without changing USB or OEM state; a later valid package passes. */
    fake_set_install_package(install_test_pkg, len);
    f.backup_install_read_fail = 1;
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "usb-file-error"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    f.backup_install_read_fail = 0;
    f.backup_install_open_read_fail = 1;
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    f.backup_install_open_read_fail = 0;
    f.backup_install_present = 0;
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(!strcmp(jr_assembly407_install_check_message(&a), "ready"));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Empty backup path reports "usb not configured", logs the result and
     * performs no file read. */
    reset_env();
    setup_install_check_ops();
    ops.backup_path = "";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "usb not configured"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(f.backup_install_open_read_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing USB read callbacks report the same clear message and log. */
    reset_env();
    setup_install_check_ops();
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "usb not configured"));
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR &&
           rows[count - 1].code ==
               JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(f.backup_install_open_read_calls == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing event log reports that explicitly; inactive and NULL calls are
     * safe. */
    reset_env();
    setup_install_check_ops();
    ops.eventlog_read = NULL;
    ops.eventlog_write = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_check_message(&a),
                   "event log unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_install_check(NULL) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(jr_assembly407_install_check_result(NULL) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_check_message(NULL),
                   "disabled"));
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_check_message(&a), "disabled"));
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
}

static uint32_t install_test_get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t install_report_crc(const uint8_t *blob)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < 12; i++) {
        crc ^= blob[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    const uint8_t *body = blob + JR_INSTALLREPORT407_HEADER_SIZE;
    for (size_t i = 0; i < JR_INSTALLREPORT407_BODY_SIZE; i++) {
        crc ^= body[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xedb88320u) : (crc >> 1);
    }
    return crc ^ 0xffffffffu;
}

static void test_install_record_and_status_card(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* Every install407 step records success/error in status with a clear
     * message, the platform time and the event log without changing flash,
     * USB role or OEM state. Repeated identical errors coalesce. */
    reset_env();
    setup_install_check_ops();
    ops.display_time_ms = display_time_ms;
    ops.eventlog_max_records = JR_EVENTLOG407_MAX_RECORDS;
    f.display_now = 1234;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.installreport_enabled);
    uint32_t garmin = 99, radio = 99, hcrc = 99;
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_NONE);
    assert(jr_assembly407_install_last_result(&a) == 0);
    assert(!jr_assembly407_install_last_have_time(&a));
    assert(jr_assembly407_install_last_time_ms(&a) == 0);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "not-recorded"));
    assert(!jr_assembly407_install_package_info(&a, &garmin, &radio, &hcrc));
    assert(!jr_assembly407_install_record(&a, 0, 0));
    assert(!jr_assembly407_install_record(&a, 8, 0));
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_NONE);

    static const int stages[] = {
        JR_ASSEMBLY407_INSTALL_STAGE_INIT,
        JR_ASSEMBLY407_INSTALL_STAGE_LOAD_PACKAGE,
        JR_ASSEMBLY407_INSTALL_STAGE_VALIDATE_STOCK,
        JR_ASSEMBLY407_INSTALL_STAGE_INSTALL,
        JR_ASSEMBLY407_INSTALL_STAGE_BOOT_SELECT,
        JR_ASSEMBLY407_INSTALL_STAGE_CONFIRM,
        JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK
    };
    static const unsigned ok_types[] = {
        JR_EVENTLOG407_EVENT_INSTALL_INIT_OK,
        JR_EVENTLOG407_EVENT_INSTALL_LOAD_OK,
        JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_OK,
        JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK,
        JR_EVENTLOG407_EVENT_INSTALL_BOOT_OK,
        JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_OK,
        JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK
    };
    static const unsigned err_types[] = {
        JR_EVENTLOG407_EVENT_INSTALL_INIT_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_LOAD_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_WRITE_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_BOOT_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_ERROR,
        JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR
    };
    static const char *const stage_names[] = {
        "init", "load-package", "validate-stock", "install",
        "boot-select", "confirm", "recover-stock"
    };
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int backup_writes = f.backup_write_calls;
    f.usb_cfg_writes = f.usb_pulls = f.usb_drains = f.usb_restores = 0;
    unsigned events = jr_assembly407_eventlog_count(&a);
    for (unsigned i = 0; i < 7; i++) {
        assert(jr_assembly407_install_record(&a, stages[i],
                                             JR_INSTALL407_OK) == 1);
        assert(jr_assembly407_install_last_stage(&a) == stages[i]);
        assert(jr_assembly407_install_last_result(&a) ==
               JR_INSTALL407_OK);
        assert(jr_assembly407_install_last_have_time(&a) == 1);
        assert(jr_assembly407_install_last_time_ms(&a) == 1234);
        const char *msg = jr_assembly407_install_status_message(&a);
        assert(strstr(msg, stage_names[i]) && strstr(msg, "ok"));
        events++;
        assert(jr_assembly407_eventlog_count(&a) == events);
        int count = jr_assembly407_eventlog_snapshot(
            &a, rows, JR_EVENTLOG407_MAX_RECORDS);
        assert(count == (int)events &&
               rows[count - 1].type == (uint8_t)ok_types[i] &&
               rows[count - 1].code == 0 &&
               rows[count - 1].repeat == 1);

        assert(jr_assembly407_install_record(&a, stages[i],
                                             JR_INSTALL407_ERR_IO) == 1);
        assert(jr_assembly407_install_last_stage(&a) == stages[i]);
        assert(jr_assembly407_install_last_result(&a) ==
               JR_INSTALL407_ERR_IO);
        msg = jr_assembly407_install_status_message(&a);
        assert(strstr(msg, stage_names[i]) && strstr(msg, "io-error"));
        events++;
        assert(jr_assembly407_eventlog_count(&a) == events);
        count = jr_assembly407_eventlog_snapshot(
            &a, rows, JR_EVENTLOG407_MAX_RECORDS);
        assert(count == (int)events &&
               rows[count - 1].type == (uint8_t)err_types[i] &&
               rows[count - 1].code == JR_INSTALL407_ERR_IO &&
               rows[count - 1].repeat == 1);
    }
    /* Repeated identical errors dedupe through the event log. */
    assert(jr_assembly407_install_record(&a,
        JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK,
        JR_INSTALL407_ERR_IO) == 1);
    assert(jr_assembly407_eventlog_count(&a) == events);
    int count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR &&
           rows[count - 1].repeat == 2);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "recover-stock: io-error"));

    /* Error result names are clear in the status message. */
    static const int error_codes[] = {
        JR_INSTALL407_ERR_INPUT, JR_INSTALL407_ERR_PACKAGE,
        JR_INSTALL407_ERR_VERSION, JR_INSTALL407_ERR_CHECKSUM,
        JR_INSTALL407_ERR_LAYOUT, JR_INSTALL407_ERR_IO,
        JR_INSTALL407_ERR_VERIFY, JR_INSTALL407_ERR_RECOVERY,
        JR_INSTALL407_ERR_STATE
    };
    static const char *const error_names[] = {
        "invalid-input", "invalid-package", "version-mismatch",
        "checksum-mismatch", "layout-mismatch", "io-error",
        "verify-error", "recovery-error", "state-error"
    };
    for (unsigned i = 0; i < 9; i++) {
        assert(jr_assembly407_install_record(
            &a, JR_ASSEMBLY407_INSTALL_STAGE_INIT,
            error_codes[i]) == 1);
        assert(strstr(jr_assembly407_install_status_message(&a),
                      error_names[i]));
    }
    assert(f.backup_write_calls == backup_writes &&
           f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* The package identity and check time are captured from a validated
     * header and cleared by a package with an invalid header. */
    f.display_now = 2000;
    size_t len = make_install_check_package(407, 500007);
    uint32_t header_crc = install_test_get_le32(
        install_test_pkg + 72);
    uint32_t package_size = install_test_get_le32(
        install_test_pkg + 68);
    assert((size_t)package_size == len);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(a.install_check_ms == 2000 && a.install_check_have_time);
    assert(jr_assembly407_install_package_info(&a, &garmin, &radio,
                                               &hcrc) == 1);
    assert(garmin == 407 && radio == 500007 && hcrc == header_crc);
    install_test_pkg[0] = 'K';
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE);
    assert(!jr_assembly407_install_package_info(&a, &garmin, &radio,
                                                &hcrc));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_NONE);
    assert(!strcmp(jr_assembly407_install_status_message(&a), "disabled"));
    assert(!jr_assembly407_install_record(&a, 1, 0));

    /* Without an event log or platform clock recording stays safe and
     * reports no time; NULL calls are safe. */
    reset_env();
    setup_install_check_ops();
    ops.eventlog_read = NULL;
    ops.eventlog_write = NULL;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled);
    assert(jr_assembly407_install_record(&a,
        JR_ASSEMBLY407_INSTALL_STAGE_INSTALL,
        JR_INSTALL407_ERR_VERIFY) == 1);
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_INSTALL);
    assert(jr_assembly407_install_last_result(&a) ==
           JR_INSTALL407_ERR_VERIFY);
    assert(!jr_assembly407_install_last_have_time(&a));
    assert(jr_assembly407_install_last_time_ms(&a) == 0);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "install: verify-error"));
    assert(jr_assembly407_install_record(NULL, 1, 0) == 0);
    assert(jr_assembly407_install_last_stage(NULL) ==
           JR_ASSEMBLY407_INSTALL_STAGE_NONE);
    assert(jr_assembly407_install_last_result(NULL) ==
           JR_INSTALL407_ERR_INPUT);
    assert(jr_assembly407_install_last_have_time(NULL) == 0);
    assert(jr_assembly407_install_last_time_ms(NULL) == 0);
    assert(!strcmp(jr_assembly407_install_status_message(NULL),
                   "disabled"));
    assert(jr_assembly407_install_package_info(NULL, &garmin, &radio,
                                               &hcrc) == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Device Status shows the last check result/message/time/path on the
     * INSTALL PACKAGE card with a clear level and updates on REFRESH. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.statusscreen_enabled && a.installreport_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "not checked"));
    int rx = a.statusscreen.refresh_x + a.statusscreen.refresh_w / 2;
    int ry = a.statusscreen.refresh_y + a.statusscreen.refresh_h / 2;
    len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    status_screen_tap(rx, ry);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "ready T=1000ms settings.bak.jrm"));
    len = make_install_check_package(511, 500101);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);
    status_screen_tap(rx, ry);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_ERROR);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "version-mismatch T=1000ms settings.bak.jrm"));
    len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    status_screen_tap(rx, ry);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_OK);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "ready T=1000ms settings.bak.jrm"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing backup path, read callbacks or event log show clear safe
     * messages on the card. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "usb not configured"));
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "usb not configured"));
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_backup_screen_ops();
    ops.status_screen_timeout_ms = 5000;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_status_screen_open(&a) == 1);
    assert(a.statusscreen.level[JR_STATUSSCREEN407_CARD_INSTALL] ==
           JR_STATUSSCREEN407_UNKNOWN);
    assert(!strcmp(a.statusscreen.detail[JR_STATUSSCREEN407_CARD_INSTALL],
                   "event log unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void test_install_report_export(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* Headless readiness report export writes the versioned CRC32 package
     * next to backup_path with the target, check result/message/time and
     * package identity, logs the result and leaves USB/OEM untouched. */
    reset_env();
    setup_install_check_ops();
    ops.display_time_ms = display_time_ms;
    f.display_now = 1500;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && a.installreport_enabled &&
           a.installreport.active);
    size_t len = make_install_check_package(407, 500007);
    uint32_t header_crc = install_test_get_le32(install_test_pkg + 72);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    unsigned events = jr_assembly407_eventlog_count(&a);
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    int backup_writes = f.backup_write_calls;
    f.usb_cfg_writes = f.usb_pulls = f.usb_drains = f.usb_restores = 0;
    assert(jr_assembly407_install_export(&a) == 1);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_OK);
    assert(!strcmp(jr_assembly407_install_export_message(&a), "ok"));
    assert(f.backup_install_report_open_write_calls == 1 &&
           f.backup_install_report_write_calls == 1 &&
           f.backup_install_report_close_write_calls == 1 &&
           f.backup_install_report_present);
    assert(f.backup_install_report_length ==
           JR_INSTALLREPORT407_PACKAGE_SIZE);
    const uint8_t *blob = f.backup_install_report_data;
    assert(blob[0] == 'J' && blob[1] == 'I' && blob[2] == 'R' &&
           blob[3] == '1');
    assert(blob[4] == JR_INSTALLREPORT407_VERSION);
    assert(blob[5] == JR_INSTALLREPORT407_MESSAGE_MAX);
    assert(blob[6] == 3 && blob[7] == 0);
    assert(install_test_get_le32(blob + 8) == 1500);
    assert(install_test_get_le32(blob + 12) == install_report_crc(blob));
    const uint8_t *body = blob + JR_INSTALLREPORT407_HEADER_SIZE;
    assert(install_test_get_le32(body + 0) ==
           (uint32_t)JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(install_test_get_le32(body + 4) == 1500);
    assert(body[8] == 3 && body[9] == 0);
    assert(install_test_get_le32(body + 10) == events);
    assert(install_test_get_le32(body + 14) == JR_INSTALL407_HWID);
    assert(install_test_get_le32(body + 18) == JR_INSTALL407_GARMIN_407);
    assert(install_test_get_le32(body + 22) ==
           JR_INSTALL407_RADIO_500007);
    assert(install_test_get_le32(body + 26) == 407);
    assert(install_test_get_le32(body + 30) == 500007);
    assert(install_test_get_le32(body + 34) == header_crc);
    assert(install_test_get_le32(body + 38) == (uint32_t)len);
    assert(!strcmp((const char *)(body + 42), "ready"));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    int count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK &&
           rows[count - 1].code == 0);
    assert(f.backup_write_calls == backup_writes &&
           f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* USB write and open failures report the USB file error and are logged;
     * a failed open does not write or close. */
    f.backup_install_report_write_fail = 1;
    assert(jr_assembly407_install_export(&a) == 0);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_ERR_FILE);
    assert(!strcmp(jr_assembly407_install_export_message(&a),
                   "usb-file-error"));
    assert(f.backup_install_report_open_write_calls == 2 &&
           f.backup_install_report_write_calls == 2 &&
           f.backup_install_report_close_write_calls == 2);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR &&
           rows[count - 1].code == JR_INSTALLREPORT407_ERR_FILE &&
           rows[count - 1].repeat == 1);
    f.backup_install_report_write_fail = 0;
    f.backup_install_report_open_write_fail = 1;
    assert(jr_assembly407_install_export(&a) == 0);
    assert(f.backup_install_report_open_write_calls == 3 &&
           f.backup_install_report_write_calls == 2 &&
           f.backup_install_report_close_write_calls == 2);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR &&
           rows[count - 1].repeat == 2);
    f.backup_install_report_open_write_fail = 0;

    /* Identity of a non-ready package is still exported with its error
     * message and result. */
    len = make_install_check_package(511, 500101);
    header_crc = install_test_get_le32(install_test_pkg + 72);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_check(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_install_export(&a) == 1);
    blob = f.backup_install_report_data;
    assert(install_test_get_le32(blob + 12) == install_report_crc(blob));
    body = blob + JR_INSTALLREPORT407_HEADER_SIZE;
    assert(install_test_get_le32(body + 0) ==
           (uint32_t)JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION);
    assert(install_test_get_le32(body + 26) == 511);
    assert(install_test_get_le32(body + 30) == 500101);
    assert(install_test_get_le32(body + 34) == header_crc);
    assert(!strcmp((const char *)(body + 42), "version-mismatch"));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing path or USB callbacks report "usb not configured", log the
     * unavailable attempt and return -1; inactive/NULL calls are safe. */
    reset_env();
    setup_install_check_ops();
    ops.display_time_ms = display_time_ms;
    ops.backup_path = "";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.eventlog_enabled && !a.installreport_enabled);
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_install_export(&a) == -1);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_export_message(&a),
                   "usb not configured"));
    assert(jr_assembly407_eventlog_count(&a) == events + 1);
    count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 1 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR &&
           rows[count - 1].code == JR_INSTALLREPORT407_ERR_INPUT);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_assembly407_install_export(&a) == -1);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_export_message(&a),
                   "disabled"));
    assert(jr_assembly407_install_export(NULL) == -1);
    assert(jr_assembly407_install_export_result(NULL) ==
           JR_INSTALLREPORT407_ERR_INPUT);
    assert(!strcmp(jr_assembly407_install_export_message(NULL),
                   "disabled"));

    reset_env();
    setup_install_check_ops();
    ops.display_time_ms = display_time_ms;
    ops.backup_open_write = NULL;
    ops.backup_write = NULL;
    ops.backup_close_write = NULL;
    ops.backup_open_read = NULL;
    ops.backup_read = NULL;
    ops.backup_close_read = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.installreport_enabled);
    assert(jr_assembly407_install_export(&a) == -1);
    assert(!strcmp(jr_assembly407_install_export_message(&a),
                   "usb not configured"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Without an event log the report is still written with event count 0
     * and the clear "event log unavailable" check message. */
    reset_env();
    setup_install_check_ops();
    ops.display_time_ms = display_time_ms;
    ops.eventlog_read = NULL;
    ops.eventlog_write = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled && a.installreport_enabled);
    assert(jr_assembly407_install_export(&a) == 1);
    assert(f.backup_install_report_present &&
           f.backup_install_report_length ==
               JR_INSTALLREPORT407_PACKAGE_SIZE);
    body = f.backup_install_report_data +
           JR_INSTALLREPORT407_HEADER_SIZE;
    assert(install_test_get_le32(body + 10) == 0);
    assert(!strcmp((const char *)(body + 42),
                   "event log unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);
}

static void setup_install_screen_ops(void)
{
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.install_screen_timeout_ms = 2000;
    ops.install_boot_info = install_boot_info_cb;
    ops.install_action = install_action_cb;
}

static void install_screen_tap(int x, int y)
{
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 1;
    assert(jr_assembly407_install_screen_update(&a) == 1);
    f.touch_available = 1;
    f.touch_x = (uint16_t)x;
    f.touch_y = (uint16_t)y;
    f.touch_pressed = 0;
    assert(jr_assembly407_install_screen_update(&a) == 1);
}

static void test_install_screen_and_combo(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];

    /* Full-screen LCD install & recovery screen: package/check/boot rows,
     * VERIFY PACKAGE, two-step INSTALL/RESTORE STOCK with provider callback
     * and recorded results, REFRESH, OEM exit and timeout. */
    reset_env();
    setup_install_screen_ops();
    f.display_now = 1000;
    f.install_boot_result = 1;
    f.install_boot.valid = 1;
    f.install_boot.active_slot = JR_INSTALL407_SLOT_JARMIN;
    f.install_boot.state = JR_INSTALL407_STATE_TRIAL;
    f.install_boot.boot_attempts = 1;
    f.install_boot.boot_limit = JR_INSTALL407_BOOT_LIMIT;
    f.install_boot.garmin_version = 407;
    f.install_boot.radio_release = 500007;
    f.install_action_result = JR_INSTALL407_OK;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.installscreen_enabled && a.installreport_enabled &&
           a.installscreen.active);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(!strcmp(jr_assembly407_install_screen_message(&a), "ready"));
    unsigned events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_install_record(&a,
        JR_ASSEMBLY407_INSTALL_STAGE_INIT, JR_INSTALL407_OK) == 1);
    size_t len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(jr_assembly407_install_screen_running(&a) &&
           a.display.idle_inhibited);
    assert(f.ir_header_seen && f.ir_verify_seen &&
           f.ir_exit_seen && f.ir_refresh_seen && f.ir_export_seen);
    assert(f.ir_last_op_seen && f.ir_boot_trial_seen && f.ir_trial_seen);
    assert(f.ir_no_package_seen);
    assert(a.installscreen.snapshot.configured);
    assert(!a.installscreen.snapshot.package_valid);
    assert(a.installscreen.snapshot.boot_info_valid &&
           a.installscreen.snapshot.active_slot == 1 &&
           a.installscreen.snapshot.state == 1 &&
           a.installscreen.snapshot.boot_attempts == 1 &&
           a.installscreen.snapshot.boot_limit == 3);
    assert(!a.installscreen.snapshot.package_parsed);
    assert(!a.installscreen.snapshot.action_available);
    assert(a.installscreen.snapshot.log_available &&
           a.installscreen.snapshot.event_count == events + 1);
    assert(a.installscreen.snapshot.op_valid &&
           a.installscreen.snapshot.op_stage ==
               JR_ASSEMBLY407_INSTALL_STAGE_INIT &&
           !strcmp(a.installscreen.snapshot.op_message, "init: ok"));
    assert(jr_assembly407_alerts_screen_open(&a) == 0);

    int vx = a.installscreen.verify_x + a.installscreen.verify_w / 2;
    int vy = a.installscreen.verify_y + a.installscreen.verify_h / 2;
    int ax = a.installscreen.action_x + a.installscreen.action_w / 2;
    int ay = a.installscreen.action_y + a.installscreen.action_h / 2;
    int rx = a.installscreen.refresh_x + a.installscreen.refresh_w / 2;
    int ry = a.installscreen.refresh_y + a.installscreen.refresh_h / 2;
    int ex = a.installscreen.export_x + a.installscreen.export_w / 2;
    int ey = a.installscreen.export_y + a.installscreen.export_h / 2;
    install_screen_tap(vx, vy);
    assert(a.installscreen.verify_attempts == 1 &&
           a.installscreen.verify_ok == 1 &&
           a.installscreen.verify_errors == 0 &&
           a.installscreen.feedback == 1);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(a.installscreen.snapshot.package_valid &&
           a.installscreen.snapshot.package_garmin == 407 &&
           a.installscreen.snapshot.package_radio == 500007 &&
           a.installscreen.snapshot.package_size == (uint32_t)len);
    assert(a.installscreen.snapshot.check_result ==
           JR_ASSEMBLY407_INSTALL_CHECK_OK);
    assert(!strcmp(a.installscreen.snapshot.check_message, "ready"));
    assert(a.installscreen.snapshot.package_parsed &&
           a.installscreen.snapshot.action_available);
    assert(f.ir_restore_seen && f.ir_ready_seen);
    assert(jr_assembly407_install_package_verified(&a) == 1);
    assert(jr_assembly407_install_screen_running(&a));

    /* EXPORT REPORT writes the install readiness report from the screen and
     * shows saved/failed feedback without leaving the screen or touching USB
     * role/OEM state. */
    f.usb_cfg_writes = f.usb_pulls = f.usb_drains = f.usb_restores = 0;
    unsigned export_attempts = a.installscreen.export_attempts;
    install_screen_tap(ex, ey);
    assert(a.installscreen.export_attempts == export_attempts + 1 &&
           a.installscreen.export_ok == 1 &&
           a.installscreen.export_errors == 0 &&
           a.installscreen.export_unavailable == 0 &&
           a.installscreen.feedback == 1 &&
           f.backup_install_report_present &&
           f.backup_install_report_length ==
               JR_INSTALLREPORT407_PACKAGE_SIZE &&
           f.ir_report_saved_seen);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_OK);
    assert(jr_assembly407_install_screen_running(&a));
    assert(f.usb_cfg_writes == 0 && f.usb_pulls == 0 &&
           f.usb_drains == 0 && f.usb_restores == 0 &&
           !f.usb_board_dev.owned);
    int export_count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(export_count > 0 &&
           rows[export_count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK);
    f.backup_install_report_write_fail = 1;
    install_screen_tap(ex, ey);
    assert(a.installscreen.export_attempts == export_attempts + 2 &&
           a.installscreen.export_ok == 1 &&
           a.installscreen.export_errors == 1 &&
           a.installscreen.export_unavailable == 0 &&
           a.installscreen.feedback == -1 &&
           f.ir_export_failed_seen);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_ERR_FILE);
    assert(jr_assembly407_install_screen_running(&a));
    export_count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(export_count > 0 &&
           rows[export_count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR);
    f.backup_install_report_write_fail = 0;

    len = make_install_check_package(407, 500007);
    install_test_pkg[JR_INSTALL407_HEADER_SIZE + 1] ^= 0x01;
    fake_set_install_package(install_test_pkg, len);
    install_screen_tap(vx, vy);
    assert(a.installscreen.verify_attempts == 2 &&
           a.installscreen.verify_errors == 1 &&
           a.installscreen.feedback == -1 &&
           f.ir_check_failed_seen);
    assert(jr_assembly407_install_check_result(&a) ==
           JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM);
    len = make_install_check_package(407, 500007);
    fake_set_install_package(install_test_pkg, len);
    install_screen_tap(vx, vy);
    assert(a.installscreen.verify_attempts == 3 &&
           a.installscreen.verify_ok == 2 &&
           a.installscreen.verify_errors == 1);

    install_screen_tap(ax, ay);
    assert(a.installscreen.action_armed &&
           a.installscreen.action_attempts == 0 &&
           f.install_action_calls == 0 &&
           f.ir_confirm_restore_seen);
    install_screen_tap(ax, ay);
    assert(!a.installscreen.action_armed &&
           a.installscreen.action_attempts == 1 &&
           a.installscreen.action_ok == 1 &&
           a.installscreen.action_errors == 0 &&
           f.install_action_calls == 1 &&
           f.install_action_last ==
               JR_ASSEMBLY407_INSTALL_ACTION_RESTORE_STOCK);
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK);
    assert(jr_assembly407_install_last_result(&a) == JR_INSTALL407_OK);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "recover-stock: ok"));
    assert(a.installscreen.snapshot.op_stage ==
           JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK &&
           !strcmp(a.installscreen.snapshot.op_message,
                   "recover-stock: ok"));
    int count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count > 0 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK &&
           rows[count - 1].code == 0);

    f.install_action_result = JR_INSTALL407_ERR_IO;
    install_screen_tap(ax, ay);
    install_screen_tap(ax, ay);
    assert(a.installscreen.action_attempts == 2 &&
           a.installscreen.action_errors == 1 &&
           a.installscreen.action_ok == 1 &&
           f.install_action_calls == 2 &&
           f.ir_action_failed_seen);
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK);
    assert(jr_assembly407_install_last_result(&a) ==
           JR_INSTALL407_ERR_IO);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "recover-stock: io-error"));
    count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count > 0 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR &&
           rows[count - 1].code == JR_INSTALL407_ERR_IO);

    /* Stock boot record switches the action to INSTALL with its own
     * confirmation label and recorded stage. */
    f.install_boot.active_slot = JR_INSTALL407_SLOT_STOCK;
    f.install_boot.state = JR_INSTALL407_STATE_STOCK;
    unsigned refreshes = a.installscreen.refreshes;
    install_screen_tap(rx, ry);
    assert(a.installscreen.refreshes == refreshes + 1);
    assert(a.installscreen.snapshot.active_slot == 0 &&
           a.installscreen.snapshot.state == 0);
    f.install_action_result = JR_INSTALL407_OK;
    install_screen_tap(ax, ay);
    assert(a.installscreen.action_armed &&
           f.ir_confirm_install_seen);
    install_screen_tap(ax, ay);
    assert(a.installscreen.action_attempts == 3 &&
           a.installscreen.action_ok == 2 &&
           f.install_action_calls == 3 &&
           f.install_action_last ==
               JR_ASSEMBLY407_INSTALL_ACTION_INSTALL);
    assert(jr_assembly407_install_last_stage(&a) ==
           JR_ASSEMBLY407_INSTALL_STAGE_INSTALL);
    assert(jr_assembly407_install_last_result(&a) == JR_INSTALL407_OK);
    assert(!strcmp(jr_assembly407_install_status_message(&a),
                   "install: ok"));
    count = jr_assembly407_eventlog_snapshot(
        &a, rows, JR_EVENTLOG407_MAX_RECORDS);
    assert(count > 0 &&
           rows[count - 1].type ==
               JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK &&
           rows[count - 1].code == 0);

    /* Action confirmation is cancelled when media identity or boot state
     * changes between the two taps. */
    install_screen_tap(ax, ay);
    assert(a.installscreen.action_armed &&
           a.installscreen.action_attempts == 3);
    a.install_package_crc32 ^= 1u;
    install_screen_tap(ax, ay);
    assert(!a.installscreen.action_armed &&
           a.installscreen.action_attempts == 3 &&
           f.install_action_calls == 3 &&
           a.installscreen.feedback == -1 &&
           f.ir_state_changed_seen);
    a.install_package_crc32 ^= 1u;
    install_screen_tap(ax, ay);
    assert(a.installscreen.action_armed);
    f.install_boot.boot_attempts++;
    install_screen_tap(ax, ay);
    assert(!a.installscreen.action_armed &&
           a.installscreen.action_attempts == 3 &&
           f.install_action_calls == 3);
    f.install_boot.boot_attempts--;

    /* OEM key exits the screen without changing OEM state or rear camera. */
    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.button_raw = 1;
    assert(jr_assembly407_button_update(&a, 3000) == 1);
    assert(jr_assembly407_button_update(&a, 3029) == 1);
    assert(jr_assembly407_button_update(&a, 3030) == 1);
    f.button_raw = 0;
    assert(jr_assembly407_button_update(&a, 3100) == 1);
    assert(jr_assembly407_button_update(&a, 3129) == 1);
    assert(jr_assembly407_button_update(&a, 3130) == 1);
    assert(!jr_assembly407_install_screen_running(&a) &&
           !a.display.idle_inhibited);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);

    /* Timeout closes the screen and releases idle inhibit. */
    f.display_now = 10000;
    assert(jr_assembly407_install_screen_open(&a) == 1);
    f.display_now = 11999;
    assert(jr_assembly407_install_screen_update(&a) == 1);
    f.display_now = 12000;
    assert(jr_assembly407_install_screen_update(&a) == 0);
    assert(!jr_assembly407_install_screen_running(&a) &&
           !a.display.idle_inhibited && a.installscreen.timeouts == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing touch callback, USB configuration or event log show explicit
     * screen messages without crashing. */
    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    a.installscreen_ops.touch_read = NULL;
    assert(!strcmp(jr_assembly407_install_screen_message(&a),
                   "touch callback missing"));
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(f.ir_touch_missing_seen);
    assert(jr_assembly407_install_screen_update(&a) == 1);
    assert(jr_assembly407_install_screen_close(&a) == 1);
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing boot-info callback or failed boot read disables the write
     * action and reports it unavailable. */
    reset_env();
    setup_install_screen_ops();
    ops.install_boot_info = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(!a.installscreen.snapshot.action_available);
    int ax4 = a.installscreen.action_x + a.installscreen.action_w / 2;
    int ay4 = a.installscreen.action_y + a.installscreen.action_h / 2;
    install_screen_tap(ax4, ay4);
    assert(a.installscreen.action_unavailable == 1 &&
           a.installscreen.action_attempts == 0);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_install_screen_ops();
    f.install_boot_result = 0;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(!a.installscreen.snapshot.action_available &&
           !a.installscreen.snapshot.boot_info_valid);
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_backup_screen_ops();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.backup_path = "";
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(f.ir_unconfigured_seen && f.ir_action_unavail_seen);
    assert(!a.installscreen.snapshot.configured &&
           !a.installscreen.snapshot.action_available);
    int ax2 = a.installscreen.action_x + a.installscreen.action_w / 2;
    int ay2 = a.installscreen.action_y + a.installscreen.action_h / 2;
    install_screen_tap(ax2, ay2);
    assert(a.installscreen.action_unavailable == 1);
    assert(jr_assembly407_install_screen_running(&a));
    int ex2 = a.installscreen.export_x + a.installscreen.export_w / 2;
    int ey2 = a.installscreen.export_y + a.installscreen.export_h / 2;
    install_screen_tap(ex2, ey2);
    assert(a.installscreen.export_attempts == 1 &&
           a.installscreen.export_unavailable == 1 &&
           a.installscreen.export_errors == 0 &&
           a.installscreen.feedback == -1);
    assert(jr_assembly407_install_export_result(&a) ==
           JR_INSTALLREPORT407_ERR_INPUT);
    assert(jr_assembly407_install_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Missing export callback reports EXPORT UNAVAILABLE and keeps the
     * screen open. */
    reset_env();
    setup_install_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(jr_assembly407_set_touch_settings(&a, 0, 640, 0, 480,
                                             0, 0, 0) == 1);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    a.installscreen_ops.export_report = NULL;
    int ex3 = a.installscreen.export_x + a.installscreen.export_w / 2;
    int ey3 = a.installscreen.export_y + a.installscreen.export_h / 2;
    install_screen_tap(ex3, ey3);
    assert(a.installscreen.export_attempts == 1 &&
           a.installscreen.export_unavailable == 1 &&
           a.installscreen.feedback == -1 &&
           f.ir_export_unavailable_seen);
    assert(jr_assembly407_install_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);

    reset_env();
    setup_backup_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.eventlog_enabled);
    assert(jr_assembly407_install_screen_open(&a) == 1);
    assert(!a.installscreen.snapshot.log_available &&
           a.installscreen.snapshot.event_count == 0 &&
           !strcmp(a.installscreen.snapshot.check_message,
                   "event log unavailable"));
    assert(jr_assembly407_shutdown(&a) == 0);

    /* Physical no-OEM volume-up + mute combo opens the screen without
     * changing gain/mute, and holding volume-down with it does not. */
    reset_env();
    setup_install_screen_ops();
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(a.installscreen_enabled && a.button_enabled &&
           a.volkeys_enabled);
    const struct jr_settings407_data *settings =
        jr_assembly407_settings(&a);
    assert(settings);
    unsigned gain = settings->output_gain;
    int muted = settings->output_muted;
    stage = jr_oem407_stage(&a.oem);
    rear = f.rear;
    rear_sets = f.rear_set_calls;
    f.button_raw = 0;
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_MUTE;
    assert(jr_assembly407_volume_keys_update(&a, 5000) == 1);
    assert(!jr_assembly407_install_screen_running(&a));
    assert(jr_assembly407_volume_keys_update(&a, 5029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 5060) == 1);
    assert(jr_assembly407_install_screen_running(&a) &&
           a.install_combo_suppress);
    settings = jr_assembly407_settings(&a);
    assert(settings->output_gain == gain &&
           settings->output_muted == muted);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(!jr_assembly407_status_screen_open(&a));
    f.volume_mask = 0;
    assert(jr_assembly407_volume_keys_update(&a, 5100) == 1);
    assert(!a.install_combo_suppress);
    assert(jr_assembly407_install_screen_close(&a) == 1);
    assert(!a.display.idle_inhibited);
    f.volume_mask = JR_VOLKEY407_UP | JR_VOLKEY407_DOWN |
        JR_VOLKEY407_MUTE;
    assert(jr_assembly407_volume_keys_update(&a, 8000) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8029) == 1);
    assert(jr_assembly407_volume_keys_update(&a, 8060) == 1);
    assert(!jr_assembly407_install_screen_running(&a));
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(!jr_assembly407_install_screen_open(NULL) &&
           jr_assembly407_install_screen_update(NULL) == -1 &&
           jr_assembly407_install_screen_close(NULL) == 0 &&
           !jr_assembly407_install_screen_running(NULL) &&
           jr_assembly407_install_screen_refresh(NULL) == 0);
    assert(!strcmp(jr_assembly407_install_screen_message(NULL),
                   "disabled"));
}

static void test_dashboard_monitor(void)
{
    struct jr_boot407_status st;
    memset(&st, 0, sizeof st);

    /* Periodic read-only probe of both ports: separate per-port counters and
     * event types, healthy/route error/pending/recovery transitions logged
     * once per state change, repeated identical probes add no duplicates. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    ops.backup_path = NULL;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    f.usb_hw.port0_route = NULL;
    f.usb_hw.port0_route_slot = usb_hw_route_slot;
    assert(a.dashboard_monitor_enabled);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        assert(jr_assembly407_port_monitor_state(&a, port) ==
               JR_ASSEMBLY407_DASHBOARD_DISABLED);
        assert(jr_assembly407_port_monitor_last_result(&a, port) == -1);
        assert(!strcmp(jr_assembly407_port_monitor_message(&a, port),
                       "waiting"));
        assert(a.port_monitor[port].probes == 0 &&
               a.port_monitor[port].transitions == 0 &&
               a.port_monitor[port].healthy == 0 &&
               a.port_monitor[port].route_errors == 0 &&
               a.port_monitor[port].pending == 0 &&
               a.port_monitor[port].generation_mismatches == 0);
    }
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_dashboard_last_result(&a) == -1);
    assert(!strcmp(jr_assembly407_dashboard_message(&a), "waiting"));
    assert(jr_assembly407_port_monitor_state(&a, 2) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_port_monitor_last_result(&a, 2) == -1);
    assert(!strcmp(jr_assembly407_port_monitor_message(&a, 2),
                   "disabled"));
    unsigned events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_dashboard_update(&a) == 1);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        struct jr_assembly407_port_monitor *m = &a.port_monitor[port];
        assert(m->probes == 1 && m->transitions == 1 && m->healthy == 1 &&
               m->route_errors == 0 && m->pending == 0 &&
               m->generation_mismatches == 0);
        assert(m->state == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
        assert(m->last_result == JR_R8_BOARD_PROBE_OK);
    }
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(jr_assembly407_dashboard_last_result(&a) ==
           JR_R8_BOARD_PROBE_OK);
    assert(!strcmp(jr_assembly407_port_monitor_message(&a, 0),
                   "slot0 route ok"));
    assert(!strcmp(jr_assembly407_port_monitor_message(&a, 1),
                   "slot route ok"));
    assert(!strcmp(jr_assembly407_dashboard_message(&a),
                   "slot0 route ok"));
    assert(f.usb_route_calls == 2 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(jr_assembly407_eventlog_count(&a) == events + 2);
    struct jr_eventlog407_record rows[JR_EVENTLOG407_MAX_RECORDS];
    int count = jr_assembly407_eventlog_snapshot(&a, rows,
                                                 JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 2 &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 2].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           rows[count - 2].repeat == 1 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           rows[count - 1].repeat == 1);

    int stage = jr_oem407_stage(&a.oem);
    int rear = f.rear;
    int rear_sets = f.rear_set_calls;
    f.display_now = 1500;
    assert(jr_assembly407_dashboard_update(&a) == 0);
    assert(a.port_monitor[0].probes == 1 && a.port_monitor[1].probes == 1 &&
           f.usb_route_calls == 2);
    f.display_now = 2000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].probes == 2 && a.port_monitor[1].probes == 2 &&
           a.port_monitor[0].healthy == 1 && a.port_monitor[1].healthy == 1 &&
           a.port_monitor[0].transitions == 1 &&
           a.port_monitor[1].transitions == 1 &&
           jr_assembly407_eventlog_count(&a) == events + 2);
    assert(f.usb_route_calls == 4);

    /* Dashboard route error leaves the front port healthy and logs only the
     * dashboard transition. */
    f.usb_route_fail_slot[0] = 1;
    f.display_now = 3000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].probes == 3 &&
           a.port_monitor[0].transitions == 2 &&
           a.port_monitor[0].route_errors == 1);
    assert(a.port_monitor[1].probes == 3 &&
           a.port_monitor[1].transitions == 1 &&
           a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].route_errors == 0);
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(jr_assembly407_port_monitor_state(&a, 0) ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(jr_assembly407_dashboard_last_result(&a) ==
           JR_R8_BOARD_PROBE_ROUTE_ERROR);
    assert(!strcmp(jr_assembly407_dashboard_message(&a), "route error"));
    assert(jr_assembly407_port_monitor_state(&a, 1) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(jr_assembly407_port_monitor_last_result(&a, 1) ==
           JR_R8_BOARD_PROBE_OK);
    assert(f.usb_route_calls == 6 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(!f.usb_board_dev.owned);
    assert(f.rear == rear && f.rear_set_calls == rear_sets &&
           jr_oem407_stage(&a.oem) == stage);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 3 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);

    /* Repeated identical state: probe count rises, no new event/counter. */
    f.display_now = 4000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].probes == 4 &&
           a.port_monitor[0].route_errors == 1 &&
           a.port_monitor[0].transitions == 2 &&
           a.port_monitor[1].probes == 4 &&
           a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].transitions == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 3);
    assert(f.usb_route_calls == 8);

    f.usb_route_fail_slot[0] = 0;
    f.display_now = 5000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[0].healthy == 2 &&
           a.port_monitor[0].transitions == 3 &&
           jr_assembly407_dashboard_last_result(&a) ==
               JR_R8_BOARD_PROBE_OK);
    assert(a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].transitions == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 4);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 4 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(f.usb_route_calls == 10);

    f.usb_route_pending_slot[0] = 1;
    f.display_now = 6000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_PENDING);
    assert(a.port_monitor[0].pending == 1 &&
           a.port_monitor[0].transitions == 4 &&
           jr_assembly407_dashboard_last_result(&a) ==
               JR_R8_BOARD_PROBE_ROUTE_PENDING);
    assert(!strcmp(jr_assembly407_dashboard_message(&a),
                   "route pending"));
    assert(a.port_monitor[1].healthy == 1 &&
           a.port_monitor[1].transitions == 1);
    assert(jr_assembly407_eventlog_count(&a) == events + 5);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 5 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_PENDING);
    assert(f.usb_route_calls == 12);

    f.usb_route_pending_slot[0] = 0;
    f.display_now = 7000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(a.port_monitor[0].healthy == 3 &&
           a.port_monitor[0].transitions == 5 &&
           jr_assembly407_dashboard_last_result(&a) ==
               JR_R8_BOARD_PROBE_OK);
    assert(jr_assembly407_eventlog_count(&a) == events + 6);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 6 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(f.usb_route_calls == 14);

    /* Front port route error and recovery use their own counters and event
     * type without touching the dashboard state. */
    f.usb_route_fail_slot[1] = 1;
    f.display_now = 8000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_port_monitor_state(&a, 1) ==
           JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(jr_assembly407_port_monitor_last_result(&a, 1) ==
           JR_R8_BOARD_PROBE_ROUTE_ERROR);
    assert(!strcmp(jr_assembly407_port_monitor_message(&a, 1),
                   "route error"));
    assert(a.port_monitor[1].probes == 8 &&
           a.port_monitor[1].route_errors == 1 &&
           a.port_monitor[1].transitions == 2);
    assert(a.port_monitor[0].healthy == 3 &&
           a.port_monitor[0].transitions == 5);
    assert(jr_assembly407_eventlog_count(&a) == events + 7);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 7 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR);
    assert(f.usb_route_calls == 16);

    f.display_now = 9000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[1].probes == 9 &&
           a.port_monitor[1].route_errors == 1 &&
           a.port_monitor[1].transitions == 2 &&
           a.port_monitor[0].probes == 9);
    assert(jr_assembly407_eventlog_count(&a) == events + 7);
    assert(f.usb_route_calls == 18);

    f.usb_route_fail_slot[1] = 0;
    f.display_now = 10000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(jr_assembly407_port_monitor_state(&a, 1) ==
           JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(jr_assembly407_port_monitor_last_result(&a, 1) ==
           JR_R8_BOARD_PROBE_OK);
    assert(a.port_monitor[1].healthy == 2 &&
           a.port_monitor[1].transitions == 3);
    assert(jr_assembly407_eventlog_count(&a) == events + 8);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 8 &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(f.usb_route_calls == 20);

    /* Generation mismatch is detected for both ports without changing USB
     * ownership or counters of a different kind. */
    int route_calls = f.usb_route_calls;
    f.usb_board_dev.owned = 1;
    f.usb_board_dev.slot = 0;
    f.usb_board_dev.generation = 12;
    f.display_now = 11000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        assert(jr_assembly407_port_monitor_state(&a, port) ==
               JR_ASSEMBLY407_DASHBOARD_MISMATCH);
        assert(jr_assembly407_port_monitor_last_result(&a, port) ==
               JR_R8_BOARD_PROBE_STALE_GENERATION);
        assert(!strcmp(jr_assembly407_port_monitor_message(&a, port),
                       "generation mismatch"));
        assert(a.port_monitor[port].generation_mismatches == 1);
    }
    assert(a.port_monitor[0].transitions == 6 &&
           a.port_monitor[1].transitions == 4);
    assert(f.usb_route_calls == route_calls && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(f.usb_board_dev.owned && f.usb_board_dev.generation == 12);
    assert(jr_assembly407_eventlog_count(&a) == events + 10);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 10 &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 2].code == JR_ASSEMBLY407_DASHBOARD_MISMATCH &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_MISMATCH);

    f.usb_board_dev.owned = 0;
    f.usb_board_dev.generation = 0;
    f.display_now = 12000;
    assert(jr_assembly407_dashboard_update(&a) == 1);
    assert(a.port_monitor[0].healthy == 4 &&
           a.port_monitor[0].transitions == 7 &&
           a.port_monitor[1].healthy == 3 &&
           a.port_monitor[1].transitions == 5);
    assert(jr_assembly407_eventlog_count(&a) == events + 12);
    count = jr_assembly407_eventlog_snapshot(&a, rows,
                                             JR_EVENTLOG407_MAX_RECORDS);
    assert(count == (int)events + 12 &&
           rows[count - 2].type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT &&
           rows[count - 2].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY &&
           rows[count - 1].type == JR_EVENTLOG407_EVENT_FRONT_PORT &&
           rows[count - 1].code == JR_ASSEMBLY407_DASHBOARD_HEALTHY);
    assert(!f.usb_board_dev.owned && f.usb_board_dev.generation == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);
    assert(jr_assembly407_dashboard_update(&a) == -1);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        assert(jr_assembly407_port_monitor_state(&a, port) ==
               JR_ASSEMBLY407_DASHBOARD_DISABLED);
        assert(jr_assembly407_port_monitor_last_result(&a, port) == -1);
        assert(!strcmp(jr_assembly407_port_monitor_message(&a, port),
                       "disabled"));
    }
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_dashboard_last_result(&a) == -1);
    assert(!strcmp(jr_assembly407_dashboard_message(&a), "disabled"));

    /* Interval zero: monitor stays disabled for both ports without probes or
     * events. */
    reset_env();
    setup_backup_screen_ops();
    setup_usb_board_ops(11);
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 0;
    f.display_now = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        assert(jr_assembly407_port_monitor_state(&a, port) ==
               JR_ASSEMBLY407_DASHBOARD_DISABLED);
        assert(jr_assembly407_port_monitor_last_result(&a, port) == -1);
        assert(!strcmp(jr_assembly407_port_monitor_message(&a, port),
                       "disabled"));
    }
    assert(jr_assembly407_dashboard_state(&a) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_dashboard_last_result(&a) == -1);
    assert(!strcmp(jr_assembly407_dashboard_message(&a), "disabled"));
    f.usb_route_calls = 0;
    f.usb_cfg_writes = 0;
    f.usb_pulls = 0;
    f.usb_drains = 0;
    f.usb_restores = 0;
    events = jr_assembly407_eventlog_count(&a);
    f.display_now = 9000;
    assert(jr_assembly407_dashboard_update(&a) == 0);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++)
        assert(a.port_monitor[port].probes == 0 &&
               a.port_monitor[port].transitions == 0);
    assert(jr_assembly407_eventlog_count(&a) == events);
    assert(f.usb_route_calls == 0 && f.usb_cfg_writes == 0 &&
           f.usb_pulls == 0 && f.usb_drains == 0 && f.usb_restores == 0);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    /* Missing platform clock: monitor stays disabled for both ports and
     * changes nothing. */
    reset_env();
    ops.eventlog_read = eventlog_read;
    ops.eventlog_write = eventlog_write;
    ops.dashboard_monitor_ms = 1000;
    assert(jr_assembly407_cold_start(&a, &ops, &client, &front, &st) == 0);
    assert(!a.dashboard_monitor_enabled);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++) {
        assert(jr_assembly407_port_monitor_state(&a, port) ==
               JR_ASSEMBLY407_DASHBOARD_DISABLED);
        assert(jr_assembly407_port_monitor_last_result(&a, port) == -1);
        assert(!strcmp(jr_assembly407_port_monitor_message(&a, port),
                       "disabled"));
    }
    events = jr_assembly407_eventlog_count(&a);
    assert(jr_assembly407_dashboard_update(&a) == 0);
    for (unsigned port = 0; port < JR_USBDIAGSCREEN407_PORTS; port++)
        assert(a.port_monitor[port].probes == 0 &&
               a.port_monitor[port].transitions == 0);
    assert(jr_assembly407_eventlog_count(&a) == events);
    assert(jr_assembly407_shutdown(&a) == 0);
    assert(jr_oem407_stage(&a.oem) == JR_OEM407_OEM);

    assert(jr_assembly407_dashboard_update(NULL) == -1);
    assert(jr_assembly407_dashboard_state(NULL) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_dashboard_last_result(NULL) == -1);
    assert(!strcmp(jr_assembly407_dashboard_message(NULL), "disabled"));
    assert(jr_assembly407_port_monitor_state(NULL, 0) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_port_monitor_state(NULL, 1) ==
           JR_ASSEMBLY407_DASHBOARD_DISABLED);
    assert(jr_assembly407_port_monitor_last_result(NULL, 1) == -1);
    assert(!strcmp(jr_assembly407_port_monitor_message(NULL, 1),
                   "disabled"));
}

int main(void)
{
    test_target_gate();
    test_prep_errors();
    test_boot_failure_and_retry();
    test_full_session();
    test_mic_failure_rollback();
    test_boot_only_shutdown();
    test_button_integration();
    test_audio_pop_suppression();
    test_settings_persistence();
    test_touch_calibration_screen();
    test_usb_settings_backup_restore();
    test_backup_previous_fallback();
    test_boot_restore_settings();
    test_thermal_safe_shutdown();
    test_thermal_auto_backup();
    test_auto_settings_backup();
    test_usb_guard_recovery();
    test_usb_guard_clean_detach();
    test_mic_processing_wiring();
    test_mic_highpass_wiring();
    test_mic_settings_persistence();
    test_output_settings_persistence();
    test_display_idle_sleep();
    test_video_stall_recovery();
    test_audio_stall_recovery();
    test_audio_route_handoff();
    test_oem_audio_retry();
    test_ambient_backlight();
    test_display_settings_persistence();
    test_volume_keys_persistence();
    test_identity_files();
    test_selftest_screen();
    test_selftest_dashboard_probe();
    test_selftest_headless_snapshot();
    test_selftest_backup_status();
    test_selftest_report_export();
    test_selftest_headless_export();
    test_diag_bundle_export();
    test_backup_screen();
    test_factory_reset();
    test_eventlog_screen();
    test_eventlog_screen_clear();
    test_eventlog_screen_shortcut();
    test_status_screen();
    test_status_screen_dashboard_card();
    test_status_screen_dashboard_monitor();
    test_status_screen_front_monitor();
    test_status_screen_transition_export();
    test_status_report_export();
    test_usbdiag_screen();
    test_usbdiag_report_export();
    test_displaytest_screen();
    test_displaytest_report_export();
    test_usbmonitor_screen();
    test_usbmonitor_report_export();
    test_usbmonitor_reset_counters();
    test_usbmonitor_flap_detection();
    test_usbtransition_screen();
    test_usbalerts_screen();
    test_usbtransition_report_export();
    test_usbtransition_clear();
    test_usbtransition_auto_export();
    test_usbtransitions_restore();
    test_install_check();
    test_install_record_and_status_card();
    test_install_report_export();
    test_install_screen_and_combo();
    test_dashboard_monitor();
    test_eventlog_integration();
    test_eventlog_backup_restore();
    test_eventlog_usb_export_restore();
    test_idle_watchdog();
    puts("PASS assembly407: production modules wired through cold-start, "
         "session lifecycle, OEM restore and clean shutdown");
    return 0;
}
