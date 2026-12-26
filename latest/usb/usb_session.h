#ifndef JARMIN_USB_SESSION_H
#define JARMIN_USB_SESSION_H
#include "usb_probe.h"
/* Synchronous backend; caller serializes operations. No assumed native ABI. */
struct jarmin_usb_ops { int (*claim)(void*,uint8_t,uint8_t); int (*release)(void*,uint8_t); int (*bulk)(void*,uint8_t,void*,size_t,size_t*); };
struct jarmin_usb_session { const struct jarmin_usb_ops *ops; void *ctx; struct jarmin_usb_candidate ep; unsigned state; };
int jarmin_usb_open(struct jarmin_usb_session*,const struct jarmin_usb_ops*,void*,const uint8_t*,size_t,uint8_t,uint8_t);
int jarmin_usb_transfer(struct jarmin_usb_session*,int,void*,size_t,size_t*);
int jarmin_usb_close(struct jarmin_usb_session*);
#endif

