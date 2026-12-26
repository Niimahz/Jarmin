#ifndef JR_FRONT_CLIENT_H
#define JR_FRONT_CLIENT_H
#include "packet_link.h"
struct jr_front_client {
    struct jr_proxy proxy;
    struct jarmin_usb_session session;
    struct jr_link *link;
    uint32_t generation;
    int failed;
};
struct jr_front_config {
    struct jr_link *link;
    const uint8_t *config;
    size_t length;
    uint32_t generation;
    uint8_t iface,alt;
};
/* Fresh zeroed client and generation-scoped link after the radio confirms
 * binding. Never reuse on error. Controller drain is handled on the radio. */
int jr_front_open(struct jr_front_client *,const struct jr_front_config *);
int jr_front_notice(struct jr_front_client *,uint8_t *,size_t,int);
int jr_front_send(struct jr_front_client *,const uint8_t *,size_t);
int jr_front_read(struct jr_front_client *,uint8_t *,size_t,int);
int jr_front_close(struct jr_front_client *);
#endif

