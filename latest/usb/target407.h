#ifndef JR_TARGET407_H
#define JR_TARGET407_H
#include <stddef.h>
#include <stdint.h>

/* Explicit boot/assembly target gate for the Jarmin receiver.
 *
 * The only accepted release/profile pair is radio 50.00.07 with Garmin 4.07
 * (407). Any other pair, including 50.01.01 with Garmin 5.11, is rejected
 * before hardware stages with the stage name "target-version". No 5.11
 * address table or execution path is defined here. */
enum {
    JR_TARGET407_RADIO_RELEASE = 500007,
    JR_TARGET407_GARMIN_VERSION = 407
};

enum jr_target407_error {
    JR_TARGET407_OK = 0,
    JR_TARGET407_ERR_INPUT = -90,
    JR_TARGET407_ERR_VERSION = -91
};

struct jr_target407 {
    uint32_t radio_release;
    uint32_t garmin_version;
};

/* Returns JR_TARGET407_OK only for 500007/407, ERR_INPUT for NULL and
 * ERR_VERSION for any other pair. */
int jr_target407_check(const struct jr_target407 *);
int jr_target407_accepts(uint32_t radio_release, uint32_t garmin_version);
const char *jr_target407_stage_name(void);
const char *jr_target407_result_name(int result);
/* Writes "50.00.07/4.07" (or the supplied pair) into out and returns 1 when
 * the pair is the accepted target, 0 otherwise. */
int jr_target407_describe(const struct jr_target407 *, char *out, size_t cap);
#endif
