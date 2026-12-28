#include "front_report.h"
#include <stdio.h>
#include <string.h>

void jr_front_report_init(struct jr_front_report *report)
{
    if (report) memset(report,0,sizeof *report);
}

const char *jr_front_report_route_name(int route)
{
    switch (route) {
    case JR_FRONT_WAIT: return "WAIT";
    case JR_FRONT_STOCK: return "STOCK";
    case JR_FRONT_NEGOTIATE: return "NEGOTIATE";
    case JR_FRONT_AUTH: return "AUTH";
    case JR_FRONT_CARPLAY: return "CARPLAY";
    default: return NULL;
    }
}

const char *jr_front_report_reason_name(int reason)
{
    switch (reason) {
    case JR_REPORT_REASON_ATTACH: return "attach";
    case JR_REPORT_REASON_SERVICE: return "service";
    case JR_REPORT_REASON_AUTH: return "auth";
    case JR_REPORT_REASON_ERROR: return "error";
    case JR_REPORT_REASON_DISCONNECT: return "disconnect";
    default: return NULL;
    }
}

int jr_front_report_add(struct jr_front_report *report, int route, int reason,
                        uint32_t key)
{
    if (!report || route==JR_FRONT_WAIT || !jr_front_report_route_name(route) ||
        !jr_front_report_reason_name(reason) ||
        report->events>=JR_FRONT_REPORT_MAX) return -1;
    unsigned event=++report->events;
    struct jr_front_report_row *row=&report->rows[event-1];
    row->event=event;
    row->route=route;
    row->reason=reason;
    row->key=key;
    return 0;
}

int jr_front_report_json(const struct jr_front_report *report, char *out,
                         size_t cap)
{
    if (!report || !out || !cap) return -1;
    size_t used=0;
    int n=snprintf(out,cap,"{\"events\":%u,\"transitions\":[",report->events);
    if (n<0 || (size_t)n>=cap) return -1;
    used=(size_t)n;
    for (unsigned i=0;i<report->events;i++) {
        const struct jr_front_report_row *row=&report->rows[i];
        const char *route=jr_front_report_route_name(row->route);
        const char *reason=jr_front_report_reason_name(row->reason);
        if (!route || !reason || used>=cap) return -1;
        n=snprintf(out+used,cap-used,
                   "%s{\"event\":%u,\"route\":\"%s\",\"reason\":\"%s\","
                   "\"key\":%u}",
                   i ? "," : "",row->event,route,reason,(unsigned)row->key);
        if (n<0 || (size_t)n>=cap-used) return -1;
        used+=(size_t)n;
    }
    if (used>=cap) return -1;
    n=snprintf(out+used,cap-used,"]}");
    if (n<0 || (size_t)n>=cap-used) return -1;
    used+=(size_t)n;
    return (int)used;
}
