#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    qemu = common.run(root_dir, test_dir)
    qemu.wait_for_debug_log("K : HPET caps ", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
