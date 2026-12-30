#include "usbdiagscreen407.h"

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

static void append_hex4(char *buf, size_t cap, size_t *used, unsigned value)
{
    static const char hex[] = "0123456789ABCDEF";
    if (!buf || !used) return;
    append_text(buf, cap, used, "0x");
    for (int shift = 12; shift >= 0; shift -= 4) {
        if (*used + 1 >= cap) break;
        buf[(*used)++] = hex[(value >> shift) & 0xFu];
    }
    if (cap) buf[*used] = 0;
}

static void draw_clamped(struct jr_usbdiag407 *s, int x, int y,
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

static void draw_centered(struct jr_usbdiag407 *s, const char *text, int y,
                          uint32_t color, int scale)
{
    const struct jr_usbdiag407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static const char *route_name(int route, int available)
{
    if (!available) return "UNAVAILABLE";
    switch (route) {
    case JR_USBDIAG407_ROUTE_OK: return "OK";
    case JR_USBDIAG407_ROUTE_PENDING: return "PENDING";
    case JR_USBDIAG407_ROUTE_ERROR: return "ERROR";
    default: return "UNAVAILABLE";
    }
}

static uint32_t route_color(int route, int available)
{
    if (!available) return JR_USBDIAGSCREEN407_YELLOW;
    if (route == JR_USBDIAG407_ROUTE_OK) return JR_USBDIAGSCREEN407_GREEN;
    if (route == JR_USBDIAG407_ROUTE_ERROR) return JR_USBDIAGSCREEN407_RED;
    return JR_USBDIAGSCREEN407_YELLOW;
}

static uint32_t level_color(int level)
{
    if (level == JR_USBDIAG407_OK) return JR_USBDIAGSCREEN407_GREEN;
    if (level == JR_USBDIAG407_WARN) return JR_USBDIAGSCREEN407_YELLOW;
    if (level == JR_USBDIAG407_ERROR) return JR_USBDIAGSCREEN407_RED;
    return JR_USBDIAGSCREEN407_YELLOW;
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_USBDIAG407_FEEDBACK_EXPORT_OK: return "REPORT SAVED";
    case JR_USBDIAG407_FEEDBACK_EXPORT_FAILED: return "EXPORT FAILED";
    case JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE:
        return "USB NOT CONFIGURED";
    default: return "";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_USBDIAG407_FEEDBACK_EXPORT_OK)
        return JR_USBDIAGSCREEN407_GREEN;
    if (feedback == JR_USBDIAG407_FEEDBACK_EXPORT_FAILED)
        return JR_USBDIAGSCREEN407_RED;
    if (feedback == JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE)
        return JR_USBDIAGSCREEN407_YELLOW;
    return JR_USBDIAGSCREEN407_GRAY;
}

static uint32_t guard_color(const struct jr_usbdiag407_port *p)
{
    if (!p || !p->guard_enabled) return JR_USBDIAGSCREEN407_YELLOW;
    if (p->guard_state == JR_USBGUARD407_FAULT ||
        p->guard_state == JR_USBGUARD407_FAILED)
        return JR_USBDIAGSCREEN407_RED;
    if (p->guard_state == JR_USBGUARD407_WAIT_READY ||
        p->guard_state == JR_USBGUARD407_RETRY_WAIT ||
        p->guard_state == JR_USBGUARD407_DETACHED)
        return JR_USBDIAGSCREEN407_YELLOW;
    if (p->guard_state == JR_USBGUARD407_HEALTHY)
        return JR_USBDIAGSCREEN407_GREEN;
    return JR_USBDIAGSCREEN407_GRAY;
}

static void port_unavailable(struct jr_usbdiag407_port *p, unsigned slot)
{
    clear_bytes(p, sizeof *p);
    p->slot = slot;
    p->available = 0;
    p->level = JR_USBDIAG407_UNKNOWN;
    p->route = JR_USBDIAG407_ROUTE_UNKNOWN;
    p->guard_enabled = 0;
    p->guard_state = -1;
    text_copy(p->guard_name, sizeof p->guard_name, "UNAVAILABLE");
    text_copy(p->last_error, sizeof p->last_error, "unavailable");
}

static void normalize_port(struct jr_usbdiag407_port *p, unsigned slot)
{
    p->slot = slot;
    if (p->level < JR_USBDIAG407_UNKNOWN ||
        p->level > JR_USBDIAG407_ERROR)
        p->level = JR_USBDIAG407_UNKNOWN;
    if (p->route < JR_USBDIAG407_ROUTE_UNKNOWN ||
        p->route > JR_USBDIAG407_ROUTE_ERROR)
        p->route = JR_USBDIAG407_ROUTE_UNKNOWN;
    p->guard_name[sizeof p->guard_name - 1] = 0;
    p->last_error[sizeof p->last_error - 1] = 0;
}

static void render(struct jr_usbdiag407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_usbdiag407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_y = margin;
    int summary_y = header_y + 9 * header_scale + 4;
    int summary_h = height / 12;
    if (summary_h < 24) summary_h = 24;
    if (summary_h > 48) summary_h = 48;
    int footer_h = height / 16;
    if (footer_h < 12) footer_h = 12;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int actions_h = height / 18;
    if (actions_h < 16) actions_h = 16;
    if (actions_h > 24) actions_h = 24;
    int actions_y = footer_y - actions_h - 2;
    if (actions_y < summary_y + summary_h)
        actions_y = summary_y + summary_h;
    int message_h = 10;
    int cards_y = summary_y + summary_h + message_h + 4;
    int cards_h = actions_y - cards_y - 3;
    if (cards_h < 72) cards_h = 72;
    int gap = margin;
    if (gap < 4) gap = 4;
    if (gap > 12) gap = 12;
    int card_w = (width - margin * 2 - gap) / 2;
    if (card_w < 60) card_w = 60;

    o->clear(o->ctx, JR_USBDIAGSCREEN407_BG);
    draw_centered(s, "USB Port Diagnostics", header_y,
                  JR_USBDIAGSCREEN407_WHITE, header_scale);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_USBDIAGSCREEN407_CARD);
    char check_text[40];
    size_t used = 0;
    check_text[0] = 0;
    append_text(check_text, sizeof check_text, &used, "LAST CHECK: ");
    if (s->have_time) {
        append_text(check_text, sizeof check_text, &used, "T=");
        append_uint(check_text, sizeof check_text, &used,
                    (unsigned)s->last_refresh_ms);
        append_text(check_text, sizeof check_text, &used, "ms");
    } else {
        append_text(check_text, sizeof check_text, &used, "--");
    }
    int check_y = summary_y + (summary_h - 8) / 2;
    if (check_y < summary_y + 1) check_y = summary_y + 1;
    draw_centered(s, check_text, check_y,
                  s->have_time ? JR_USBDIAGSCREEN407_WHITE :
                                 JR_USBDIAGSCREEN407_GRAY, 1);
    if (s->feedback != JR_USBDIAG407_FEEDBACK_READY)
        draw_centered(s, feedback_text(s->feedback),
                      summary_y + summary_h + 2,
                      feedback_color(s->feedback), 1);

    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        const struct jr_usbdiag407_port *p = &s->ports[slot];
        int x = margin + (int)slot * (card_w + gap);
        o->fill_rect(o->ctx, x, cards_y, card_w, cards_h,
                     JR_USBDIAGSCREEN407_CARD);
        int radius = 6;
        if (radius > card_w / 12) radius = card_w / 12;
        if (radius < 3) radius = 3;
        int cx = x + 8 + radius;
        int cy = cards_y + 10;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 1,
                       level_color(p->level));
        int title_x = cx + radius + 6;
        int title_room = (x + card_w - 6 - title_x) / 6;
        if (title_room < 1) {
            title_x = x + 6;
            title_room = (card_w - 12) / 6;
        }
        const char *title = slot == 0 ? "DASHBOARD (SLOT 0)" :
            "FRONT (SLOT 1)";
        draw_clamped(s, title_x, cards_y + 6, title,
                     JR_USBDIAGSCREEN407_WHITE, title_room);
        o->draw_line(o->ctx, x + 6, cards_y + 20, x + card_w - 6,
                     cards_y + 20, 1, JR_USBDIAGSCREEN407_GRAY);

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

        char route_buf[40];
        used = 0;
        route_buf[0] = 0;
        append_text(route_buf, sizeof route_buf, &used, "PORT0: ");
        append_text(route_buf, sizeof route_buf, &used,
                    route_name(p->route, p->available));
        draw_clamped(s, row_x, row_y, route_buf,
                     route_color(p->route, p->available), max_chars);
        row_y += line_h;

        char gen_buf[32];
        used = 0;
        gen_buf[0] = 0;
        append_text(gen_buf, sizeof gen_buf, &used, "GEN: ");
        if (p->available && p->generation)
            append_uint(gen_buf, sizeof gen_buf, &used,
                        (unsigned)p->generation);
        else
            append_text(gen_buf, sizeof gen_buf, &used, "--");
        draw_clamped(s, row_x, row_y, gen_buf, JR_USBDIAGSCREEN407_WHITE,
                     max_chars);
        row_y += line_h;

        char ready_buf[48];
        used = 0;
        ready_buf[0] = 0;
        append_text(ready_buf, sizeof ready_buf, &used, "READY: ");
        if (!p->available) {
            append_text(ready_buf, sizeof ready_buf, &used, "--");
        } else {
            append_text(ready_buf, sizeof ready_buf, &used,
                        p->ready ? "YES" : "NO");
            if (p->have_cfg) {
                append_text(ready_buf, sizeof ready_buf, &used, " CFG=");
                append_hex4(ready_buf, sizeof ready_buf, &used, p->cfg);
            }
        }
        draw_clamped(s, row_x, row_y, ready_buf, JR_USBDIAGSCREEN407_WHITE,
                     max_chars);
        row_y += line_h;

        char guard_buf[40];
        used = 0;
        guard_buf[0] = 0;
        append_text(guard_buf, sizeof guard_buf, &used, "GUARD: ");
        append_text(guard_buf, sizeof guard_buf, &used,
                    p->guard_enabled && p->guard_name[0] ?
                    p->guard_name : "UNAVAILABLE");
        draw_clamped(s, row_x, row_y, guard_buf, guard_color(p), max_chars);
        row_y += line_h;

        char count_buf[56];
        used = 0;
        count_buf[0] = 0;
        if (p->guard_enabled) {
            append_text(count_buf, sizeof count_buf, &used,
                        "COUNTERS: ERR=");
            append_uint(count_buf, sizeof count_buf, &used,
                        p->guard_errors);
            append_text(count_buf, sizeof count_buf, &used, " RST=");
            append_uint(count_buf, sizeof count_buf, &used,
                        p->guard_resets);
            append_text(count_buf, sizeof count_buf, &used, " FLT=");
            append_uint(count_buf, sizeof count_buf, &used,
                        p->guard_faults);
        } else {
            append_text(count_buf, sizeof count_buf, &used,
                        "COUNTERS: --");
        }
        draw_clamped(s, row_x, row_y, count_buf, JR_USBDIAGSCREEN407_GRAY,
                     max_chars);
        row_y += line_h;

        char error_buf[72];
        used = 0;
        error_buf[0] = 0;
        append_text(error_buf, sizeof error_buf, &used, "LAST ERR: ");
        append_text(error_buf, sizeof error_buf, &used,
                    p->last_error[0] ? p->last_error : "none");
        uint32_t error_color = JR_USBDIAGSCREEN407_GRAY;
        if (p->level == JR_USBDIAG407_ERROR)
            error_color = JR_USBDIAGSCREEN407_RED;
        else if (p->level == JR_USBDIAG407_WARN || !p->available)
            error_color = JR_USBDIAGSCREEN407_YELLOW;
        draw_clamped(s, row_x, row_y, error_buf, error_color, max_chars);
    }

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_USBDIAGSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_USBDIAGSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_USBDIAGSCREEN407_WHITE, 1);
    int button_gap = margin;
    if (button_gap < 4) button_gap = 4;
    int total_w = width - margin * 2;
    int button_w = (total_w - button_gap) / 2;
    if (button_w < 20) button_w = 20;
    int export_x = margin;
    int refresh_x = margin + button_w + button_gap;
    if (refresh_x + button_w > width - margin) {
        button_w = width - margin - refresh_x;
        if (button_w < 20) button_w = 20;
    }
    s->export_x = export_x;
    s->export_y = actions_y;
    s->export_w = button_w;
    s->export_h = actions_h;
    s->refresh_x = refresh_x;
    s->refresh_y = actions_y;
    s->refresh_w = button_w;
    s->refresh_h = actions_h;
    o->fill_rect(o->ctx, s->export_x, s->export_y, s->export_w, s->export_h,
                 JR_USBDIAGSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->refresh_x, s->refresh_y, s->refresh_w,
                 s->refresh_h, JR_USBDIAGSCREEN407_BUTTON);
    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    const char *export_label = "EXPORT REPORT";
    int export_label_w = text_length(export_label) * 6 * button_scale;
    if (export_label_w > s->export_w - 4) {
        button_scale = 1;
        export_label_w = text_length(export_label) * 6;
    }
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    int export_text_x = s->export_x + (s->export_w - export_label_w) / 2;
    if (export_text_x < 0) export_text_x = 0;
    o->draw_text(o->ctx, export_text_x, label_y, export_label,
                 JR_USBDIAGSCREEN407_WHITE, button_scale);
    const char *refresh_label = "REFRESH";
    int refresh_scale = button_scale;
    int refresh_label_w = text_length(refresh_label) * 6 * refresh_scale;
    if (refresh_label_w > s->refresh_w - 4) {
        refresh_scale = 1;
        refresh_label_w = text_length(refresh_label) * 6;
    }
    int refresh_text_x = s->refresh_x + (s->refresh_w - refresh_label_w) / 2;
    if (refresh_text_x < 0) refresh_text_x = 0;
    o->draw_text(o->ctx, refresh_text_x, label_y, refresh_label,
                 JR_USBDIAGSCREEN407_WHITE, refresh_scale);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_usbdiag407_init(struct jr_usbdiag407 *s,
                       const struct jr_usbdiag407_ops *ops)
{
    if (!s || !ops || !ops->clear || !ops->fill_rect || !ops->draw_line ||
        !ops->draw_circle || !ops->draw_text || !ops->present ||
        !ops->touch_read || !ops->collect ||
        ops->width < 200 || ops->width > 4096 ||
        ops->height < 200 || ops->height > 4096) return -1;
    clear_bytes(s, sizeof *s);
    s->ops = ops;
    s->width = ops->width;
    s->height = ops->height;
    s->active = 1;
    s->timeout_ms = ops->timeout_ms ? ops->timeout_ms :
        JR_USBDIAGSCREEN407_DEFAULT_TIMEOUT_MS;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++)
        port_unavailable(&s->ports[slot], slot);
    return 0;
}

int jr_usbdiag407_running(const struct jr_usbdiag407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_usbdiag407_feedback(const struct jr_usbdiag407 *s)
{
    return s && s->active ? s->feedback :
        JR_USBDIAG407_FEEDBACK_READY;
}

int jr_usbdiag407_refresh(struct jr_usbdiag407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    struct jr_usbdiag407_snapshot snap;
    clear_bytes(&snap, sizeof snap);
    int ok = s->ops->collect ?
        s->ops->collect(s->ops->ctx, &snap) == 1 : 0;
    if (ok) s->refreshes++;
    else s->collect_errors++;
    for (unsigned slot = 0; slot < JR_USBDIAGSCREEN407_PORTS; slot++) {
        if (ok) {
            s->ports[slot] = snap.ports[slot];
            normalize_port(&s->ports[slot], slot);
        } else {
            port_unavailable(&s->ports[slot], slot);
        }
    }
    s->have_time = s->ops->time_ms != NULL;
    s->last_refresh_ms = s->have_time ?
        s->ops->time_ms(s->ops->ctx) : 0;
    if (s->open) render(s);
    return ok;
}

int jr_usbdiag407_open(struct jr_usbdiag407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->feedback = JR_USBDIAG407_FEEDBACK_READY;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    (void)jr_usbdiag407_refresh(s);
    if (s->renders == 0) render(s);
    return 1;
}

int jr_usbdiag407_close(struct jr_usbdiag407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    return was_open;
}

int jr_usbdiag407_update(struct jr_usbdiag407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_usbdiag407_close(s);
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
        if ((int)x >= s->refresh_x && (int)y >= s->refresh_y &&
            (int)x < s->refresh_x + s->refresh_w &&
            (int)y < s->refresh_y + s->refresh_h) {
            (void)jr_usbdiag407_refresh(s);
        } else if ((int)x >= s->export_x && (int)y >= s->export_y &&
                   (int)x < s->export_x + s->export_w &&
                   (int)y < s->export_y + s->export_h) {
            s->export_attempts++;
            int result = s->ops->export_report ?
                s->ops->export_report(s->ops->ctx) : -1;
            if (result == 1) {
                s->export_ok++;
                s->feedback = JR_USBDIAG407_FEEDBACK_EXPORT_OK;
            } else if (result < 0) {
                s->export_unavailable++;
                s->feedback =
                    JR_USBDIAG407_FEEDBACK_EXPORT_UNAVAILABLE;
            } else {
                s->export_errors++;
                s->feedback = JR_USBDIAG407_FEEDBACK_EXPORT_FAILED;
            }
            render(s);
        }
    }
    return 1;
}
