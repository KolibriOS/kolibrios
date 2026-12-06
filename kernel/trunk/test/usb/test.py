#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    qemu = common.run(root_dir, test_dir, "-usb -device usb-kbd")
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/UHCI.sys mapped to ", timeout = 10)
    qemu.wait_for_debug_log("K : UHCI controller at ", timeout = 10)
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.wait_for_debug_log("K : found USB device with ID ", timeout = 30)
    qemu.wait_for_debug_log("K : USB HID device detected", timeout = 30)
    qemu.kill()
