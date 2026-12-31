#include "usbmonitorscreen407.h"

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

static void draw_clamped(struct jr_usbmonitorscreen407 *s, int x, int y,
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

static void draw_centered(struct jr_usbmonitorscreen407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_usbmonitorscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void draw_button_label(struct jr_usbmonitorscreen407 *s, int x, int y,
                              int w, const char *label, int scale)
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
                      JR_USBMONITORSCREEN407_WHITE, scale);
}

static const char *state_name(int state)
{
    switch (state) {
    case 1: return "ok";
    case 2: return "pending";
    case 3: return "route error";
    case 4: return "gen mismatch";
    case 5: return "not ready";
    case 6: return "io error";
    case 7: return "unavailable";
    case 0: return "disabled";
    default: return "waiting";
    }
}

static uint32_t state_color(int state)
{
    if (state == 1) return JR_USBMONITORSCREEN407_GREEN;
    if (state == 3 || state == 4 || state == 6)
        return JR_USBMONITORSCREEN407_RED;
    return JR_USBMONITORSCREEN407_YELLOW;
}

static const char *status_message(const struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->ops || !s->ops->collect || !s->available)
        return "MONITOR UNAVAILABLE";
    if (!s->ops->touch_read) return "TOUCH CALLBACK MISSING";
    if (!s->snapshot.monitor_enabled) return "MONITOR DISABLED";
    return "MONITOR ACTIVE";
}

static uint32_t status_color(const struct jr_usbmonitorscreen407 *s)
{
    if (s && s->available && s->ops && s->ops->collect &&
        s->ops->touch_read && s->snapshot.monitor_enabled)
        return JR_USBMONITORSCREEN407_GREEN;
    return JR_USBMONITORSCREEN407_YELLOW;
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK: return "REPORT SAVED";
    case JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED:
        return "EXPORT FAILED";
    case JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE:
        return "USB NOT CONFIGURED";
    case JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK: return "COUNTERS RESET";
    case JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED:
        return "RESET FAILED";
    case JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE:
        return "RESET UNAVAILABLE";
    default: return "";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK ||
        feedback == JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK)
        return JR_USBMONITORSCREEN407_GREEN;
    if (feedback == JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED ||
        feedback == JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED)
        return JR_USBMONITORSCREEN407_RED;
    if (feedback == JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE ||
        feedback == JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE)
        return JR_USBMONITORSCREEN407_YELLOW;
    return JR_USBMONITORSCREEN407_GRAY;
}

static const char *event_port_name(int port)
{
    if (port == 0) return "DASHBOARD";
    if (port == 1) return "FRONT";
    return "PORT";
}

static void render(struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_usbmonitorscreen407_ops *o = s->ops;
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
    int actions_h = height / 18;
    if (actions_h < 16) actions_h = 16;
    if (actions_h > 24) actions_h = 24;
    int actions_y = footer_y - actions_h - 2;
    if (actions_y < msg_y + msg_h) actions_y = msg_y + msg_h;
    int feedback_h = (s->reset_pending ||
        s->feedback != JR_USBMONITORSCREEN407_FEEDBACK_READY) ? 10 : 0;
    int cards_y = msg_y + msg_h + 2 + feedback_h;
    int available_h = actions_y - cards_y - 4;
    if (available_h < 70) available_h = 70;
    int recent_title_h = 10;
    int event_line_h = 11;
    int recent_h = recent_title_h +
        JR_USBMONITORSCREEN407_MAX_EVENTS * event_line_h;
    if (recent_h > available_h / 2) recent_h = available_h / 2;
    if (recent_h < recent_title_h + event_line_h)
        recent_h = recent_title_h + event_line_h;
    if (recent_h > available_h - 50)
        recent_h = available_h > 50 ? available_h - 50 :
            recent_title_h + event_line_h;
    int cards_h = available_h - recent_h - 4;
    if (cards_h < 50) cards_h = 50;
    int recent_y = cards_y + cards_h + 4;
    int gap = margin;
    if (gap < 4) gap = 4;
    if (gap > 12) gap = 12;
    int card_w = (width - margin * 2 - gap) / 2;
    if (card_w < 60) card_w = 60;

    o->clear(o->ctx, JR_USBMONITORSCREEN407_BG);
    draw_centered(s, "USB Port Monitor", header_y,
                  JR_USBMONITORSCREEN407_WHITE, header_scale);
    draw_centered(s, status_message(s), msg_y, status_color(s), 1);
    if (feedback_h) {
        if (s->reset_pending)
            draw_centered(s, "TAP AGAIN TO CONFIRM RESET", msg_y + msg_h,
                          JR_USBMONITORSCREEN407_YELLOW, 1);
        else
            draw_centered(s, feedback_text(s->feedback), msg_y + msg_h,
                          feedback_color(s->feedback), 1);
    }

    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        const struct jr_usbmonitorscreen407_port *p = &s->snapshot.ports[slot];
        if (!s->available) {
            static const struct jr_usbmonitorscreen407_port empty;
            p = &empty;
        }
        int x = margin + (int)slot * (card_w + gap);
        o->fill_rect(o->ctx, x, cards_y, card_w, cards_h,
                     JR_USBMONITORSCREEN407_CARD);
        int radius = 6;
        if (radius > card_w / 12) radius = card_w / 12;
        if (radius < 3) radius = 3;
        int cx = x + 8 + radius;
        int cy = cards_y + 10;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 1,
                       p->flapping ? JR_USBMONITORSCREEN407_RED :
                                     state_color(p->state));
        int title_x = cx + radius + 6;
        int title_room = (x + card_w - 6 - title_x) / 6;
        if (title_room < 1) {
            title_x = x + 6;
            title_room = (card_w - 12) / 6;
        }
        const char *title = slot == 0 ? "DASHBOARD (SLOT 0)" :
            "FRONT (SLOT 1)";
        draw_clamped(s, title_x, cards_y + 6, title,
                     JR_USBMONITORSCREEN407_WHITE, title_room);
        o->draw_line(o->ctx, x + 6, cards_y + 20, x + card_w - 6,
                     cards_y + 20, 1, JR_USBMONITORSCREEN407_GRAY);

        int rows_area = cards_h - 28;
        if (rows_area < 0) rows_area = 0;
        int line_h = rows_area / 6;
        if (line_h < 10) line_h = 10;
        if (line_h > 22) line_h = 22;
        int rows_total = line_h * 6;
        int row_y = cards_y + 24;
        if (rows_area > rows_total) row_y += (rows_area - rows_total) / 2;
        int row_x = x + 8;
        int max_chars = (card_w - 16) / 6;
        if (max_chars < 8) max_chars = 8;

        char last_buf[32];
        size_t used = 0;
        last_buf[0] = 0;
        append_text(last_buf, sizeof last_buf, &used, "LAST: ");
        append_text(last_buf, sizeof last_buf, &used, state_name(p->state));
        draw_clamped(s, row_x, row_y, last_buf, state_color(p->state),
                     max_chars);
        row_y += line_h;

        char time_buf[32];
        used = 0;
        time_buf[0] = 0;
        append_text(time_buf, sizeof time_buf, &used, "TIME: ");
        if (p->have_sample) {
            append_uint(time_buf, sizeof time_buf, &used,
                        (unsigned)p->last_ms);
            append_text(time_buf, sizeof time_buf, &used, "ms");
        } else {
            append_text(time_buf, sizeof time_buf, &used, "--");
        }
        draw_clamped(s, row_x, row_y, time_buf,
                     JR_USBMONITORSCREEN407_WHITE, max_chars);
        row_y += line_h;

        char probes_buf[32];
        used = 0;
        probes_buf[0] = 0;
        append_text(probes_buf, sizeof probes_buf, &used, "PROBES: ");
        append_uint(probes_buf, sizeof probes_buf, &used, p->probes);
        draw_clamped(s, row_x, row_y, probes_buf,
                     JR_USBMONITORSCREEN407_WHITE, max_chars);
        row_y += line_h;

        char trans_buf[32];
        used = 0;
        trans_buf[0] = 0;
        append_text(trans_buf, sizeof trans_buf, &used, "TRANS: ");
        append_uint(trans_buf, sizeof trans_buf, &used, p->transitions);
        draw_clamped(s, row_x, row_y, trans_buf,
                     JR_USBMONITORSCREEN407_WHITE, max_chars);
        row_y += line_h;

        char errors_buf[32];
        used = 0;
        errors_buf[0] = 0;
        append_text(errors_buf, sizeof errors_buf, &used, "ERRORS: ");
        append_uint(errors_buf, sizeof errors_buf, &used, p->errors);
        draw_clamped(s, row_x, row_y, errors_buf,
                     p->errors ? JR_USBMONITORSCREEN407_RED :
                                 JR_USBMONITORSCREEN407_GRAY,
                     max_chars);
        row_y += line_h;

        char flap_buf[40];
        used = 0;
        flap_buf[0] = 0;
        append_text(flap_buf, sizeof flap_buf, &used, "FLAP: ");
        if (p->flapping) {
            append_uint(flap_buf, sizeof flap_buf, &used, p->flap_count);
            append_text(flap_buf, sizeof flap_buf, &used, " T=");
            append_uint(flap_buf, sizeof flap_buf, &used,
                        (unsigned)p->flap_last_ms);
            append_text(flap_buf, sizeof flap_buf, &used, "ms");
        } else {
            append_text(flap_buf, sizeof flap_buf, &used, "--");
        }
        draw_clamped(s, row_x, row_y, flap_buf,
                     p->flapping ? JR_USBMONITORSCREEN407_RED :
                                   JR_USBMONITORSCREEN407_GRAY,
                     max_chars);
    }

    o->fill_rect(o->ctx, margin, recent_y, width - margin * 2, recent_h,
                 JR_USBMONITORSCREEN407_CARD);
    int recent_room = (width - margin * 2 - 12) / 6;
    if (recent_room < 8) recent_room = 8;
    draw_clamped(s, margin + 6, recent_y + 2, "RECENT TRANSITIONS",
                 JR_USBMONITORSCREEN407_WHITE, recent_room);
    int row_y = recent_y + 14;
    if (!s->available || !s->ops->collect || !s->snapshot.log_available) {
        draw_clamped(s, margin + 6, row_y, "LOG UNAVAILABLE",
                     JR_USBMONITORSCREEN407_YELLOW, recent_room);
    } else if (s->snapshot.log_corrupt) {
        draw_clamped(s, margin + 6, row_y, "LOG CORRUPT",
                     JR_USBMONITORSCREEN407_RED, recent_room);
    } else if (!s->snapshot.event_count) {
        draw_clamped(s, margin + 6, row_y, "NO RECENT TRANSITIONS",
                     JR_USBMONITORSCREEN407_GRAY, recent_room);
    } else {
        unsigned shown = s->snapshot.event_count;
        if (shown > JR_USBMONITORSCREEN407_MAX_EVENTS)
            shown = JR_USBMONITORSCREEN407_MAX_EVENTS;
        for (unsigned i = 0; i < shown; i++) {
            if (row_y + 8 > recent_y + recent_h - 1) break;
            const struct jr_usbmonitorscreen407_event *ev =
                &s->snapshot.events[i];
            char line[64];
            size_t used = 0;
            line[0] = 0;
            append_text(line, sizeof line, &used, event_port_name(ev->port));
            append_text(line, sizeof line, &used, ": ");
            append_text(line, sizeof line, &used, state_name(ev->state));
            if (ev->repeat > 1) {
                append_text(line, sizeof line, &used, " x");
                append_uint(line, sizeof line, &used, ev->repeat);
            }
            append_text(line, sizeof line, &used, " T=");
            if (ev->have_time) {
                append_uint(line, sizeof line, &used,
                            (unsigned)ev->timestamp);
                append_text(line, sizeof line, &used, "ms");
            } else {
                append_text(line, sizeof line, &used, "--");
            }
            draw_clamped(s, margin + 6, row_y, line,
                         state_color(ev->state), recent_room);
            row_y += event_line_h;
        }
    }

    int button_gap = margin;
    if (button_gap < 4) button_gap = 4;
    int total_w = width - margin * 2;
    int button_w = (total_w - button_gap * 2) / 3;
    if (button_w < 20) button_w = 20;
    int export_x = margin;
    int reset_x = export_x + button_w + button_gap;
    int refresh_x = reset_x + button_w + button_gap;
    if (refresh_x + button_w > width - margin) {
        button_w = width - margin - refresh_x;
        if (button_w < 20) button_w = 20;
    }
    s->export_x = export_x;
    s->export_y = actions_y;
    s->export_w = button_w;
    s->export_h = actions_h;
    s->reset_x = reset_x;
    s->reset_y = actions_y;
    s->reset_w = button_w;
    s->reset_h = actions_h;
    s->refresh_x = refresh_x;
    s->refresh_y = actions_y;
    s->refresh_w = button_w;
    s->refresh_h = actions_h;
    o->fill_rect(o->ctx, s->export_x, s->export_y, s->export_w, s->export_h,
                 JR_USBMONITORSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->reset_x, s->reset_y, s->reset_w, s->reset_h,
                 s->reset_pending ?
                 JR_USBMONITORSCREEN407_BUTTON_ACTIVE :
                 JR_USBMONITORSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->refresh_x, s->refresh_y, s->refresh_w,
                 s->refresh_h, JR_USBMONITORSCREEN407_BUTTON);
    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    if (button_scale == 2) {
        const int pad = 4;
        if (text_length("EXPORT REPORT") * 12 > button_w - pad ||
            text_length("RESET") * 12 > button_w - pad ||
            text_length("REFRESH") * 12 > button_w - pad)
            button_scale = 1;
    }
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    draw_button_label(s, s->export_x, label_y, s->export_w,
                      "EXPORT REPORT", button_scale);
    draw_button_label(s, s->reset_x, label_y, s->reset_w, "RESET",
                      button_scale);
    draw_button_label(s, s->refresh_x, label_y, s->refresh_w, "REFRESH",
                      button_scale);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_USBMONITORSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_USBMONITORSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_USBMONITORSCREEN407_WHITE, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_usbmonitorscreen407_init(struct jr_usbmonitorscreen407 *s,
                                const struct jr_usbmonitorscreen407_ops *ops)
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
        JR_USBMONITORSCREEN407_DEFAULT_TIMEOUT_MS;
    return 0;
}

int jr_usbmonitorscreen407_running(const struct jr_usbmonitorscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_usbmonitorscreen407_feedback(const struct jr_usbmonitorscreen407 *s)
{
    return s && s->active ? s->feedback :
        JR_USBMONITORSCREEN407_FEEDBACK_READY;
}

static void normalize_snapshot(struct jr_usbmonitorscreen407_snapshot *snap)
{
    for (unsigned slot = 0; slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
        if (snap->ports[slot].state < 0 || snap->ports[slot].state > 7)
            snap->ports[slot].state = 0;
        snap->ports[slot].flapping = snap->ports[slot].flapping ? 1 : 0;
    }
    if (snap->event_count > JR_USBMONITORSCREEN407_MAX_EVENTS)
        snap->event_count = JR_USBMONITORSCREEN407_MAX_EVENTS;
    for (unsigned i = 0; i < snap->event_count; i++) {
        if (snap->events[i].port < 0 || snap->events[i].port > 1)
            snap->events[i].port = 0;
        if (snap->events[i].state < 0 || snap->events[i].state > 7)
            snap->events[i].state = 0;
        if (!snap->events[i].repeat) snap->events[i].repeat = 1;
    }
}

int jr_usbmonitorscreen407_refresh(struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    clear_bytes(&s->snapshot, sizeof s->snapshot);
    int ok = 0;
    if (s->ops->collect) {
        ok = s->ops->collect(s->ops->ctx, &s->snapshot) == 1;
        if (ok) {
            normalize_snapshot(&s->snapshot);
        } else {
            clear_bytes(&s->snapshot, sizeof s->snapshot);
        }
    }
    if (ok) s->refreshes++;
    else s->collect_errors++;
    s->available = ok;
    s->have_time = s->ops->time_ms != NULL;
    s->last_refresh_ms = s->have_time ?
        s->ops->time_ms(s->ops->ctx) : 0;
    if (s->open) render(s);
    return ok;
}

int jr_usbmonitorscreen407_open(struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->feedback = JR_USBMONITORSCREEN407_FEEDBACK_READY;
    s->reset_pending = 0;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    (void)jr_usbmonitorscreen407_refresh(s);
    if (s->renders == 0) render(s);
    return 1;
}

int jr_usbmonitorscreen407_close(struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    s->reset_pending = 0;
    return was_open;
}

int jr_usbmonitorscreen407_update(struct jr_usbmonitorscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_usbmonitorscreen407_close(s);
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
        int in_refresh = (int)x >= s->refresh_x && (int)y >= s->refresh_y &&
            (int)x < s->refresh_x + s->refresh_w &&
            (int)y < s->refresh_y + s->refresh_h;
        int in_export = (int)x >= s->export_x && (int)y >= s->export_y &&
            (int)x < s->export_x + s->export_w &&
            (int)y < s->export_y + s->export_h;
        int in_reset = (int)x >= s->reset_x && (int)y >= s->reset_y &&
            (int)x < s->reset_x + s->reset_w &&
            (int)y < s->reset_y + s->reset_h;
        if (in_reset) {
            if (!s->reset_pending) {
                s->reset_pending = 1;
                render(s);
            } else {
                s->reset_pending = 0;
                s->reset_attempts++;
                int result = s->ops->reset_counters ?
                    s->ops->reset_counters(s->ops->ctx) : -1;
                if (result == 1) {
                    s->reset_ok++;
                    s->feedback =
                        JR_USBMONITORSCREEN407_FEEDBACK_RESET_OK;
                    for (unsigned slot = 0;
                         slot < JR_USBMONITORSCREEN407_PORTS; slot++) {
                        s->snapshot.ports[slot].probes = 0;
                        s->snapshot.ports[slot].transitions = 0;
                        s->snapshot.ports[slot].errors = 0;
                        s->snapshot.ports[slot].flapping = 0;
                        s->snapshot.ports[slot].flap_count = 0;
                        s->snapshot.ports[slot].flap_last_ms = 0;
                    }
                } else if (result < 0) {
                    s->reset_unavailable++;
                    s->feedback =
                        JR_USBMONITORSCREEN407_FEEDBACK_RESET_UNAVAILABLE;
                } else {
                    s->reset_errors++;
                    s->feedback =
                        JR_USBMONITORSCREEN407_FEEDBACK_RESET_FAILED;
                }
                render(s);
            }
        } else if (in_refresh) {
            s->reset_pending = 0;
            (void)jr_usbmonitorscreen407_refresh(s);
        } else if (in_export) {
            s->reset_pending = 0;
            s->export_attempts++;
            int result = s->ops->export_report ?
                s->ops->export_report(s->ops->ctx) : -1;
            if (result == 1) {
                s->export_ok++;
                s->feedback = JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_OK;
            } else if (result < 0) {
                s->export_unavailable++;
                s->feedback =
                    JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE;
            } else {
                s->export_errors++;
                s->feedback = JR_USBMONITORSCREEN407_FEEDBACK_EXPORT_FAILED;
            }
            render(s);
        } else if (s->reset_pending) {
            s->reset_pending = 0;
            render(s);
        }
    }
    return 1;
}
