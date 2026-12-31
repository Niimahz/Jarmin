#include "usbtransitionscreen407.h"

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

static void append_int(char *buf, size_t cap, size_t *used, int value)
{
    if (!buf || !used) return;
    if (value < 0) {
        append_text(buf, cap, used, "-");
        append_uint(buf, cap, used, (unsigned)(-(value + 1)) + 1u);
    } else {
        append_uint(buf, cap, used, (unsigned)value);
    }
}

static void draw_clamped(struct jr_usbtransitionscreen407 *s, int x, int y,
                         const char *text, uint32_t color, int max_chars)
{
    if (!s || !s->ops || !s->ops->draw_text || !text || max_chars <= 0)
        return;
    char buffer[96];
    int n = 0;
    while (text[n] && n < max_chars && n + 1 < (int)sizeof buffer) {
        buffer[n] = text[n];
        n++;
    }
    buffer[n] = 0;
    if (n) s->ops->draw_text(s->ops->ctx, x, y, buffer, color, 1);
}

static void draw_centered(struct jr_usbtransitionscreen407 *s,
                          const char *text, int y, uint32_t color, int scale)
{
    const struct jr_usbtransitionscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void draw_action_label(struct jr_usbtransitionscreen407 *s, int x,
                              int y, int w, int h, const char *label,
                              uint32_t color)
{
    const struct jr_usbtransitionscreen407_ops *o = s->ops;
    int scale = s->width >= 420 && h >= 20 ? 2 : 1;
    int label_w = text_length(label) * 6 * scale;
    if (label_w > w - 4) {
        scale = 1;
        label_w = text_length(label) * 6;
    }
    int label_y = y + (h - 8 * scale) / 2;
    if (label_y < y + 1) label_y = y + 1;
    int label_x = x + (w - label_w) / 2;
    if (label_x < 0) label_x = 0;
    if (label_w <= w - 4)
        o->draw_text(o->ctx, label_x, label_y, label, color, scale);
    else
        draw_clamped(s, x + 4, label_y, label, color, (w - 8) / 6);
}

static int is_port_event(unsigned type)
{
    return type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT ||
        type == JR_EVENTLOG407_EVENT_FRONT_PORT;
}

static const char *port_name(unsigned type)
{
    if (type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT) return "DASHBOARD";
    if (type == JR_EVENTLOG407_EVENT_FRONT_PORT) return "FRONT";
    return "PORT";
}

static const char *state_name(int code)
{
    switch (code) {
    case JR_EVENTLOG407_DASHBOARD_HEALTHY: return "ok";
    case JR_EVENTLOG407_DASHBOARD_PENDING: return "pending";
    case JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR: return "route error";
    case JR_EVENTLOG407_DASHBOARD_MISMATCH: return "gen mismatch";
    case JR_EVENTLOG407_DASHBOARD_NOT_READY: return "not ready";
    case JR_EVENTLOG407_DASHBOARD_IO_ERROR: return "io error";
    case JR_EVENTLOG407_DASHBOARD_UNAVAILABLE: return "unavailable";
    default: return "disabled";
    }
}

static uint32_t state_color(int code)
{
    if (code == JR_EVENTLOG407_DASHBOARD_HEALTHY)
        return JR_USBTRANSITIONSCREEN407_GREEN;
    if (code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR ||
        code == JR_EVENTLOG407_DASHBOARD_MISMATCH ||
        code == JR_EVENTLOG407_DASHBOARD_IO_ERROR)
        return JR_USBTRANSITIONSCREEN407_RED;
    return JR_USBTRANSITIONSCREEN407_YELLOW;
}

static int state_is_error(int code)
{
    return code == JR_EVENTLOG407_DASHBOARD_ROUTE_ERROR ||
        code == JR_EVENTLOG407_DASHBOARD_MISMATCH ||
        code == JR_EVENTLOG407_DASHBOARD_IO_ERROR;
}

static const char *filter_name(int filter)
{
    switch (filter) {
    case JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD: return "DASHBOARD";
    case JR_USBTRANSITIONSCREEN407_FILTER_FRONT: return "FRONT";
    default: return "ALL";
    }
}

static int record_matches(const struct jr_usbtransitionscreen407 *s,
                          const struct jr_eventlog407_record *r)
{
    if (!is_port_event(r->type)) return 0;
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD)
        return r->type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT;
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_FRONT)
        return r->type == JR_EVENTLOG407_EVENT_FRONT_PORT;
    return 1;
}

static int filtered_record_newest(const struct jr_usbtransitionscreen407 *s,
                                  unsigned index,
                                  struct jr_eventlog407_record *out)
{
    unsigned seen = 0;
    for (int i = (int)s->count - 1; i >= 0; i--) {
        if (!record_matches(s, &s->records[i])) continue;
        if (seen == index) {
            if (out) *out = s->records[i];
            return 1;
        }
        seen++;
    }
    return 0;
}

static const char *status_text(const struct jr_usbtransitionscreen407 *s)
{
    if (!s->ops || !s->ops->touch_read) return "TOUCH CALLBACK MISSING";
    if (!s->ops->read_log) return "LOG CALLBACK MISSING";
    if (!s->available) return "LOG UNAVAILABLE";
    if (s->corrupt) return "LOG CORRUPT";
    return NULL;
}

static uint32_t status_color(const struct jr_usbtransitionscreen407 *s)
{
    if (s->ops && s->ops->read_log && s->available && s->corrupt)
        return JR_USBTRANSITIONSCREEN407_RED;
    return JR_USBTRANSITIONSCREEN407_YELLOW;
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK:
        return "REPORT SAVED";
    case JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED:
        return "EXPORT FAILED";
    case JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE:
        return "USB NOT CONFIGURED";
    default:
        return "";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK)
        return JR_USBTRANSITIONSCREEN407_GREEN;
    if (feedback == JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED)
        return JR_USBTRANSITIONSCREEN407_RED;
    if (feedback == JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE)
        return JR_USBTRANSITIONSCREEN407_YELLOW;
    return JR_USBTRANSITIONSCREEN407_GRAY;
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
    append_text(out, cap, &used, port_name(r->type));
    append_text(out, cap, &used, " ");
    append_text(out, cap, &used, state_name(r->code));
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

static void format_port_stats(
    char *out, size_t cap, const char *label,
    const struct jr_usbtransitionscreen407_stats *stats, int valid)
{
    size_t used = 0;
    if (!out || !cap) return;
    out[0] = 0;
    append_text(out, cap, &used, label);
    append_text(out, cap, &used, ": ");
    if (!valid || !stats) {
        append_text(out, cap, &used, "-- EV, -- ERR, LAST --");
        return;
    }
    append_uint(out, cap, &used, stats->total);
    append_text(out, cap, &used, " EV, ");
    append_uint(out, cap, &used, stats->errors);
    append_text(out, cap, &used, " ERR, LAST ");
    if (stats->have_time) {
        append_uint(out, cap, &used, stats->last_ms);
        append_text(out, cap, &used, "ms");
    } else {
        append_text(out, cap, &used, "--");
    }
}

static int port_stats_active(const struct jr_usbtransitionscreen407 *s,
                             unsigned port)
{
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_DASHBOARD)
        return port == JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD;
    if (s->filter == JR_USBTRANSITIONSCREEN407_FILTER_FRONT)
        return port == JR_USBTRANSITIONSCREEN407_PORT_FRONT;
    return 1;
}

static void render(struct jr_usbtransitionscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_usbtransitionscreen407_ops *o = s->ops;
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
    int summary_y = msg_y + msg_h + 2;
    int summary_h = height / 8;
    if (summary_h < 54) summary_h = 54;
    if (summary_h > 96) summary_h = 96;
    int footer_h = height / 12;
    if (footer_h < 16) footer_h = 16;
    if (footer_h > 36) footer_h = 36;
    int footer_y = height - margin - footer_h;
    int actions_h = height / 22;
    if (actions_h < 16) actions_h = 16;
    if (actions_h > 24) actions_h = 24;
    int actions_y = footer_y - actions_h - 2;
    int list_y = summary_y + summary_h + 4;
    int list_h = actions_y - list_y - 2;
    if (list_h < JR_USBTRANSITIONSCREEN407_PAGE_ROWS * 12)
        list_h = JR_USBTRANSITIONSCREEN407_PAGE_ROWS * 12;
    int row_h = list_h / JR_USBTRANSITIONSCREEN407_PAGE_ROWS;
    if (row_h < 14) row_h = 14;

    o->clear(o->ctx, JR_USBTRANSITIONSCREEN407_BG);
    draw_centered(s, "USB Port Transitions", header_y,
                  JR_USBTRANSITIONSCREEN407_WHITE, header_scale);
    if (s->clear_failed) {
        draw_centered(s, "CLEAR FAILED", msg_y,
                      JR_USBTRANSITIONSCREEN407_RED, 1);
    } else if (s->feedback != JR_USBTRANSITIONSCREEN407_FEEDBACK_READY) {
        draw_centered(s, feedback_text(s->feedback), msg_y,
                      feedback_color(s->feedback), 1);
    } else {
        const char *status = status_text(s);
        if (status) draw_centered(s, status, msg_y, status_color(s), 1);
    }

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_USBTRANSITIONSCREEN407_CARD);
    int summary_room = (width - margin * 2 - 12) / 6;
    if (summary_room < 8) summary_room = 8;
    char shown_text[32];
    size_t used = 0;
    shown_text[0] = 0;
    append_text(shown_text, sizeof shown_text, &used, "SHOWING: ");
    append_uint(shown_text, sizeof shown_text, &used, s->shown_count);
    draw_clamped(s, margin + 6, summary_y + 5, shown_text,
                 JR_USBTRANSITIONSCREEN407_WHITE, summary_room);
    char filter_text[32];
    used = 0;
    filter_text[0] = 0;
    append_text(filter_text, sizeof filter_text, &used, "FILTER: ");
    append_text(filter_text, sizeof filter_text, &used, filter_name(s->filter));
    int filter_scale = width >= 420 && summary_h >= 54 ? 2 : 1;
    int filter_text_w = text_length(filter_text) * 6 * filter_scale;
    int filter_text_x = width - margin - 6 - filter_text_w;
    if (filter_text_x < margin + 6) {
        filter_scale = 1;
        filter_text_w = text_length(filter_text) * 6;
        filter_text_x = width - margin - 6 - filter_text_w;
        if (filter_text_x < margin + 6) filter_text_x = margin + 6;
    }
    o->draw_text(o->ctx, filter_text_x, summary_y + 5, filter_text,
                 JR_USBTRANSITIONSCREEN407_YELLOW, filter_scale);
    char page_text[32];
    used = 0;
    page_text[0] = 0;
    append_text(page_text, sizeof page_text, &used, "PAGE ");
    unsigned shown_page = s->page_count ? s->page + 1 : 1;
    unsigned shown_pages = s->page_count ? s->page_count : 1;
    append_uint(page_text, sizeof page_text, &used, shown_page);
    append_text(page_text, sizeof page_text, &used, "/");
    append_uint(page_text, sizeof page_text, &used, shown_pages);
    draw_clamped(s, margin + 6,
                 summary_y + 5 + 8 * filter_scale + 3, page_text,
                 JR_USBTRANSITIONSCREEN407_GRAY, summary_room);
    int stats_valid = s->ops->read_log && s->available && !s->corrupt;
    int stats_y = summary_y + 5 + 8 * filter_scale + 3 + 8 + 2;
    char dash_stats[64];
    char front_stats[64];
    format_port_stats(dash_stats, sizeof dash_stats, "DASHBOARD",
                      &s->stats[JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD],
                      stats_valid);
    format_port_stats(front_stats, sizeof front_stats, "FRONT",
                      &s->stats[JR_USBTRANSITIONSCREEN407_PORT_FRONT],
                      stats_valid);
    draw_clamped(s, margin + 6, stats_y, dash_stats,
                 stats_valid &&
                     port_stats_active(
                         s, JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD) ?
                     JR_USBTRANSITIONSCREEN407_WHITE :
                     JR_USBTRANSITIONSCREEN407_GRAY,
                 summary_room);
    draw_clamped(s, margin + 6, stats_y + 10, front_stats,
                 stats_valid &&
                     port_stats_active(
                         s, JR_USBTRANSITIONSCREEN407_PORT_FRONT) ?
                     JR_USBTRANSITIONSCREEN407_WHITE :
                     JR_USBTRANSITIONSCREEN407_GRAY,
                 summary_room);

    int message_y = list_y + list_h / 2 - 4;
    const char *message = NULL;
    uint32_t message_color = JR_USBTRANSITIONSCREEN407_YELLOW;
    if (!s->ops->read_log) {
        message = "LOG CALLBACK MISSING";
    } else if (!s->available) {
        message = "LOG UNAVAILABLE";
    } else if (!s->count) {
        if (s->corrupt) {
            message = "LOG CORRUPT";
            message_color = JR_USBTRANSITIONSCREEN407_RED;
        } else if (s->ports_cleared) {
            message = "NO PORT TRANSITIONS";
            message_color = JR_USBTRANSITIONSCREEN407_GRAY;
        } else {
            message = "NO EVENTS LOGGED";
            message_color = JR_USBTRANSITIONSCREEN407_GRAY;
        }
    } else if (!s->shown_count) {
        message = "NO PORT TRANSITIONS";
        message_color = JR_USBTRANSITIONSCREEN407_GRAY;
    }
    if (message) {
        draw_centered(s, message, message_y, message_color, 1);
    } else {
        int text_x = margin + 6;
        int text_w = width - margin - 6 - text_x;
        if (text_w < 36) text_w = 36;
        for (unsigned row = 0;
             row < JR_USBTRANSITIONSCREEN407_PAGE_ROWS; row++) {
            unsigned index =
                s->page * JR_USBTRANSITIONSCREEN407_PAGE_ROWS + row;
            struct jr_eventlog407_record r;
            if (!filtered_record_newest(s, index, &r)) break;
            int y = list_y + (int)row * row_h;
            int card_h = row_h - 1;
            if (card_h < 8) card_h = 8;
            if (y + card_h > actions_y - 1) card_h = actions_y - 1 - y;
            if (card_h < 2) card_h = 2;
            uint32_t color = state_color(r.code);
            o->fill_rect(o->ctx, margin, y, width - margin * 2, card_h,
                         JR_USBTRANSITIONSCREEN407_CARD);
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
                         JR_USBTRANSITIONSCREEN407_WHITE, room);
        }
    }

    int action_gap = 4;
    int action_total_w = width - margin * 2;
    int action_scale = width >= 420 && actions_h >= 20 ? 2 : 1;
    int clear_w = text_length("CONFIRM") * 6 * action_scale + 16;
    if (clear_w > action_total_w / 2) clear_w = action_total_w / 2;
    int export_w = action_total_w - clear_w - action_gap;
    if (export_w < 40) export_w = 40;
    const char *clear_label = s->clear_pending ? "CONFIRM" : "CLEAR";
    const char *export_label = "EXPORT REPORT";
    s->export_x = margin;
    s->export_y = actions_y;
    s->export_w = export_w;
    s->export_h = actions_h;
    s->clear_x = margin + export_w + action_gap;
    s->clear_y = actions_y;
    s->clear_w = clear_w;
    s->clear_h = actions_h;
    o->fill_rect(o->ctx, s->export_x, s->export_y, s->export_w,
                 s->export_h, JR_USBTRANSITIONSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->clear_x, s->clear_y, s->clear_w,
                 s->clear_h, s->clear_pending ?
                     JR_USBTRANSITIONSCREEN407_BUTTON_ACTIVE :
                     JR_USBTRANSITIONSCREEN407_BUTTON);
    draw_action_label(s, s->export_x, s->export_y, s->export_w,
                      s->export_h, export_label,
                      JR_USBTRANSITIONSCREEN407_WHITE);
    draw_action_label(s, s->clear_x, s->clear_y, s->clear_w,
                      s->clear_h, clear_label,
                      JR_USBTRANSITIONSCREEN407_WHITE);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_USBTRANSITIONSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_USBTRANSITIONSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_USBTRANSITIONSCREEN407_WHITE, 1);
    const char *prev_label = "PREV";
    const char *filter_label = "FILTER";
    const char *next_label = "NEXT";
    int compact = width < 360;
    int button_pad = compact ? 2 : 16;
    int gap = compact ? 2 : 6;
    int prev_w = text_length(prev_label) * 6 + button_pad * 2;
    int filter_w = text_length(filter_label) * 6 + button_pad * 2;
    int next_w = text_length(next_label) * 6 + button_pad * 2;
    if (prev_w < 20) prev_w = 20;
    if (filter_w < 20) filter_w = 20;
    if (next_w < 20) next_w = 20;
    int next_x = width - margin - next_w;
    int filter_x_btn = next_x - gap - filter_w;
    int prev_x = filter_x_btn - gap - prev_w;
    if (prev_x < margin + 4) {
        prev_x = margin + 4;
        filter_x_btn = prev_x + prev_w + gap;
        next_x = filter_x_btn + filter_w + gap;
    }
    s->prev_x = prev_x;
    s->prev_y = footer_y;
    s->prev_w = prev_w;
    s->prev_h = footer_h;
    s->filter_x = filter_x_btn;
    s->filter_y = footer_y;
    s->filter_w = filter_w;
    s->filter_h = footer_h;
    s->next_x = next_x;
    s->next_y = footer_y;
    s->next_w = next_w;
    s->next_h = footer_h;
    int have_prev = s->page > 0;
    int have_next = s->page + 1 < s->page_count;
    o->fill_rect(o->ctx, prev_x, footer_y, prev_w, footer_h,
                 have_prev ? JR_USBTRANSITIONSCREEN407_BUTTON :
                             JR_USBTRANSITIONSCREEN407_CARD);
    o->fill_rect(o->ctx, filter_x_btn, footer_y, filter_w, footer_h,
                 JR_USBTRANSITIONSCREEN407_BUTTON_ACTIVE);
    o->fill_rect(o->ctx, next_x, footer_y, next_w, footer_h,
                 have_next ? JR_USBTRANSITIONSCREEN407_BUTTON :
                             JR_USBTRANSITIONSCREEN407_CARD);
    int prev_text_x = prev_x + (prev_w - text_length(prev_label) * 6) / 2;
    int filter_label_x =
        filter_x_btn + (filter_w - text_length(filter_label) * 6) / 2;
    int next_text_x = next_x + (next_w - text_length(next_label) * 6) / 2;
    if (prev_text_x < 0) prev_text_x = 0;
    if (filter_label_x < 0) filter_label_x = 0;
    if (next_text_x < 0) next_text_x = 0;
    o->draw_text(o->ctx, prev_text_x, hint_y, prev_label,
                 have_prev ? JR_USBTRANSITIONSCREEN407_WHITE :
                             JR_USBTRANSITIONSCREEN407_GRAY, 1);
    o->draw_text(o->ctx, filter_label_x, hint_y, filter_label,
                 JR_USBTRANSITIONSCREEN407_WHITE, 1);
    o->draw_text(o->ctx, next_text_x, hint_y, next_label,
                 have_next ? JR_USBTRANSITIONSCREEN407_WHITE :
                             JR_USBTRANSITIONSCREEN407_GRAY, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

static void update_stats(struct jr_usbtransitionscreen407 *s)
{
    if (!s) return;
    clear_bytes(s->stats, sizeof s->stats);
    if (!s->ops || !s->ops->read_log || !s->available || s->corrupt)
        return;
    for (unsigned i = 0; i < s->count; i++) {
        const struct jr_eventlog407_record *r = &s->records[i];
        unsigned port;
        if (r->type == JR_EVENTLOG407_EVENT_DASHBOARD_PORT)
            port = JR_USBTRANSITIONSCREEN407_PORT_DASHBOARD;
        else if (r->type == JR_EVENTLOG407_EVENT_FRONT_PORT)
            port = JR_USBTRANSITIONSCREEN407_PORT_FRONT;
        else
            continue;
        struct jr_usbtransitionscreen407_stats *st = &s->stats[port];
        st->total++;
        if (state_is_error(r->code)) st->errors++;
        if (r->flags & JR_EVENTLOG407_FLAG_TIME) {
            st->have_time = 1;
            st->last_ms = r->timestamp;
        } else {
            st->have_time = 0;
            st->last_ms = 0;
        }
    }
}

static void update_shown(struct jr_usbtransitionscreen407 *s)
{
    if (!s) return;
    update_stats(s);
    s->shown_count = 0;
    for (unsigned i = 0; i < s->count; i++)
        if (record_matches(s, &s->records[i])) s->shown_count++;
    s->page_count = s->shown_count ?
        (s->shown_count + JR_USBTRANSITIONSCREEN407_PAGE_ROWS - 1) /
            JR_USBTRANSITIONSCREEN407_PAGE_ROWS : 1;
    if (!s->page_count) s->page_count = 1;
    if (s->page >= s->page_count) s->page = s->page_count - 1;
}

int jr_usbtransitionscreen407_init(
    struct jr_usbtransitionscreen407 *s,
    const struct jr_usbtransitionscreen407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096)
        return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->timeout_ms = ops->timeout_ms ? ops->timeout_ms :
        JR_USBTRANSITIONSCREEN407_DEFAULT_TIMEOUT_MS;
    return 0;
}

int jr_usbtransitionscreen407_running(
    const struct jr_usbtransitionscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

static int load_snapshot(struct jr_usbtransitionscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    clear_bytes(s->records, sizeof s->records);
    s->available = 0;
    s->corrupt = 0;
    s->count = 0;
    if (!s->ops->read_log) return 0;
    struct jr_usbtransitionscreen407_snapshot snap;
    clear_bytes(&snap, sizeof snap);
    int ok = s->ops->read_log(s->ops->ctx, &snap) == 1;
    if (!ok) s->snapshot_errors++;
    if (!ok) return 0;
    s->available = snap.available ? 1 : 0;
    s->corrupt = snap.corrupt ? 1 : 0;
    unsigned count = snap.count;
    if (count > JR_USBTRANSITIONSCREEN407_MAX_RECORDS)
        count = JR_USBTRANSITIONSCREEN407_MAX_RECORDS;
    s->count = count;
    for (unsigned i = 0; i < count; i++) s->records[i] = snap.records[i];
    return ok;
}

int jr_usbtransitionscreen407_open(struct jr_usbtransitionscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->feedback = JR_USBTRANSITIONSCREEN407_FEEDBACK_READY;
    s->clear_pending = 0;
    s->clear_failed = 0;
    s->ports_cleared = 0;
    s->filter = JR_USBTRANSITIONSCREEN407_FILTER_ALL;
    s->page = 0;
    (void)load_snapshot(s);
    update_shown(s);
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    render(s);
    return 1;
}

int jr_usbtransitionscreen407_close(struct jr_usbtransitionscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    s->clear_pending = 0;
    return was_open;
}

static int change_page(struct jr_usbtransitionscreen407 *s, int delta)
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

static void cycle_filter(struct jr_usbtransitionscreen407 *s)
{
    s->filter = (s->filter + 1) % JR_USBTRANSITIONSCREEN407_FILTER_COUNT;
    s->page = 0;
    s->filter_changes++;
    update_shown(s);
    render(s);
}

static void run_clear(struct jr_usbtransitionscreen407 *s)
{
    s->clear_attempts++;
    s->clear_pending = 0;
    if (s->ops && s->ops->clear_ports &&
        s->ops->clear_ports(s->ops->ctx) == 1) {
        s->clear_ok++;
        s->clear_failed = 0;
        s->feedback = JR_USBTRANSITIONSCREEN407_FEEDBACK_READY;
        s->ports_cleared = 1;
        (void)load_snapshot(s);
        s->page = 0;
        update_shown(s);
    } else {
        s->clear_errors++;
        s->clear_failed = 1;
    }
    render(s);
}

int jr_usbtransitionscreen407_update(struct jr_usbtransitionscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_usbtransitionscreen407_close(s);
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
        int in_prev = (int)x >= s->prev_x && (int)y >= s->prev_y &&
            (int)x < s->prev_x + s->prev_w &&
            (int)y < s->prev_y + s->prev_h;
        int in_next = (int)x >= s->next_x && (int)y >= s->next_y &&
            (int)x < s->next_x + s->next_w &&
            (int)y < s->next_y + s->next_h;
        int in_filter = (int)x >= s->filter_x && (int)y >= s->filter_y &&
            (int)x < s->filter_x + s->filter_w &&
            (int)y < s->filter_y + s->filter_h;
        int in_export = (int)x >= s->export_x && (int)y >= s->export_y &&
            (int)x < s->export_x + s->export_w &&
            (int)y < s->export_y + s->export_h;
        int in_clear = (int)x >= s->clear_x && (int)y >= s->clear_y &&
            (int)x < s->clear_x + s->clear_w &&
            (int)y < s->clear_y + s->clear_h;
        if (in_clear) {
            if (!s->clear_pending) {
                s->clear_pending = 1;
                s->clear_failed = 0;
                render(s);
            } else {
                run_clear(s);
            }
            continue;
        }
        int cancelled = s->clear_pending;
        if (cancelled) s->clear_pending = 0;
        if (in_prev) {
            unsigned before = s->page_changes;
            (void)change_page(s, -1);
            if (cancelled && s->page_changes == before) render(s);
        } else if (in_next) {
            unsigned before = s->page_changes;
            (void)change_page(s, 1);
            if (cancelled && s->page_changes == before) render(s);
        } else if (in_filter) {
            cycle_filter(s);
        } else if (in_export) {
            s->export_attempts++;
            int result = s->ops->export_report ?
                s->ops->export_report(s->ops->ctx) : -1;
            if (result == 1) {
                s->export_ok++;
                s->feedback =
                    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_OK;
            } else if (result < 0) {
                s->export_unavailable++;
                s->feedback =
                    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE;
            } else {
                s->export_errors++;
                s->feedback =
                    JR_USBTRANSITIONSCREEN407_FEEDBACK_EXPORT_FAILED;
            }
            render(s);
        } else if (cancelled) {
            render(s);
        }
    }
    return 1;
}

int jr_usbtransitionscreen407_feedback(
    const struct jr_usbtransitionscreen407 *s)
{
    return s && s->active ? s->feedback :
        JR_USBTRANSITIONSCREEN407_FEEDBACK_READY;
}
