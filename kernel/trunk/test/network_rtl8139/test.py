#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    # NETCFG from AUTORUN.DAT loads the RTL8139 driver the harness attaches.
    qemu = common.run(root_dir, test_dir)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/RTL8139.sys mapped to ", timeout = 30)
    qemu.wait_for_debug_log("link is up", timeout = 10)
    qemu.kill()
