#ifndef JR_FRONT_BLUETOOTH_H
#define JR_FRONT_BLUETOOTH_H
#include <stdint.h>

struct jr_manual_usb;

/* Factory Bluetooth state that must remain operational alongside CarPlay. */
struct jr_bluetooth_state {
    int enabled, connected;
    unsigned profile;
};

enum jr_bluetooth_stage {
    JR_BLUETOOTH_STOCK=0,
    JR_BLUETOOTH_CARPLAY,
    JR_BLUETOOTH_FALLBACK
};

struct jr_front_bluetooth {
    struct jr_bluetooth_state initial, current;
    int stage;
    unsigned entries, guards, restores;
};

void jr_front_bluetooth_init(struct jr_front_bluetooth *,
                             struct jr_bluetooth_state initial);
/* Provider reports a factory Bluetooth state change. Sync enforces the
 * preservation and OEM restore rules against the initial snapshot. */
void jr_front_bluetooth_update(struct jr_front_bluetooth *,
                               struct jr_bluetooth_state current);
/* Sync the guard with the front route. Returns 1 when CarPlay is active and
 * the factory Bluetooth state is preserved; 0 otherwise. Disconnect/error
 * never leaves Bluetooth disabled, and returning to STOCK restores initial. */
int jr_front_bluetooth_sync(struct jr_front_bluetooth *,
                            const struct jr_manual_usb *, uint32_t key);
#endif
