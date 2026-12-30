#include "early_usb.h"
#include "radio_io_wire.h"
#include <string.h>

/* Called before class selection, serialized with disconnect and replacement.
 * On replacement the OEM provider drains the old lease before releasing its
 * driver. WAIT defers class selection. STOCK hands it back to the OEM caller. */
int jr_radio_enumerated(struct jr_event_sender *sender,
                        const struct jr_enumerated_usb sockets[2],
                        jr_probe_exchange probe, jr_event_send send, void *ctx)
{
    if (!sockets || !sender || !probe || !send) return JR_FRONT_WAIT;
    /* Prefer dashboard data socket (0); faceplate (1) remains supported. */
    unsigned slot = sockets[0].attachment ? 0u : 1u;
    const struct jr_enumerated_usb *front=&sockets[slot];
    uint32_t keys[2]={0,0};
    if (sender->source.keys[slot]!=front->attachment || !front->attachment) {
        if (jr_radio_publish(sender,keys,send,ctx)) return JR_FRONT_WAIT;
    }
    if (!front->attachment) return JR_FRONT_STOCK;
    if (!front->device_descriptor || front->length!=18) return JR_FRONT_WAIT;
    uint8_t request[JR_PROBE_BYTES], reply[JR_DECISION_BYTES];
    size_t used=0;
    jr_put(request,0x4a465031);
    jr_put(request+4,front->attachment);
    for (unsigned i=0;i<18;++i) request[8+i]=front->device_descriptor[i];
    if (probe(ctx,request,sizeof(request),reply,sizeof(reply),&used) ||
        used!=sizeof(reply) || jr_get(reply)!=jr_get(request) ||
        jr_get(reply+4)!=front->attachment || reply[8]>1) return JR_FRONT_WAIT;
    if (reply[8]==JR_FRONT_NEGOTIATE) keys[slot]=front->attachment;
    if (jr_radio_publish(sender,keys,send,ctx)) return JR_FRONT_WAIT;
    return reply[8];
}

int jr_radio_socket_changed(struct jr_event_sender *sender,unsigned slot,
                            uint32_t key,jr_probe_exchange exchange,
                            jr_front_ep0_read read_ep0,jr_event_send send,
                            void *ctx)
{
    if (!sender || !exchange || !send || slot>1) return JR_FRONT_WAIT;
    struct jr_enumerated_usb sockets[2];
    memset(sockets,0,sizeof sockets);
    sockets[slot].attachment=key;
    if (!key) return jr_radio_enumerated(sender,sockets,exchange,send,ctx);
    if (!read_ep0) return JR_FRONT_WAIT;
    if (sender->source.keys[slot] && sender->source.keys[slot]!=key) {
        uint32_t absent[2]={0,0};
        if (jr_radio_publish(sender,absent,send,ctx)) return JR_FRONT_WAIT;
    }
    uint8_t request[JR_ATTACH_BYTES], reply[JR_SETUP_REPLY_BYTES], descriptor[18];
    size_t used=0;
    jr_put(request,JR_ATTACH_MAGIC);
    jr_put(request+4,key);
    if (exchange(ctx,request,sizeof(request),reply,sizeof(reply),&used) ||
        used!=sizeof(reply) || jr_get(reply)!=JR_ATTACH_MAGIC || jr_get(reply+4)!=key)
        return JR_FRONT_WAIT;
    /* Only the standard read-only device-descriptor request is valid here. */
    static const uint8_t allowed[8]={0x80,6,0,1,0,0,18,0};
    for (unsigned i=0;i<8;++i)
        if (reply[8+i]!=allowed[i]) return JR_FRONT_WAIT;
    used=0;
    if (read_ep0(ctx,key,reply+8,descriptor,sizeof(descriptor),&used) ||
        used!=sizeof(descriptor)) return JR_FRONT_WAIT;
    sockets[slot].device_descriptor=descriptor;
    sockets[slot].length=used;
    return jr_radio_enumerated(sender,sockets,exchange,send,ctx);
}

int jr_radio_front_changed(struct jr_event_sender *sender,uint32_t key,
                           jr_probe_exchange exchange,jr_front_ep0_read read_ep0,
                           jr_event_send send,void *ctx)
{
    return jr_radio_socket_changed(sender,1,key,exchange,read_ep0,send,ctx);
}

void jr_usb_button_pressed(struct jr_manual_usb *mode)
{
    if (mode && !mode->attachment) mode->armed=1;
}

void jr_front_reset(struct jr_manual_usb *mode)
{
    if (!mode) return;
    uint32_t serial=mode->sender.source.state.serial;
    memset(mode,0,sizeof *mode);
    if (serial) {
        mode->sender.source.state.serial =
            serial==UINT32_MAX ? 1 : serial+1;
    }
    mode->route=JR_FRONT_STOCK;
}

static unsigned mode_slot(const struct jr_manual_usb *mode)
{
    return mode && mode->dashboard ? 0u : 1u;
}

int jr_manual_front_changed(struct jr_manual_usb *mode,uint32_t key,
                            jr_probe_exchange probe,jr_front_ep0_read read_ep0,
                            jr_event_send send,void *ctx)
{
    if (!mode) return JR_FRONT_WAIT;
    if (mode->returning && mode->attachment==key) return JR_FRONT_WAIT;
    if (mode->attachment && mode->attachment!=key) {
        if (mode->armed && !mode->returning &&
            jr_radio_socket_changed(&mode->sender,mode_slot(mode),0,probe,read_ep0,send,ctx)==JR_FRONT_WAIT)
            return JR_FRONT_WAIT;
        mode->armed=0;
        mode->attachment=0;
        mode->returning=0;
        mode->route=JR_FRONT_STOCK;
        mode->waiting=0;
    }
    if (!key) return JR_FRONT_STOCK;
    if (mode->attachment!=key) {
        mode->attachment=key;
        mode->route=mode->armed ? JR_FRONT_WAIT : JR_FRONT_STOCK;
    }
    if (mode->route==JR_FRONT_WAIT)
        mode->route=jr_radio_socket_changed(&mode->sender,mode_slot(mode),key,probe,read_ep0,send,ctx);
    return mode->route;
}

int jr_manual_return_stock(struct jr_manual_usb *mode, uint32_t key,
                           jr_oem_step drain, jr_oem_step resume, void *ctx)
{
    if (!mode || mode->attachment!=key) return JR_FRONT_WAIT;
    if (!key || mode->route==JR_FRONT_STOCK) {
        mode->armed=0;
        return JR_FRONT_STOCK;
    }
    if (!drain || !resume) return JR_FRONT_WAIT;
    if (mode->returning!=JR_RESUMING) {
        mode->returning=JR_DRAINING;
        if (drain(ctx,key)) return JR_FRONT_WAIT;
        mode->returning=JR_RESUMING;
    }
    /* Retire the old attachment locally after the peer has been fenced.
     * Keep the serial monotonic for the next attachment. */
    if (mode->sender.source.keys[mode_slot(mode)]) {
        uint32_t empty[2]={0,0};
        uint8_t event[JARMIN_RADIO_EVENT_SIZE];
        if (jarmin_radio_snapshot(&mode->sender.source,empty,event))
            return JR_FRONT_WAIT;
    }
    if (resume(ctx,key)) return JR_FRONT_WAIT;
    mode->route=JR_FRONT_STOCK;
    mode->armed=0;
    mode->returning=0;
    return JR_FRONT_STOCK;
}

static int ready_front(const struct jr_manual_usb *mode, uint32_t key)
{
    unsigned slot = mode_slot(mode);
    return mode->armed && mode->sender.source.keys[slot]==key &&
        mode->sender.source.state.generation[slot] &&
        mode->sender.acknowledged==mode->sender.source.state.serial;
}

int jr_front_service_result(struct jr_manual_usb *mode, uint32_t key, int result,
                            jr_oem_step drain, jr_oem_step resume, void *ctx)
{
    if (!mode || !key || mode->attachment!=key) return JR_FRONT_WAIT;
    if (result) {
        int rc=jr_manual_return_stock(mode,key,drain,resume,ctx);
        if (rc==JR_FRONT_STOCK) mode->waiting=0;
        return rc;
    }
    if (mode->returning) return JR_FRONT_WAIT;
    if (mode->route==JR_FRONT_AUTH) return JR_FRONT_AUTH;
    if (mode->route==JR_FRONT_CARPLAY) return JR_FRONT_CARPLAY;
    if (mode->route!=JR_FRONT_NEGOTIATE || !ready_front(mode,key))
        return mode->route==JR_FRONT_STOCK ? JR_FRONT_STOCK : JR_FRONT_WAIT;
    mode->route=JR_FRONT_AUTH;
    mode->waiting=0;
    mode->reason=JR_FRONT_REASON_NONE;
    return JR_FRONT_AUTH;
}

int jr_front_auth_result(struct jr_manual_usb *mode, uint32_t key, int result,
                         jr_oem_step drain, jr_oem_step resume, void *ctx)
{
    if (!mode || !key || mode->attachment!=key) return JR_FRONT_WAIT;
    if (result) {
        int rc=jr_manual_return_stock(mode,key,drain,resume,ctx);
        if (rc==JR_FRONT_STOCK) mode->waiting=0;
        return rc;
    }
    if (mode->returning) return JR_FRONT_WAIT;
    if (mode->route==JR_FRONT_CARPLAY) return JR_FRONT_CARPLAY;
    if (mode->route!=JR_FRONT_AUTH || !ready_front(mode,key))
        return mode->route==JR_FRONT_STOCK ? JR_FRONT_STOCK : JR_FRONT_WAIT;
    mode->route=JR_FRONT_CARPLAY;
    mode->waiting=0;
    mode->reason=JR_FRONT_REASON_NONE;
    return JR_FRONT_CARPLAY;
}

const char *jr_front_reason_name(const struct jr_manual_usb *mode)
{
    if (!mode || mode->reason==JR_FRONT_REASON_NONE) return "none";
    if (mode->reason==JR_FRONT_REASON_AUTH_TIMEOUT) return "auth-timeout";
    return "unknown";
}


int jr_front_service(struct jr_manual_usb *mode, uint32_t key, uint32_t now,
                     uint32_t timeout, const struct jr_front_ops *ops, void *ctx)
{
    if (!mode || !ops || !timeout || timeout>INT32_MAX) return JR_FRONT_WAIT;
    if (!key || mode->attachment!=key) mode->waiting=0;
    if (key && key==mode->attachment && (mode->returning ||
        (mode->waiting && now-mode->wait_start>=timeout))) {
        if (!mode->returning && mode->route==JR_FRONT_AUTH)
            mode->reason=JR_FRONT_REASON_AUTH_TIMEOUT;
        int result=jr_manual_return_stock(mode,key,ops->drain,ops->resume,ctx);
        if (result==JR_FRONT_STOCK) mode->waiting=0;
        return result;
    }
    int result=jr_manual_front_changed(mode,key,ops->probe,ops->read,ops->send,ctx);
    if ((result==JR_FRONT_WAIT || result==JR_FRONT_AUTH) &&
        key && mode->attachment==key) {
        if (!mode->waiting) mode->wait_start=now;
        mode->waiting=1;
    } else {
        mode->waiting=0;
    }
    return result;
}

