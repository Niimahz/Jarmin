#ifndef JARMIN_TABLE_LIFECYCLE_H
#define JARMIN_TABLE_LIFECYCLE_H
#include "usb_session.h"
#include <stdint.h>
/* Unpublished caller-owned ARM table. Caller serializes and drains callbacks.
 * Original USB open/close must refer to the same handle and not claim/release
 * the interface independently. No native backend is implied. */
struct jarmin_usb_bridge { struct jarmin_usb_session *session; void *handle; int (*bounded_read)(struct jarmin_usb_session*,void*,size_t,int,size_t*); };
extern int jarmin_usb_register(void*,size_t,struct jarmin_usb_bridge*);
extern int jarmin_usb_unbind(void*);
struct jarmin_usb_table_lifecycle { struct jarmin_usb_session session; struct jarmin_usb_bridge bridge; uint32_t *table; uint32_t saved_read,saved_write; unsigned bound; };
int jarmin_usb_table_start(struct jarmin_usb_table_lifecycle *,uint32_t *,size_t,const struct jarmin_usb_ops *,void *,const uint8_t *,size_t,uint8_t,uint8_t,void *,int (*)(struct jarmin_usb_session*,void*,size_t,int,size_t*));
int jarmin_usb_table_stop(struct jarmin_usb_table_lifecycle *);
#endif

