#include "radio_io_app.h"

static int resolve(void *ctx, unsigned slot, uint32_t gen, struct jarmin_phone_port *out)
{
    struct jr_attachment *ports=ctx;
    if (slot>1) return 0;
    const struct jr_attachment *a=&ports[slot];
    if (!a->proxy || a->proxy->fenced || !a->proxy->exchange ||
        a->proxy->slot!=slot || a->proxy->generation!=gen ||
        !a->configuration || !a->length || !a->handle) return 0;
    *out=(struct jarmin_phone_port){.generation=gen,.ctx=a->proxy,.ops=&jr_proxy_ops,
        .configuration=a->configuration,.length=a->length,.handle=a->handle,
        .iface=a->iface,.alternate=a->alternate};
    return 1;
}

int jr_app_event(struct jarmin_radio_app *app, uint32_t *table, size_t bytes,
                 const uint8_t *event, size_t length, struct jr_attachment ports[2],
                 int *ran, int *status)
{
    if (!ports) return -1;
    return jarmin_radio_app_event(app,table,bytes,event,length,resolve,ports,ran,status);
}

