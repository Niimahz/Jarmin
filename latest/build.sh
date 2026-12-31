#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p obj/arm
for src in usb/*.c; do
    obj=$(basename "$src" .c)
    arm-none-eabi-gcc -std=c11 -Os -mcpu=cortex-a8 -mthumb -ffreestanding -Wa,--noexecstack -Wall -Wextra -Werror -c "$src" -o "obj/arm/$obj.o"
done
arm-none-eabi-ld -e jr_start407 -Map=receiver-407-usb.LAB.map integrated-provider.LAB.o obj/arm/*.o -o receiver-407-usb.LAB.elf
undefined=$(arm-none-eabi-nm -u receiver-407-usb.LAB.elf)
if [ -n "$undefined" ]; then
    printf 'undefined symbols in receiver-407-usb.LAB.elf:\n%s\n' "$undefined" >&2
    exit 1
fi

