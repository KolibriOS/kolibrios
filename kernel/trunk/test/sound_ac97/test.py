#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    # @VOLUME in AUTORUN.DAT starts SOUND.SYS, which selects the AC97 driver
    # for QEMU's Intel 82801AA controller.
    qemu = common.run(root_dir, test_dir, "-device AC97")
    qemu.wait_for_debug_log("Detecting hardware...", timeout = 30)
    qemu.wait_for_debug_log(
        "Multimedia audio controller detected with PciId=8086:2415",
        timeout = 10)
    qemu.wait_for_debug_log("Loading AC97", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/AC97.sys mapped to ", timeout = 30)
    qemu.kill()
