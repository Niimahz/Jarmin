#ifndef JR_GARMIN_RX_H
#define JR_GARMIN_RX_H
#include <stddef.h>
#include <stdint.h>
/* Serialized one-frame mailbox. Only publish after checksum validation and
 * successful queue delivery. Provider owns the copy until receive returns. */
struct jr_garmin_inbox {
 uint32_t command, generation, available;
 uint8_t record[8+255];
};
int jr_garmin_receive(void *,uint8_t *,size_t,size_t *);
#endif

