#include "displaytestscreen407.h"

static const uint32_t test_colors[JR_DISPLAYTESTSCREEN407_COLORS] = {
    JR_DISPLAYTESTSCREEN407_RED,
    JR_DISPLAYTESTSCREEN407_GREEN,
    JR_DISPLAYTESTSCREEN407_BLUE,
    JR_DISPLAYTESTSCREEN407_WHITE,
    JR_DISPLAYTESTSCREEN407_BLACK
};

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

static void draw_clamped(struct jr_displaytest407 *s, int x, int y,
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

static void draw_centered(struct jr_displaytest407 *s, const char *text,
                          int y, uint32_t color, int scale)
{
    const struct jr_displaytest407_ops *o = s->ops;
    int width = text_length(text) * 6 * scale;
    int x = ((int)s->width - width) >> 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    o->draw_text(o->ctx, x, y, text, color, scale);
}

static void render(struct jr_displaytest407 *s)
{
    if (!s || !s->active || !s->ops) return;
    const struct jr_displaytest407_ops *o = s->ops;
    int width = (int)s->width, height = (int)s->height;
    int min_dim = width < height ? width : height;
    int margin = min_dim / 32;
    if (margin < 2) margin = 2;
    if (margin > 16) margin = 16;
    int header_scale = width >= 300 ? 2 : 1;
    int header_h = 8 * header_scale + 12;
    int header_y = margin;
    int summary_y = header_y + header_h + 4;
    int summary_h = 36;
    int footer_h = height / 16;
    if (footer_h < 12) footer_h = 12;
    if (footer_h > 32) footer_h = 32;
    int footer_y = height - margin - footer_h;
    int actions_h = height / 18;
    if (actions_h < 16) actions_h = 16;
    if (actions_h > 24) actions_h = 24;
    int actions_y = footer_y - actions_h - 4;
    if (actions_y < summary_y + summary_h)
        actions_y = summary_y + summary_h;

    uint32_t color = test_colors[s->color];
    o->clear(o->ctx, color);

    o->fill_rect(o->ctx, margin, header_y, width - margin * 2, header_h,
                 JR_DISPLAYTESTSCREEN407_CARD);
    draw_centered(s, "Display & Touch Test",
                  header_y + (header_h - 8 * header_scale) / 2,
                  JR_DISPLAYTESTSCREEN407_WHITE, header_scale);

    o->fill_rect(o->ctx, margin, summary_y, width - margin * 2, summary_h,
                 JR_DISPLAYTESTSCREEN407_CARD);
    int text_x = margin + 8;
    int max_chars = (width - margin * 2 - 16) / 6;
    if (max_chars < 8) max_chars = 8;
    draw_clamped(s, text_x, summary_y + 4, "LAST TOUCH",
                 JR_DISPLAYTESTSCREEN407_WHITE, max_chars);
    char coord[64];
    size_t used = 0;
    coord[0] = 0;
    uint32_t coord_color = JR_DISPLAYTESTSCREEN407_GRAY;
    if (!o->touch_read) {
        append_text(coord, sizeof coord, &used, "TOUCH CALLBACK MISSING");
        coord_color = JR_DISPLAYTESTSCREEN407_YELLOW;
    } else if (s->have_touch) {
        append_text(coord, sizeof coord, &used, "X: ");
        append_uint(coord, sizeof coord, &used, s->last_x);
        append_text(coord, sizeof coord, &used, " Y: ");
        append_uint(coord, sizeof coord, &used, s->last_y);
        coord_color = JR_DISPLAYTESTSCREEN407_WHITE;
    } else {
        append_text(coord, sizeof coord, &used, "NO TOUCH YET");
    }
    draw_clamped(s, text_x, summary_y + 14, coord, coord_color, max_chars);
    char count_text[32];
    used = 0;
    count_text[0] = 0;
    append_text(count_text, sizeof count_text, &used, "TOUCHES: ");
    append_uint(count_text, sizeof count_text, &used, s->touches);
    draw_clamped(s, text_x, summary_y + 24, count_text,
                 JR_DISPLAYTESTSCREEN407_WHITE, max_chars);

    if (s->have_touch) {
        int radius = min_dim / 32;
        if (radius < 6) radius = 6;
        if (radius > 16) radius = 16;
        int pad = radius + 4;
        int cx = s->last_x <= width - 1 ? (int)s->last_x : width - 1;
        int cy = s->last_y <= height - 1 ? (int)s->last_y : height - 1;
        if (cx < pad) cx = pad;
        if (cx > width - 1 - pad) cx = width - 1 - pad;
        if (cy < pad) cy = pad;
        if (cy > height - 1 - pad) cy = height - 1 - pad;
        uint32_t marker = color == JR_DISPLAYTESTSCREEN407_WHITE ?
            JR_DISPLAYTESTSCREEN407_BLACK : JR_DISPLAYTESTSCREEN407_WHITE;
        o->draw_circle(o->ctx, cx, cy, radius, 2, 0, marker);
        o->draw_line(o->ctx, cx - radius - 4, cy, cx + radius + 4, cy, 2,
                     marker);
        o->draw_line(o->ctx, cx, cy - radius - 4, cx, cy + radius + 4, 2,
                     marker);
    }

    int button_scale = actions_h >= 20 && width >= 420 ? 2 : 1;
    const char *label = "NEXT COLOR";
    int label_w = text_length(label) * 6 * button_scale;
    int button_w = label_w + 32;
    if (button_w > width - margin * 2)
        button_w = width - margin * 2;
    if (button_w < label_w + 8) {
        button_scale = 1;
        label_w = text_length(label) * 6;
        button_w = label_w + 16;
        if (button_w > width - margin * 2)
            button_w = width - margin * 2;
    }
    int button_x = (width - button_w) / 2;
    if (button_x < margin) button_x = margin;
    s->next_x = button_x;
    s->next_y = actions_y;
    s->next_w = button_w;
    s->next_h = actions_h;
    o->fill_rect(o->ctx, button_x, actions_y, button_w, actions_h,
                 JR_DISPLAYTESTSCREEN407_BUTTON);
    int label_x = button_x + (button_w - label_w) / 2;
    if (label_x < 0) label_x = 0;
    int label_y = actions_y + (actions_h - 8 * button_scale) / 2;
    if (label_y < actions_y + 1) label_y = actions_y + 1;
    o->draw_text(o->ctx, label_x, label_y, label,
                 JR_DISPLAYTESTSCREEN407_WHITE, button_scale);

    o->fill_rect(o->ctx, margin, footer_y, width - margin * 2, footer_h,
                 JR_DISPLAYTESTSCREEN407_CARD);
    int hint_y = footer_y + (footer_h - 8) / 2;
    if (hint_y < footer_y + 1) hint_y = footer_y + 1;
    o->draw_text(o->ctx, margin + 4, hint_y, "OEM KEY: EXIT",
                 JR_DISPLAYTESTSCREEN407_WHITE, 1);
    if (o->present(o->ctx) != 1) s->present_errors++;
    s->renders++;
}

int jr_displaytest407_init(struct jr_displaytest407 *s,
                          const struct jr_displaytest407_ops *ops)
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
        JR_DISPLAYTESTSCREEN407_DEFAULT_TIMEOUT_MS;
    return 0;
}

int jr_displaytest407_running(const struct jr_displaytest407 *s)
{
    return s && s->active && s->open ? 1 : 0;
}

int jr_displaytest407_color(const struct jr_displaytest407 *s)
{
    return s && s->active ? s->color : 0;
}

unsigned jr_displaytest407_touches(const struct jr_displaytest407 *s)
{
    return s && s->active ? s->touches : 0;
}

int jr_displaytest407_last_touch(const struct jr_displaytest407 *s,
                                 uint16_t *x, uint16_t *y)
{
    if (!s || !s->active || !x || !y || !s->have_touch) return 0;
    *x = s->last_x;
    *y = s->last_y;
    return 1;
}

int jr_displaytest407_open(struct jr_displaytest407 *s)
{
    if (!s || !s->active || !s->ops) return 0;
    s->open = 1;
    s->touch_down = 0;
    s->color = 0;
    s->touches = 0;
    s->color_changes = 0;
    s->have_touch = 0;
    s->last_x = 0;
    s->last_y = 0;
    s->have_time = s->ops->time_ms != NULL;
    s->opened_ms = s->have_time ? s->ops->time_ms(s->ops->ctx) : 0;
    render(s);
    return 1;
}

int jr_displaytest407_close(struct jr_displaytest407 *s)
{
    if (!s || !s->active) return 0;
    int was_open = s->open;
    s->open = 0;
    s->touch_down = 0;
    return was_open;
}

int jr_displaytest407_update(struct jr_displaytest407 *s)
{
    if (!s || !s->active || !s->ops) return -1;
    if (!s->open) return 0;
    if (s->ops->time_ms && s->timeout_ms) {
        uint32_t now = s->ops->time_ms(s->ops->ctx);
        if ((uint32_t)(now - s->opened_ms) >= s->timeout_ms) {
            s->timeouts++;
            (void)jr_displaytest407_close(s);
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
        s->last_x = x;
        s->last_y = y;
        s->have_touch = 1;
        s->touches++;
        s->color = (s->color + 1) % JR_DISPLAYTESTSCREEN407_COLORS;
        s->color_changes++;
        render(s);
    }
    return 1;
}
