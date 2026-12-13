#!/usr/bin/env python3
"""Run one KITT program in a writable copy of the paired hosted guest.

Run under xvfb-run. The program's output goes to <out>/<program>.log; each
"snapshot NAME" line it prints is captured from the X display to
<out>/NAME.png while the program waits. Passes when the log ends with
"<marker>=pass"."""
import argparse
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

CRASH = re.compile(r"Trap signal|\[UserAlert\]|task suspended|Segmentation fault")

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--sdk", type=Path, default=Path(os.environ.get(
    "AROS_SDK", Path.home() / "aros-sdk/hosted-x86_64/current")))
parser.add_argument("--timeout", type=float, default=120)
parser.add_argument("--marker", required=True)
parser.add_argument("--guest-from", type=Path,
                    help="copy this prepared guest (for example one staged by aros-inference) instead of the pair's")
parser.add_argument("out", type=Path)
parser.add_argument("program", type=Path)
parser.add_argument("arguments", nargs="*")
args = parser.parse_args()

sdk = args.sdk.resolve(strict=True)
out = args.out.resolve()
guest = out / "guest"
shutil.rmtree(guest, ignore_errors=True)
out.mkdir(parents=True, exist_ok=True)
for old in out.glob("*.png"):
    old.unlink()
# The Developer SDK is not needed at run time.
source = args.guest_from.resolve(strict=True) if args.guest_from else sdk / "guest"
subprocess.run(["cp", "-a", "--reflink=auto", source, guest], check=True)
if (guest / "Developer").exists():
    shutil.rmtree(guest / "Developer")
name = args.program.name
shutil.copy2(args.program, guest / "C" / name)
log = out / f"{name}.log"
guest_log = guest / f"{name}.log"
guest_log.write_text("")
(guest / "S/Startup-Sequence").write_text(
    f"FailAt 21\nStack 1048576\nC:{name} {' '.join(args.arguments)} >SYS:{name}.log\nC:Shutdown\n")
print(f"SDK {sdk}\nkernel {subprocess.check_output(['sha256sum', guest / 'boot/linux/kernel'], text=True).split()[0]}",
      flush=True)

taken = set()
with (out / "boot.log").open("wb") as boot_log:
    process = subprocess.Popen(["./boot/linux/AROSBootstrap"], cwd=guest, stdin=subprocess.PIPE,
                               stdout=boot_log, stderr=subprocess.STDOUT, start_new_session=True)
    process.stdin.write(b"Execute S:Startup-Sequence\nEndCLI\n")
    process.stdin.close()
    deadline = time.monotonic() + args.timeout
    crashed = False
    while process.poll() is None and time.monotonic() < deadline:
        text = guest_log.read_text(errors="replace")
        for snap in re.findall(r"^snapshot (\S+)$", text, re.MULTILINE):
            if snap not in taken:
                taken.add(snap)
                # The hosted screen opens at the top left of the X display (800x600 here).
                subprocess.run(["import", "-window", "root", "-crop", "800x600+0+0", "+repage",
                                out / f"{snap}.png"], check=False)
        if CRASH.search((out / "boot.log").read_text(errors="replace")):
            crashed = True
            break
        time.sleep(0.05)
    if process.poll() is None:
        os.killpg(process.pid, 9)
        process.wait()
shutil.copy2(guest_log, log)
text = log.read_text(errors="replace")
print(text, end="")
for snap in sorted(taken):
    print(f"captured {out / (snap + '.png')}")
if crashed:
    print("guest crash, see boot.log")
if not re.search(rf"^{re.escape(args.marker)}=pass$", text, re.MULTILINE):
    sys.exit(1)
shutil.rmtree(guest)
