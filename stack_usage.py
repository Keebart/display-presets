"""Estimate a preset's own peak call path on ARM, without executing the preset."""

import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

LIMIT = 1024
ROOT = Path(__file__).resolve().parent


def compiler(wireless):
    if wireless:
        # Prefer the same SDK selected by Zephyr in the ZMK build container.
        sdk = os.environ.get("ZEPHYR_SDK_INSTALL_DIR")
        roots = [Path(sdk)] if sdk else sorted(Path("/opt").glob("zephyr-sdk-*"), reverse=True)
        for root in roots:
            gcc = root / "arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc"
            if gcc.is_file():
                return str(gcc)
    gcc = shutil.which("arm-none-eabi-gcc")
    if not gcc:
        raise ValueError("Install Arm GNU Toolchain (arm-none-eabi-gcc and binutils) for the stack check")
    return gcc


def function(name):
    # GCC omits the numeric suffix of optimizer clones from its .su output.
    return re.sub(r"\.(constprop|isra|part)\.\d+$", r".\1", name)


def estimate(report, assembly, relocations, roots):
    frames, calls = {}, {}
    for line in report.splitlines():
        location, size, kind = line.split("\t")
        name = function(location.split(":")[-1])
        if kind != "static":
            raise ValueError(f"Unbounded or dynamic stack in {name}")
        frames[name] = max(int(size), frames.get(name, 0))

    # Separate function sections give each direct call a relocation, including
    # calls to static helpers. Inlined code is already in its caller's frame.
    # Callback tables may live outside .text. Include every address-taken
    # function at each indirect call site. Ignore section-relative jump tables.
    callbacks = {function(name) for name in re.findall(
        r"R_ARM_(?:ABS32|REL32)\s+(\w[\w.]*)", relocations
    ) if function(name) in frames}
    caller = None
    for line in assembly.splitlines():
        label = re.match(r"^[0-9a-f]+ <([^>]+)>:", line)
        if label:
            caller = function(label[1])
        call = re.search(r"R_ARM_THM_(CALL|JUMP24|JUMP11)\s+(\S+)", line)
        if call:
            callee = function(call[2].removeprefix(".text."))
            if callee in frames:
                calls.setdefault(caller, set()).add((callee, call[1] == "CALL"))
            elif not callee.startswith(("__aeabi_", "__gnu_")) and callee not in {
                "memcpy", "memmove", "memset", "memcmp", "strlen", "strcmp", "strncmp", "strncpy", "strcpy"
            }:
                raise ValueError(f"Cannot measure call to {callee} in {caller}")
        if re.search(r"\b(?:blx|bx)\s+(?:r\d+|ip|fp|sl|sb)\b", line):
            if not callbacks:
                raise ValueError(f"Cannot measure indirect call in {caller}")
            calls.setdefault(caller, set()).update((target, True) for target in callbacks)

    peaks = {}

    def peak(name, active):
        if name in active:
            raise ValueError(f"Recursive display helper: {name}")
        if name not in frames:
            raise ValueError(f"No ARM stack report for {name}")
        if name not in peaks:
            own = frames[name]
            best = (own, name)
            for child, nested in calls.get(name, ()):
                used, path = peak(child, active | {name})
                # A tail jump releases the caller's frame before the jump.
                best = max(best, (used + (own if nested else 0), name + " → " + path))
            peaks[name] = best
        return peaks[name]

    used, path = max(peak(name, set()) for name in roots)
    if used > LIMIT:
        raise ValueError(f"Display stack exceeds {LIMIT} bytes ({used} bytes): {path}")
    return used


def check_stack(path):
    path = Path(path).resolve()
    wireless = path.parent.name == "sharp_mip"
    gcc = compiler(wireless)
    cpu = "cortex-m4" if wireless else "cortex-m0plus"
    roots = ("ksm_preset_render_left", "ksm_preset_render_right") if wireless else ("kso_preset_render",)
    with tempfile.TemporaryDirectory() as work:
        subprocess.run([
            gcc, "-mcpu=" + cpu, "-mthumb", "-Os", "-std=c11", "-ffreestanding",
            "-ffunction-sections", "-fstack-usage", "-I", str(ROOT / "sdk"),
            "-c", str(path), "-o", "preset.o",
        ], cwd=work, check=True)
        def dump(flags):
            return subprocess.check_output(
                [gcc.removesuffix("gcc") + "objdump", flags, "preset.o"], cwd=work, text=True
            )
        used = estimate((Path(work) / "preset.su").read_text(), dump("-dr"), dump("-r"), roots)
        print(f"{path.parent.parent.name}/{path.parent.name}: ARM preset stack {used}/{LIMIT} bytes")
        return used


if __name__ == "__main__":
    import sys
    for source in sys.argv[1:]:
        check_stack(source)
