#!/usr/bin/python3
import os
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    disk = f"{test_dir}/disk.raw"
    if not os.path.exists(disk):
        with open(disk, "wb") as f:
            f.write(bytes(1 << 20))
    qemu = common.run(
        root_dir, test_dir,
        f"-drive file={disk},format=raw,if=ide,index=0")
    qemu.wait_for_debug_log("K : Channel 1 Disk 0", timeout = 10)
    qemu.wait_for_debug_log("K : Dev: ", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
