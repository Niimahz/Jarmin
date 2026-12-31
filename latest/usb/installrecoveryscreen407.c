#include "installrecoveryscreen407.h"

static void clear_bytes(void *p, size_t n)
{
    unsigned char *b = (unsigned char *)p;
    for (size_t i = 0; i < n; i++) b[i] = 0;
}

static int text_length(const char *s)
{
    int n = 0;
    while (s && s[n]) n++;
    return n;
}

static void copy_text(char *dst, size_t cap, const char *src)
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

static void append_text(char *buf, size_t cap, size_t *used, const char *text)
{
    if (!buf || !used || *used + 1 >= cap || !text) return;
    size_t i = 0;
    while (text[i] && *used + 1 < cap) buf[(*used)++] = text[i++];
    buf[*used] = 0;
}

static void append_uint(char *buf, size_t cap, size_t *used, unsigned value)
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

static void draw_clamped(struct jr_installrecoveryscreen407 *s, int x, int y,
                         const char *text, uint32_t color, int max_chars)
{
    if (!s || !s->ops || !s->ops->draw_text || !text || max_chars <= 0)
        return;
    char buffer[64];
    int n = 0;
    while (text[n] && n < max_chars && n + 1 < (int)sizeof buffer) {
        buffer[n] = text[n];
        n++;
    }
    buffer[n] = 0;
    if (n) s->ops->draw_text(s->ops->ctx, x, y, buffer, color, 1);
}

static void draw_centered(struct jr_installrecoveryscreen407 *s,
                          const char *text, int y, uint32_t color, int scale)
{
    const struct jr_installrecoveryscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void draw_button_label(struct jr_installrecoveryscreen407 *s, int x,
                              int y, int w, const char *label, int scale)
{
    if (!s || !s->ops || !s->ops->draw_text || !label) return;
    int max_chars = (w - 4) / (6 * scale);
    if (max_chars < 1) max_chars = 1;
    char buffer[32];
    int n = 0;
    while (label[n] && n < max_chars && n + 1 < (int)sizeof buffer) {
        buffer[n] = label[n];
        n++;
    }
    buffer[n] = 0;
    if (!n) return;
    int text_x = x + (w - n * 6 * scale) / 2;
    if (text_x < 0) text_x = 0;
    s->ops->draw_text(s->ops->ctx, text_x, y, buffer,
                      JR_INSTALLRECOVERYSCREEN407_WHITE, scale);
}

static const char *boot_state_name(uint32_t state)
{
    switch (state) {
    case 0: return "stock";
    case 1: return "trial";
    case 2: return "confirmed";
    default: return "unknown";
    }
}

static const char *stage_name(int stage)
{
    switch (stage) {
    case 1: return "init";
    case 2: return "load-package";
    case 3: return "validate-stock";
    case 4: return "install";
    case 5: return "boot-select";
    case 6: return "confirm";
    case 7: return "recover-stock";
    default: return "--";
    }
}

static uint32_t status_color(const struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->available || !s->snapshot.configured)
        return JR_INSTALLRECOVERYSCREEN407_YELLOW;
    if (s->feedback == 1) return JR_INSTALLRECOVERYSCREEN407_GREEN;
    if (s->feedback == -1) return JR_INSTALLRECOVERYSCREEN407_RED;
    if (s->snapshot.check_result == 0) return JR_INSTALLRECOVERYSCREEN407_GREEN;
    if (s->snapshot.check_result == 1) return JR_INSTALLRECOVERYSCREEN407_GRAY;
    return JR_INSTALLRECOVERYSCREEN407_YELLOW;
}

static const char *status_message(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->available) return "INSTALL SNAPSHOT UNAVAILABLE";
    if (!s->snapshot.configured) return "USB NOT CONFIGURED";
    if (!s->ops || !s->ops->touch_read) return "TOUCH CALLBACK MISSING";
    if (s->message[0]) return s->message;
    if (!s->snapshot.package_parsed) return "NO PACKAGE";
    if (s->snapshot.check_result == 0) return "FILE VERIFIED";
    if (s->snapshot.check_result == 1) return "PACKAGE NOT CHECKED";
    return "PRE-INSTALL CHECK FAILED";
}

static const char *action_label(const struct jr_installrecoveryscreen407 *s)
{
    int restore = s->snapshot.boot_info_valid &&
        (s->snapshot.active_slot == 1 || s->snapshot.state != 0);
    if (!s->snapshot.action_available) return "ACTION UNAVAILABLE";
    if (s->action_armed)
        return restore ? "CONFIRM RESTORE" : "CONFIRM INSTALL";
    return restore ? "RESTORE STOCK" : "INSTALL";
}

static void render(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_installrecoveryscreen407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_y = margin;
    int header_h = 8 * header_scale;
    int msg_y = header_y + header_h + 2;
    int msg_h = 10;
    int footer_h = height / 16;
    if (footer_h < 12) footer_h = 12;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int actions_h = height / 14;
    if (actions_h < 20) actions_h = 20;
    if (actions_h > 36) actions_h = 36;
    int actions_y = footer_y - actions_h - 2;
    if (actions_y < msg_y + msg_h) actions_y = msg_y + msg_h;
    int summary_y = msg_y + msg_h + 2;
    int summary_h = actions_y - summary_y - 4;
    if (summary_h < 100) summary_h = 100;
    int gap = margin;
    if (gap < 4) gap = 4;
    if (gap > 12) gap = 12;
    int button_w = (width - margin * 2 - gap * 2) / 3;
    if (button_w < 20) button_w = 20;

    o->clear(o->ctx, JR_INSTALLRECOVERYSCREEN407_BG);
    draw_centered(s, "Install & Recovery", header_y,
                  JR_INSTALLRECOVERYSCREEN407_WHITE, header_scale);
    draw_centered(s, status_message(s), msg_y, status_color(s), 1);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2,
                 summary_h, JR_INSTALLRECOVERYSCREEN407_CARD);
    int row_x = margin + 6;
    int room = (width - margin * 2 - 12) / 6;
    if (room < 8) room = 8;
    int line_h = summary_h / 5;
    if (line_h < 11) line_h = 11;
    if (line_h > 22) line_h = 22;
    int row_y = summary_y + 6;
    char line[96];
    size_t used = 0;

    line[0] = 0;
    used = 0;
    append_text(line, sizeof line, &used, "PACKAGE: ");
    if (!s->snapshot.configured) {
        append_text(line, sizeof line, &used, "USB NOT CONFIGURED");
    } else if (!s->snapshot.package_parsed) {
        append_text(line, sizeof line, &used, "NO PACKAGE");
    } else {
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.package_garmin);
        append_text(line, sizeof line, &used, "/");
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.package_radio);
        append_text(line, sizeof line, &used, " HDR=");
        append_uint(line, sizeof line, &used,
                    (unsigned)(s->snapshot.package_crc32 & 0xffffffu));
    }
    draw_clamped(s, row_x, row_y, line,
                 s->snapshot.package_valid ?
                 JR_INSTALLRECOVERYSCREEN407_WHITE :
                 JR_INSTALLRECOVERYSCREEN407_YELLOW, room);
    row_y += line_h;

    line[0] = 0;
    used = 0;
    append_text(line, sizeof line, &used, "CHECK: ");
    append_text(line, sizeof line, &used,
                s->snapshot.check_message[0] ?
                s->snapshot.check_message : "not-checked");
    append_text(line, sizeof line, &used, " T=");
    if (s->snapshot.check_have_time) {
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.check_ms);
        append_text(line, sizeof line, &used, "ms");
    } else {
        append_text(line, sizeof line, &used, "--");
    }
    uint32_t check_color = s->snapshot.check_result == 0 ?
        JR_INSTALLRECOVERYSCREEN407_GREEN :
        (s->snapshot.check_result == 1 ?
         JR_INSTALLRECOVERYSCREEN407_GRAY :
         JR_INSTALLRECOVERYSCREEN407_YELLOW);
    draw_clamped(s, row_x, row_y, line, check_color, room);
    row_y += line_h;

    line[0] = 0;
    used = 0;
    append_text(line, sizeof line, &used, "BOOT: ");
    if (s->snapshot.boot_info_valid) {
        append_text(line, sizeof line, &used,
                    boot_state_name(s->snapshot.state));
        append_text(line, sizeof line, &used, " slot=");
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.active_slot);
    } else {
        append_text(line, sizeof line, &used, "UNAVAILABLE");
    }
    draw_clamped(s, row_x, row_y, line,
                 s->snapshot.boot_info_valid ?
                 JR_INSTALLRECOVERYSCREEN407_WHITE :
                 JR_INSTALLRECOVERYSCREEN407_YELLOW, room);
    row_y += line_h;

    line[0] = 0;
    used = 0;
    append_text(line, sizeof line, &used, "TRIAL: ");
    if (s->snapshot.boot_info_valid) {
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.boot_attempts);
        append_text(line, sizeof line, &used, "/");
        append_uint(line, sizeof line, &used,
                    (unsigned)s->snapshot.boot_limit);
    } else {
        append_text(line, sizeof line, &used, "--");
    }
    append_text(line, sizeof line, &used, "  LOG: ");
    append_uint(line, sizeof line, &used,
                s->snapshot.log_available ? s->snapshot.event_count : 0);
    draw_clamped(s, row_x, row_y, line, JR_INSTALLRECOVERYSCREEN407_WHITE,
                 room);
    row_y += line_h;

    line[0] = 0;
    used = 0;
    append_text(line, sizeof line, &used, "LAST OP: ");
    if (s->snapshot.op_valid) {
        if (s->snapshot.op_message[0]) {
            append_text(line, sizeof line, &used,
                        s->snapshot.op_message);
        } else {
            append_text(line, sizeof line, &used,
                        stage_name(s->snapshot.op_stage));
            append_text(line, sizeof line, &used, ": ");
            append_uint(line, sizeof line, &used,
                        (unsigned)s->snapshot.op_result);
        }
    } else {
        append_text(line, sizeof line, &used, "--");
    }
    draw_clamped(s, row_x, row_y, line, JR_INSTALLRECOVERYSCREEN407_GRAY,
                 room);

    s->verify_x = margin;
    s->verify_y = actions_y;
    s->verify_w = button_w;
    s->verify_h = actions_h;
    s->action_x = margin + button_w + gap;
    s->action_y = actions_y;
    s->action_w = button_w;
    s->action_h = actions_h;
    s->export_x = s->action_x + button_w + gap;
    s->export_y = actions_y;
    s->export_w = width - margin - s->export_x;
    if (s->export_w < 20) s->export_w = 20;
    s->export_h = actions_h;
    o->fill_rect(o->ctx, s->verify_x, s->verify_y, s->verify_w, s->verify_h,
                 JR_INSTALLRECOVERYSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->action_x, s->action_y, s->action_w, s->action_h,
                 JR_INSTALLRECOVERYSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->export_x, s->export_y, s->export_w, s->export_h,
                 JR_INSTALLRECOVERYSCREEN407_BUTTON);
    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    if (text_length("VERIFY PACKAGE") * 6 * button_scale >
        s->verify_w - 4)
        button_scale = 1;
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    draw_button_label(s, s->verify_x, label_y, s->verify_w,
                      "VERIFY PACKAGE", button_scale);
    int action_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    if (text_length(action_label(s)) * 6 * action_scale >
        s->action_w - 4)
        action_scale = 1;
    int action_label_y = actions_y +
        (actions_h - 8 * action_scale) / 2;
    if (action_label_y < actions_y + 1) action_label_y = actions_y + 1;
    draw_button_label(s, s->action_x, action_label_y, s->action_w,
                      action_label(s), action_scale);
    int export_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    if (text_length("EXPORT REPORT") * 6 * export_scale >
        s->export_w - 4)
        export_scale = 1;
    int export_label_y = actions_y +
        (actions_h - 8 * export_scale) / 2;
    if (export_label_y < actions_y + 1) export_label_y = actions_y + 1;
    draw_button_label(s, s->export_x, export_label_y, s->export_w,
                      "EXPORT REPORT", export_scale);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_INSTALLRECOVERYSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_INSTALLRECOVERYSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_INSTALLRECOVERYSCREEN407_WHITE, 1);
    s->refresh_x = width - margin - width / 4;
    if (s->refresh_x < margin + 100) s->refresh_x = margin + 100;
    s->refresh_y = footer_y + 1;
    s->refresh_w = width - margin - s->refresh_x;
    s->refresh_h = footer_h > 2 ? footer_h - 2 : footer_h;
    if (s->refresh_w < 20) s->refresh_w = 20;
    o->fill_rect(o->ctx, s->refresh_x, s->refresh_y, s->refresh_w,
                 s->refresh_h, JR_INSTALLRECOVERYSCREEN407_BUTTON);
    draw_button_label(s, s->refresh_x, hint_y, s->refresh_w, "REFRESH", 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_installrecoveryscreen407_init(
    struct jr_installrecoveryscreen407 *s,
    const struct jr_installrecoveryscreen407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096) return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->timeout_ms = ops->timeout_ms ? ops->timeout_ms :
        JR_INSTALLRECOVERYSCREEN407_DEFAULT_TIMEOUT_MS;
    return 0;
}

int jr_installrecoveryscreen407_running(
    const struct jr_installrecoveryscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_installrecoveryscreen407_refresh(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    clear_bytes(&s->snapshot, sizeof s->snapshot);
    int ok = 0;
    if (s->ops->collect)
        ok = s->ops->collect(s->ops->ctx, &s->snapshot) == 1;
    if (!ok) clear_bytes(&s->snapshot, sizeof s->snapshot);
    s->available = ok;
    if (ok) s->refreshes++;
    else s->collect_errors++;
    s->have_time = s->ops->time_ms != NULL;
    s->last_refresh_ms = s->have_time ?
        s->ops->time_ms(s->ops->ctx) : 0;
    if (s->open) render(s);
    return ok;
}

int jr_installrecoveryscreen407_open(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->action_armed = 0;
    s->feedback = 0;
    s->message[0] = 0;
    s->action_package_crc32 = 0;
    s->action_package_size = 0;
    s->action_package_garmin = 0;
    s->action_package_radio = 0;
    s->action_active_slot = 0;
    s->action_state = 0;
    s->action_boot_attempts = 0;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    (void)jr_installrecoveryscreen407_refresh(s);
    if (s->renders == 0) render(s);
    return 1;
}

int jr_installrecoveryscreen407_close(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    s->action_armed = 0;
    s->action_package_crc32 = 0;
    s->action_package_size = 0;
    return was_open;
}

int jr_installrecoveryscreen407_update(struct jr_installrecoveryscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_installrecoveryscreen407_close(s);
            return 0;
        }
    }
    if (!s->ops->touch_read) return 1;
    for (unsigned i = 0; i < 8; i++) {
        uint16_t x = 0, y = 0;
        int pressed = 0;
        int rc = s->ops->touch_read(s->ops->ctx, &x, &y, &pressed);
        if (rc < 0) {
            s->touch_errors++;
            return -1;
        }
        if (rc == 0) break;
        s->touch_events++;
        if (!pressed) {
            s->touch_down = 0;
            continue;
        }
        if (s->touch_down) continue;
        s->touch_down = 1;
        int in_refresh = (int)x >= s->refresh_x &&
            (int)y >= s->refresh_y &&
            (int)x < s->refresh_x + s->refresh_w &&
            (int)y < s->refresh_y + s->refresh_h;
        int in_verify = (int)x >= s->verify_x &&
            (int)y >= s->verify_y &&
            (int)x < s->verify_x + s->verify_w &&
            (int)y < s->verify_y + s->verify_h;
        int in_action = (int)x >= s->action_x &&
            (int)y >= s->action_y &&
            (int)x < s->action_x + s->action_w &&
            (int)y < s->action_y + s->action_h;
        int in_export = (int)x >= s->export_x &&
            (int)y >= s->export_y &&
            (int)x < s->export_x + s->export_w &&
            (int)y < s->export_y + s->export_h;
        if (in_refresh) {
            s->action_armed = 0;
            s->message[0] = 0;
            s->feedback = 0;
            (void)jr_installrecoveryscreen407_refresh(s);
        } else if (in_verify) {
            s->action_armed = 0;
            s->verify_attempts++;
            int result = s->ops->verify && s->ops->collect ?
                s->ops->verify(s->ops->ctx) : -1;
            if (result == 1) {
                s->verify_ok++;
                s->feedback = 1;
                copy_text(s->message, sizeof s->message, "FILE VERIFIED");
            } else if (result < 0) {
                s->verify_errors++;
                s->feedback = -1;
                copy_text(s->message, sizeof s->message,
                          "CHECK UNAVAILABLE");
            } else {
                s->verify_errors++;
                s->feedback = -1;
                copy_text(s->message, sizeof s->message, "CHECK FAILED");
            }
            (void)jr_installrecoveryscreen407_refresh(s);
            render(s);
        } else if (in_action) {
            if (!s->snapshot.action_available) {
                s->action_unavailable++;
                s->feedback = -1;
                copy_text(s->message, sizeof s->message,
                          "ACTION UNAVAILABLE");
                render(s);
            } else if (!s->action_armed) {
                s->action_armed = 1;
                s->feedback = 0;
                s->action_package_crc32 = s->snapshot.package_crc32;
                s->action_package_size = s->snapshot.package_size;
                s->action_package_garmin = s->snapshot.package_garmin;
                s->action_package_radio = s->snapshot.package_radio;
                s->action_active_slot = s->snapshot.active_slot;
                s->action_state = s->snapshot.state;
                s->action_boot_attempts = s->snapshot.boot_attempts;
                copy_text(s->message, sizeof s->message,
                          "TAP AGAIN TO CONFIRM");
                render(s);
            } else {
                s->action_armed = 0;
                uint32_t crc32 = s->action_package_crc32;
                uint32_t size = s->action_package_size;
                uint32_t garmin = s->action_package_garmin;
                uint32_t radio = s->action_package_radio;
                uint32_t slot_id = s->action_active_slot;
                uint32_t state = s->action_state;
                uint32_t attempts = s->action_boot_attempts;
                (void)jr_installrecoveryscreen407_refresh(s);
                int same = s->snapshot.action_available &&
                    s->snapshot.package_valid &&
                    s->snapshot.check_result == 0 &&
                    s->snapshot.package_crc32 == crc32 &&
                    s->snapshot.package_size == size &&
                    s->snapshot.package_garmin == garmin &&
                    s->snapshot.package_radio == radio &&
                    s->snapshot.active_slot == slot_id &&
                    s->snapshot.state == state &&
                    s->snapshot.boot_attempts == attempts;
                if (!same) {
                    s->feedback = -1;
                    copy_text(s->message, sizeof s->message,
                              "STATE CHANGED");
                    render(s);
                } else {
                    int restore = s->snapshot.boot_info_valid &&
                        (s->snapshot.active_slot == 1 ||
                         s->snapshot.state != 0);
                    copy_text(s->message, sizeof s->message,
                              restore ? "RESTORE STOCK" : "INSTALL");
                    s->action_attempts++;
                    int result = s->ops->action && s->ops->collect ?
                        s->ops->action(s->ops->ctx) : -1;
                    if (result == 1) {
                        s->action_ok++;
                        s->feedback = 1;
                    } else if (result < 0) {
                        s->action_errors++;
                        s->feedback = -1;
                        copy_text(s->message, sizeof s->message,
                                  "ACTION UNAVAILABLE");
                    } else {
                        s->action_errors++;
                        s->feedback = -1;
                        copy_text(s->message, sizeof s->message,
                                  "ACTION FAILED");
                    }
                    (void)jr_installrecoveryscreen407_refresh(s);
                    render(s);
                }
            }
        } else if (in_export) {
            s->action_armed = 0;
            s->export_attempts++;
            int result = s->ops->export_report ?
                s->ops->export_report(s->ops->ctx) : -1;
            if (result == 1) {
                s->export_ok++;
                s->feedback = 1;
                copy_text(s->message, sizeof s->message, "REPORT SAVED");
            } else if (result < 0) {
                s->export_unavailable++;
                s->feedback = -1;
                copy_text(s->message, sizeof s->message,
                          s->snapshot.configured ?
                          "EXPORT UNAVAILABLE" : "USB NOT CONFIGURED");
            } else {
                s->export_errors++;
                s->feedback = -1;
                copy_text(s->message, sizeof s->message, "EXPORT FAILED");
            }
            (void)jr_installrecoveryscreen407_refresh(s);
            render(s);
        }
    }
    return 1;
}
