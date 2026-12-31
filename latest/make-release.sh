#!/bin/sh
# Build the installable Jarmin 4.07 release bundle: flatten the ARM receiver
# image, extract the stock CPU0/GCD blobs from the private stock inputs, build
# the versioned .jrm install package and zip it with manifest.json, VERSION
# and SHA256SUMS. The produced package is then validated on the host with
# jr_install407_load_package/validate_stock. No flash is written.
set -eu
cd "$(dirname "$0")"

stock_iso=${1:-stock.iso}
firmware_zip=${2:-firmware.zip}
jarmin_elf=${3:-receiver-407-usb.LAB.elf}
out_dir=${4:-release}

for input in "$stock_iso" "$firmware_zip" "$jarmin_elf"; do
    if [ ! -f "$input" ]; then
        printf 'make-release.sh: missing input %s\n' "$input" >&2
        exit 1
    fi
done

mkdir -p "$out_dir"
python3 -B test/make_release.py --release 50.00.07 --out "$out_dir" \
    "$stock_iso" "$firmware_zip" "$jarmin_elf"

cc -std=c11 -Wall -Wextra -Werror -Iusb test/install_validate407.c \
    usb/install407.c usb/target407.c -o "$out_dir/validation/install_validate407"
"$out_dir/validation/install_validate407" \
    "$out_dir/jarmin-install-50.00.07.jrm" \
    "$out_dir/validation/stock_cpu0.bin" \
    "$out_dir/validation/stock_gcd.bin"

python3 -B test/install_readiness.py --release "$out_dir" \
    --ci-result "${JR_CI_GATE_RESULT:-not-recorded}" \
    --tag "${JR_RELEASE_TAG:-}"

cp ../docs/Jarmin-Install-Guide-FA.md "$out_dir/Jarmin-Install-Guide-FA.md"
cp ../docs/Jarmin-Apple-Auth-Files-FA.md "$out_dir/Jarmin-Apple-Auth-Files-FA.md"

printf 'make-release.sh: release bundle ready at %s/jarmin-4.07-release.zip\n' \
    "$out_dir"
printf 'make-release.sh: readiness report at %s/install-readiness.html and %s/install-readiness.md\n' \
    "$out_dir" "$out_dir"
