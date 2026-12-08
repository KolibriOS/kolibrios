# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 KolibriOS team

"""Run tup, retrying without user namespaces when the kernel denies them."""

import os
import subprocess
import sys

#: The stderr line of tup 0.8 when the user namespace setup fails.
DENIED = "Unable to deny setgroups"

#: The variable tup reads to skip the user namespace setup.
NO_NAMESPACING = "TUP_NO_NAMESPACING"


def run_tup(args, cwd=None):
    """Run `tup args`; retry once without user namespaces when they fail.

    Tup 0.8 aborts when unprivileged user namespaces are denied, as Ubuntu's
    AppArmor restriction does. The retry sets `TUP_NO_NAMESPACING=1`; tup then
    runs in a degraded mode where some dependencies may be missed.
    """
    for attempt in range(2):
        process = subprocess.Popen(["tup", *args], stderr=subprocess.PIPE,
                                   text=True, cwd=cwd)
        assert process.stderr is not None
        lines = []
        for line in process.stderr:
            sys.stderr.write(line)
            sys.stderr.flush()
            lines.append(line)
        process.wait()
        stderr = "".join(lines)
        if process.returncode == 0:
            return process.returncode, stderr
        if (attempt == 0 and NO_NAMESPACING not in os.environ
                and DENIED in stderr):
            print("tup cannot create user namespaces; retrying without them "
                  "(some dependencies may be missed)", file=sys.stderr)
            os.environ[NO_NAMESPACING] = "1"
            continue
        return process.returncode, stderr
