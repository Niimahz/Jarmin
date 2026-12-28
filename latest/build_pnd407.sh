#!/bin/sh
set -eu
cd "$(dirname "$0")"
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/pnd407.c -o pnd407-sh.LAB.o
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/pnd_session.c -o pnd-session-sh.LAB.o
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/oem_irq.c -o pnd-irq-sh.LAB.o
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/pnd_manager.c -o pnd-manager-sh.LAB.o
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/pnd_claim.c -o pnd-claim-sh.LAB.o
sh-elf-gcc -m2a-nofpu -mb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -c radio/pnd_admit.c -o pnd-admit-sh.LAB.o
sh-elf-ld -r -EB pnd-admit-sh.LAB.o pnd-claim-sh.LAB.o pnd-manager-sh.LAB.o pnd-irq-sh.LAB.o pnd407-sh.LAB.o pnd-session-sh.LAB.o -o pnd-link-sh.LAB.o
undefined=$(sh-elf-nm -u pnd-link-sh.LAB.o)
if [ -n "$undefined" ]; then
    printf 'undefined symbols in pnd-link-sh.LAB.o:\n%s\n' "$undefined" >&2
    exit 1
fi
arm-none-eabi-gcc -mcpu=cortex-a8 -mthumb -Os -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iusb -nostdlib -Wl,-Ttext=0x26000000,-e,jr_pnd_accept radio/pnd407.c radio/pnd_receiver.c radio/pnd_register.c -o pnd407-arm.LAB.elf
undefined=$(arm-none-eabi-nm -u pnd407-arm.LAB.elf)
if [ -n "$undefined" ]; then
    printf 'undefined symbols in pnd407-arm.LAB.elf:\n%s\n' "$undefined" >&2
    exit 1
fi

