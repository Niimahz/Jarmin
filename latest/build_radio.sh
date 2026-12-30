#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p obj
for source in radio/assembly.c radio/bulk.c radio/pipe_bind.c usb/packet_link.c radio/rpc_send.c radio/oem_irq.c radio/pnd_profile.c radio/front_bind.c usb/usb_probe.c usb/r8_role.c usb/r8_usb407.c usb/ep0_descriptor.c radio/early_usb.c radio/snapshot.c radio/radio_io_dispatch.c radio/freestanding.c; do
    sh-elf-gcc -DJR_RADIO_SERVER -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c "$source" -o "obj/$(basename "$source" .c).sh.o"
done
sh-elf-ld -r -EB obj/assembly.sh.o obj/bulk.sh.o obj/pipe_bind.sh.o obj/packet_link.sh.o obj/rpc_send.sh.o obj/oem_irq.sh.o obj/pnd_profile.sh.o obj/front_bind.sh.o obj/usb_probe.sh.o obj/r8_role.sh.o obj/r8_usb407.sh.o obj/ep0_descriptor.sh.o obj/early_usb.sh.o obj/snapshot.sh.o obj/radio_io_dispatch.sh.o obj/freestanding.sh.o -o radio-407-LAB.o
undefined=$(sh-elf-nm -u radio-407-LAB.o)
if [ -n "$undefined" ]; then
    printf 'undefined symbols in radio-407-LAB.o:\n%s\n' "$undefined" >&2
    exit 1
fi

