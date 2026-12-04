import sys
import os
import subprocess

path_to_tools_workspace = os.path.dirname(os.path.abspath(__file__))
path_to_tools = os.path.dirname(path_to_tools_workspace)
sys.path.append(path_to_tools)

from lib.tupfile_parser import parse_required_compilers, parse_tupfile_outputs
from lib.logging import require_tools

def get_executable_file(output_file_list):
    for name in output_file_list:
        if name.endswith(".inc"):
            continue
        return name

def run_tup(args):
    # Tup 0.8 aborts when unprivileged user namespaces are denied, as Ubuntu's
    # AppArmor restriction does. Retry with TUP_NO_NAMESPACING=1; tup then
    # runs in a degraded mode where some dependencies may be missed.
    for attempt in range(2):
        process = subprocess.Popen(["tup", *args], stderr = subprocess.PIPE,
                                   text = True)
        lines = []
        for line in process.stderr:
            sys.stderr.write(line)
            sys.stderr.flush()
            lines.append(line)
        process.wait()
        stderr = "".join(lines)
        if process.returncode == 0:
            return process.returncode, stderr
        if (attempt == 0 and "TUP_NO_NAMESPACING" not in os.environ
                and "Unable to deny setgroups" in stderr):
            print("tup cannot create user namespaces; retrying without them "
                  "(some dependencies may be missed)", file = sys.stderr)
            os.environ["TUP_NO_NAMESPACING"] = "1"
            continue
        return process.returncode, stderr

def build():
    required_compilers = parse_required_compilers("Tupfile.lua")
    require_tools(required_compilers)
    # Build the current directory and below: a bare tup updates the whole tree.
    run_tup(["."])
    output_file_list = parse_tupfile_outputs("Tupfile.lua")
    return get_executable_file(output_file_list)

def clean():
    output_file_list = parse_tupfile_outputs("Tupfile.lua")
    for output_file in output_file_list:
        if os.path.exists(output_file):
            os.remove(output_file)

def main(argv):
    if len(argv) == 2 and argv[1] == "clean":
        clean()
    else:
        build()

if __name__ == "__main__":
    main(sys.argv)
