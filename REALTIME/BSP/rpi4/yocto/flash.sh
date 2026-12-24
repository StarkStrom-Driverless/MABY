#!/usr/bin/env bash
set -euo pipefail

IMAGE="$1"
BUILD_TARGET="$2"
DEV="/dev/$(basename "${SD:-}")"

is_card() {
    local name type size rm tran
    [ -b "$1" ] || return 1
    read -r type size rm < <(lsblk -bdno TYPE,SIZE,RM "$1")
    tran="$(lsblk -dno TRAN "$1" | tr -d ' ')"
    name="$(basename "$1")"
    [ "$type" = disk ] && [ "$size" -gt 0 ] || return 1
    [ "$rm" = 1 ] || [ "$tran" = usb ] || [[ "$name" == mmcblk* ]] || return 1
    ! lsblk -no MOUNTPOINTS "$1" | grep -qE '^(/|/boot.*|/home.*|/usr.*|/var.*|\[SWAP\])$'
}

if [ ! -f "$IMAGE" ]; then
    echo "Image not found: $IMAGE" >&2
    echo "Build it first with the target $BUILD_TARGET" >&2
    exit 1
fi

if [ -z "${SD:-}" ] || ! is_card "$DEV"; then
    [ -z "${SD:-}" ] && echo "No SD card given, set SD=<device>, e.g. SD=sdd" >&2
    [ -n "${SD:-}" ] && echo "$DEV is not an SD card (missing, internal or system disk)" >&2
    echo "Possible devices:" >&2
    for name in $(lsblk -dno NAME); do
        if is_card "/dev/$name"; then
            lsblk -dno NAME,SIZE,MODEL "/dev/$name" >&2
        fi
    done
    exit 1
fi

echo "Image: $(readlink -f "$IMAGE")"
lsblk -o NAME,SIZE,MODEL,LABEL,MOUNTPOINTS "$DEV"
read -r -p "Everything on $DEV will be overwritten. Continue? [y/N] " answer
[[ "$answer" == [yY] ]] || { echo "Cancelled"; exit 1; }

while read -r part; do
    sudo umount "$part"
done < <(lsblk -nro PATH,MOUNTPOINT "$DEV" | awk '$2 != "" {print $1}')

bzcat "$IMAGE" | sudo dd of="$DEV" bs=4M status=progress conv=fsync
echo "Done, $DEV can be removed"
