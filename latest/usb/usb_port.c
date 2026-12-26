#include "usb_port.h"

static int port_read(struct jarmin_usb_session *session, void *buffer,
                     size_t size, int timeout_ms, size_t *done)
{
    *done = 0;
    if (session->state != 1 || timeout_ms < 0)
        return -1;

    /* port_start always installs the first member of jarmin_usb_port_ops. */
    const struct jarmin_usb_port_ops *ops =
        (const struct jarmin_usb_port_ops *)session->ops;
    size_t received = 0;
    session->state = 2;
    int rc = ops->bulk_read(session->ctx, session->ep.bulk_in, buffer, size,
                            timeout_ms, &received);
    if (received > size) {
        session->state = 3;
        return -1;
    }
    session->state = 1;
    if (rc == 0)
        *done = received;
    return rc;
}

int jarmin_usb_port_start(struct jarmin_usb_table_lifecycle *l, uint32_t *table,
                          size_t bytes, const struct jarmin_usb_port_ops *ops,
                          void *ctx, const uint8_t *descriptor, size_t length,
                          uint8_t iface, uint8_t alt, void *handle)
{
    if (!ops || !ops->bulk_read)
        return -1;
    return jarmin_usb_table_start(l, table, bytes, &ops->session, ctx,
                                  descriptor, length, iface, alt, handle, port_read);
}

