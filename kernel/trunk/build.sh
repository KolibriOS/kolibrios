#!/bin/sh
# Compile the KolibriOS kernel on Linux
# 2017, The KolibriOS team

cd "$(dirname "$0")" || exit 1

KERPACK=${KERPACK:-../../programs/other/kpack/kerpack_linux/kerpack}
KOLIBRI_IMG=$HOME/nightly/kolibri.img

replace=0; # Replace kernel in the image file?
echo 'lang fix en_US' > lang.inc
fasm -m 65536 kernel.asm kernel.mnt
"$KERPACK" kernel.mnt kernel.mnt

if [ "$replace" -eq 1 ]; then
    mntpt=$(mktemp -d)

    sudo mount -o loop "$KOLIBRI_IMG" "$mntpt"
    sudo mount -o remount,rw "$mntpt"
    sudo cp kernel.mnt "$mntpt/KERNEL.MNT"
    sudo umount "$mntpt"
    rmdir "$mntpt"
fi
