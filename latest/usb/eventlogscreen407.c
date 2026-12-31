#include "eventlogscreen407.h"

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

static void append_int(char *buf, size_t cap, size_t *used, int32_t value)
{
    if (!buf || !used) return;
    if (value < 0) {
        append_text(buf, cap, used, "-");
        uint32_t magnitude = (uint32_t)(-(value + 1));
        magnitude += 1u;
        append_uint(buf, cap, used, magnitude);
    } else {
        append_uint(buf, cap, used, (uint32_t)value);
    }
}

static void draw_clamped(struct jr_eventlogscreen407 *s, int x, int y,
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

static void draw_centered(struct jr_eventlogscreen407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_eventlogscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static const char *event_type_name(unsigned type)
{
    switch (type) {
    case JR_EVENTLOG407_EVENT_IPHONE_CONNECT: return "IPHONE CONNECT";
    case JR_EVENTLOG407_EVENT_IPHONE_DISCONNECT:
        return "IPHONE DISCONNECT";
    case JR_EVENTLOG407_EVENT_ROUTE_CHANGE: return "ROUTE CHANGE";
    case JR_EVENTLOG407_EVENT_AUTH_RESULT: return "AUTH RESULT";
    case JR_EVENTLOG407_EVENT_PND_ERROR: return "PND ERROR";
    case JR_EVENTLOG407_EVENT_STARTUP_ERROR: return "STARTUP ERROR";
    case JR_EVENTLOG407_EVENT_OEM_RETURN: return "OEM RETURN";
    case JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK:
        return "SETTINGS BACKUP OK";
    case JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_ERROR:
        return "SETTINGS BACKUP ERROR";
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK:
        return "SETTINGS RESTORE OK";
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_INVALID:
        return "SETTINGS RESTORE INVALID";
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR:
        return "SETTINGS RESTORE ERROR";
    case JR_EVENTLOG407_EVENT_LOG_EXPORT_OK: return "LOG EXPORT OK";
    case JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR: return "LOG EXPORT ERROR";
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_OK: return "LOG RESTORE OK";
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID:
        return "LOG RESTORE INVALID";
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR:
        return "LOG RESTORE ERROR";
    case JR_EVENTLOG407_EVENT_SETTINGS_RESET_OK:
        return "SETTINGS RESET OK";
    case JR_EVENTLOG407_EVENT_SETTINGS_RESET_ERROR:
        return "SETTINGS RESET ERROR";
    case JR_EVENTLOG407_EVENT_STATUS_REPORT_OK:
        return "STATUS REPORT OK";
    case JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR:
        return "STATUS REPORT ERROR";
    case JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK:
        return "SELF-TEST REPORT OK";
    case JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR:
        return "SELF-TEST REPORT ERROR";
    case JR_EVENTLOG407_EVENT_DASHBOARD_PORT:
        return "DASHBOARD PORT";
    case JR_EVENTLOG407_EVENT_FRONT_PORT:
        return "FRONT PORT";
    case JR_EVENTLOG407_EVENT_USBDIAG_REPORT_OK:
        return "USB DIAG REPORT OK";
    case JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR:
        return "USB DIAG REPORT ERROR";
    case JR_EVENTLOG407_EVENT_DIAG_BUNDLE_OK:
        return "DIAG BUNDLE OK";
    case JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR:
        return "DIAG BUNDLE ERROR";
    case JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_OK:
        return "DISPLAY TEST REPORT OK";
    case JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR:
        return "DISPLAY TEST REPORT ERROR";
    case JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_OK:
        return "USB MONITOR REPORT OK";
    case JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR:
        return "USB MONITOR REPORT ERROR";
    case JR_EVENTLOG407_EVENT_USBMONITOR_RESET_OK:
        return "USB MONITOR RESET OK";
    case JR_EVENTLOG407_EVENT_USBMONITOR_RESET_ERROR:
        return "USB MONITOR RESET ERROR";
    case JR_EVENTLOG407_EVENT_DASHBOARD_FLAP:
        return "DASHBOARD FLAP";
    case JR_EVENTLOG407_EVENT_FRONT_FLAP:
        return "FRONT FLAP";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK:
        return "USB TRANSITION REPORT OK";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR:
        return "USB TRANSITION REPORT ERROR";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_OK:
        return "USB TRANSITION CLEAR OK";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_ERROR:
        return "USB TRANSITION CLEAR ERROR";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_OK:
        return "USB TRANSITION RESTORE OK";
    case JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR:
        return "USB TRANSITION RESTORE ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_CHECK_OK:
        return "INSTALL CHECK OK";
    case JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR:
        return "INSTALL CHECK ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_INIT_OK:
        return "INSTALL INIT OK";
    case JR_EVENTLOG407_EVENT_INSTALL_INIT_ERROR:
        return "INSTALL INIT ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_LOAD_OK:
        return "INSTALL LOAD OK";
    case JR_EVENTLOG407_EVENT_INSTALL_LOAD_ERROR:
        return "INSTALL LOAD ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_OK:
        return "INSTALL VALIDATE OK";
    case JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_ERROR:
        return "INSTALL VALIDATE ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK:
        return "INSTALL WRITE OK";
    case JR_EVENTLOG407_EVENT_INSTALL_WRITE_ERROR:
        return "INSTALL WRITE ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_BOOT_OK:
        return "INSTALL BOOT OK";
    case JR_EVENTLOG407_EVENT_INSTALL_BOOT_ERROR:
        return "INSTALL BOOT ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_OK:
        return "INSTALL CONFIRM OK";
    case JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_ERROR:
        return "INSTALL CONFIRM ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK:
        return "INSTALL RECOVER OK";
    case JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR:
        return "INSTALL RECOVER ERROR";
    case JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK:
        return "INSTALL REPORT OK";
    case JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR:
        return "INSTALL REPORT ERROR";
    default: return "EVENT";
    }
}

enum { SEVERITY_INFO = 0, SEVERITY_WARN = 1, SEVERITY_ERROR = 2 };

static int event_severity(unsigned type, int32_t code)
{
    switch (type) {
    case JR_EVENTLOG407_EVENT_PND_ERROR:
    case JR_EVENTLOG407_EVENT_STARTUP_ERROR:
    case JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_ERROR:
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_INVALID:
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_ERROR:
    case JR_EVENTLOG407_EVENT_LOG_EXPORT_ERROR:
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_INVALID:
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_ERROR:
    case JR_EVENTLOG407_EVENT_SETTINGS_RESET_ERROR:
    case JR_EVENTLOG407_EVENT_STATUS_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_SELFTEST_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_USBDIAG_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_DIAG_BUNDLE_ERROR:
    case JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_USBMONITOR_RESET_ERROR:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_ERROR:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_ERROR:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_CHECK_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_INIT_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_LOAD_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_WRITE_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_BOOT_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_RECOVER_ERROR:
    case JR_EVENTLOG407_EVENT_INSTALL_REPORT_ERROR:
        return SEVERITY_ERROR;
    case JR_EVENTLOG407_EVENT_IPHONE_CONNECT:
    case JR_EVENTLOG407_EVENT_SETTINGS_BACKUP_OK:
    case JR_EVENTLOG407_EVENT_LOG_EXPORT_OK:
    case JR_EVENTLOG407_EVENT_LOG_RESTORE_OK:
    case JR_EVENTLOG407_EVENT_SETTINGS_RESET_OK:
    case JR_EVENTLOG407_EVENT_STATUS_REPORT_OK:
    case JR_EVENTLOG407_EVENT_SELFTEST_REPORT_OK:
    case JR_EVENTLOG407_EVENT_USBDIAG_REPORT_OK:
    case JR_EVENTLOG407_EVENT_DIAG_BUNDLE_OK:
    case JR_EVENTLOG407_EVENT_DISPLAYTEST_REPORT_OK:
    case JR_EVENTLOG407_EVENT_USBMONITOR_REPORT_OK:
    case JR_EVENTLOG407_EVENT_USBMONITOR_RESET_OK:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_REPORT_OK:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_CLEAR_OK:
    case JR_EVENTLOG407_EVENT_USBTRANSITION_RESTORE_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_CHECK_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_INIT_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_LOAD_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_VALIDATE_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_WRITE_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_BOOT_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_CONFIRM_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_RECOVER_OK:
    case JR_EVENTLOG407_EVENT_INSTALL_REPORT_OK:
        return SEVERITY_INFO;
    case JR_EVENTLOG407_EVENT_SETTINGS_RESTORE_OK:
        return code ? SEVERITY_WARN : SEVERITY_INFO;
    case JR_EVENTLOG407_EVENT_DASHBOARD_PORT:
    case JR_EVENTLOG407_EVENT_FRONT_PORT:
        if (code == JR_EVENTLOG407_DASHBOARD_HEALTHY)
            return SEVERITY_INFO;
        if (code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR ||
            code == JR_EVENTLOG407_DASHBOARD_MISMATCH ||
            code == JR_EVENTLOG407_DASHBOARD_IO_ERROR)
            return SEVERITY_ERROR;
        return SEVERITY_WARN;
    default:
        return SEVERITY_WARN;
    }
}

static uint32_t severity_color(int severity)
{
    if (severity == SEVERITY_ERROR) return JR_EVENTLOGSCREEN407_RED;
    if (severity == SEVERITY_WARN) return JR_EVENTLOGSCREEN407_YELLOW;
    return JR_EVENTLOGSCREEN407_GREEN;
}

static void format_record_line1(char *out, size_t cap,
                                const struct jr_eventlog407_record *r)
{
    size_t used = 0;
    if (!out || !cap) return;
    out[0] = 0;
    append_text(out, cap, &used, "#");
    append_uint(out, cap, &used, r->sequence);
    append_text(out, cap, &used, " ");
    append_text(out, cap, &used, event_type_name(r->type));
    append_text(out, cap, &used, " x");
    append_uint(out, cap, &used, r->repeat);
}

static void format_record_line2(char *out, size_t cap,
                                const struct jr_eventlog407_record *r)
{
    size_t used = 0;
    if (!out || !cap) return;
    out[0] = 0;
    append_text(out, cap, &used, "T=");
    if (r->flags & JR_EVENTLOG407_FLAG_TIME) {
        append_uint(out, cap, &used, r->timestamp);
        append_text(out, cap, &used, "ms");
    } else {
        append_text(out, cap, &used, "--");
    }
    append_text(out, cap, &used, " C=");
    append_int(out, cap, &used, r->code);
}

static const char *status_label(const struct jr_eventlogscreen407 *s)
{
    if (!s->available) return "UNAVAILABLE";
    if (s->corrupt) return "CORRUPT";
    return "HEALTHY";
}

static uint32_t status_color(const struct jr_eventlogscreen407 *s)
{
    if (!s->available) return JR_EVENTLOGSCREEN407_YELLOW;
    if (s->corrupt) return JR_EVENTLOGSCREEN407_RED;
    return JR_EVENTLOGSCREEN407_GREEN;
}

static void render(struct jr_eventlogscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_eventlogscreen407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_y = margin;
    int content_y = header_y + 9 * header_scale + 4;
    int summary_h = height / 8;
    if (summary_h < 36) summary_h = 36;
    if (summary_h > 72) summary_h = 72;
    int footer_h = height / 12;
    if (footer_h < 16) footer_h = 16;
    if (footer_h > 36) footer_h = 36;
    int footer_y = height - margin - footer_h;
    int list_y = content_y + summary_h + 4;
    int list_h = footer_y - list_y - 2;
    if (list_h < JR_EVENTLOGSCREEN407_PAGE_ROWS * 12)
        list_h = JR_EVENTLOGSCREEN407_PAGE_ROWS * 12;
    int row_h = list_h / JR_EVENTLOGSCREEN407_PAGE_ROWS;
    if (row_h < 14) row_h = 14;

    o->clear(o->ctx, JR_EVENTLOGSCREEN407_BG);
    draw_centered(s, "Event Log", header_y, JR_EVENTLOGSCREEN407_WHITE,
                  header_scale);

    o->fill_rect(o->ctx, margin, content_y, width - margin * 2, summary_h,
                 JR_EVENTLOGSCREEN407_CARD);
    char records_text[32];
    size_t used = 0;
    records_text[0] = 0;
    append_text(records_text, sizeof records_text, &used, "RECORDS: ");
    append_uint(records_text, sizeof records_text, &used, s->count);
    draw_clamped(s, margin + 6, content_y + 5, records_text,
                 JR_EVENTLOGSCREEN407_WHITE, (width - margin * 2 - 12) / 6);
    const char *status = status_label(s);
    int status_scale = width >= 420 && summary_h >= 54 ? 2 : 1;
    int status_w = text_length(status) * 6 * status_scale;
    int status_x = width - margin - 6 - status_w;
    if (status_x < margin + 6) status_x = margin + 6;
    o->draw_text(o->ctx, status_x, content_y + 5, status, status_color(s),
                 status_scale);
    char page_text[32];
    used = 0;
    page_text[0] = 0;
    append_text(page_text, sizeof page_text, &used, "PAGE ");
    unsigned shown_page = s->page_count ? s->page + 1 : 1;
    unsigned shown_pages = s->page_count ? s->page_count : 1;
    append_uint(page_text, sizeof page_text, &used, shown_page);
    append_text(page_text, sizeof page_text, &used, "/");
    append_uint(page_text, sizeof page_text, &used, shown_pages);
    draw_clamped(s, margin + 6, content_y + 5 + 8 * status_scale + 3,
                 page_text, JR_EVENTLOGSCREEN407_GRAY,
                 (width - margin * 2 - 12) / 6);
    if (s->clear_failed) {
        const char *failed = "CLEAR FAILED";
        int failed_w = text_length(failed) * 6;
        int failed_x = width - margin - 6 - failed_w;
        if (failed_x < margin + 6) failed_x = margin + 6;
        o->draw_text(o->ctx, failed_x,
                     content_y + 5 + 8 * status_scale + 3, failed,
                     JR_EVENTLOGSCREEN407_RED, 1);
    }

    if (!s->available) {
        int message_y = list_y + list_h / 2 - 4;
        if (width >= 300)
            draw_centered(s, "EVENT LOG UNAVAILABLE", message_y,
                          JR_EVENTLOGSCREEN407_YELLOW, 1);
        else
            draw_centered(s, "EVENT LOG UNAVAILABLE", message_y,
                          JR_EVENTLOGSCREEN407_YELLOW, 1);
    } else if (!s->count) {
        int message_y = list_y + list_h / 2 - 4;
        int corrupt = s->corrupt;
        draw_centered(s, corrupt ? "LOG CORRUPT" : "NO EVENTS LOGGED",
                      message_y,
                      corrupt ? JR_EVENTLOGSCREEN407_RED :
                                JR_EVENTLOGSCREEN407_GRAY, 1);
    } else {
        int text_x = margin + 6;
        int text_w = width - margin - 6 - text_x;
        if (text_w < 36) text_w = 36;
        for (unsigned row = 0; row < JR_EVENTLOGSCREEN407_PAGE_ROWS; row++) {
            int index = (int)s->count - 1 -
                (int)(s->page * JR_EVENTLOGSCREEN407_PAGE_ROWS + row);
            if (index < 0) break;
            struct jr_eventlog407_record r = s->records[index];
            int y = list_y + (int)row * row_h;
            int card_h = row_h - 1;
            if (card_h < 8) card_h = 8;
            if (y + card_h > footer_y - 1) card_h = footer_y - 1 - y;
            if (card_h < 2) card_h = 2;
            uint32_t color = severity_color(event_severity(r.type, r.code));
            o->fill_rect(o->ctx, margin, y, width - margin * 2, card_h,
                         JR_EVENTLOGSCREEN407_CARD);
            int radius = row_h / 5;
            if (radius < 2) radius = 2;
            if (radius > 7) radius = 7;
            int cx = margin + radius + 4;
            int cy = y + row_h / 2;
            if (cx + radius >= width) cx = width - radius - 1;
            if (cy < radius) cy = radius;
            o->draw_circle(o->ctx, cx, cy, radius, 2, 1, color);
            int row_text_x = cx + radius + 4;
            if (row_text_x > width - margin - 12) row_text_x = margin + 2;
            int room = (width - margin - 6 - row_text_x) / 6;
            if (room < 1) room = 1;
            int line1 = y + (row_h >= 20 ? 3 : 1);
            int line2 = line1 + 9;
            if (line2 + 8 > y + card_h + 1) line2 = y + card_h - 8;
            if (line2 < line1) line2 = line1;
            char line1_text[64];
            char line2_text[32];
            format_record_line1(line1_text, sizeof line1_text, &r);
            format_record_line2(line2_text, sizeof line2_text, &r);
            draw_clamped(s, row_text_x, line1, line1_text, color, room);
            draw_clamped(s, row_text_x, line2, line2_text,
                         JR_EVENTLOGSCREEN407_WHITE, room);
        }
    }

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_EVENTLOGSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_EVENTLOGSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_EVENTLOGSCREEN407_WHITE, 1);
    const char *prev_label = "PREV";
    const char *next_label = "NEXT";
    const char *clear_label = s->clear_pending ? "CONFIRM" : "CLEAR";
    int compact = width < 360;
    int button_pad = compact ? 2 : 16;
    int gap = compact ? 2 : 6;
    int prev_w = text_length(prev_label) * 6 + button_pad * 2;
    int clear_w = text_length(clear_label) * 6 + button_pad * 2;
    int next_w = text_length(next_label) * 6 + button_pad * 2;
    if (prev_w < 20) prev_w = 20;
    if (clear_w < 20) clear_w = 20;
    if (next_w < 20) next_w = 20;
    int next_x = width - margin - next_w;
    int clear_x = next_x - gap - clear_w;
    int prev_x = clear_x - gap - prev_w;
    if (prev_x < margin + 4) {
        prev_x = margin + 4;
        clear_x = prev_x + prev_w + gap;
        next_x = clear_x + clear_w + gap;
    }
    s->prev_x = prev_x;
    s->prev_y = footer_y;
    s->prev_w = prev_w;
    s->prev_h = footer_h;
    s->clear_x = clear_x;
    s->clear_y = footer_y;
    s->clear_w = clear_w;
    s->clear_h = footer_h;
    s->next_x = next_x;
    s->next_y = footer_y;
    s->next_w = next_w;
    s->next_h = footer_h;
    int have_prev = s->page > 0;
    int have_next = s->page + 1 < s->page_count;
    o->fill_rect(o->ctx, prev_x, footer_y, prev_w, footer_h,
                 have_prev ? JR_EVENTLOGSCREEN407_BUTTON :
                             JR_EVENTLOGSCREEN407_CARD);
    o->fill_rect(o->ctx, clear_x, footer_y, clear_w, footer_h,
                 s->clear_pending ? JR_EVENTLOGSCREEN407_BUTTON_ACTIVE :
                                    JR_EVENTLOGSCREEN407_BUTTON);
    o->fill_rect(o->ctx, next_x, footer_y, next_w, footer_h,
                 have_next ? JR_EVENTLOGSCREEN407_BUTTON :
                             JR_EVENTLOGSCREEN407_CARD);
    int prev_text_x = prev_x + (prev_w - text_length(prev_label) * 6) / 2;
    int clear_text_x = clear_x + (clear_w - text_length(clear_label) * 6) / 2;
    int next_text_x = next_x + (next_w - text_length(next_label) * 6) / 2;
    if (prev_text_x < 0) prev_text_x = 0;
    if (clear_text_x < 0) clear_text_x = 0;
    if (next_text_x < 0) next_text_x = 0;
    o->draw_text(o->ctx, prev_text_x, hint_y, prev_label,
                 have_prev ? JR_EVENTLOGSCREEN407_WHITE :
                             JR_EVENTLOGSCREEN407_GRAY, 1);
    o->draw_text(o->ctx, clear_text_x, hint_y, clear_label,
                 JR_EVENTLOGSCREEN407_WHITE, 1);
    o->draw_text(o->ctx, next_text_x, hint_y, next_label,
                 have_next ? JR_EVENTLOGSCREEN407_WHITE :
                             JR_EVENTLOGSCREEN407_GRAY, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

static void update_page_count(struct jr_eventlogscreen407 *s)
{
    if (!s) return;
    s->page_count = s->count ?
        (s->count + JR_EVENTLOGSCREEN407_PAGE_ROWS - 1) /
            JR_EVENTLOGSCREEN407_PAGE_ROWS : 1;
    if (!s->page_count) s->page_count = 1;
    if (s->page >= s->page_count) s->page = s->page_count - 1;
}

int jr_eventlogscreen407_init(struct jr_eventlogscreen407 *s,
                              const struct jr_eventlogscreen407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        !ops->touch_read || !ops->read_log || !ops->clear_log ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096)
        return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->timeout_ms = ops->timeout_ms ? ops->timeout_ms :
        JR_EVENTLOGSCREEN407_DEFAULT_TIMEOUT_MS;
    s->key_debounce_ms = ops->key_debounce_ms ? ops->key_debounce_ms : 20;
    return 0;
}

int jr_eventlogscreen407_running(const struct jr_eventlogscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

static int load_snapshot(struct jr_eventlogscreen407 *s)
{
    if (!s || !s->active || !s->ops || !s->ops->read_log) return 0;
    struct jr_eventlogscreen407_snapshot snap;
    clear_bytes(&snap, sizeof snap);
    int ok = s->ops->read_log(s->ops->ctx, &snap) == 1;
    if (!ok) s->snapshot_errors++;
    clear_bytes(s->records, sizeof s->records);
    s->available = 0;
    s->corrupt = 0;
    s->count = 0;
    if (ok) {
        s->available = snap.available ? 1 : 0;
        s->corrupt = snap.corrupt ? 1 : 0;
        unsigned count = snap.count;
        if (count > JR_EVENTLOGSCREEN407_MAX_RECORDS)
            count = JR_EVENTLOGSCREEN407_MAX_RECORDS;
        s->count = count;
        for (unsigned i = 0; i < count; i++)
            s->records[i] = snap.records[i];
    }
    return ok;
}

int jr_eventlogscreen407_open(struct jr_eventlogscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    (void)load_snapshot(s);
    s->page = 0;
    update_page_count(s);
    s->open = 1;
    s->touch_down = 0;
    s->clear_pending = 0;
    s->clear_failed = 0;
    for (unsigned key = 0; key < 2; key++) {
        s->key_stable[key] = 0;
        s->key_candidate[key] = 0;
        s->key_candidate_valid[key] = 0;
        s->key_candidate_since[key] = 0;
    }
    s->opened_ms = s->ops->time_ms ? s->ops->time_ms(s->ops->ctx) : 0;
    render(s);
    return 1;
}

int jr_eventlogscreen407_close(struct jr_eventlogscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    s->clear_pending = 0;
    return was_open;
}

static void run_clear(struct jr_eventlogscreen407 *s)
{
    s->clear_attempts++;
    s->clear_pending = 0;
    if (s->ops->clear_log(s->ops->ctx) == 1) {
        s->clear_ok++;
        s->clear_failed = 0;
        (void)load_snapshot(s);
        s->page = 0;
        update_page_count(s);
    } else {
        s->clear_errors++;
        s->clear_failed = 1;
    }
    render(s);
}

static int change_page(struct jr_eventlogscreen407 *s, int delta)
{
    if (!s || !s->active || !s->open) return 0;
    int max_page = (int)s->page_count - 1;
    if (max_page < 0) max_page = 0;
    int page = (int)s->page + delta;
    if (page < 0) page = 0;
    if (page > max_page) page = max_page;
    if (page == (int)s->page) return 0;
    s->page = (unsigned)page;
    s->page_changes++;
    render(s);
    return 1;
}

static void press_page_key(struct jr_eventlogscreen407 *s, unsigned key)
{
    s->key_events++;
    if (key == 0) (void)change_page(s, -1);
    else (void)change_page(s, 1);
}

int jr_eventlogscreen407_update(struct jr_eventlogscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    int have_time = s->ops->time_ms != NULL;
    uint32_t now = have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    if (have_time && s->timeout_ms &&
        (uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
        s->timeouts++;
        (void)jr_eventlogscreen407_close(s);
        return 0;
    }
    if (s->ops->keys_read) {
        int keys = s->ops->keys_read(s->ops->ctx);
        if (keys < 0 || keys > JR_EVENTLOGSCREEN407_KEY_MASK) {
            s->key_errors++;
            return -1;
        }
        if (have_time) {
            for (unsigned key = 0; key < 2; key++) {
                int raw = (keys & (1 << key)) ? 1 : 0;
                if (raw == s->key_stable[key]) {
                    s->key_candidate_valid[key] = 0;
                } else if (!s->key_candidate_valid[key]) {
                    s->key_candidate[key] = raw;
                    s->key_candidate_valid[key] = 1;
                    s->key_candidate_since[key] = now;
                } else if (s->key_candidate[key] != raw) {
                    s->key_candidate[key] = raw;
                    s->key_candidate_since[key] = now;
                } else if ((uint32_t)(now -
                                      s->key_candidate_since[key]) >=
                           s->key_debounce_ms) {
                    s->key_stable[key] = raw;
                    s->key_candidate_valid[key] = 0;
                    if (raw) press_page_key(s, key);
                }
            }
        } else {
            for (unsigned key = 0; key < 2; key++) {
                int raw = (keys & (1 << key)) ? 1 : 0;
                if (raw && !s->key_stable[key]) press_page_key(s, key);
                s->key_stable[key] = raw;
            }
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
        int in_prev = (int)x >= s->prev_x && (int)y >= s->prev_y &&
            (int)x < s->prev_x + s->prev_w &&
            (int)y < s->prev_y + s->prev_h;
        int in_clear = (int)x >= s->clear_x && (int)y >= s->clear_y &&
            (int)x < s->clear_x + s->clear_w &&
            (int)y < s->clear_y + s->clear_h;
        int in_next = (int)x >= s->next_x && (int)y >= s->next_y &&
            (int)x < s->next_x + s->next_w &&
            (int)y < s->next_y + s->next_h;
        if (in_clear) {
            if (!s->clear_pending) {
                s->clear_pending = 1;
                s->clear_failed = 0;
                render(s);
            } else {
                run_clear(s);
            }
        } else {
            int cancelled = s->clear_pending;
            if (cancelled) s->clear_pending = 0;
            if (in_prev) {
                if (!change_page(s, -1) && cancelled) render(s);
            } else if (in_next) {
                if (!change_page(s, 1) && cancelled) render(s);
            } else if (cancelled) {
                render(s);
            }
        }
    }
    return 1;
}
