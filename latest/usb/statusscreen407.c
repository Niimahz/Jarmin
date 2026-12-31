#include "statusscreen407.h"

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

static void draw_clamped(struct jr_statusscreen407 *s, int x, int y,
                         const char *text, uint32_t color, int max_chars)
{
    if (!s || !s->ops || !s->ops->draw_text || !text || max_chars <= 0)
        return;
    char buffer[128];
    int n = 0;
    while (text[n] && n < max_chars && n + 1 < (int)sizeof buffer) {
        buffer[n] = text[n];
        n++;
    }
    buffer[n] = 0;
    if (n) s->ops->draw_text(s->ops->ctx, x, y, buffer, color, 1);
}

static void draw_centered(struct jr_statusscreen407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_statusscreen407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static const char *card_label(unsigned card)
{
    switch (card) {
    case JR_STATUSSCREEN407_CARD_BOOT: return "BOOT/RESTORE";
    case JR_STATUSSCREEN407_CARD_BACKUP: return "SETTINGS BACKUP";
    case JR_STATUSSCREEN407_CARD_EVENTLOG: return "EVENT LOG";
    case JR_STATUSSCREEN407_CARD_DISPLAY_AUDIO: return "DISPLAY/AUDIO";
    case JR_STATUSSCREEN407_CARD_FRONT_USB: return "FRONT/USB";
    case JR_STATUSSCREEN407_CARD_USB_DASHBOARD: return "USB DASHBOARD";
    case JR_STATUSSCREEN407_CARD_TRANSITION_EXPORT:
        return "TRANSITION EXPORT";
    case JR_STATUSSCREEN407_CARD_INSTALL:
        return "INSTALL PACKAGE";
    default: return "STATUS";
    }
}

static const char *level_name(int level)
{
    if (level == JR_STATUSSCREEN407_OK) return "OK";
    if (level == JR_STATUSSCREEN407_WARN) return "WARNING";
    if (level == JR_STATUSSCREEN407_ERROR) return "ERROR";
    return "UNKNOWN";
}

static uint32_t level_color(int level)
{
    if (level == JR_STATUSSCREEN407_OK) return JR_STATUSSCREEN407_GREEN;
    if (level == JR_STATUSSCREEN407_WARN) return JR_STATUSSCREEN407_YELLOW;
    if (level == JR_STATUSSCREEN407_ERROR) return JR_STATUSSCREEN407_RED;
    return JR_STATUSSCREEN407_YELLOW;
}

static const char *feedback_text(int feedback)
{
    switch (feedback) {
    case JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK: return "REPORT SAVED";
    case JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED: return "EXPORT FAILED";
    case JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE:
        return "USB NOT CONFIGURED";
    default: return "";
    }
}

static uint32_t feedback_color(int feedback)
{
    if (feedback == JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK)
        return JR_STATUSSCREEN407_GREEN;
    if (feedback == JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED)
        return JR_STATUSSCREEN407_RED;
    if (feedback == JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE)
        return JR_STATUSSCREEN407_YELLOW;
    return JR_STATUSSCREEN407_GRAY;
}

static int clamp_level(int level)
{
    if (level >= JR_STATUSSCREEN407_UNKNOWN &&
        level <= JR_STATUSSCREEN407_ERROR)
        return level;
    return JR_STATUSSCREEN407_UNKNOWN;
}

static const char *default_detail(int level)
{
    if (level == JR_STATUSSCREEN407_OK) return "ok";
    if (level == JR_STATUSSCREEN407_WARN) return "warning";
    if (level == JR_STATUSSCREEN407_ERROR) return "error";
    return "unavailable";
}

static int compute_overall(const struct jr_statusscreen407 *s)
{
    int any_ok = 0, any_unknown = 0, any_warn = 0;
    for (unsigned i = 0; i < JR_STATUSSCREEN407_CARDS; i++) {
        int level = s->level[i];
        if (level == JR_STATUSSCREEN407_ERROR)
            return JR_STATUSSCREEN407_ERROR;
        if (level == JR_STATUSSCREEN407_WARN) any_warn = 1;
        else if (level == JR_STATUSSCREEN407_UNKNOWN) any_unknown = 1;
        else any_ok = 1;
    }
    if (any_warn) return JR_STATUSSCREEN407_WARN;
    if (any_unknown) return any_ok ? JR_STATUSSCREEN407_WARN :
        JR_STATUSSCREEN407_UNKNOWN;
    return JR_STATUSSCREEN407_OK;
}

static void render(struct jr_statusscreen407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_statusscreen407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_y = margin;
    int summary_y = header_y + 9 * header_scale + 4;
    int summary_h = height / 6;
    if (summary_h < 32) summary_h = 32;
    if (summary_h > 72) summary_h = 72;
    int footer_h = height / 14;
    if (footer_h < 16) footer_h = 16;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int actions_h = height / 18;
    if (actions_h < 16) actions_h = 16;
    if (actions_h > 24) actions_h = 24;
    int actions_y = footer_y - actions_h - 2;
    if (actions_y < summary_y + summary_h)
        actions_y = summary_y + summary_h;
    int message_y = summary_y + summary_h + 2;
    int message_h = 10;
    int cards_start = message_y + message_h + 2;
    int cards_h = actions_y - cards_start - 4;
    if (cards_h < 18) cards_h = 18;
    int gap = margin / 2;
    if (gap < 2) gap = 2;
    if (gap > 8) gap = 8;
    int rows = (JR_STATUSSCREEN407_CARDS + 1) / 2;
    if ((JR_STATUSSCREEN407_CARDS % 2) == 0) rows++;
    int card_h = cards_h / rows;
    if (card_h < 18) card_h = 18;
    int card_w = (width - margin * 2 - gap) / 2;
    if (card_w < 30) card_w = 30;

    o->clear(o->ctx, JR_STATUSSCREEN407_BG);
    draw_centered(s, "Device Status", header_y, JR_STATUSSCREEN407_WHITE,
                  header_scale);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_STATUSSCREEN407_CARD);
    char overall_text[32];
    size_t used = 0;
    overall_text[0] = 0;
    append_text(overall_text, sizeof overall_text, &used, "OVERALL: ");
    append_text(overall_text, sizeof overall_text, &used,
                level_name(s->overall));
    int overall_scale = width >= 420 && summary_h >= 44 ? 2 : 1;
    int line_y = summary_y + 4;
    draw_centered(s, overall_text, line_y, level_color(s->overall),
                  overall_scale);
    char updated_text[40];
    used = 0;
    updated_text[0] = 0;
    append_text(updated_text, sizeof updated_text, &used, "UPDATED: ");
    if (s->have_time) {
        append_text(updated_text, sizeof updated_text, &used, "T=");
        append_uint(updated_text, sizeof updated_text, &used,
                    (unsigned)s->last_refresh_ms);
        append_text(updated_text, sizeof updated_text, &used, "ms");
    } else {
        append_text(updated_text, sizeof updated_text, &used, "--");
    }
    int updated_y = line_y + 8 * overall_scale + 4;
    if (updated_y + 8 > summary_y + summary_h)
        updated_y = summary_y + summary_h - 9;
    if (updated_y < summary_y + 1) updated_y = summary_y + 1;
    draw_centered(s, updated_text, updated_y, JR_STATUSSCREEN407_GRAY, 1);
    if (s->feedback != JR_STATUSSCREEN407_FEEDBACK_READY) {
        int feedback_y = message_y;
        if (feedback_y + 8 > actions_y)
            feedback_y = actions_y > 8 ? actions_y - 8 : 0;
        draw_centered(s, feedback_text(s->feedback), feedback_y,
                      feedback_color(s->feedback), 1);
    }

    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        int full_last = card == JR_STATUSSCREEN407_CARDS - 1;
        int row = full_last ? rows - 1 : (int)(card / 2);
        int col = full_last ? 0 : (int)(card % 2);
        int x = margin + col * (card_w + gap);
        int y = cards_start + row * card_h;
        int w = full_last ? width - margin * 2 : card_w;
        int h = card_h - 2;
        if (h < 16) h = 16;
        if (y + h > footer_y - 1) h = footer_y - 1 - y;
        if (h < 4) h = 4;
        if (x + w > width - margin) w = width - margin - x;
        if (w < 8) w = 8;
        int level = s->level[card];
        uint32_t color = level_color(level);
        o->fill_rect(o->ctx, x, y, w, h, JR_STATUSSCREEN407_CARD);
        int radius = h / 5;
        if (radius < 2) radius = 2;
        if (radius > 7) radius = 7;
        int cx = x + radius + 5;
        int cy = y + h / 2;
        if (cx + radius >= width) cx = width - radius - 1;
        if (cy < radius) cy = radius;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 1, color);
        int text_x = cx + radius + 5;
        if (text_x > x + w - 10) text_x = x + 3;
        int room = (x + w - 3 - text_x) / 6;
        if (room < 1) room = 1;
        int label_y = y + (h >= 30 ? 4 : 2);
        int detail_y = label_y + 10;
        if (detail_y + 8 > y + h - 1) detail_y = y + h - 9;
        if (detail_y < label_y) detail_y = label_y;
        draw_clamped(s, text_x, label_y, card_label(card),
                     JR_STATUSSCREEN407_WHITE, room);
        draw_clamped(s, text_x, detail_y, s->detail[card], color, room);
    }

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_STATUSSCREEN407_CARD);
    o->draw_line(o->ctx, margin, footer_y, width - margin, footer_y, 1,
                 JR_STATUSSCREEN407_GRAY);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_STATUSSCREEN407_WHITE, 1);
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
                 JR_STATUSSCREEN407_BUTTON);
    o->fill_rect(o->ctx, s->refresh_x, s->refresh_y, s->refresh_w,
                 s->refresh_h, JR_STATUSSCREEN407_BUTTON);
    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    const char *export_label = "EXPORT REPORT";
    int export_w = text_length(export_label) * 6 * button_scale;
    if (export_w > s->export_w - 4) {
        button_scale = 1;
        export_w = text_length(export_label) * 6;
    }
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    int export_text_x = s->export_x + (s->export_w - export_w) / 2;
    if (export_text_x < 0) export_text_x = 0;
    o->draw_text(o->ctx, export_text_x, label_y, export_label,
                 JR_STATUSSCREEN407_WHITE, button_scale);
    const char *refresh_label = "REFRESH";
    int refresh_scale = button_scale;
    int refresh_w = text_length(refresh_label) * 6 * refresh_scale;
    if (refresh_w > s->refresh_w - 4) {
        refresh_scale = 1;
        refresh_w = text_length(refresh_label) * 6;
    }
    int refresh_text_x = s->refresh_x + (s->refresh_w - refresh_w) / 2;
    if (refresh_text_x < 0) refresh_text_x = 0;
    o->draw_text(o->ctx, refresh_text_x, label_y, refresh_label,
                 JR_STATUSSCREEN407_WHITE, refresh_scale);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_statusscreen407_init(struct jr_statusscreen407 *s,
                            const struct jr_statusscreen407_ops *ops)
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
        JR_STATUSSCREEN407_DEFAULT_TIMEOUT_MS;
    s->overall = JR_STATUSSCREEN407_UNKNOWN;
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        s->level[card] = JR_STATUSSCREEN407_UNKNOWN;
        text_copy(s->detail[card], JR_STATUSSCREEN407_DETAIL_MAX,
                  default_detail(JR_STATUSSCREEN407_UNKNOWN));
    }
    return 0;
}

int jr_statusscreen407_running(const struct jr_statusscreen407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_statusscreen407_status(const struct jr_statusscreen407 *s)
{
    return s && s->active ? s->overall : JR_STATUSSCREEN407_UNKNOWN;
}

int jr_statusscreen407_feedback(const struct jr_statusscreen407 *s)
{
    return s && s->active ? s->feedback :
        JR_STATUSSCREEN407_FEEDBACK_READY;
}

int jr_statusscreen407_refresh(struct jr_statusscreen407 *s)
{
    if (!s || !s->active || !s->ops || !s->ops->collect) return 0;
    struct jr_statusscreen407_snapshot snap;
    clear_bytes(&snap, sizeof snap);
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++)
        snap.level[card] = JR_STATUSSCREEN407_UNKNOWN;
    int collected = s->ops->collect(s->ops->ctx, &snap) == 1;
    if (collected) s->refreshes++;
    else s->collect_errors++;
    for (unsigned card = 0; card < JR_STATUSSCREEN407_CARDS; card++) {
        int level = clamp_level(collected ? snap.level[card] :
                               JR_STATUSSCREEN407_UNKNOWN);
        s->level[card] = level;
        if (collected && snap.detail[card][0])
            text_copy(s->detail[card], JR_STATUSSCREEN407_DETAIL_MAX,
                      snap.detail[card]);
        else
            text_copy(s->detail[card], JR_STATUSSCREEN407_DETAIL_MAX,
                      default_detail(level));
    }
    s->overall = compute_overall(s);
    s->have_time = s->ops->time_ms != NULL;
    s->last_refresh_ms = s->have_time ?
        s->ops->time_ms(s->ops->ctx) : 0;
    if (s->open) render(s);
    return collected;
}

int jr_statusscreen407_open(struct jr_statusscreen407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->feedback = JR_STATUSSCREEN407_FEEDBACK_READY;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    (void)jr_statusscreen407_refresh(s);
    if (s->renders == 0) render(s);
    return 1;
}

int jr_statusscreen407_close(struct jr_statusscreen407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    return was_open;
}

int jr_statusscreen407_update(struct jr_statusscreen407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_statusscreen407_close(s);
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
            (void)jr_statusscreen407_refresh(s);
        } else if ((int)x >= s->export_x && (int)y >= s->export_y &&
                   (int)x < s->export_x + s->export_w &&
                   (int)y < s->export_y + s->export_h) {
            s->export_attempts++;
            int result = s->ops->export_report ?
                s->ops->export_report(s->ops->ctx) : -1;
            if (result == 1) {
                s->export_ok++;
                s->feedback = JR_STATUSSCREEN407_FEEDBACK_EXPORT_OK;
            } else if (result < 0) {
                s->export_unavailable++;
                s->feedback =
                    JR_STATUSSCREEN407_FEEDBACK_EXPORT_UNAVAILABLE;
            } else {
                s->export_errors++;
                s->feedback = JR_STATUSSCREEN407_FEEDBACK_EXPORT_FAILED;
            }
            render(s);
        }
    }
    return 1;
}
