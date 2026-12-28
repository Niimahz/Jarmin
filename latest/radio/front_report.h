#ifndef JR_FRONT_REPORT_H
#define JR_FRONT_REPORT_H
#include "front_probe.h"
#include <stddef.h>
#include <stdint.h>

/* JSON route-selection report for front transitions. Each row stores the
 * monotonic event counter, selected route, cause and attachment key. */
enum jr_front_report_reason {
    JR_REPORT_REASON_ATTACH=1,
    JR_REPORT_REASON_SERVICE,
    JR_REPORT_REASON_AUTH,
    JR_REPORT_REASON_ERROR,
    JR_REPORT_REASON_DISCONNECT
};

enum { JR_FRONT_REPORT_MAX=64 };

struct jr_front_report_row {
    unsigned event;
    int route;
    int reason;
    uint32_t key;
};

struct jr_front_report {
    unsigned events;
    struct jr_front_report_row rows[JR_FRONT_REPORT_MAX];
};

void jr_front_report_init(struct jr_front_report *);
int jr_front_report_add(struct jr_front_report *, int route, int reason,
                        uint32_t key);
const char *jr_front_report_route_name(int route);
const char *jr_front_report_reason_name(int reason);
int jr_front_report_json(const struct jr_front_report *, char *out, size_t cap);
#endif
