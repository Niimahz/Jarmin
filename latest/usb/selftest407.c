#include "selftest407.h"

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

static void text_copy(char *dst, size_t cap, const char *src)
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

static void format_time(char *out, size_t cap, uint32_t ms)
{
    if (!out || !cap) return;
    size_t used = 0;
    out[0] = 0;
    append_text(out, cap, &used, "T=");
    append_uint(out, cap, &used, (unsigned)ms);
    append_text(out, cap, &used, "ms");
}

static const char *row_label(unsigned row)
{
    switch (row) {
    case JR_SELFTEST407_ROW_BOOT: return "BOOT/STARTUP";
    case JR_SELFTEST407_ROW_USB: return "USB FRONT";
    case JR_SELFTEST407_ROW_USB_DASHBOARD: return "USB DASHBOARD";
    case JR_SELFTEST407_ROW_AUTH: return "APPLE AUTH";
    case JR_SELFTEST407_ROW_PND: return "PND SESSION";
    case JR_SELFTEST407_ROW_DISPLAY: return "DISPLAY/TOUCH";
    case JR_SELFTEST407_ROW_AUDIO: return "AUDIO/MIC";
    case JR_SELFTEST407_ROW_NETWORK: return "NETWORK";
    case JR_SELFTEST407_ROW_BACKUP: return "SETTINGS BACKUP";
    case JR_SELFTEST407_ROW_ERRORS: return "LAST ERRORS";
    default: return "STATUS";
    }
}

static const char *status_name(int status)
{
    if (status == JR_SELFTEST407_PASS) return "PASS";
    if (status == JR_SELFTEST407_FAIL) return "FAIL";
    return "UNKNOWN";
}

static uint32_t status_color(int status)
{
    if (status == JR_SELFTEST407_PASS) return JR_SELFTEST407_GREEN;
    if (status == JR_SELFTEST407_FAIL) return JR_SELFTEST407_RED;
    return JR_SELFTEST407_YELLOW;
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_SELFTEST407_FEEDBACK_SAVE_OK: return "REPORT SAVED";
    case JR_SELFTEST407_FEEDBACK_SAVE_FAILED: return "SAVE FAILED";
    case JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE:
        return "USB NOT CONFIGURED";
    default: return "";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_SELFTEST407_FEEDBACK_SAVE_OK)
        return JR_SELFTEST407_GREEN;
    if (feedback == JR_SELFTEST407_FEEDBACK_SAVE_FAILED)
        return JR_SELFTEST407_RED;
    if (feedback == JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE)
        return JR_SELFTEST407_YELLOW;
    return JR_SELFTEST407_GRAY;
}

static const char *default_reason(int status)
{
    if (status == JR_SELFTEST407_PASS) return "ok";
    if (status == JR_SELFTEST407_FAIL) return "fault";
    return "waiting";
}

static void draw_clamped(struct jr_selftest407 *s, int x, int y,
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

static void draw_centered(struct jr_selftest407 *s, const char *text, int y,
                          uint32_t color, int scale)
{
    const struct jr_selftest407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void render(struct jr_selftest407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_selftest407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    int header_scale = width >= 300 ? 2 : 1;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_y = margin;
    int summary_y = header_y + 9 * header_scale + 2;
    int summary_h = height / 6;
    if (summary_h < 18) summary_h = 18;
    if (summary_h > 80) summary_h = 80;
    int footer_h = height / 16;
    if (footer_h < 12) footer_h = 12;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int feedback_h = 10;
    if (feedback_h > footer_h) feedback_h = footer_h;
    int feedback_y = footer_y - feedback_h - 2;
    if (feedback_y < summary_y + summary_h)
        feedback_y = summary_y + summary_h;
    int rows_start = summary_y + summary_h + 2;
    int rows_area = feedback_y - rows_start - 2;
    if (rows_area < (int)JR_SELFTEST407_ROWS * 8)
        rows_area = (int)JR_SELFTEST407_ROWS * 8;
    int row_h = rows_area / (int)JR_SELFTEST407_ROWS;
    if (row_h < 8) row_h = 8;

    o->clear(o->ctx, JR_SELFTEST407_BG);
    draw_centered(s, "Hardware Self-Test", header_y, JR_SELFTEST407_WHITE,
                  header_scale);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_SELFTEST407_CARD);
    char summary[48];
    size_t used = 0;
    summary[0] = 0;
    append_text(summary, sizeof summary, &used, "OVERALL: ");
    append_text(summary, sizeof summary, &used,
                status_name(s->overall_status));
    char errors[32];
    used = 0;
    errors[0] = 0;
    append_text(errors, sizeof errors, &used, "ERRORS: ");
    append_uint(errors, sizeof errors, &used, s->error_count);
    int summary_scale = width >= 420 ? 2 : 1;
    int summary_text_h = 8 * summary_scale + 10;
    int summary_line = summary_y + (summary_h - summary_text_h) / 2;
    if (summary_line < summary_y + 2) summary_line = summary_y + 2;
    draw_centered(s, summary, summary_line,
                  status_color(s->overall_status), summary_scale);
    draw_centered(s, errors, summary_line + 8 * summary_scale + 2,
                  JR_SELFTEST407_WHITE, 1);
    if (s->feedback != JR_SELFTEST407_FEEDBACK_READY) {
        int text_y = feedback_y;
        if (text_y + 8 > footer_y)
            text_y = footer_y > 8 ? footer_y - 8 : 0;
        draw_centered(s, feedback_text(s->feedback), text_y,
                      feedback_color(s->feedback), 1);
    }

    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        int y = rows_start + (int)row * row_h;
        int card_h = row_h - 1;
        if (card_h < 8) card_h = 8;
        if (y + card_h > footer_y - 1) card_h = footer_y - 1 - y;
        if (card_h < 2) card_h = 2;
        o->fill_rect(o->ctx, margin, y, width - margin * 2, card_h,
                     JR_SELFTEST407_CARD);
        int status = s->row_status[row];
        uint32_t color = status_color(status);
        int radius = row_h / 5;
        if (radius < 2) radius = 2;
        if (radius > 8) radius = 8;
        int cx = margin + radius + 4;
        int cy = y + row_h / 2;
        if (cx + radius >= width) cx = width - radius - 1;
        if (cy < radius) cy = radius;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 1, color);
        int text_x = cx + radius + 4;
        if (text_x > width - margin - 12) text_x = margin + 2;
        int line1 = y + (row_h >= 20 ? 3 : 1);
        int line2 = line1 + 9;
        if (line2 + 8 > y + row_h + 2) line2 = y + row_h - 8;
        if (line2 < line1) line2 = line1;
        const char *label = row_label(row);
        int label_w = text_length(label) * 6;
        if (text_x + label_w < width - margin - 4)
            o->draw_text(o->ctx, text_x, line1, label,
                         JR_SELFTEST407_WHITE, 1);
        else
            draw_clamped(s, text_x, line1, label, JR_SELFTEST407_WHITE,
                         (width - margin - 4 - text_x) / 6);
        const char *name = status_name(status);
        int name_w = text_length(name) * 6;
        int name_x = width - margin - name_w;
        if (name_x > text_x + label_w + 4 || name_x > margin + 4)
            o->draw_text(o->ctx, name_x < 0 ? 0 : name_x, line1, name,
                         color, 1);
        char time_text[24];
        format_time(time_text, sizeof time_text,
                    s->row_checked_ms[row]);
        int time_w = text_length(time_text) * 6;
        int time_x = width - margin - time_w;
        if (time_x < margin) time_x = margin;
        const char *reason = s->row_reason[row];
        int reason_room = (time_x - text_x - 6) / 6;
        if (reason_room > 0)
            draw_clamped(s, text_x, line2, reason,
                         status == JR_SELFTEST407_PASS ? JR_SELFTEST407_WHITE
                                                       : color,
                         reason_room);
        if (time_x + time_w <= width)
            o->draw_text(o->ctx, time_x, line2, time_text,
                         JR_SELFTEST407_GRAY, 1);
    }

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_SELFTEST407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_SELFTEST407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    const char *hint = "OEM KEY: EXIT";
    o->draw_text(o->ctx, margin + 4, hint_y, hint, JR_SELFTEST407_WHITE, 1);
    const char *button = "RE-RUN";
    int label_w = text_length(button) * 6;
    int button_w = label_w + 16;
    if (button_w > width / 2) button_w = width / 2;
    if (button_w < label_w + 4) button_w = label_w + 4;
    int button_x = width - margin - button_w;
    if (button_x < margin + 4) button_x = margin + 4;
    s->rerun_x = button_x;
    s->rerun_y = footer_y;
    s->rerun_w = button_w;
    s->rerun_h = footer_h;
    const char *save_label = "SAVE REPORT";
    int save_label_w = text_length(save_label) * 6;
    int save_pad = width < 360 ? 2 : 16;
    int save_gap = width < 360 ? 2 : 6;
    int save_w = save_label_w + save_pad * 2;
    if (save_w > width / 2) save_w = width / 2;
    if (save_w < save_label_w + 4) save_w = save_label_w + 4;
    int save_x = button_x - save_gap - save_w;
    if (save_x < margin + 4) save_x = margin + 4;
    s->save_x = save_x;
    s->save_y = footer_y;
    s->save_w = save_w;
    s->save_h = footer_h;
    o->fill_rect(o->ctx, save_x, footer_y, save_w, footer_h,
                 JR_SELFTEST407_BUTTON);
    int save_text_x = save_x + (save_w - save_label_w) / 2;
    if (save_text_x < 0) save_text_x = 0;
    o->draw_text(o->ctx, save_text_x, hint_y, save_label,
                 JR_SELFTEST407_WHITE, 1);
    o->fill_rect(o->ctx, button_x, footer_y, button_w, footer_h,
                 JR_SELFTEST407_BUTTON);
    int button_text_x = button_x + (button_w - label_w) / 2;
    if (button_text_x < 0) button_text_x = 0;
    o->draw_text(o->ctx, button_text_x, hint_y, button,
                 JR_SELFTEST407_WHITE, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_selftest407_init(struct jr_selftest407 *s,
                        const struct jr_selftest407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        !ops->touch_read || !ops->time_ms || !ops->collect ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096) return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->overall_status = JR_SELFTEST407_UNKNOWN;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        s->row_status[row] = JR_SELFTEST407_UNKNOWN;
        text_copy(s->row_reason[row], JR_SELFTEST407_REASON_MAX,
                  default_reason(JR_SELFTEST407_UNKNOWN));
    }
    return 0;
}

int jr_selftest407_running(const struct jr_selftest407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_selftest407_status(const struct jr_selftest407 *s)
{
    return s && s->active ? s->overall_status : JR_SELFTEST407_UNKNOWN;
}

int jr_selftest407_feedback(const struct jr_selftest407 *s)
{
    return s && s->active ? s->feedback :
        JR_SELFTEST407_FEEDBACK_READY;
}

int jr_selftest407_row_status(const struct jr_selftest407 *s, unsigned row)
{
    if (!s || !s->active || row >= JR_SELFTEST407_ROWS)
        return JR_SELFTEST407_UNKNOWN;
    return s->row_status[row];
}

const char *jr_selftest407_row_reason(const struct jr_selftest407 *s,
                                      unsigned row)
{
    if (!s || !s->active || row >= JR_SELFTEST407_ROWS) return "";
    return s->row_reason[row];
}

uint32_t jr_selftest407_row_checked_ms(const struct jr_selftest407 *s,
                                       unsigned row)
{
    if (!s || !s->active || row >= JR_SELFTEST407_ROWS) return 0;
    return s->row_checked_ms[row];
}

unsigned jr_selftest407_error_count(const struct jr_selftest407 *s)
{
    return s && s->active ? s->error_count : 0;
}

int jr_selftest407_refresh(struct jr_selftest407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    struct jr_selftest407_snapshot snap;
    clear_bytes(&snap, sizeof snap);
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        snap.rows[row].status = JR_SELFTEST407_UNKNOWN;
        snap.rows[row].reason = NULL;
    }
    int collected = s->ops->collect(s->ops->ctx, &snap) == 1;
    if (collected) s->refreshes++;
    else s->collect_errors++;
    uint32_t now = s->ops->time_ms(s->ops->ctx);
    unsigned fail_rows = 0;
    int any_unknown = 0;
    for (unsigned row = 0; row < JR_SELFTEST407_ROWS; row++) {
        int status = JR_SELFTEST407_UNKNOWN;
        const char *reason = "unavailable";
        if (collected) {
            status = snap.rows[row].status;
            if (status != JR_SELFTEST407_PASS &&
                status != JR_SELFTEST407_FAIL)
                status = JR_SELFTEST407_UNKNOWN;
            if (snap.rows[row].reason && snap.rows[row].reason[0])
                reason = snap.rows[row].reason;
            else
                reason = default_reason(status);
        }
        s->row_status[row] = status;
        text_copy(s->row_reason[row], JR_SELFTEST407_REASON_MAX, reason);
        s->row_checked_ms[row] = now;
        if (status == JR_SELFTEST407_FAIL) fail_rows++;
        else if (status != JR_SELFTEST407_PASS) any_unknown = 1;
    }
    unsigned reported = collected ? snap.error_count : 0;
    s->error_count = reported > fail_rows ? reported : fail_rows;
    if (fail_rows)
        s->overall_status = JR_SELFTEST407_FAIL;
    else if (any_unknown)
        s->overall_status = JR_SELFTEST407_UNKNOWN;
    else
        s->overall_status = JR_SELFTEST407_PASS;
    s->last_refresh_ms = now;
    if (s->open) render(s);
    return collected;
}

int jr_selftest407_open(struct jr_selftest407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->feedback = JR_SELFTEST407_FEEDBACK_READY;
    (void)jr_selftest407_refresh(s);
    s->opened_ms = s->last_refresh_ms;
    if (s->renders == 0) render(s);
    return 1;
}

int jr_selftest407_close(struct jr_selftest407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    return was_open;
}

int jr_selftest407_update(struct jr_selftest407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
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
        if (pressed) {
            if (!s->touch_down) {
                s->touch_down = 1;
                if ((int)x >= s->rerun_x && (int)y >= s->rerun_y &&
                    (int)x < s->rerun_x + s->rerun_w &&
                    (int)y < s->rerun_y + s->rerun_h) {
                    s->reruns++;
                    (void)jr_selftest407_refresh(s);
                } else if ((int)x >= s->save_x && (int)y >= s->save_y &&
                           (int)x < s->save_x + s->save_w &&
                           (int)y < s->save_y + s->save_h) {
                    s->save_attempts++;
                    int result = s->ops->save_report ?
                        s->ops->save_report(s->ops->ctx) : -1;
                    if (result == 1) {
                        s->save_ok++;
                        s->feedback =
                            JR_SELFTEST407_FEEDBACK_SAVE_OK;
                    } else if (result < 0) {
                        s->save_unavailable++;
                        s->feedback =
                            JR_SELFTEST407_FEEDBACK_SAVE_UNAVAILABLE;
                    } else {
                        s->save_errors++;
                        s->feedback =
                            JR_SELFTEST407_FEEDBACK_SAVE_FAILED;
                    }
                    render(s);
                }
            }
        } else {
            s->touch_down = 0;
        }
    }
    return 1;
}
