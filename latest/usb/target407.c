#include "target407.h"

static void append_text(char *out, size_t cap, size_t *used,
                        const char *text)
{
    if (!out || !used || !text) return;
    size_t i = 0;
    while (text[i] && *used + 1 < cap) out[(*used)++] = text[i++];
    out[*used] = 0;
}

static void append_uint(char *out, size_t cap, size_t *used, uint32_t value,
                        unsigned width)
{
    char digits[12];
    unsigned count = 0;
    if (!out || !used) return;
    do {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value && count < sizeof digits);
    while (count < width && count < sizeof digits)
        digits[count++] = '0';
    while (count && *used + 1 < cap) out[(*used)++] = digits[--count];
    out[*used] = 0;
}

int jr_target407_accepts(uint32_t radio_release, uint32_t garmin_version)
{
    return radio_release == (uint32_t)JR_TARGET407_RADIO_RELEASE &&
        garmin_version == (uint32_t)JR_TARGET407_GARMIN_VERSION;
}

int jr_target407_check(const struct jr_target407 *target)
{
    if (!target) return JR_TARGET407_ERR_INPUT;
    if (!jr_target407_accepts(target->radio_release,
                              target->garmin_version))
        return JR_TARGET407_ERR_VERSION;
    return JR_TARGET407_OK;
}

const char *jr_target407_stage_name(void)
{
    return "target-version";
}

const char *jr_target407_result_name(int result)
{
    switch (result) {
    case JR_TARGET407_OK: return "ok";
    case JR_TARGET407_ERR_INPUT: return "input";
    case JR_TARGET407_ERR_VERSION: return "target-version";
    default: return "unknown";
    }
}

int jr_target407_describe(const struct jr_target407 *target, char *out,
                          size_t cap)
{
    if (!out || !cap) return 0;
    out[0] = 0;
    size_t used = 0;
    if (!target) {
        append_text(out, cap, &used, "none");
        return 0;
    }
    append_uint(out, cap, &used, target->radio_release / 10000u, 1);
    append_text(out, cap, &used, ".");
    append_uint(out, cap, &used, (target->radio_release / 100u) % 100u, 2);
    append_text(out, cap, &used, ".");
    append_uint(out, cap, &used, target->radio_release % 100u, 2);
    append_text(out, cap, &used, "/");
    append_uint(out, cap, &used, target->garmin_version / 100u, 1);
    append_text(out, cap, &used, ".");
    append_uint(out, cap, &used, target->garmin_version % 100u, 2);
    return jr_target407_check(target) == JR_TARGET407_OK ? 1 : 0;
}
