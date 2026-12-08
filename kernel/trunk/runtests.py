#!/usr/bin/python3
# Copyright 2021 Magomed Kostoev
# Published under MIT License

import argparse
import importlib.util
import os
import sys
import urllib
from concurrent.futures import ThreadPoolExecutor, as_completed
from shutil import which
import timeit
import urllib.request
import subprocess
from threading import Lock
import tempfile
import traceback
import shlex

# _tools holds the tup retry and the floppy image helper; it must be on the
# path before common, which imports lib.makeflop.
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                             "..", "..", "_tools"))
from lib.tup import run_tup

sys.path.append('test')
import common


def physical_cpu_count():
    """The physical cores among the CPUs this process may run on."""
    topology = "/sys/devices/system/cpu"
    try:
        entries = os.listdir(topology)
    except OSError:
        return os.cpu_count() or 1
    allowed = None
    if hasattr(os, "sched_getaffinity"):
        try:
            allowed = os.sched_getaffinity(0)
        except OSError:
            allowed = None
    cores = set()
    for entry in entries:
        suffix = entry[3:]
        if not entry.startswith("cpu") or not suffix.isdigit():
            continue
        if allowed is not None and int(suffix) not in allowed:
            continue
        online = os.path.join(topology, entry, "online")
        if os.path.exists(online):
            with open(online) as f:
                if f.read().strip() != "1":
                    continue
        siblings = os.path.join(topology, entry, "topology",
                                "thread_siblings_list")
        try:
            with open(siblings) as f:
                cores.add(f.read().strip())
        except OSError:
            continue
    return len(cores) if cores else os.cpu_count() or 1


def parse_args():
    parser = argparse.ArgumentParser(
        description="Run the QEMU tests of kernel/trunk/test.")
    parser.add_argument(
        "-j", "--jobs", type=int, default=physical_cpu_count(),
        help="number of tests to run in parallel (default: the physical "
             "core count)")
    parser.add_argument(
        "--umka", action="store_true",
        help="also run the UMKa tests")
    parser.add_argument(
        "builds_dir", nargs="?",
        help="directory holding data/data/kolibri.img and data/kernel/trunk/kernel.mnt.pretest")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be at least 1")
    return args


def log(s, end="\n"):
    print(s, end=end, flush=True)


def execute(s, mute=False):
    mute = ">/dev/null" if mute else ""
    code = os.system(f"{s}{mute}")
    if code:
        print(f"Command returned {code}: \"{s}\"")
        sys.exit(1)


def download(link, path):
    log(f"Downloading {path}... ", end="")
    urllib.request.urlretrieve(link, path)
    log("Done.")


def tool_exists(name):
    assert(type(name) == str)
    return which(name) is not None


def check_tools(tools):
    assert(type(tools) == list)
    for name_package_pair in tools:
        assert(type(name_package_pair) == list)
        assert(len(name_package_pair) == 2)
        assert(type(name_package_pair[0]) == str)
        assert(type(name_package_pair[1]) == str)

    not_exists = []
    for name, package in tools:
        if not tool_exists(name):
            not_exists.append((name, package))
    if len(not_exists) != 0:
        log("Sorry, I can't find some tools:")

        header_name = "Name"
        header_package = "Package (probably)"

        max_name_len = len(header_name)
        max_package_name_len = len(header_package)
        for name, package in not_exists:
            if len(package) > max_package_name_len:
                max_package_name_len = len(package)
            if len(name) > max_name_len:
                max_name_len = len(name)

        def draw_row(name, package):
            log((f" | {name.ljust(max_name_len)}" +
                 f" | {package.ljust(max_package_name_len)} |"))

        def draw_line():
            log(f" +-{'-' * max_name_len}-+-{'-' * max_package_name_len}-+")

        draw_line()
        draw_row(header_name, header_package)
        draw_line()
        for name, package in not_exists:
            draw_row(name, package)
        draw_line()
        install_command = 'sudo apt install'
        for _, package in not_exists:
            install_command += f' {package}'
        log(f"Try to install with:\n  {install_command}\n")
        sys.exit(1)


def tup_root():
    """The nearest directory above this script that holds Tuprules.lua."""
    path = os.path.dirname(os.path.abspath(__file__))
    while True:
        if os.path.isfile(os.path.join(path, "Tuprules.lua")):
            return path
        parent = os.path.dirname(path)
        if parent == path:
            return None
        path = parent


def prepare_test_img(builds_dir):
    # Get IMG
    if not os.path.exists("kolibri_test.img"):
        if builds_dir is None:
            download("https://builds.kolibrios.org/ci/latest/en_US/data/data/"
                     "kolibri.img", "kolibri_test.img")
        else:
            execute(f"cp {builds_dir}/data/data/kolibri.img kolibri_test.img")

    # Open the IMG
    with open("kolibri_test.img", "rb") as img:
        img_data = img.read()
    img = common.Floppy(img_data)

    # Remove useless folders
    img.delete_path("GAMES")
    img.delete_path("DEMOS")
    img.delete_path("3D")

    # Get test kernel.  The default run goes through the build system every
    # time, so the test exercises this checkout and not a stale image.
    if builds_dir is None:
        root = tup_root()
        if root is None:
            log("runtests.py: no directory with Tuprules.lua above this script")
            sys.exit(1)
        if run_tup(["dbconfig"])[0] != 0:
            if run_tup(["init"], cwd=root)[0] != 0:
                sys.exit(1)
        if run_tup(["kernel.mnt.pretest"])[0] != 0:
            sys.exit(1)
    elif not os.path.exists("kernel.mnt.pretest"):
        kernel_mnt_pretest_subpath = "data/kernel/trunk/kernel.mnt.pretest"
        kernel_mnt_pretest = f"{builds_dir}/{kernel_mnt_pretest_subpath}"
        execute(f"cp {kernel_mnt_pretest} kernel.mnt.pretest", mute=True)

    # Put the kernel into IMG
    with open("kernel.mnt.pretest", "rb") as kernel_mnt_pretest:
        kernel_mnt_pretest_data = kernel_mnt_pretest.read()
    img.add_file_path("KERNEL.MNT", kernel_mnt_pretest_data)
    img.save("kolibri_test.img")


def collect_tests():
    tests = []

    # Collect tests from test folder (not recursively yet)
    for test_folder in os.listdir("test"):
        test_folder_path = f"test/{test_folder}"
        test_file = f"{test_folder_path}/test.py"

        if not os.path.isdir(test_folder_path):
            continue

        if os.path.exists(test_file):
            tests.append(test_folder_path)
    return tests


def run_test(test, root_dir, number, total, print_lock):
    test_dir = f"{root_dir}/{test}"
    start = timeit.default_timer()
    try:
        module_name = "qemu_test_" + test.replace("/", "_").replace("-", "_")
        spec = importlib.util.spec_from_file_location(
            module_name, f"{test_dir}/test.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        module.run(root_dir, test_dir)
    except common.TestException as exception:
        result = exception.kind()
        error = (test, exception)
    except Exception as exception:
        result = "FAILURE"
        error = (test, exception)
    else:
        result = "SUCCESS"
        error = None
    finish = timeit.default_timer()
    with print_lock:
        print(f"[{number}/{total}] {test}... {result} "
              f"({finish - start:.2f} seconds)", flush=True)
    return error


def report_errors(errors):
    if not errors:
        return
    print("Some tests failed:")
    for test, exception in errors:
        print(f"\n{test}: {str(exception)}\n\nTraceback:")
        traceback.print_tb(exception.__traceback__)
        if isinstance(exception, common.TestException):
            print(f"\nQemu command:\n  {exception.cmd()}\n")


def run_tests(tests, root_dir, jobs):
    print("\nRunning QEMU tests.")
    total = len(tests)
    print_lock = Lock()
    errors = []

    def task(number, test):
        return run_test(test, root_dir, number, total, print_lock)

    if jobs <= 1:
        for number, test in enumerate(tests, 1):
            error = task(number, test)
            if error:
                errors.append(error)
    else:
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            futures = [pool.submit(task, number, test)
                       for number, test in enumerate(tests, 1)]
            for future in as_completed(futures):
                error = future.result()
                if error:
                    errors.append(error)
    report_errors(errors)
    return errors


def umka_test_cases():
    """The UMKa cases the kernel runner runs: the non-filesystem ones."""
    def is_filesystem_case(test_dir):
        try:
            with open(f"{test_dir}/tags.txt") as f:
                return any(tag.startswith("fs:") for tag in f.read().split())
        except FileNotFoundError:
            return False

    cases = []
    for test_name in sorted(os.listdir("umka/test")):
        if (len(test_name) < 4 or test_name[0] != "t"
                or not test_name[1:4].isdigit()):
            continue
        test_dir = f"umka/test/{test_name}"
        if not os.path.isfile(f"{test_dir}/run.us"):
            continue
        if is_filesystem_case(test_dir):
            continue
        cases.append(test_name)
    return cases


def umka_test_images():
    """The images the selected cases need, by the names img/gen.sh uses."""
    images = set()
    for test_name in umka_test_cases():
        with open(f"umka/test/{test_name}/run.us") as f:
            for line in f:
                parts = line.split()
                for command in ("disk_add", "ramdisk_init"):
                    if command in parts:
                        index = parts.index(command) + 1
                        if index < len(parts):
                            images.add(os.path.basename(parts[index]))
    return sorted(images)


def test_umka(jobs):
    print("\nRunning UMKa tests.", flush = True)
    tests = umka_test_cases()
    print(f"Skipping the filesystem cases, running {len(tests)} case(s).")
    with tempfile.TemporaryDirectory() as run_dir:
        for test_name in tests:
            os.symlink(os.path.abspath(f"umka/test/{test_name}"),
                       os.path.join(run_dir, test_name))
        process = subprocess.run([os.path.abspath("umka/runtests"),
                                  f"-j{jobs}"], cwd=run_dir)
    return 1 if process.returncode != 0 else 0


def build_umka():
    print("\nBuilding UMKa... ", end = "", flush = True)
    env = os.environ
    env["KOLIBRIOS"] = os.path.abspath("../../")
    env["HOST"] = "linux"
    env["CC"] = "clang"
    popen = subprocess.Popen(shlex.split("make --silent -C umka umka_shell default.skn runtests"), env = env)
    if popen.wait() != 0:
        popen = subprocess.Popen(
            shlex.split("make --no-print-directory -C umka clean "
                        "umka_shell default.skn runtests"), env = env)
        if popen.wait() != 0:
            print("Couldn't build the UMKa tests")
            sys.exit(1)
    if os.system("make --silent -C umka/apps board_cycle") != 0:
        os.system("make --no-print-directory -C umka/apps clean board_cycle")
    if os.system("make --silent -C umka/tools all") != 0:
        os.system("make --no-print-directory -C umka/tools clean all")
    print("Done.")

    print("\nGenerating images for UMKa tests.", flush = True)
    images = umka_test_images()
    if images:
        process = subprocess.run(["sudo", "./gen.sh", *images], cwd="umka/img")
        if process.returncode != 0:
            print("Couldn't generate the UMKa test images")
            sys.exit(1)


def download_umka():
	if not os.path.exists("umka"):
		if os.system("git clone https://github.com/KolibriOS/umka") != 0:
			print("Couldn't clone UMKa repo")
			sys.exit(1)


if __name__ == "__main__":
    args = parse_args()
    root_dir = os.getcwd()

    # Check available tools
    tools = [
        ["qemu-system-i386", "qemu-system-x86"],
        ["fasm", "fasm"],
        ["tup", "tup"],
    ]
    if args.umka:
        tools.append(["git", "git"])
        tools.append(["make", "make"])
    check_tools(tools)

    prepare_test_img(args.builds_dir)
    failed = 0
    if args.umka:
        download_umka()
        build_umka()
        failed += test_umka(args.jobs)
    tests = collect_tests()
    failed += len(run_tests(tests, root_dir, args.jobs))
    sys.exit(1 if failed else 0)
