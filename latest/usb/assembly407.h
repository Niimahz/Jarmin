#ifndef JR_ASSEMBLY407_H
#define JR_ASSEMBLY407_H
#include <stddef.h>
#include <stdint.h>
#include "boot407.h"
#include "bridge407.h"
#include "display407.h"
#include "media407.h"
#include "oem407.h"
#include "net407.h"
#include "identity407.h"
#include "apple_auth407.h"
#include "button407.h"
#include "settings407.h"
#include "calibration407.h"
#include "backup407.h"
#include "thermal407.h"
#include "usbguard407.h"
#include "volkey407.h"
#include "selftest407.h"
#include "selftestreport407.h"
#include "eventlog407.h"
#include "idle407.h"
#include "autobackup407.h"
#include "backupscreen407.h"
#include "eventlogusb407.h"
#include "eventlogscreen407.h"
#include "statusscreen407.h"
#include "statusreport407.h"
#include "usbdiagscreen407.h"
#include "usbdiagreport407.h"
#include "displaytestscreen407.h"
#include "displaytestreport407.h"
#include "usbmonitorscreen407.h"
#include "usbmonitorreport407.h"
#include "usbtransitionscreen407.h"
#include "usbtransitionreport407.h"
#include "usbalertscreen407.h"
#include "diagbundle407.h"
#include "install407.h"
#include "installreport407.h"
#include "installrecoveryscreen407.h"
#include "target407.h"

struct jr_chain_health;

/* Production assembly of the receiver modules. The platform supplies the
 * physical phone stream, display/video/touch, PCM/microphone, network,
 * identity, Bluetooth/rear-camera and boot callbacks; this module wires the
 * production bridge/display/media/oem/net/identity modules together, runs
 * jr_boot407_cold_start with the published rhb_bridge_v2 table, and
 * coordinates session start/stop and OEM restore across them. */
enum jr_assembly407_error {
    JR_ASSEMBLY407_OK = 0,
    JR_ASSEMBLY407_ERR_INPUT = -1,
    JR_ASSEMBLY407_ERR_IDENTITY = -2,
    JR_ASSEMBLY407_ERR_NET = -3,
    JR_ASSEMBLY407_ERR_DISPLAY = -4,
    JR_ASSEMBLY407_ERR_MEDIA = -5,
    JR_ASSEMBLY407_ERR_OEM = -6,
    JR_ASSEMBLY407_ERR_BRIDGE = -7,
    JR_ASSEMBLY407_ERR_BUTTON = -8,
    JR_ASSEMBLY407_ERR_SETTINGS = -9,
    JR_ASSEMBLY407_ERR_CALIBRATION = -20,
    JR_ASSEMBLY407_ERR_BACKUP = -21,
    JR_ASSEMBLY407_ERR_THERMAL = -22,
    JR_ASSEMBLY407_ERR_USBGUARD = -23,
    JR_ASSEMBLY407_ERR_VOLKEY = -24,
    JR_ASSEMBLY407_ERR_SELFTEST = -25,
    JR_ASSEMBLY407_ERR_EVENTLOG = -26,
    JR_ASSEMBLY407_ERR_IDLE = -27,
    JR_ASSEMBLY407_ERR_BACKUP_SCREEN = -28,
    JR_ASSEMBLY407_ERR_EVENTLOG_USB = -29,
    JR_ASSEMBLY407_ERR_EVENTLOG_SCREEN = -30,
    JR_ASSEMBLY407_ERR_STATUS_SCREEN = -31,
    JR_ASSEMBLY407_ERR_TARGET = -32,
    JR_ASSEMBLY407_ERR_USBDIAG_SCREEN = -33,
    JR_ASSEMBLY407_ERR_DISPLAYTEST_SCREEN = -34,
    JR_ASSEMBLY407_ERR_USBMONITOR_SCREEN = -35,
    JR_ASSEMBLY407_ERR_USBTRANSITION_SCREEN = -36,
    JR_ASSEMBLY407_ERR_USBALERTS_SCREEN = -37
};

enum jr_assembly407_install_check_result {
    JR_ASSEMBLY407_INSTALL_CHECK_OK = 0,
    JR_ASSEMBLY407_INSTALL_CHECK_NOT_RUN = 1,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_INPUT = -1,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_USB = -2,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_PACKAGE = -3,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_VERSION = -4,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_CHECKSUM = -5,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_LAYOUT = -6,
    JR_ASSEMBLY407_INSTALL_CHECK_ERR_INCOMPLETE = -7
};

enum jr_assembly407_install_stage {
    JR_ASSEMBLY407_INSTALL_STAGE_NONE = 0,
    JR_ASSEMBLY407_INSTALL_STAGE_INIT = 1,
    JR_ASSEMBLY407_INSTALL_STAGE_LOAD_PACKAGE = 2,
    JR_ASSEMBLY407_INSTALL_STAGE_VALIDATE_STOCK = 3,
    JR_ASSEMBLY407_INSTALL_STAGE_INSTALL = 4,
    JR_ASSEMBLY407_INSTALL_STAGE_BOOT_SELECT = 5,
    JR_ASSEMBLY407_INSTALL_STAGE_CONFIRM = 6,
    JR_ASSEMBLY407_INSTALL_STAGE_RECOVER_STOCK = 7
};

enum jr_assembly407_install_action {
    JR_ASSEMBLY407_INSTALL_ACTION_INSTALL = 1,
    JR_ASSEMBLY407_INSTALL_ACTION_RESTORE_STOCK = 2
};

struct jr_assembly407_install_boot_info {
    int valid;
    uint32_t active_slot, state, boot_attempts, boot_limit;
    uint32_t garmin_version, radio_release;
};

enum jr_assembly407_boot_restore_state {
    JR_ASSEMBLY407_BOOT_RESTORE_NOT_NEEDED = 0,
    JR_ASSEMBLY407_BOOT_RESTORE_DISABLED = 1,
    JR_ASSEMBLY407_BOOT_RESTORE_APPLIED = 2,
    JR_ASSEMBLY407_BOOT_RESTORE_NOT_FOUND = 3,
    JR_ASSEMBLY407_BOOT_RESTORE_INVALID = 4,
    JR_ASSEMBLY407_BOOT_RESTORE_FAILED = 5
};

/* Headless self-test snapshot: the same ten rows, overall result, error count
 * and read-only dashboard probe result as the on-screen self-test, without
 * opening the LCD screen or requiring screen callbacks. */
struct jr_assembly407_selftest_snapshot {
    int row_status[JR_SELFTEST407_ROWS];
    char row_reason[JR_SELFTEST407_ROWS][JR_SELFTEST407_REASON_MAX];
    int overall_status;
    unsigned error_count;
    int dashboard_status;
    char dashboard_reason[JR_SELFTEST407_REASON_MAX];
    uint32_t checked_ms;
    int have_time;
};

enum jr_assembly407_dashboard_state {
    JR_ASSEMBLY407_DASHBOARD_DISABLED = 0,
    JR_ASSEMBLY407_DASHBOARD_HEALTHY = JR_EVENTLOG407_DASHBOARD_HEALTHY,
    JR_ASSEMBLY407_DASHBOARD_PENDING = JR_EVENTLOG407_DASHBOARD_PENDING,
    JR_ASSEMBLY407_DASHBOARD_ROUTE_ERROR =
        JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR,
    JR_ASSEMBLY407_DASHBOARD_MISMATCH =
        JR_EVENTLOG407_DASHBOARD_MISMATCH,
    JR_ASSEMBLY407_DASHBOARD_NOT_READY =
        JR_EVENTLOG407_DASHBOARD_NOT_READY,
    JR_ASSEMBLY407_DASHBOARD_IO_ERROR =
        JR_EVENTLOG407_DASHBOARD_IO_ERROR,
    JR_ASSEMBLY407_DASHBOARD_UNAVAILABLE =
        JR_EVENTLOG407_DASHBOARD_UNAVAILABLE
};

/* Per-port periodic monitor state and counters (port 0 dashboard, port 1
 * front). Each port keeps its own last state/result and transition counters
 * so repeated identical probes add no duplicate event records. */
struct jr_assembly407_port_monitor {
    int state;
    int last_result;
    int have_sample;
    uint32_t last_ms;
    unsigned probes, transitions;
    unsigned healthy, pending, route_errors;
    unsigned generation_mismatches, not_ready;
    unsigned io_errors, unavailable;
    int flapping;
    unsigned flap_count;
    uint32_t flap_window_start_ms, flap_last_ms;
    /* Last automatic transition-history export triggered by this port. */
    int export_valid;
    uint32_t export_ms;
    int export_result, export_trigger;
    char reason[JR_SELFTEST407_REASON_MAX];
};

/* Short suppression window between automatic transition-history exports
 * triggered by route/IO errors or flapping warnings. */
enum { JR_ASSEMBLY407_AUTO_TRANSITION_EXPORT_MS = 10000 };

/* Trigger reason recorded with the last automatic transition-history export. */
enum jr_assembly407_auto_transition_export_trigger {
    JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_NONE = 0,
    JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_ROUTE_ERROR,
    JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_IO_ERROR,
    JR_ASSEMBLY407_AUTO_EXPORT_TRIGGER_FLAP_WARNING
};

struct jr_assembly407_ops {
    void *ctx;
    const char *state_dir;
    int width, height, fps;
    /* Target release/profile pair checked before any hardware stage. Only
     * 50.00.07 with Garmin 4.07 is accepted. */
    struct jr_target407 target;
    /* Physical phone stream. */
    int (*open_phone)(void *, unsigned, int, struct rhb_phone *,
                      struct jr_device_stream *);
    void (*close_phone)(void *);
    int (*preflight)(void *);
    /* Base audio/control and state callbacks forwarded by the bridge. */
    int (*audio_config)(void *, int, int, int);
    void (*audio_frame)(void *, const uint8_t *, size_t, uint32_t);
    void (*audio_reset)(void *);
    void (*state)(void *, unsigned, const char *);
    /* Display, H.264 and touch platform callbacks. When display_override is
     * set, it replaces the raw display callbacks below (used by a hardware
     * backend such as display_backend407). */
    int (*display_allowed)(void *);
    void (*display_restore)(void *);
    int (*decode)(void *, const uint8_t *, size_t, unsigned, unsigned,
                  const uint8_t **, unsigned *, unsigned *);
    int (*present_rgb565)(void *, const uint8_t *, unsigned, unsigned);
    int (*touch_read)(void *, uint16_t *, uint16_t *, int *);
    const struct jr_display407_ops *display_override;
    uint16_t touch_x_min, touch_x_max;
    uint16_t touch_y_min, touch_y_max;
    int swap_xy, invert_x, invert_y;
    void (*video_reset)(void *);
    void (*video_flush)(void *);
    uint8_t *au_scratch;
    size_t au_scratch_size;
    /* Optional LCD backlight and idle sleep callbacks. */
    int (*backlight)(void *, unsigned level);
    uint32_t (*display_time_ms)(void *);
    unsigned backlight_normal, backlight_dim;
    uint32_t idle_dim_ms, idle_off_ms;
    int (*ambient_read)(void *, unsigned *level);
    unsigned ambient_min, ambient_max;
    /* Optional video frame stall watchdog using display_time_ms. */
    uint32_t video_stall_ms;
    unsigned video_recovery_limit;
    /* PCM output and microphone platform callbacks. When media_override is
     * set it replaces the raw media callbacks below (used by a hardware
     * backend such as audio_backend407). */
    int (*pcm_open)(void *, int, int, int);
    int (*pcm_write)(void *, const uint8_t *, size_t, uint32_t);
    void (*pcm_close)(void *);
    int (*mic_open)(void *, int, int, int);
    int (*mic_read)(void *, uint8_t *, size_t, size_t *);
    void (*mic_close)(void *);
    int (*mic_config)(void *, struct jr_media407_mic_config *);
    int (*pcm_control)(void *, int muted, unsigned gain);
    unsigned pcm_initial_gain;
    int pcm_big_endian;
    uint8_t *pcm_scratch;
    size_t pcm_scratch_size;
    const struct jr_media407_ops *media_override;
    /* Optional PCM output stall watchdog using audio_time_ms. */
    uint32_t (*audio_time_ms)(void *);
    uint32_t audio_stall_ms;
    unsigned audio_recovery_limit;
    int mic_rate, mic_channels;
    uint32_t mic_timestamp;
    /* Network and identity platform callbacks. */
    struct jr_net407_backend net;
    const uint8_t *certificate;
    size_t certificate_length;
    jr_identity407_signer signer;
    void *signer_ctx;
    /* Optional manual-file Apple identity provider. When identity_files is
     * set, the provider's certificate and signing-key files replace the raw
     * certificate/signer fields above. Paths are passed to the file callback
     * as configured; default provider paths apply when either path is NULL. */
    const struct jr_apple_auth407_ops *identity_files;
    const char *identity_certificate_path;
    const char *identity_key_path;
    /* Factory Bluetooth and rear-camera platform callbacks. */
    int (*bluetooth_get)(void *, struct jr_oem407_bluetooth *);
    int (*bluetooth_set)(void *, const struct jr_oem407_bluetooth *);
    int (*rear_camera_get)(void *, int *);
    int (*rear_camera_set)(void *, int);
    int (*audio_route_oem)(void *);
    /* When set, replaces the raw factory BT/rear-camera/audio-route
     * callbacks above (used by audio_backend407). */
    const struct jr_oem407_ops *oem_override;
    /* Optional timed retry of the OEM audio route after a failed handoff. */
    uint32_t (*oem_time_ms)(void *);
    uint32_t oem_retry_ms;
    unsigned oem_retry_limit;
    /* Optional physical OEM/rear-camera key input. */
    int (*button_read)(void *);
    uint32_t button_debounce_ms, button_long_ms;
    /* Optional physical volume/mute keys. */
    int (*volume_keys_read)(void *);
    uint32_t volume_debounce_ms;
    unsigned volume_step, volume_min_gain, volume_max_gain;
    /* Optional persistent device settings storage callbacks. */
    int (*settings_read)(void *, uint8_t *, size_t cap, size_t *length);
    int (*settings_write)(void *, const uint8_t *, size_t length);
    /* Optional LCD drawing callbacks for the touch calibration screen. */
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
    /* Optional USB file callbacks for settings backup/restore. */
    int (*backup_open_write)(void *, const char *path);
    int (*backup_write)(void *, const uint8_t *data, size_t length);
    void (*backup_close_write)(void *);
    int (*backup_open_read)(void *, const char *path, size_t *size);
    int (*backup_read)(void *, uint8_t *buffer, size_t cap, size_t *length);
    void (*backup_close_read)(void *);
    /* Optional path for automatic settings backup after valid saved changes
     * and before thermal shutdown. Without backup callbacks or a non-empty
     * path nothing is written automatically. */
    const char *backup_path;
    /* Optional clock and delay for automatic settings backup. When no clock
     * callback is configured the pending backup flushes on the next periodic
     * update. A zero delay uses JR_AUTOBACKUP407_DEFAULT_DELAY_MS. */
    uint32_t (*backup_time_ms)(void *);
    uint32_t backup_delay_ms;
    /* Optional timeout and key-combo hold for the Settings Backup screen. A
     * zero timeout uses JR_BACKUPSCREEN407_DEFAULT_TIMEOUT_MS when a screen
     * clock is available; a zero combo hold derives a short debounce. */
    uint32_t backup_screen_timeout_ms;
    uint32_t backup_combo_ms;
    /* Optional timeout for the Event Log screen. A zero timeout uses
     * JR_EVENTLOGSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t eventlog_screen_timeout_ms;
    /* Optional timeout for the Device Status screen. A zero timeout uses
     * JR_STATUSSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t status_screen_timeout_ms;
    /* Optional timeout for the USB Port Diagnostics screen. A zero timeout
     * uses JR_USBDIAGSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t usbdiag_screen_timeout_ms;
    /* Optional timeout for the Display & Touch Test screen. A zero timeout
     * uses JR_DISPLAYTESTSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t displaytest_screen_timeout_ms;
    /* Optional timeout for the USB Port Monitor screen. A zero timeout uses
     * JR_USBMONITORSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t usbmonitor_screen_timeout_ms;
    /* Optional timeout for the USB Port Transitions screen. A zero timeout
     * uses JR_USBTRANSITIONSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock
     * is available. */
    uint32_t usbtransitions_screen_timeout_ms;
    /* Optional timeout for the USB Port Alerts screen. A zero timeout uses
     * JR_USBALERTSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock is
     * available. */
    uint32_t usalerts_screen_timeout_ms;
    /* Optional timeout for the Install & Recovery screen. A zero timeout
     * uses JR_INSTALLRECOVERYSCREEN407_DEFAULT_TIMEOUT_MS when a screen clock
     * is available. */
    uint32_t install_screen_timeout_ms;
    /* Optional provider hooks for the Install & Recovery screen: report the
     * current boot record state/attempts and run install or restore-stock
     * actions. Missing callbacks show explicit unavailable messages. */
    int (*install_boot_info)(void *,
                             struct jr_assembly407_install_boot_info *);
    int (*install_action)(void *, int action);
    /* Optional thermal monitoring and safe-shutdown callbacks. */
    int (*thermal_read)(void *, int32_t *millic);
    uint32_t (*thermal_time_ms)(void *);
    void (*thermal_shutdown)(void *);
    int32_t thermal_warning_mc, thermal_critical_mc, thermal_hysteresis_mc;
    unsigned thermal_confirm_samples;
    uint32_t thermal_interval_ms;
    /* Optional USB link guard callbacks and R8 board identity. */
    uint32_t (*usb_time_ms)(void *);
    int (*usb_count)(void *, unsigned *count);
    int (*usb_ready)(void *);
    struct jr_r8_board_device *usb_board;
    unsigned usb_slot;
    uint32_t usb_generation;
    uint32_t usb_stall_ms, usb_retry_ms;
    unsigned usb_error_limit, usb_max_resets;
    /* Optional periodic read-only dashboard port monitor interval in ms.
     * Zero or a missing platform clock keeps the monitor disabled. */
    uint32_t dashboard_monitor_ms;
    /* Optional USB port flap detector: a port that switches between healthy
     * and an error state at least port_monitor_flap_count times within
     * port_monitor_flap_ms is flagged as flapping. Zero in either field
     * disables detection. */
    uint32_t port_monitor_flap_ms;
    unsigned port_monitor_flap_count;
    /* 4.07 boot interface (tasks, allocator, boot tables, gate, entropy). */
    struct jr_boot407_interface boot;
    /* Optional chain-health report provider and self-test key combo hold
     * time. When the screen, OEM key and volume keys are configured, a zero
     * hold time uses a short default derived from the key debounce; set a
     * nonzero time to choose the hold duration. The screen is also available
     * through jr_assembly407_selftest_open. */
    const struct jr_chain_health *(*chain_health)(void *);
    uint32_t selftest_combo_ms;
    /* Optional persistent rotating event-log storage callbacks and bounds. */
    int (*eventlog_read)(void *, uint8_t *, size_t cap, size_t *length);
    int (*eventlog_write)(void *, const uint8_t *, size_t length);
    uint32_t (*eventlog_time_ms)(void *);
    unsigned eventlog_max_records;
    uint32_t eventlog_dedup_ms;
    /* Optional idle watchdog. Without a platform clock callback (or with
     * zero timeout/limit) it stays disabled and behavior is unchanged. */
    uint32_t (*idle_time_ms)(void *);
    uint32_t idle_timeout_ms, idle_retry_ms;
    unsigned idle_recovery_limit;
    int (*idle_return_stock)(void *);
};

struct jr_assembly407 {
    const struct jr_assembly407_ops *ops;
    int active, booted, button_enabled, settings_enabled, calibration_enabled;
    int backup_enabled, thermal_enabled, usbguard_enabled, volkeys_enabled;
    int autobackup_enabled;
    int backupscreen_enabled;
    int backup_combo_active, backup_combo_suppress;
    uint32_t backup_combo_since_ms;
    int eventlog_combo_active, eventlog_combo_suppress;
    uint32_t eventlog_combo_since_ms;
    int usbdiag_combo_active, usbdiag_combo_suppress;
    uint32_t usbdiag_combo_since_ms;
    int displaytest_combo_active, displaytest_combo_suppress;
    uint32_t displaytest_combo_since_ms;
    int usbmonitor_combo_active, usbmonitor_combo_suppress;
    uint32_t usbmonitor_combo_since_ms;
    int usbtransition_combo_active, usbtransition_combo_suppress;
    uint32_t usbtransition_combo_since_ms;
    int backup_last_attempted, backup_last_result;
    int backup_last_have_time;
    uint32_t backup_last_ms;
    char selftest_backup_reason[JR_SELFTEST407_REASON_MAX];
    char selftest_boot_reason[JR_SELFTEST407_REASON_MAX];
    int boot_restore_state, boot_restore_result;
    struct jr_target407 target;
    int target_checked, target_result;
    char target_reason[JR_SELFTEST407_REASON_MAX];
    int selftest_enabled;
    int eventlog_enabled;
    int eventlogusb_enabled;
    int eventlogscreen_enabled;
    int statusscreen_enabled;
    int usbdiagscreen_enabled;
    int displaytestscreen_enabled;
    int usbmonitorscreen_enabled;
    int usbtransitionscreen_enabled;
    int usalertscreen_enabled;
    int usalerts_combo_active, usalerts_combo_suppress;
    uint32_t usalerts_combo_since_ms;
    int statusreport_enabled;
    int selftestreport_enabled;
    int usbdiagreport_enabled;
    int displaytestreport_enabled;
    int usbmonitorreport_enabled;
    int usbtransitionreport_enabled;
    int diagbundle_enabled;
    int selftest_last_valid;
    struct jr_assembly407_selftest_snapshot selftest_last;
    int dashboard_monitor_enabled;
    int dashboard_have_sample;
    uint32_t dashboard_last_ms;
    int transition_auto_export_valid;
    uint32_t transition_auto_export_ms;
    int transition_auto_result;
    int transition_auto_trigger;
    unsigned transition_auto_exports, transition_auto_errors;
    unsigned transition_auto_suppressed;
    int transition_restore_result;
    int install_check_result;
    int install_check_have_time;
    uint32_t install_check_ms;
    int install_package_valid;
    int install_header_parsed;
    uint32_t install_package_garmin, install_package_radio;
    uint32_t install_package_crc32, install_package_size;
    int install_op_valid, install_op_stage, install_op_result;
    int install_op_have_time;
    uint32_t install_op_ms;
    char install_op_message[JR_INSTALLRECOVERYSCREEN407_MESSAGE_MAX];
    int installreport_enabled;
    int installscreen_enabled;
    int install_combo_active, install_combo_suppress;
    uint32_t install_combo_since_ms;
    struct jr_assembly407_port_monitor
        port_monitor[JR_USBDIAGSCREEN407_PORTS];
    int idle_enabled;
    int eventlog_health_valid;
    int eventlog_route, eventlog_auth_state, eventlog_authenticated;
    int eventlog_pnd_errors, eventlog_pnd_last_code;
    int eventlog_startup_result;
    int settings_event_valid, settings_event_code;
    unsigned settings_event_type;
    int shutdown_backup_done;
    int button_raw_cache, volume_raw_cache;
    int combo_active, combo_suppress;
    uint32_t combo_since_ms;
    unsigned usb_phone_address, usb_phone_config;
    struct jr_bridge407 bridge;
    struct jr_display407 display;
    struct jr_media407 media;
    struct jr_oem407 oem;
    struct jr_net407 net;
    struct jr_identity407 identity;
    struct jr_apple_auth407 apple_auth;
    struct jr_apple_auth407 identity_probe;
    int identity_file_mode;
    int apple_auth_enabled;
    int identity_loaded;
    int identity_error;
    struct jr_button407 button;
    struct jr_settings407 settings;
    struct jr_calibration407 calibration;
    struct jr_backup407 backup;
    struct jr_thermal407 thermal;
    struct jr_usbguard407 usbguard;
    struct jr_volkey407 volkeys;
    struct jr_selftest407 selftest;
    struct jr_eventlog407 eventlog;
    struct jr_eventlogusb407 eventlogusb;
    struct jr_eventlogscreen407 eventlogscreen;
    struct jr_statusscreen407 statusscreen;
    struct jr_usbdiag407 usbdiagscreen;
    struct jr_displaytest407 displaytestscreen;
    struct jr_usbmonitorscreen407 usbmonitorscreen;
    struct jr_usbtransitionscreen407 usbtransitionscreen;
    struct jr_usbalertscreen407 usalertscreen;
    struct jr_statusreport407 statusreport;
    struct jr_selftestreport407 selftestreport;
    struct jr_usbdiagreport407 usbdiagreport;
    struct jr_displaytestreport407 displaytestreport;
    struct jr_usbmonitorreport407 usbmonitorreport;
    struct jr_usbtransitionreport407 usbtransitionreport;
    struct jr_diagbundle407 diagbundle;
    struct jr_installreport407 installreport;
    struct jr_installrecoveryscreen407 installscreen;
    struct jr_idle407 idle;
    struct jr_autobackup407 autobackup;
    struct jr_backupscreen407 backupscreen;
    struct jr_boot407_device boot_device;
    struct jr_bridge407_ops bridge_ops;
    struct jr_display407_ops display_ops;
    struct jr_media407_ops media_ops;
    struct jr_oem407_ops oem_ops;
    struct jr_button407_ops button_ops;
    struct jr_settings407_ops settings_ops;
    struct jr_calibration407_ops calibration_ops;
    struct jr_backup407_ops backup_ops;
    struct jr_thermal407_ops thermal_ops;
    struct jr_usbguard407_ops usbguard_ops;
    struct jr_volkey407_ops volkeys_ops;
    struct jr_selftest407_ops selftest_ops;
    struct jr_eventlog407_ops eventlog_ops;
    struct jr_eventlogusb407_ops eventlogusb_ops;
    struct jr_eventlogscreen407_ops eventlogscreen_ops;
    struct jr_statusscreen407_ops statusscreen_ops;
    struct jr_usbdiag407_ops usbdiagscreen_ops;
    struct jr_displaytest407_ops displaytestscreen_ops;
    struct jr_usbmonitorscreen407_ops usbmonitorscreen_ops;
    struct jr_usbtransitionscreen407_ops usbtransitionscreen_ops;
    struct jr_usbalertscreen407_ops usalertscreen_ops;
    struct jr_statusreport407_ops statusreport_ops;
    struct jr_selftestreport407_ops selftestreport_ops;
    struct jr_usbdiagreport407_ops usbdiagreport_ops;
    struct jr_displaytestreport407_ops displaytestreport_ops;
    struct jr_usbmonitorreport407_ops usbmonitorreport_ops;
    struct jr_usbtransitionreport407_ops usbtransitionreport_ops;
    struct jr_diagbundle407_ops diagbundle_ops;
    struct jr_installreport407_ops installreport_ops;
    struct jr_installrecoveryscreen407_ops installscreen_ops;
    struct jr_idle407_ops idle_ops;
    struct jr_autobackup407_ops autobackup_ops;
    struct jr_backupscreen407_ops backupscreen_ops;
    struct jr_boot407_interface boot_interface;
};

/* Validate the target release/profile before hardware stages. Stores the
 * result for boot/self-test status; returns 0 or JR_ASSEMBLY407_ERR_TARGET. */
int jr_assembly407_target_check(struct jr_assembly407 *,
                                const struct jr_target407 *);
int jr_assembly407_target_result(const struct jr_assembly407 *);
const char *jr_assembly407_target_status(const struct jr_assembly407 *);
/* Prepare every production module, publish the bridge table into the boot
 * runtime and run jr_boot407_cold_start. Returns 0 when ready, one of
 * jr_assembly407_error for a module preparation failure (status stage_name
 * identifies the section), or the boot407 result (-10..-19). */
int jr_assembly407_cold_start(struct jr_assembly407 *,
                              const struct jr_assembly407_ops *,
                              struct jr_front_client *,
                              const struct jr_front_config *,
                              struct jr_boot407_status *);
/* Stop the active session and close bridge/USB, media/microphone, display,
 * OEM state (Bluetooth/rear camera/display) and network handles. Idempotent. */
int jr_assembly407_shutdown(struct jr_assembly407 *);
const struct rhb_bridge_v1 *jr_assembly407_bridge(const struct jr_assembly407 *);
int jr_assembly407_booted(const struct jr_assembly407 *);
/* Apple identity status. Missing or invalid identity files configure an
 * OEM-functional boot with no authorized identity instead of failing
 * assembly-identity; raw certificate/signer mode keeps its strict contract.
 * Returns 1 only when a valid identity is active, and the last load error
 * (JR_APPLE_AUTH407_OK or negative) in identity_error(). */
int jr_assembly407_identity_loaded(const struct jr_assembly407 *);
int jr_assembly407_identity_error(const struct jr_assembly407 *);
struct jr_assembly407_identity_diagnostic {
    int configured;
    int loaded;
    int error;
    int protocol_major;
    size_t certificate_length;
};
/* Read-only probe of the configured manual Apple identity files. Re-reads and
 * validates them through identity_files without changing the active identity,
 * starting CarPlay, touching USB/display/OEM state or logging. Returns 1 when
 * a probe ran, 0 when identity_files is not configured or input is invalid. */
int jr_assembly407_identity_probe(struct jr_assembly407 *,
                                  struct jr_assembly407_identity_diagnostic *);
int jr_assembly407_mic_read(struct jr_assembly407 *, int16_t *, size_t,
                            size_t *, uint32_t *);
int jr_assembly407_button_update(struct jr_assembly407 *, uint32_t now_ms);
int jr_assembly407_button_poll(struct jr_assembly407 *,
                               struct jr_button407_event *, unsigned count);
int jr_assembly407_set_touch_settings(struct jr_assembly407 *, uint16_t x_min,
                                      uint16_t x_max, uint16_t y_min,
                                      uint16_t y_max, int swap_xy,
                                      int invert_x, int invert_y);
int jr_assembly407_set_audio_settings(struct jr_assembly407 *, int big_endian,
                                      unsigned rate, unsigned channels);
int jr_assembly407_set_audio_output(struct jr_assembly407 *, unsigned gain,
                                    int muted);
int jr_assembly407_set_mic_config(struct jr_assembly407 *,
                                  const struct jr_media407_mic_config *);
int jr_assembly407_set_display_settings(struct jr_assembly407 *,
                                        unsigned backlight_normal,
                                        unsigned backlight_dim,
                                        uint32_t idle_dim_ms,
                                        uint32_t idle_off_ms,
                                        unsigned ambient_min,
                                        unsigned ambient_max);
const struct jr_settings407_data *jr_assembly407_settings(
    const struct jr_assembly407 *);
int jr_assembly407_touch_calibration_start(struct jr_assembly407 *,
                                           uint32_t now_ms);
int jr_assembly407_touch_calibration_update(struct jr_assembly407 *,
                                            uint32_t now_ms);
int jr_assembly407_touch_calibration_running(const struct jr_assembly407 *);
int jr_assembly407_touch_calibration_state(const struct jr_assembly407 *);
int jr_assembly407_touch_calibration_result(const struct jr_assembly407 *);
int jr_assembly407_backup_update(struct jr_assembly407 *);
int jr_assembly407_backup_settings(struct jr_assembly407 *, const char *path);
int jr_assembly407_restore_settings(struct jr_assembly407 *, const char *path);
int jr_assembly407_reset_settings(struct jr_assembly407 *);
int jr_assembly407_backup_result(const struct jr_assembly407 *);
const char *jr_assembly407_backup_message(const struct jr_assembly407 *);
int jr_assembly407_boot_restore_state(const struct jr_assembly407 *);
const char *jr_assembly407_boot_restore_message(const struct jr_assembly407 *);
int jr_assembly407_thermal_update(struct jr_assembly407 *);
int jr_assembly407_thermal_state(const struct jr_assembly407 *);
int jr_assembly407_thermal_fault(const struct jr_assembly407 *);
int jr_assembly407_usb_guard_update(struct jr_assembly407 *);
int jr_assembly407_usb_guard_count(struct jr_assembly407 *, unsigned *count);
int jr_assembly407_usb_guard_state(const struct jr_assembly407 *);
/* Periodic read-only USB port monitor (slot 0 dashboard and slot 1 front).
 * Uses the platform clock and probes both ports only when the configured
 * interval has elapsed. Returns 1 when probes were performed, 0 while
 * disabled/not due, -1 on invalid input or inactive assembly. Each port keeps
 * separate counters and logs transitions once per state change without
 * repeated identical records. The dashboard API addresses port 0. */
int jr_assembly407_dashboard_update(struct jr_assembly407 *);
/* Zero the probe/transition/error counters of both monitored ports while
 * keeping the last state/result and last check time so the next periodic
 * probe counts from scratch. Returns 1 when reset, 0 when inactive or the
 * monitor is unavailable; the result is recorded in the event log. */
int jr_assembly407_port_monitor_reset(struct jr_assembly407 *);
int jr_assembly407_dashboard_state(const struct jr_assembly407 *);
int jr_assembly407_dashboard_last_result(const struct jr_assembly407 *);
const char *jr_assembly407_dashboard_message(const struct jr_assembly407 *);
/* Per-port status: port 0 dashboard, port 1 front. Invalid input, inactive
 * assembly or an unknown port reports DISABLED/-1/"disabled". */
int jr_assembly407_port_monitor_state(const struct jr_assembly407 *,
                                      unsigned port);
int jr_assembly407_port_monitor_last_result(const struct jr_assembly407 *,
                                            unsigned port);
const char *jr_assembly407_port_monitor_message(
    const struct jr_assembly407 *, unsigned port);
/* Flapping status: 1 while the port is flagged for repeated healthy/error
 * switches, the switch count in the current window and the time of the last
 * counted switch. Invalid input/inactive assembly reports 0. */
int jr_assembly407_port_monitor_flapping(const struct jr_assembly407 *,
                                         unsigned port);
unsigned jr_assembly407_port_monitor_flap_count(
    const struct jr_assembly407 *, unsigned port);
uint32_t jr_assembly407_port_monitor_flap_last_ms(
    const struct jr_assembly407 *, unsigned port);
int jr_assembly407_display_idle_update(struct jr_assembly407 *);
int jr_assembly407_display_idle_state(const struct jr_assembly407 *);
int jr_assembly407_video_stall_update(struct jr_assembly407 *);
int jr_assembly407_audio_stall_update(struct jr_assembly407 *);
int jr_assembly407_set_ambient_range(struct jr_assembly407 *, unsigned min,
                                     unsigned max);
int jr_assembly407_volume_keys_update(struct jr_assembly407 *,
                                      uint32_t now_ms);
int jr_assembly407_oem_audio_retry_update(struct jr_assembly407 *);
int jr_assembly407_selftest_open(struct jr_assembly407 *);
int jr_assembly407_selftest_close(struct jr_assembly407 *);
int jr_assembly407_selftest_update(struct jr_assembly407 *);
int jr_assembly407_selftest_running(const struct jr_assembly407 *);
/* Collect the self-test snapshot without opening the LCD screen. Uses the
 * same row reasons and read-only dashboard probe as the on-screen self-test;
 * missing sections report their unavailable messages. Returns 1 when
 * collected (active assembly), 0 on invalid input/inactive and fills the
 * snapshot with unavailable rows. The last result is kept for status/report
 * queries. */
int jr_assembly407_selftest_snapshot(
    struct jr_assembly407 *, struct jr_assembly407_selftest_snapshot *);
const struct jr_assembly407_selftest_snapshot *
jr_assembly407_selftest_last(const struct jr_assembly407 *);
/* Export a freshly collected headless self-test snapshot (ten rows, overall,
 * error count and dashboard probe result) as a versioned CRC32 package next
 * to backup_path through the existing USB file callbacks. Works without screen
 * callbacks and does not change OEM state. Returns 1 when written, 0 on USB
 * file error, -1 when inactive or the path/file callbacks are unavailable. */
int jr_assembly407_selftest_export(struct jr_assembly407 *);
int jr_assembly407_selftest_export_result(const struct jr_assembly407 *);
/* Clear status message: "disabled", "usb not configured", "ok",
 * "invalid-input" or "usb-file-error". */
const char *jr_assembly407_selftest_export_message(
    const struct jr_assembly407 *);
/* Export the complete diagnostic bundle (device status report, headless
 * self-test snapshot, both-port USB diagnostics report, USB port transition
 * history with the ALL filter and event log snapshot)
 * as one versioned CRC32 package next to backup_path through the existing USB
 * file callbacks. Returns 1 when written, 0 on USB file error, -1 when
 * inactive, the path/file callbacks are unavailable or a section is missing.
 * Never changes the USB role or OEM state. */
int jr_assembly407_diag_export(struct jr_assembly407 *);
int jr_assembly407_diag_export_result(const struct jr_assembly407 *);
/* Clear status message: "disabled", "usb not configured", "ok",
 * "invalid-input", "missing-section", "usb-file-error" or another specific
 * bundle result name. */
const char *jr_assembly407_diag_export_message(
    const struct jr_assembly407 *);
int jr_assembly407_backup_screen_open(struct jr_assembly407 *);
int jr_assembly407_backup_screen_close(struct jr_assembly407 *);
int jr_assembly407_backup_screen_update(struct jr_assembly407 *);
int jr_assembly407_backup_screen_running(const struct jr_assembly407 *);
int jr_assembly407_eventlog_screen_open(struct jr_assembly407 *);
int jr_assembly407_eventlog_screen_close(struct jr_assembly407 *);
int jr_assembly407_eventlog_screen_update(struct jr_assembly407 *);
int jr_assembly407_eventlog_screen_running(const struct jr_assembly407 *);
int jr_assembly407_status_screen_open(struct jr_assembly407 *);
int jr_assembly407_status_screen_close(struct jr_assembly407 *);
int jr_assembly407_status_screen_update(struct jr_assembly407 *);
int jr_assembly407_status_screen_running(const struct jr_assembly407 *);
int jr_assembly407_usbdiag_screen_open(struct jr_assembly407 *);
int jr_assembly407_usbdiag_screen_close(struct jr_assembly407 *);
int jr_assembly407_usbdiag_screen_update(struct jr_assembly407 *);
int jr_assembly407_usbdiag_screen_running(const struct jr_assembly407 *);
int jr_assembly407_displaytest_screen_open(struct jr_assembly407 *);
int jr_assembly407_displaytest_screen_close(struct jr_assembly407 *);
int jr_assembly407_displaytest_screen_update(struct jr_assembly407 *);
int jr_assembly407_displaytest_screen_running(const struct jr_assembly407 *);
/* Screen availability message: "disabled" when inactive, "display
 * unavailable" when the screen callbacks are missing, "touch callback missing"
 * when enabled without a touch callback, otherwise "ready". */
const char *jr_assembly407_displaytest_message(const struct jr_assembly407 *);
int jr_assembly407_usbmonitor_screen_open(struct jr_assembly407 *);
int jr_assembly407_usbmonitor_screen_close(struct jr_assembly407 *);
int jr_assembly407_usbmonitor_screen_update(struct jr_assembly407 *);
int jr_assembly407_usbmonitor_screen_running(const struct jr_assembly407 *);
/* Screen availability message: "disabled" when inactive, "display
 * unavailable" when the screen callbacks are missing, "touch callback missing"
 * when enabled without a touch callback, otherwise "ready". */
const char *jr_assembly407_usbmonitor_message(const struct jr_assembly407 *);
int jr_assembly407_usbtransitions_screen_open(struct jr_assembly407 *);
int jr_assembly407_usbtransitions_screen_close(struct jr_assembly407 *);
int jr_assembly407_usbtransitions_screen_update(struct jr_assembly407 *);
int jr_assembly407_usbtransitions_screen_running(
    const struct jr_assembly407 *);
/* Screen availability message: "disabled" when inactive, "display
 * unavailable" when the screen callbacks are missing, "touch callback missing"
 * when enabled without a touch callback, otherwise "ready". */
const char *jr_assembly407_usbtransitions_message(
    const struct jr_assembly407 *);
/* Production USB Port Alerts screen: recent route/IO errors and flap warnings
 * of both monitored ports, the last monitor result and the last automatic
 * transition-history export of each port, a touch REFRESH and OEM/timeout exit.
 * It never changes the USB role or blocks OEM return; a missing snapshot
 * callback, monitor, touch callback or event log shows an explicit message. */
int jr_assembly407_alerts_screen_open(struct jr_assembly407 *);
int jr_assembly407_alerts_screen_close(struct jr_assembly407 *);
int jr_assembly407_alerts_screen_update(struct jr_assembly407 *);
int jr_assembly407_alerts_screen_running(const struct jr_assembly407 *);
/* Re-read the alert snapshot without opening the screen. Returns 1 when
 * collected, 0 when invalid input, inactive assembly or unavailable. */
int jr_assembly407_alerts_screen_refresh(struct jr_assembly407 *);
/* Screen availability message: "disabled" when inactive, "display
 * unavailable" when the screen callbacks are missing, "touch callback missing"
 * when enabled without a touch callback, otherwise "ready". */
const char *jr_assembly407_alerts_message(const struct jr_assembly407 *);
/* Restore the USB port transition history from the versioned CRC32 package
 * next to backup_path ("<backup_path>.usbtransitions") through the existing
 * USB file read callbacks. A validated package replaces only the dashboard/
 * front port events in the rotating log while keeping other events; invalid,
 * incomplete, corrupted or version-mismatched packages are rejected with a
 * specific result and leave the current history unchanged. The result is
 * logged in the event log and neither the USB role nor OEM return changes.
 * Returns a jr_usbtransitionreport407_result code. */
int jr_assembly407_usbtransitions_restore(struct jr_assembly407 *);
int jr_assembly407_usbtransitions_restore_result(
    const struct jr_assembly407 *);
/* Clear restore status message: "disabled", "usb not configured",
 * "event log unavailable", "ok" or a specific package/file error name. */
const char *jr_assembly407_usbtransitions_restore_message(
    const struct jr_assembly407 *);
/* Pre-install check of the 4.07 install package next to backup_path
 * ("<backup_path>.jrm") through the existing USB file read callbacks. Reads and
 * validates the package header (magic, version, size, header CRC32), the
 * version pair against the 4.07/50.00.07 device target, every payload CRC32
 * and the package bounds without writing flash or changing the USB role or
 * OEM return. Works headless, records the result and clear message in status
 * and the event log, and returns a jr_assembly407_install_check_result. */
int jr_assembly407_install_check(struct jr_assembly407 *);
int jr_assembly407_install_check_result(const struct jr_assembly407 *);
/* Clear check message: "disabled", "usb not configured", "event log
 * unavailable", "not-checked", "ready", "usb-file-error", "invalid-package",
 * "version-mismatch", "checksum-mismatch", "layout-mismatch",
 * "incomplete-package" or "invalid-input". */
const char *jr_assembly407_install_check_message(
    const struct jr_assembly407 *);
/* Record the result of one install407 step (init, load-package,
 * validate-stock, install, boot-select, confirm, recover-stock) in status and
 * the event log. Status keeps stage/result, time when a platform clock is
 * available and the last checked package identity. Returns 1 when recorded,
 * 0 for invalid input/inactive assembly. Never writes flash or changes USB or
 * OEM state. */
int jr_assembly407_install_record(struct jr_assembly407 *, int stage,
                                  int result);
int jr_assembly407_install_last_stage(const struct jr_assembly407 *);
int jr_assembly407_install_last_result(const struct jr_assembly407 *);
int jr_assembly407_install_last_have_time(
    const struct jr_assembly407 *);
int jr_assembly407_install_last_time_ms(const struct jr_assembly407 *);
/* Clear status message of the last install/recovery step or "not-recorded". */
const char *jr_assembly407_install_status_message(
    const struct jr_assembly407 *);
/* Last checked package identity: 1 when valid and fields stored, 0 if none. */
int jr_assembly407_install_package_info(const struct jr_assembly407 *,
                                        uint32_t *garmin_version,
                                        uint32_t *radio_release,
                                        uint32_t *header_crc32);
/* 1 only after the package payload checks and exact size passed; a parsed
 * header alone leaves this 0. */
int jr_assembly407_install_package_verified(
    const struct jr_assembly407 *);
/* Export the on-device install readiness report next to backup_path
 * ("<backup_path>.install") through the shared USB read/write callbacks.
 * Headless; returns 1 when written, 0 on USB file error, -1 when unavailable
 * or inactive. Records the result in the event log without changing USB role
 * or OEM return. */
int jr_assembly407_install_export(struct jr_assembly407 *);
int jr_assembly407_install_export_result(const struct jr_assembly407 *);
const char *jr_assembly407_install_export_message(
    const struct jr_assembly407 *);
/* Install & Recovery LCD screen: package/check/boot state, VERIFY PACKAGE,
 * INSTALL/RESTORE STOCK (two-step confirmation) and EXPORT REPORT touch
 * actions, REFRESH and OEM/timeout exit. */
int jr_assembly407_install_screen_open(struct jr_assembly407 *);
int jr_assembly407_install_screen_close(struct jr_assembly407 *);
int jr_assembly407_install_screen_update(struct jr_assembly407 *);
int jr_assembly407_install_screen_running(const struct jr_assembly407 *);
int jr_assembly407_install_screen_refresh(struct jr_assembly407 *);
const char *jr_assembly407_install_screen_message(
    const struct jr_assembly407 *);
int jr_assembly407_eventlog_record(struct jr_assembly407 *, unsigned type,
                                   int code);
int jr_assembly407_eventlog_flush(struct jr_assembly407 *);
int jr_assembly407_eventlog_snapshot(const struct jr_assembly407 *,
                                     struct jr_eventlog407_record *out,
                                     unsigned capacity);
unsigned jr_assembly407_eventlog_count(const struct jr_assembly407 *);
int jr_assembly407_eventlog_sync(struct jr_assembly407 *);
int jr_assembly407_eventlog_export(struct jr_assembly407 *);
int jr_assembly407_eventlog_restore(struct jr_assembly407 *);
int jr_assembly407_eventlog_usb_result(const struct jr_assembly407 *);
const char *jr_assembly407_eventlog_usb_message(
    const struct jr_assembly407 *);
int jr_assembly407_idle_update(struct jr_assembly407 *);
int jr_assembly407_idle_stop(struct jr_assembly407 *);
int jr_assembly407_idle_state(const struct jr_assembly407 *);
#endif
