#include "backupscreen407.h"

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

static void draw_clamped(struct jr_backupscreen407 *s, int x, int y,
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

static void draw_centered(struct jr_backupscreen407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_backupscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void draw_usb_icon(struct jr_backupscreen407 *s, int x, int y, int w,
                          int h, uint32_t color)
{
    const struct jr_backupscreen407_ops *o = s->ops;
    int body_y = y + h / 4;
    int body_h = h - h / 4;
    if (body_h < 2) body_h = 2;
    o->fill_rect(o->ctx, x, body_y, w, body_h, color);
    int plug_w = w / 3;
    if (plug_w < 2) plug_w = 2;
    int plug_y = y;
    int plug_h = h / 4;
    if (plug_h < 1) plug_h = 1;
    o->fill_rect(o->ctx, x + (w - plug_w) / 2, plug_y, plug_w, plug_h, color);
    int slot_w = w / 8;
    if (slot_w < 1) slot_w = 1;
    int slot_h = body_h - 6;
    if (slot_h > 0)
        o->fill_rect(o->ctx, x + (w - slot_w) / 2, body_y + 3, slot_w,
                     slot_h, JR_BACKUPSCREEN407_CARD);
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_BACKUPSCREEN407_BACKUP_OK: return "BACKUP OK";
    case JR_BACKUPSCREEN407_BACKUP_FAILED: return "BACKUP FAILED";
    case JR_BACKUPSCREEN407_RESTORE_OK: return "RESTORE OK";
    case JR_BACKUPSCREEN407_RESTORE_FAILED: return "RESTORE FAILED";
    case JR_BACKUPSCREEN407_RESET_OK: return "RESET OK";
    case JR_BACKUPSCREEN407_RESET_FAILED: return "RESET FAILED";
    default: return "READY";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_BACKUPSCREEN407_BACKUP_OK ||
        feedback == JR_BACKUPSCREEN407_RESTORE_OK ||
        feedback == JR_BACKUPSCREEN407_RESET_OK)
        return JR_BACKUPSCREEN407_GREEN;
    if (feedback == JR_BACKUPSCREEN407_BACKUP_FAILED ||
        feedback == JR_BACKUPSCREEN407_RESTORE_FAILED ||
        feedback == JR_BACKUPSCREEN407_RESET_FAILED)
        return JR_BACKUPSCREEN407_RED;
    return JR_BACKUPSCREEN407_GRAY;
}

static void render(struct jr_backupscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_backupscreen407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_y = margin;
    int content_y = header_y + 9 * header_scale + 4;
    int footer_h = height / 16;
    if (footer_h < 12) footer_h = 12;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int inner_h = footer_y - content_y - 4;
    if (inner_h < 48) inner_h = 48;
    int status_h = inner_h * 42 / 100;
    if (status_h < 28) status_h = 28;
    int message_h = 14;
    int message_y = content_y + status_h + 4;
    int buttons_y = message_y + message_h + 4;
    int buttons_h = footer_y - buttons_y - 4;
    if (buttons_h < 20) buttons_h = 20;

    o->clear(o->ctx, JR_BACKUPSCREEN407_BG);
    draw_centered(s, "Settings Backup", header_y,
                  JR_BACKUPSCREEN407_WHITE, header_scale);

    struct jr_backupscreen407_status st;
    clear_bytes(&st, sizeof st);
    int have_status = o->status(o->ctx, &st) == 1;
    if (!have_status) s->status_errors++;
    o->fill_rect(o->ctx, margin, content_y, width - margin * 2, status_h,
                 JR_BACKUPSCREEN407_CARD);
    int icon_w = status_h / 2;
    if (icon_w < 20) icon_w = 20;
    if (icon_w > 64) icon_w = 64;
    int icon_h = icon_w * 2 / 3;
    if (icon_h < 12) icon_h = 12;
    int icon_x = margin + 6;
    int icon_y = content_y + (status_h - icon_h) / 2;
    uint32_t icon_color = have_status && st.configured ?
        JR_BACKUPSCREEN407_WHITE : JR_BACKUPSCREEN407_GRAY;
    draw_usb_icon(s, icon_x, icon_y, icon_w, icon_h, icon_color);

    int text_x = icon_x + icon_w + 8;
    int text_w = width - margin - 6 - text_x;
    if (text_w < 36) text_w = 36;
    const char *result_text = "NO BACKUP YET";
    uint32_t result_color = JR_BACKUPSCREEN407_GRAY;
    if (!have_status) {
        result_text = "STATUS UNAVAILABLE";
        result_color = JR_BACKUPSCREEN407_RED;
    } else if (!st.configured) {
        result_text = "USB NOT CONFIGURED";
        result_color = JR_BACKUPSCREEN407_YELLOW;
    } else if (st.have_backup) {
        result_text = (st.result && st.result[0]) ? st.result : "OK";
        result_color = st.success ? JR_BACKUPSCREEN407_GREEN :
            JR_BACKUPSCREEN407_RED;
    }
    int text_y = content_y + 6;
    draw_clamped(s, text_x, text_y, "LAST BACKUP",
                 JR_BACKUPSCREEN407_WHITE, text_w / 6);
    text_y += 12;
    int result_scale = width >= 420 && status_h >= 80 ? 2 : 1;
    int result_chars = text_w / (6 * result_scale);
    if (result_chars > 0) {
        char result_buf[40];
        int n = 0;
        while (result_text[n] && n < result_chars &&
               n + 1 < (int)sizeof result_buf) {
            result_buf[n] = result_text[n];
            n++;
        }
        result_buf[n] = 0;
        if (n)
            o->draw_text(o->ctx, text_x, text_y, result_buf, result_color,
                         result_scale);
    }
    text_y += 8 * result_scale + 4;
    char time_text[32];
    size_t used = 0;
    time_text[0] = 0;
    append_text(time_text, sizeof time_text, &used, "TIME: ");
    if (have_status && st.have_backup && st.have_time) {
        append_uint(time_text, sizeof time_text, &used, (unsigned)st.time_ms);
        append_text(time_text, sizeof time_text, &used, " ms");
    } else {
        append_text(time_text, sizeof time_text, &used, "--");
    }
    draw_clamped(s, text_x, text_y, time_text, JR_BACKUPSCREEN407_GRAY,
                 text_w / 6);
    text_y += 12;
    char path_text[64];
    used = 0;
    path_text[0] = 0;
    append_text(path_text, sizeof path_text, &used, "PATH: ");
    if (have_status && st.path && st.path[0])
        append_text(path_text, sizeof path_text, &used, st.path);
    else
        append_text(path_text, sizeof path_text, &used, "--");
    draw_clamped(s, text_x, text_y, path_text, JR_BACKUPSCREEN407_WHITE,
                 text_w / 6);

    const char *message = feedback_text(s->feedback);
    uint32_t message_color = feedback_color(s->feedback);
    if (s->pending_action == JR_BACKUPSCREEN407_ACTION_BACKUP) {
        message = "TAP AGAIN TO CONFIRM BACKUP";
        message_color = JR_BACKUPSCREEN407_YELLOW;
    } else if (s->pending_action == JR_BACKUPSCREEN407_ACTION_RESTORE) {
        message = "TAP AGAIN TO CONFIRM RESTORE";
        message_color = JR_BACKUPSCREEN407_YELLOW;
    } else if (s->pending_action == JR_BACKUPSCREEN407_ACTION_RESET) {
        message = "TAP AGAIN TO CONFIRM RESET";
        message_color = JR_BACKUPSCREEN407_YELLOW;
    }
    draw_centered(s, message, message_y + 2, message_color, 1);

    int gap = margin;
    int total_w = width - margin * 2;
    int button_w = (total_w - gap) / 2;
    if (button_w < 20) button_w = 20;
    int button_x2 = margin + button_w + gap;
    int reset_h = buttons_h * 35 / 100;
    if (reset_h < 20) reset_h = 20;
    int top_h = buttons_h - reset_h - 4;
    if (top_h < 20) {
        top_h = 20;
        reset_h = buttons_h - top_h - 4;
        if (reset_h < 14) reset_h = 14;
    }
    s->backup_x = margin;
    s->backup_y = buttons_y;
    s->backup_w = button_w;
    s->backup_h = top_h;
    s->restore_x = button_x2;
    s->restore_y = buttons_y;
    s->restore_w = button_w;
    s->restore_h = top_h;
    s->reset_x = margin;
    s->reset_y = buttons_y + top_h + 4;
    s->reset_w = total_w;
    s->reset_h = reset_h;
    uint32_t backup_color = s->pending_action ==
        JR_BACKUPSCREEN407_ACTION_BACKUP ?
        JR_BACKUPSCREEN407_BUTTON_ACTIVE : JR_BACKUPSCREEN407_BUTTON;
    uint32_t restore_color = s->pending_action ==
        JR_BACKUPSCREEN407_ACTION_RESTORE ?
        JR_BACKUPSCREEN407_BUTTON_ACTIVE : JR_BACKUPSCREEN407_BUTTON;
    uint32_t reset_color = s->pending_action ==
        JR_BACKUPSCREEN407_ACTION_RESET ?
        JR_BACKUPSCREEN407_BUTTON_ACTIVE : JR_BACKUPSCREEN407_BUTTON;
    o->fill_rect(o->ctx, s->backup_x, s->backup_y, s->backup_w, s->backup_h,
                 backup_color);
    o->fill_rect(o->ctx, s->restore_x, s->restore_y, s->restore_w,
                 s->restore_h, restore_color);
    o->fill_rect(o->ctx, s->reset_x, s->reset_y, s->reset_w,
                 s->reset_h, reset_color);
    int label_scale = top_h >= 28 && width >= 420 ? 2 : 1;
    const char *backup_label = "BACKUP NOW";
    int backup_label_w = text_length(backup_label) * 6 * label_scale;
    if (backup_label_w > button_w - 4) {
        label_scale = 1;
        backup_label_w = text_length(backup_label) * 6;
    }
    int label_y = s->backup_y + (s->backup_h - 8 * label_scale) / 2;
    if (label_y < s->backup_y + 1) label_y = s->backup_y + 1;
    int backup_label_x = s->backup_x + (s->backup_w - backup_label_w) / 2;
    if (backup_label_x < 0) backup_label_x = 0;
    o->draw_text(o->ctx, backup_label_x, label_y, backup_label,
                 JR_BACKUPSCREEN407_WHITE, label_scale);
    const char *restore_label = "RESTORE";
    int restore_label_w = text_length(restore_label) * 6 * label_scale;
    int restore_label_x = s->restore_x + (s->restore_w - restore_label_w) / 2;
    if (restore_label_x < 0) restore_label_x = 0;
    o->draw_text(o->ctx, restore_label_x, label_y, restore_label,
                 JR_BACKUPSCREEN407_WHITE, label_scale);
    int reset_scale = reset_h >= 28 && width >= 420 ? 2 : 1;
    const char *reset_label = "FACTORY RESET";
    int reset_label_w = text_length(reset_label) * 6 * reset_scale;
    if (reset_label_w > s->reset_w - 4) {
        reset_scale = 1;
        reset_label_w = text_length(reset_label) * 6;
    }
    int reset_label_y = s->reset_y + (s->reset_h - 8 * reset_scale) / 2;
    if (reset_label_y < s->reset_y + 1) reset_label_y = s->reset_y + 1;
    int reset_label_x = s->reset_x + (s->reset_w - reset_label_w) / 2;
    if (reset_label_x < 0) reset_label_x = 0;
    o->draw_text(o->ctx, reset_label_x, reset_label_y, reset_label,
                 JR_BACKUPSCREEN407_WHITE, reset_scale);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_BACKUPSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_BACKUPSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_BACKUPSCREEN407_WHITE, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_backupscreen407_init(struct jr_backupscreen407 *s,
                            const struct jr_backupscreen407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        !ops->touch_read || !ops->status || !ops->backup_now ||
        !ops->restore_backup || !ops->factory_reset ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096) return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->timeout_ms = ops->timeout_ms ? ops->timeout_ms :
        JR_BACKUPSCREEN407_DEFAULT_TIMEOUT_MS;
    s->feedback = JR_BACKUPSCREEN407_READY;
    return 0;
}

int jr_backupscreen407_running(const struct jr_backupscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_backupscreen407_pending(const struct jr_backupscreen407 *s)
{
    return s && s->active && s->open ? s->pending_action :
        JR_BACKUPSCREEN407_ACTION_NONE;
}

int jr_backupscreen407_open(struct jr_backupscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->pending_action = JR_BACKUPSCREEN407_ACTION_NONE;
    s->feedback = JR_BACKUPSCREEN407_READY;
    s->opened_ms = s->ops->time_ms ? s->ops->time_ms(s->ops->ctx) : 0;
    render(s);
    return 1;
}

int jr_backupscreen407_close(struct jr_backupscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    s->pending_action = JR_BACKUPSCREEN407_ACTION_NONE;
    return was_open;
}

static void run_action(struct jr_backupscreen407 *s, int action)
{
    s->confirmations++;
    if (action == JR_BACKUPSCREEN407_ACTION_BACKUP) {
        s->backup_attempts++;
        if (s->ops->backup_now(s->ops->ctx) == 1) {
            s->backup_ok++;
            s->feedback = JR_BACKUPSCREEN407_BACKUP_OK;
        } else {
            s->feedback = JR_BACKUPSCREEN407_BACKUP_FAILED;
        }
    } else if (action == JR_BACKUPSCREEN407_ACTION_RESTORE) {
        s->restore_attempts++;
        if (s->ops->restore_backup(s->ops->ctx) == 1) {
            s->restore_ok++;
            s->feedback = JR_BACKUPSCREEN407_RESTORE_OK;
        } else {
            s->feedback = JR_BACKUPSCREEN407_RESTORE_FAILED;
        }
    } else {
        s->reset_attempts++;
        if (s->ops->factory_reset(s->ops->ctx) == 1) {
            s->reset_ok++;
            s->feedback = JR_BACKUPSCREEN407_RESET_OK;
        } else {
            s->feedback = JR_BACKUPSCREEN407_RESET_FAILED;
        }
    }
}

int jr_backupscreen407_update(struct jr_backupscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_backupscreen407_close(s);
            return 0;
        }
    }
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
        int action = JR_BACKUPSCREEN407_ACTION_NONE;
        if ((int)x >= s->backup_x && (int)y >= s->backup_y &&
            (int)x < s->backup_x + s->backup_w &&
            (int)y < s->backup_y + s->backup_h)
            action = JR_BACKUPSCREEN407_ACTION_BACKUP;
        else if ((int)x >= s->restore_x && (int)y >= s->restore_y &&
                 (int)x < s->restore_x + s->restore_w &&
                 (int)y < s->restore_y + s->restore_h)
            action = JR_BACKUPSCREEN407_ACTION_RESTORE;
        else if ((int)x >= s->reset_x && (int)y >= s->reset_y &&
                 (int)x < s->reset_x + s->reset_w &&
                 (int)y < s->reset_y + s->reset_h)
            action = JR_BACKUPSCREEN407_ACTION_RESET;
        if (action == JR_BACKUPSCREEN407_ACTION_NONE) {
            if (s->pending_action != JR_BACKUPSCREEN407_ACTION_NONE) {
                s->pending_action = JR_BACKUPSCREEN407_ACTION_NONE;
                s->feedback = JR_BACKUPSCREEN407_READY;
                render(s);
            }
            continue;
        }
        if (s->pending_action == action) {
            s->pending_action = JR_BACKUPSCREEN407_ACTION_NONE;
            run_action(s, action);
            render(s);
        } else {
            s->pending_action = action;
            render(s);
        }
    }
    return 1;
}
