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


def run_tup(args, cwd=None, capture_stdout=False):
    """Run `tup args`; retry once without user namespaces when they fail.

    Tup 0.8 aborts when unprivileged user namespaces are denied, as Ubuntu's
    AppArmor restriction does. The retry sets `TUP_NO_NAMESPACING=1`; tup then
    runs in a degraded mode where some dependencies may be missed.

    Returns `(returncode, stdout, stderr)`. Without `capture_stdout`, stdout is
    `None` and stderr is echoed as it arrives; with it, the whole output is
    captured and a failed run raises `CalledProcessError`.
    """
    for attempt in range(2):
        if capture_stdout:
            done = subprocess.run(["tup", *args], capture_output=True,
                                  text=True, cwd=cwd)
            returncode, stdout, stderr = (done.returncode, done.stdout,
                                          done.stderr)
        else:
            process = subprocess.Popen(["tup", *args],
                                       stderr=subprocess.PIPE, text=True,
                                       cwd=cwd)
            assert process.stderr is not None
            lines = []
            for line in process.stderr:
                sys.stderr.write(line)
                sys.stderr.flush()
                lines.append(line)
            process.wait()
            returncode, stdout, stderr = (process.returncode, None,
                                          "".join(lines))
        if returncode == 0:
            return returncode, stdout, stderr
        if (attempt == 0 and NO_NAMESPACING not in os.environ
                and DENIED in stderr):
            print("tup cannot create user namespaces; retrying without them "
                  "(some dependencies may be missed)", file=sys.stderr)
            os.environ[NO_NAMESPACING] = "1"
            continue
        if capture_stdout:
            raise subprocess.CalledProcessError(returncode, ["tup", *args],
                                                stderr=stderr)
        return returncode, stdout, stderr
