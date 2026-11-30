"""E2E runner (I7 minimal; grows into I8a). Scenario E1: launch -> main menu.

Each run gets a private directory under build/e2e/runs/:
  game/   symlinks to the pinned install + a hard link of the exe, so the
          game's rgl_log.txt lands here and runs can't contaminate each other
  home/   HOME with .mbwarband/{rgl_config.txt (config/e2e), module, language}
The game runs inside gamescope's headless backend (GPU, no window) with the
test-only no-Steam shim (e2e/nosteam_shim.c) and optionally libwbre.so
preloaded. "Menu reached" = rgl_log.txt says "Finished All"; the runner then
sends SIGTERM (libwbre dumps hit counters on it) and checks for crashes.

Usage:
  uv run tools/e2e.py e1 [--wbre build/wbre/libwbre.so | --wbre none] [--env K=V ...]
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

import wbre_config

ROOT = wbre_config.ROOT
RUNS = ROOT / "build" / "e2e" / "runs"
SHIM_SRC = ROOT / "e2e" / "nosteam_shim.c"
SHIM = ROOT / "build" / "e2e" / "libnosteam.so"
MENU_MARK = b"Finished All"
EXE = "mb_warband_linux"
CRASH_SIGNALS = {signal.SIGSEGV, signal.SIGBUS, signal.SIGILL, signal.SIGFPE, signal.SIGABRT}


def build_shim() -> Path:
    if not SHIM.exists() or SHIM.stat().st_mtime < SHIM_SRC.stat().st_mtime:
        SHIM.parent.mkdir(parents=True, exist_ok=True)
        gcc = ROOT / "tools" / "bin" / "wbre-gcc"
        cmd = [str(gcc), "-std=gnu99", "-O2", "-fPIC", "-shared", "-Wall", "-Wextra", "-Werror"]
        subprocess.run([*cmd, "-o", str(SHIM), str(SHIM_SRC)], check=True)
    return SHIM


def prune_runs(keep: int) -> None:
    """Keep only the newest `keep` run dirs (they hold logs, not game data)."""
    if not RUNS.exists():
        return
    runs = sorted((d for d in RUNS.iterdir() if d.is_dir()), key=lambda d: d.stat().st_mtime, reverse=True)
    for d in runs[keep:]:
        shutil.rmtree(d, ignore_errors=True)


def make_run_dir(name: str, game_dir: Path, module: str) -> Path:
    run = RUNS / f"{name}-{time.strftime('%Y%m%d-%H%M%S')}-{os.getpid()}"
    game = run / "game"
    mb = run / "home" / ".mbwarband"
    game.mkdir(parents=True)
    mb.mkdir(parents=True)
    for entry in game_dir.iterdir():
        if entry.name in (EXE, "rgl_log.txt"):
            continue
        (game / entry.name).symlink_to(entry)
    try:
        os.link(game_dir / EXE, game / EXE)  # /proc/self/exe must point into the run dir
    except OSError:
        shutil.copy2(game_dir / EXE, game / EXE)
    shutil.copy(ROOT / "config" / "e2e" / "rgl_config.txt", mb / "rgl_config.txt")
    (mb / "last_module_warband").write_text(module)
    (mb / "language.txt").write_text("en")
    return run


def run_e1(
    wbre: Path | None = None,
    env: dict[str, str] | None = None,
    module: str = "Native",
    timeout: float = 90.0,
    name: str = "e1",
    keep: int = 30,
) -> dict:
    if not shutil.which("gamescope"):
        sys.exit("gamescope not found: E2E runs need it (headless backend). Arch: pacman -S gamescope")
    prune_runs(max(keep - 1, 0))
    cfg = wbre_config.load()
    exe = wbre_config.require_target(cfg)
    run = make_run_dir(name, exe.parent, module)
    game, log = run / "game", run / "game" / "rgl_log.txt"
    preload = [str(build_shim())] + ([str(wbre.resolve())] if wbre else [])
    genv = {
        "HOME": str(run / "home"),
        "LD_LIBRARY_PATH": str(game),
        "WBRE_HITS": str(run / "hits.txt"),
        "WBRE_CRASH": str(run / "crash.txt"),
        **(env or {}),
    }
    # The wrapper records the game's pid and exit status (gamescope's own
    # exit status says nothing about the game).
    # LD_PRELOAD goes to the game only, not to the shell.
    wrapper = (
        f'cd "{game}" && LD_PRELOAD="{":".join(preload)}" ./{EXE} & '
        f'echo $! > "{run}/pid"; wait $!; echo $? > "{run}/status"'
    )
    cmd = ["gamescope", "--backend", "headless", "-W", "640", "-H", "480", "-w", "640", "-h", "480", "--"]
    cmd += ["env", *[f"{k}={v}" for k, v in genv.items()], "sh", "-c", wrapper]
    t0 = time.monotonic()
    with (run / "stdout.txt").open("wb") as out:
        gs = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)
    menu_s = None
    pid = None
    try:
        while time.monotonic() - t0 < timeout:
            if pid is None and (run / "pid").exists():
                text = (run / "pid").read_text().strip()
                pid = int(text) if text else None
            if log.exists() and MENU_MARK in log.read_bytes():
                menu_s = time.monotonic() - t0
                break
            if (run / "status").exists() or gs.poll() is not None:
                break
            time.sleep(0.05)
        if pid is not None and not (run / "status").exists():
            try:
                os.kill(pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
            deadline = time.monotonic() + 10
            while not (run / "status").exists() and time.monotonic() < deadline:
                time.sleep(0.05)
    finally:
        try:
            os.killpg(gs.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        gs.wait()

    status_text = (run / "status").read_text().strip() if (run / "status").exists() else ""
    status = int(status_text) if status_text else None
    sig = status - 128 if status is not None and status > 128 else None
    crash = (run / "crash.txt").read_text() if (run / "crash.txt").exists() else ""
    hits = {}
    if (run / "hits.txt").exists():
        for line in (run / "hits.txt").read_text().splitlines():
            _addr, count, sym = line.split(" ", 2)
            hits[sym] = int(count)
    crashed = bool(crash) or (sig is not None and sig in CRASH_SIGNALS)
    ok = menu_s is not None and not crashed and status in (0, 128 + signal.SIGTERM)
    result = {
        "scenario": "E1",
        "ok": ok,
        "menu_s": round(menu_s, 2) if menu_s is not None else None,
        "wall_s": round(time.monotonic() - t0, 2),
        "exit_status": status,
        "crashed": crashed,
        "crash": crash,
        "hits": hits,
        "run_dir": str(run),
    }
    (run / "result.json").write_text(json.dumps(result, indent=1))
    return result


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("scenario", choices=["e1"])
    ap.add_argument("--wbre", default=str(ROOT / "build" / "wbre" / "libwbre.so"), help="path or 'none'")
    ap.add_argument("--env", action="append", default=[], metavar="K=V")
    ap.add_argument("--module", default="Native")
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument(
        "--keep", type=int, default=30, help="run dirs to keep under build/e2e/runs (incl. this one)"
    )
    a = ap.parse_args(argv)
    env = dict(kv.split("=", 1) for kv in a.env)
    wbre = None if a.wbre == "none" else Path(a.wbre)
    res = run_e1(wbre, env, a.module, a.timeout, keep=a.keep)
    print(json.dumps(res, indent=1))
    return 0 if res["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
