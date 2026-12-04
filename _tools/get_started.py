#!/usr/bin/python3
# Copyright Magomed Kostoev
# Published under MIT license

import os
import shutil
import subprocess

from lib.network import download
from lib.logging import log
from lib.constants import tools, tools_workspace, tools_cache, tools_cache_kolibri_img

def generate_script_executing_script(script_to_execute):
    script_to_execute = script_to_execute.replace("\\", "\\\\")
    contents = ""
    contents += "#!/usr/bin/env python3\n"
    contents += "from importlib.machinery import SourceFileLoader\n"
    contents += f"SourceFileLoader('__main__', '{script_to_execute}').load_module()\n"
    return contents

def create_workspace_script(name, script_to_execute):
    log(f"Installing {name}... ", end = "")

    script_contents = generate_script_executing_script(script_to_execute)
    with open(name, "w") as f:
        f.write(script_contents)
    os.chmod(name, os.stat(name).st_mode | 0o111)

    log("Done")

def init_tup():
    tup_root = os.path.dirname(tools)
    nested = os.path.join(os.getcwd(), ".tup")
    if os.path.isdir(nested) and os.path.abspath(os.getcwd()) != tup_root:
        print(f"Found {nested}, which shadows the repository root")
        print(f"{tup_root}. Remove it and run this script again.")
        exit(1)
    if not os.path.isdir(os.path.join(tup_root, ".tup")):
        subprocess.run(["tup", "init"], cwd=tup_root, check=True)

if __name__ == "__main__":
    # Check if we have tup installed
    if shutil.which("tup") == None:
        print("Sorry, I haven't found tup")
        print("Possible solutions:")
        print("- Run nix-shell in the repository root: shell.nix provides")
        print("  the tup the project builds with")
        print("- If you already have a tup 0.8 build, add its folder to PATH")
        print("The Ubuntu tup package might not provide tup.getvariantdir(),")
        print("and the current tup from the upstream repository might reject")
        print("the in-tree data/<lang>/tup.config files; the project builds")
        print("with tup 0.8, which nixpkgs provides.")
        exit()
    # Initialize tup at the repository root: the tree's Tuprules.lua, which
    # defines HELPERDIR, lives there.
    init_tup()
    # Create (in current directory) scripts that execute
    # the same named scripts from _tools/workspace
    tools_workspace_run_py = os.path.join(tools_workspace, "run.py")
    tools_workspace_build_py = os.path.join(tools_workspace, "build.py")
    create_workspace_script("run.py", tools_workspace_run_py)
    create_workspace_script("build.py", tools_workspace_build_py)
    print()
    print("Run ./build.py to build the project;")
    print("run ./run.py to run it.")

