#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    qemu = common.run(root_dir, test_dir, "-device ich9-ahci")
    qemu.wait_for_debug_log("K: found AHCI controller", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
