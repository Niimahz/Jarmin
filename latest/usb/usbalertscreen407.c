#include "usbalertscreen407.h"
#include "usbtransitionreport407.h"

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

static void draw_clamped(struct jr_usbalertscreen407 *s, int x, int y,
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

static void draw_centered(struct jr_usbalertscreen407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_usbalertscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void draw_button_label(struct jr_usbalertscreen407 *s, int x, int y,
                              int w, const char *label, int scale)
{
    if (!s || !s->ops || !s->ops->draw_text || !label) return;
    int max_chars = (w - 4) / (6 * scale);
    if (max_chars < 1) max_chars = 1;
    char buffer[24];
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
                      JR_USBALERTSCREEN407_WHITE, scale);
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
    if (state == 1) return JR_USBALERTSCREEN407_GREEN;
    if (state == 3 || state == 4 || state == 6)
        return JR_USBALERTSCREEN407_RED;
    return JR_USBALERTSCREEN407_YELLOW;
}

static const char *trigger_name(int trigger)
{
    switch (trigger) {
    case 1: return "route error";
    case 2: return "io error";
    case 3: return "flap warning";
    default: return "--";
    }
}

static const char *export_name(int result)
{
    if (result == JR_USBTRANSITIONREPORT407_OK) return "ok";
    return jr_usbtransitionreport407_result_name(result);
}

static int error_state(int state)
{
    return state == 3 || state == 4 || state == 5 || state == 6 ||
        state == 7;
}

static int ports_alerting(const struct jr_usbalertscreen407 *s)
{
    if (!s) return 0;
    unsigned ports = 0;
    for (unsigned slot = 0; slot < JR_USBALERTSCREEN407_PORTS; slot++) {
        const struct jr_usbalertscreen407_port *p = &s->snapshot.ports[slot];
        if (!s->available) continue;
        if (error_state(p->state) || p->flapping) ports++;
    }
    return (int)ports;
}

static const char *status_message(struct jr_usbalertscreen407 *s)
{
    if (!s || !s->ops || !s->ops->collect || !s->available)
        return "MONITOR UNAVAILABLE";
    if (!s->ops->touch_read) return "TOUCH CALLBACK MISSING";
    if (!s->snapshot.monitor_enabled) return "MONITOR DISABLED";
    return ports_alerting(s) ? "ALERTS ACTIVE" : "NO ACTIVE ALERTS";
}

static uint32_t status_color(struct jr_usbalertscreen407 *s)
{
    if (s && s->available && s->ops && s->ops->collect &&
        s->ops->touch_read && s->snapshot.monitor_enabled)
        return ports_alerting(s) ? JR_USBALERTSCREEN407_RED :
            JR_USBALERTSCREEN407_GREEN;
    return JR_USBALERTSCREEN407_YELLOW;
}

static const char *port_name(int port)
{
    return port == 0 ? "DASHBOARD" : "FRONT";
}

static const char *event_name(int kind, int code)
{
    if (kind == JR_USBALERTSCREEN407_KIND_FLAP) return "flap warning";
    return state_name(code);
}

static void render_row(struct jr_usbalertscreen407 *s, int x, int y,
                       int max_chars, const char *label, const char *value,
                       uint32_t color)
{
    char line[48];
    size_t used = 0;
    line[0] = 0;
    append_text(line, sizeof line, &used, label);
    append_text(line, sizeof line, &used, value);
    draw_clamped(s, x, y, line, color, max_chars);
}

static void render(struct jr_usbalertscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_usbalertscreen407_ops *o = s->ops;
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
    int summary_y = msg_y + msg_h + 2;
    int summary_h = 34;
    int cards_y = summary_y + summary_h + 2;
    int available_h = actions_y - cards_y - 4;
    if (available_h < 70) available_h = 70;
    int recent_title_h = 10;
    int event_line_h = 11;
    int recent_h = recent_title_h +
        JR_USBALERTSCREEN407_MAX_ALERTS * event_line_h;
    if (recent_h > available_h / 2) recent_h = available_h / 2;
    if (recent_h < recent_title_h + event_line_h)
        recent_h = recent_title_h + event_line_h;
    int cards_h = available_h - recent_h - 4;
    if (cards_h < 50) cards_h = 50;
    int recent_y = cards_y + cards_h + 4;
    int gap = margin;
    if (gap < 4) gap = 4;
    if (gap > 12) gap = 12;
    int card_w = (width - margin * 2 - gap) / 2;
    if (card_w < 60) card_w = 60;

    o->clear(o->ctx, JR_USBALERTSCREEN407_BG);
    draw_centered(s, "USB Port Alerts", header_y, JR_USBALERTSCREEN407_WHITE,
                  header_scale);
    draw_centered(s, status_message(s), msg_y, status_color(s), 1);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_USBALERTSCREEN407_CARD);
    int summary_x = margin + 6;
    int summary_room = (width - margin * 2 - 12) / 6;
    if (summary_room < 8) summary_room = 8;
    char alert_buf[32];
    size_t used = 0;
    alert_buf[0] = 0;
    append_text(alert_buf, sizeof alert_buf, &used, "ACTIVE ALERTS: ");
    append_uint(alert_buf, sizeof alert_buf, &used,
                (unsigned)ports_alerting(s));
    draw_clamped(s, summary_x, summary_y + 3, alert_buf,
                 ports_alerting(s) ? JR_USBALERTSCREEN407_RED :
                     JR_USBALERTSCREEN407_GREEN, summary_room);

    char export_buf[48];
    used = 0;
    export_buf[0] = 0;
    if (!s->available) {
        append_text(export_buf, sizeof export_buf, &used, "EXPORT: --");
    } else if (!s->snapshot.export_enabled) {
        append_text(export_buf, sizeof export_buf, &used, "EXPORT DISABLED");
    } else if (!s->snapshot.export_valid) {
        append_text(export_buf, sizeof export_buf, &used, "NO EXPORT YET");
    } else {
        append_text(export_buf, sizeof export_buf, &used, "LAST EXPORT: ");
        append_text(export_buf, sizeof export_buf, &used,
                    export_name(s->snapshot.export_result));
        append_text(export_buf, sizeof export_buf, &used, " T=");
        append_uint(export_buf, sizeof export_buf, &used,
                    (unsigned)s->snapshot.export_ms);
        append_text(export_buf, sizeof export_buf, &used, "ms");
    }
    uint32_t export_color = JR_USBALERTSCREEN407_GRAY;
    if (s->available && s->snapshot.export_enabled &&
        s->snapshot.export_valid)
        export_color = s->snapshot.export_result ==
            JR_USBTRANSITIONREPORT407_OK ? JR_USBALERTSCREEN407_GREEN :
            JR_USBALERTSCREEN407_RED;
    draw_clamped(s, summary_x, summary_y + 13, export_buf, export_color,
                 summary_room);

    char trigger_buf[40];
    used = 0;
    trigger_buf[0] = 0;
    append_text(trigger_buf, sizeof trigger_buf, &used, "TRIGGER: ");
    if (s->available && s->snapshot.export_enabled &&
        s->snapshot.export_valid)
        append_text(trigger_buf, sizeof trigger_buf, &used,
                    trigger_name(s->snapshot.export_trigger));
    else
        append_text(trigger_buf, sizeof trigger_buf, &used, "--");
    draw_clamped(s, summary_x, summary_y + 23, trigger_buf,
                 JR_USBALERTSCREEN407_WHITE, summary_room);

    for (unsigned slot = 0; slot < JR_USBALERTSCREEN407_PORTS; slot++) {
        const struct jr_usbalertscreen407_port *p =
            &s->snapshot.ports[slot];
        if (!s->available) {
            static const struct jr_usbalertscreen407_port empty;
            p = &empty;
        }
        int x = margin + (int)slot * (card_w + gap);
        o->fill_rect(o->ctx, x, cards_y, card_w, cards_h,
                     JR_USBALERTSCREEN407_CARD);
        int radius = 6;
        if (radius > card_w / 12) radius = card_w / 12;
        if (radius < 3) radius = 3;
        int cx = x + 8 + radius;
        int cy = cards_y + 10;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 1,
                       p->flapping ? JR_USBALERTSCREEN407_RED :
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
                     JR_USBALERTSCREEN407_WHITE, title_room);
        o->draw_line(o->ctx, x + 6, cards_y + 20, x + card_w - 6,
                     cards_y + 20, 1, JR_USBALERTSCREEN407_GRAY);

        int rows_area = cards_h - 28;
        if (rows_area < 0) rows_area = 0;
        int line_h = rows_area / 5;
        if (line_h < 10) line_h = 10;
        if (line_h > 22) line_h = 22;
        int rows_total = line_h * 5;
        int row_y = cards_y + 24;
        if (rows_area > rows_total) row_y += (rows_area - rows_total) / 2;
        int row_x = x + 8;
        int max_chars = (card_w - 16) / 6;
        if (max_chars < 8) max_chars = 8;

        render_row(s, row_x, row_y, max_chars, "STATE: ",
                   state_name(p->state), state_color(p->state));
        row_y += line_h;

        const char *alert = p->last_alert[0] ? p->last_alert : "--";
        render_row(s, row_x, row_y, max_chars, "ALERT: ", alert,
                   p->last_alert[0] ? JR_USBALERTSCREEN407_RED :
                       JR_USBALERTSCREEN407_GRAY);
        row_y += line_h;

        char flap_buf[32];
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
                     p->flapping ? JR_USBALERTSCREEN407_RED :
                         JR_USBALERTSCREEN407_GRAY, max_chars);
        row_y += line_h;

        char port_export[48];
        used = 0;
        port_export[0] = 0;
        append_text(port_export, sizeof port_export, &used, "EXPORT: ");
        if (p->export_valid) {
            append_text(port_export, sizeof port_export, &used,
                        export_name(p->export_result));
            append_text(port_export, sizeof port_export, &used, " T=");
            append_uint(port_export, sizeof port_export, &used,
                        (unsigned)p->export_ms);
            append_text(port_export, sizeof port_export, &used, "ms");
        } else {
            append_text(port_export, sizeof port_export, &used, "--");
        }
        draw_clamped(s, row_x, row_y, port_export,
                     p->export_valid &&
                         p->export_result != JR_USBTRANSITIONREPORT407_OK ?
                         JR_USBALERTSCREEN407_RED :
                         JR_USBALERTSCREEN407_WHITE,
                     max_chars);
        row_y += line_h;

        char check_buf[32];
        used = 0;
        check_buf[0] = 0;
        append_text(check_buf, sizeof check_buf, &used, "CHECK: ");
        if (p->have_sample) {
            append_uint(check_buf, sizeof check_buf, &used,
                        (unsigned)p->last_ms);
            append_text(check_buf, sizeof check_buf, &used, "ms");
        } else {
            append_text(check_buf, sizeof check_buf, &used, "--");
        }
        draw_clamped(s, row_x, row_y, check_buf, JR_USBALERTSCREEN407_GRAY,
                     max_chars);
    }

    o->fill_rect(o->ctx, margin, recent_y, width - margin * 2, recent_h,
                 JR_USBALERTSCREEN407_CARD);
    int recent_room = (width - margin * 2 - 12) / 6;
    if (recent_room < 8) recent_room = 8;
    draw_clamped(s, margin + 6, recent_y + 2, "RECENT ALERTS",
                 JR_USBALERTSCREEN407_WHITE, recent_room);
    int row_y = recent_y + 14;
    if (!s->available || !s->ops->collect || !s->snapshot.log_available) {
        draw_clamped(s, margin + 6, row_y, "LOG UNAVAILABLE",
                     JR_USBALERTSCREEN407_YELLOW, recent_room);
    } else if (s->snapshot.log_corrupt) {
        draw_clamped(s, margin + 6, row_y, "LOG CORRUPT",
                     JR_USBALERTSCREEN407_RED, recent_room);
    } else if (!s->snapshot.alert_count) {
        draw_clamped(s, margin + 6, row_y, "NO RECENT ALERTS",
                     JR_USBALERTSCREEN407_GRAY, recent_room);
    } else {
        unsigned shown = s->snapshot.alert_count;
        if (shown > JR_USBALERTSCREEN407_MAX_ALERTS)
            shown = JR_USBALERTSCREEN407_MAX_ALERTS;
        for (unsigned i = 0; i < shown; i++) {
            if (row_y + 8 > recent_y + recent_h - 1) break;
            const struct jr_usbalertscreen407_alert *ev =
                &s->snapshot.alerts[i];
            char line[64];
            used = 0;
            line[0] = 0;
            append_text(line, sizeof line, &used, port_name(ev->port));
            append_text(line, sizeof line, &used, ": ");
            append_text(line, sizeof line, &used,
                        event_name(ev->kind, ev->code));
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
            uint32_t color = ev->kind == JR_USBALERTSCREEN407_KIND_FLAP ?
                JR_USBALERTSCREEN407_YELLOW :
                state_color(ev->code);
            draw_clamped(s, margin + 6, row_y, line, color, recent_room);
            row_y += event_line_h;
        }
    }

    int button_w = width - margin * 2;
    if (button_w < 20) button_w = 20;
    s->refresh_x = margin;
    s->refresh_y = actions_y;
    s->refresh_w = button_w;
    s->refresh_h = actions_h;
    o->fill_rect(o->ctx, s->refresh_x, s->refresh_y, s->refresh_w,
                 s->refresh_h, JR_USBALERTSCREEN407_BUTTON);
    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    if (button_scale == 2 && text_length("REFRESH") * 12 > button_w - 4)
        button_scale = 1;
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    draw_button_label(s, s->refresh_x, label_y, s->refresh_w, "REFRESH",
                      button_scale);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_USBALERTSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_USBALERTSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_USBALERTSCREEN407_WHITE, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_usbalertscreen407_init(struct jr_usbalertscreen407 *s,
                              const struct jr_usbalertscreen407_ops *ops)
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
        JR_USBALERTSCREEN407_DEFAULT_TIMEOUT_MS;
    return 0;
}

int jr_usbalertscreen407_running(const struct jr_usbalertscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

static void normalize_snapshot(struct jr_usbalertsscreen407_snapshot *snap)
{
    for (unsigned slot = 0; slot < JR_USBALERTSCREEN407_PORTS; slot++) {
        struct jr_usbalertscreen407_port *p = &snap->ports[slot];
        if (p->state < 0 || p->state > 7) p->state = 0;
        p->flapping = p->flapping ? 1 : 0;
        p->last_alert[JR_USBALERTSCREEN407_ALERT_MAX - 1] = 0;
    }
    if (snap->alert_count > JR_USBALERTSCREEN407_MAX_ALERTS)
        snap->alert_count = JR_USBALERTSCREEN407_MAX_ALERTS;
    for (unsigned i = 0; i < snap->alert_count; i++) {
        struct jr_usbalertscreen407_alert *ev = &snap->alerts[i];
        if (ev->port < 0 || ev->port > 1) ev->port = 0;
        if (ev->kind != JR_USBALERTSCREEN407_KIND_FLAP)
            ev->kind = JR_USBALERTSCREEN407_KIND_PORT;
        if (ev->code < 0 || ev->code > 7) ev->code = 0;
        if (!ev->repeat) ev->repeat = 1;
    }
}

int jr_usbalertscreen407_refresh(struct jr_usbalertscreen407 *s)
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

int jr_usbalertscreen407_open(struct jr_usbalertscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    (void)jr_usbalertscreen407_refresh(s);
    if (s->renders == 0) render(s);
    return 1;
}

int jr_usbalertscreen407_close(struct jr_usbalertscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    return was_open;
}

int jr_usbalertscreen407_update(struct jr_usbalertscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_usbalertscreen407_close(s);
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
        if (in_refresh) (void)jr_usbalertscreen407_refresh(s);
    }
    return 1;
}
