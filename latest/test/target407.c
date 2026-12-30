#include "../usb/target407.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    assert(!strcmp(jr_target407_stage_name(), "target-version"));
    assert(jr_target407_result_name(JR_TARGET407_OK) &&
           !strcmp(jr_target407_result_name(JR_TARGET407_OK), "ok"));
    assert(!strcmp(jr_target407_result_name(JR_TARGET407_ERR_INPUT),
                   "input"));
    assert(!strcmp(jr_target407_result_name(JR_TARGET407_ERR_VERSION),
                   "target-version"));

    struct jr_target407 good = {JR_TARGET407_RADIO_RELEASE,
                                JR_TARGET407_GARMIN_VERSION};
    assert(jr_target407_check(&good) == JR_TARGET407_OK);
    assert(jr_target407_check(NULL) == JR_TARGET407_ERR_INPUT);
    assert(jr_target407_accepts(500007, 407));
    assert(!jr_target407_accepts(500101, 407));
    assert(!jr_target407_accepts(500007, 511));
    assert(!jr_target407_accepts(500101, 511));
    assert(!jr_target407_accepts(0, 0));

    char text[32];
    assert(jr_target407_describe(&good, text, sizeof text) == 1);
    assert(!strcmp(text, "50.00.07/4.07"));

    struct jr_target407 pkg = {500101, 511};
    assert(jr_target407_check(&pkg) == JR_TARGET407_ERR_VERSION);
    assert(jr_target407_describe(&pkg, text, sizeof text) == 0);
    assert(!strcmp(text, "50.01.01/5.11"));

    struct jr_target407 radio_only = {500101, 407};
    assert(jr_target407_check(&radio_only) == JR_TARGET407_ERR_VERSION);
    assert(jr_target407_describe(&radio_only, text, sizeof text) == 0);
    assert(!strcmp(text, "50.01.01/4.07"));

    struct jr_target407 garmin_only = {500007, 511};
    assert(jr_target407_check(&garmin_only) == JR_TARGET407_ERR_VERSION);
    assert(jr_target407_describe(&garmin_only, text, sizeof text) == 0);
    assert(!strcmp(text, "50.00.07/5.11"));

    struct jr_target407 zero = {0, 0};
    assert(jr_target407_check(&zero) == JR_TARGET407_ERR_VERSION);
    assert(jr_target407_describe(&zero, text, sizeof text) == 0);
    assert(!strcmp(text, "0.00.00/0.00"));

    assert(jr_target407_describe(NULL, text, sizeof text) == 0);
    assert(!strcmp(text, "none"));
    assert(jr_target407_describe(&good, NULL, 10) == 0);
    char small[4];
    assert(jr_target407_describe(&good, small, sizeof small) == 1);
    assert(strlen(small) == 3 && !strcmp(small, "50."));
    puts("PASS target407: 50.00.07 / Garmin 4.07 target gate");
    return 0;
}
