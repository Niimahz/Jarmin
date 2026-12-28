#!/bin/sh
set -eu
cd "$(dirname "$0")"
arm-none-eabi-gcc -std=c11 -Os -mcpu=cortex-a8 -mthumb -ffreestanding \
    -fno-builtin -Wall -Wextra -Werror -Iusb -Iradio -nostdlib \
    -Wl,-Ttext=0x20000000,-e,ar_reset \
    radio/early_usb.c radio/pnd407.c radio/pnd_session.c radio/pnd_manager.c \
    radio/oem_irq.c radio/snapshot.c usb/radio_decode.c usb/front_probe.c \
    test/arm_replay.c -o arm-replay.LAB.elf
undefined=$(arm-none-eabi-nm -u arm-replay.LAB.elf)
if [ -n "$undefined" ]; then
    printf 'undefined symbols in arm-replay.LAB.elf:\n%s\n' "$undefined" >&2
    exit 1
fi
