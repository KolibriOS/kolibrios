#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    # The default harness boots with the vmware adapter; this checks the boot
    # with the QEMU standard VGA adapter.
    qemu = common.run(root_dir, test_dir, "-vga std")
    qemu.wait_for_debug_log("K : OS version: ", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
