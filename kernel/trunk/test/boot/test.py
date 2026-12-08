#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    qemu = common.run(root_dir, test_dir)
    qemu.wait_for_debug_log("K : OS version: ", timeout = 10)
    qemu.wait_for_debug_log("K : Kernel ABI: ", timeout = 10)
    # The last kernel debug line before the first application is started:
    # the boot reached the end of the kernel initialisation.
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
