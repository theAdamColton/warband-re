"""clang-tidy over libwbre's compile database, against GCC 5.4's own headers.

The headers (libstdc++ 5, glibc of the toolchain image) are copied once from
the docker image into build/toolchain/sysroot, so clang parses exactly what
GCC 5.4 compiled. Checks live in .clang-tidy. hook/ findings are errors;
src/ findings are reported but don't fail (reconstructed code mirrors the
original, bugs included).

  uv run tools/build_wbre.py      # writes build/wbre/compile_commands.json
  uv run tools/tidy.py [--db build/wbre] [files...]
"""

from __future__ import annotations

import argparse
import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

import wbre_config

ROOT = wbre_config.ROOT
SYSROOT = ROOT / "build" / "toolchain" / "sysroot"
INCLUDE_DIRS = [  # `g++ -E -v` search order inside the image
    "/usr/include/c++/5",
    "/usr/include/x86_64-linux-gnu/c++/5",
    "/usr/include/c++/5/backward",
    "/usr/lib/gcc/x86_64-linux-gnu/5/include",
    "/usr/local/include",
    "/usr/lib/gcc/x86_64-linux-gnu/5/include-fixed",
    "/usr/include/x86_64-linux-gnu",
    "/usr/include",
]
COPY = ["/usr/include", "/usr/local/include", "/usr/lib/gcc/x86_64-linux-gnu/5"]
GCC_ONLY = {"-fno-optimize-sibling-calls"}  # flags clang warns about; irrelevant to analysis


def image() -> str:
    return os.environ.get("WBRE_TOOLCHAIN_IMAGE", "wbre-gcc54")


def ensure_sysroot() -> Path:
    chroot = os.environ.get("WBRE_TOOLCHAIN_CHROOT")  # agent sandbox: same image rootfs, no docker
    if chroot:
        stamp = SYSROOT / ".image"
        if not (stamp.exists() and stamp.read_text() == "chroot"):
            shutil.rmtree(SYSROOT, ignore_errors=True)
            for d in COPY:
                shutil.copytree(Path(chroot) / d.lstrip("/"), SYSROOT / d.lstrip("/"), symlinks=True)
            stamp.write_text("chroot")
        return SYSROOT
    img_id = subprocess.run(
        ["docker", "image", "inspect", "-f", "{{.Id}}", image()], check=True, capture_output=True, text=True
    ).stdout.strip()
    stamp = SYSROOT / ".image"
    if stamp.exists() and stamp.read_text() == img_id:
        return SYSROOT
    shutil.rmtree(SYSROOT, ignore_errors=True)
    cid = subprocess.run(
        ["docker", "create", image()], check=True, capture_output=True, text=True
    ).stdout.strip()
    try:
        for d in COPY:
            dest = SYSROOT / d.lstrip("/")
            dest.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(["docker", "cp", "-q", f"{cid}:{d}", str(dest)], check=True)
    finally:
        subprocess.run(["docker", "rm", cid], check=True, capture_output=True)
    stamp.write_text(img_id)
    return SYSROOT


def clang_db(db_dir: Path, sysroot: Path, out: Path) -> list[str]:
    entries = json.loads((db_dir / "compile_commands.json").read_text())
    inc = ["-nostdinc", "-nostdinc++"] + [a for d in INCLUDE_DIRS for a in ("-isystem", str(sysroot) + d)]
    for e in entries:
        args = [a for a in shlex.split(e["command"])[1:] if a not in GCC_ONLY]
        e["command"] = shlex.join(["clang++", "-std=gnu++98", "--target=x86_64-linux-gnu", *inc, *args])
    out.mkdir(parents=True, exist_ok=True)
    (out / "compile_commands.json").write_text(json.dumps(entries, indent=1))
    return [e["file"] for e in entries]


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--db", type=Path, default=ROOT / "build" / "wbre")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args(argv)
    if not (a.db / "compile_commands.json").exists():
        sys.exit(f"{a.db}/compile_commands.json missing: run `uv run tools/build_wbre.py`")
    out = ROOT / "build" / "tidy"
    files = a.files or clang_db(a.db, ensure_sysroot(), out)
    if a.files:
        clang_db(a.db, ensure_sysroot(), out)
    hook = [f for f in files if "/hook/" in f]
    rest = [f for f in files if "/hook/" not in f]
    rc = 0
    base = ["clang-tidy", "-p", str(out), "--quiet"]
    if hook:
        rc |= subprocess.run([*base, "--warnings-as-errors=*", *hook], check=False).returncode
    if rest:
        subprocess.run([*base, *rest], check=False)
    return rc


if __name__ == "__main__":
    sys.exit(main())
