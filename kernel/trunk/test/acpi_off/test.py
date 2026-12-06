#!/usr/bin/python3
import sys

sys.path.append('../')
import common


def run(root_dir, test_dir):
    # Without ACPI the kernel falls back to the PIC and the PIT: it does not
    # bring up the second CPU and does not find the HPET.
    qemu = common.run(root_dir, test_dir, "-smp 2 -machine acpi=off")
    qemu.wait_for_debug_log("K : OS version: ", timeout = 10)
    qemu.wait_for_debug_log("K : 1 CPU detected", timeout = 10)
    qemu.assert_no_debug_log("K : HPET caps ")
    qemu.wait_for_debug_log(
        "K : driver /sys/drivers/PS2MOUSE.SYS mapped to ", timeout = 30)
    qemu.kill()
