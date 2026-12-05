"""E2E runner (I7/I8a).

Scenarios:
  e1  launch -> main menu ("Finished All" in rgl_log.txt)
  e2  launch -> main menu -> click "Custom Battle" -> click "Start" -> battle scene

Each run gets a private directory under build/e2e/runs/:
  game/   symlinks to the pinned install + a hard link of the exe, so the
          game's rgl_log.txt lands here and runs can't contaminate each other
  home/   HOME with .mbwarband/{rgl_config.txt (config/e2e), module, language}
  shots/  PNG screenshots captured during interactive scenarios (e2)

The game runs inside gamescope's headless backend (GPU, no window) with the
test-only no-Steam shim (e2e/nosteam_shim.c) and optionally libwbre.so
preloaded.

Usage:
  uv run tools/e2e.py e1 [--wbre build/wbre/libwbre.so | --wbre none] [--env K=V ...]
  uv run tools/e2e.py e2 [--wbre build/wbre/libwbre.so | --wbre none] [--env K=V ...]
"""

from __future__ import annotations

import argparse
import ctypes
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
        subprocess.run([*cmd, "-o", str(SHIM), str(SHIM_SRC), "-ldl"], check=True)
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


# 640x480 click coordinates for Native 1.174 (configurable via CLI for discovery/tuning)
DEFAULT_CUSTOM_BATTLE_XY = (92, 262)
DEFAULT_START_BATTLE_XY = (265, 460)


def _read_ppm_rgb(ppm: Path) -> bytes:
    """Return raw RGB pixel bytes from a binary P6 PPM file."""
    data = ppm.read_bytes()
    # Header is 3 newline-separated lines: P6 / "W H" / "255"
    idx = 0
    for _ in range(3):
        idx = data.index(b"\n", idx) + 1
    return data[idx:]


def _frame_diff(a: bytes, b: bytes) -> float:
    """Mean absolute per-channel difference (0..255) across two equal-sized RGB frames."""
    if not a or len(a) != len(b):
        return 0.0
    # Subsample every 16th byte for speed (~57k samples at 640x480x3)
    sa, sb = a[::16], b[::16]
    return sum(abs(x - y) for x, y in zip(sa, sb, strict=True)) / len(sa)


class X11Driver:
    """Minimal X11/XTest mouse driver + ffmpeg x11grab screenshot helper."""

    def __init__(self, display: str, width: int = 640, height: int = 480) -> None:
        self.display = display
        self.width = width
        self.height = height
        self._x11 = ctypes.CDLL("libX11.so.6")
        self._xtst = ctypes.CDLL("libXtst.so.6")
        self._x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
        self._x11.XOpenDisplay.restype = ctypes.c_void_p
        self._x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
        self._x11.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
        self._xtst.XTestFakeMotionEvent.argtypes = [
            ctypes.c_void_p,
            ctypes.c_int,
            ctypes.c_int,
            ctypes.c_int,
            ctypes.c_ulong,
        ]
        self._xtst.XTestFakeButtonEvent.argtypes = [
            ctypes.c_void_p,
            ctypes.c_uint,
            ctypes.c_int,
            ctypes.c_ulong,
        ]
        self._dpy = self._x11.XOpenDisplay(display.encode())
        if not self._dpy:
            raise RuntimeError(f"XOpenDisplay({display!r}) failed")

    def close(self) -> None:
        if self._dpy:
            self._x11.XCloseDisplay(self._dpy)
            self._dpy = None

    def move(self, x: int, y: int) -> None:
        self._xtst.XTestFakeMotionEvent(self._dpy, -1, x, y, 0)
        self._x11.XSync(self._dpy, 0)

    def click(self, x: int, y: int, *, hover_s: float = 0.25, hold_s: float = 0.15) -> None:
        self.move(x, y)
        time.sleep(hover_s)
        self._xtst.XTestFakeButtonEvent(self._dpy, 1, 1, 0)
        self._x11.XSync(self._dpy, 0)
        time.sleep(hold_s)
        self._xtst.XTestFakeButtonEvent(self._dpy, 1, 0, 0)
        self._x11.XSync(self._dpy, 0)

    def screenshot(self, out_png: Path, shot_req: Path, timeout_s: float = 5.0) -> bytes | None:
        out_png.parent.mkdir(parents=True, exist_ok=True)
        ppm = out_png.with_suffix(".ppm")
        ppm.unlink(missing_ok=True)
        shot_req.write_text(str(ppm))
        deadline = time.monotonic() + timeout_s
        while not ppm.exists() and time.monotonic() < deadline:
            time.sleep(0.05)
        if not ppm.exists():
            return None
        rgb = _read_ppm_rgb(ppm)
        r = subprocess.run(
            ["ffmpeg", "-y", "-loglevel", "error", "-i", str(ppm), str(out_png)],
            capture_output=True,
            check=False,
        )
        ppm.unlink(missing_ok=True)
        return rgb if r.returncode == 0 and out_png.exists() else None


def _parse_xy(spec: str) -> tuple[int, int]:
    x_s, y_s = spec.split(",", 1)
    return int(x_s), int(y_s)


def run_e1(
    wbre: Path | None = None,
    env: dict[str, str] | None = None,
    module: str = "Native",
    timeout: float = 90.0,
    name: str = "e1",
    keep: int = 30,
    *,
    scenario: str = "E1",
    custom_battle_xy: tuple[int, int] = DEFAULT_CUSTOM_BATTLE_XY,
    start_battle_xy: tuple[int, int] = DEFAULT_START_BATTLE_XY,
    battle_settle_s: float = 6.0,
) -> dict:
    if not shutil.which("gamescope"):
        sys.exit("gamescope not found: E2E runs need it (headless backend). Arch: pacman -S gamescope")
    prune_runs(max(keep - 1, 0))
    cfg = wbre_config.load()
    exe = wbre_config.require_target(cfg)
    run = make_run_dir(name, exe.parent, module)
    game, log = run / "game", run / "game" / "rgl_log.txt"
    preload = [str(build_shim())] + ([str(wbre.resolve())] if wbre else [])
    shot_req = run / "shot.req"
    genv = {
        "HOME": str(run / "home"),
        "LD_LIBRARY_PATH": str(game),
        "WBRE_HITS": str(run / "hits.txt"),
        "WBRE_CRASH": str(run / "crash.txt"),
        "WBRE_E2E_SHOT_REQ": str(shot_req),
        **(env or {}),
    }
    # The wrapper records the game's pid and exit status (gamescope's own
    # exit status says nothing about the game).
    # LD_PRELOAD goes to the game only, not to the shell.
    wrapper = (
        f'printf "%s" "$DISPLAY" > "{run}/display"; '
        f'cd "{game}" && LD_PRELOAD="{":".join(preload)}" ./{EXE} & '
        f'echo $! > "{run}/pid"; wait $!; echo $? > "{run}/status"'
    )
    cmd = ["gamescope", "--backend", "headless", "-W", "640", "-H", "480", "-w", "640", "-h", "480", "--"]
    cmd += ["env", *[f"{k}={v}" for k, v in genv.items()], "sh", "-c", wrapper]
    t0 = time.monotonic()
    with (run / "stdout.txt").open("wb") as out:
        gs = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)
    menu_s = None
    custom_battle_s = None
    battle_started_s = None
    menu_to_cb_diff = 0.0
    cb_to_battle_diff = 0.0
    shots: list[str] = []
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

        if scenario == "E2" and menu_s is not None and not (run / "status").exists():
            display = (run / "display").read_text().strip() if (run / "display").exists() else ""
            drv = X11Driver(display) if display else None
            rgb1 = rgb2 = rgb3 = None
            try:
                # Let the main menu finish fading in / rendering a few frames.
                time.sleep(2.5)
                if drv is not None and not (run / "status").exists():
                    p1 = run / "shots" / "01_main_menu.png"
                    rgb1 = drv.screenshot(p1, shot_req)
                    if rgb1 is not None:
                        shots.append(str(p1))
                    drv.click(*custom_battle_xy)
                    custom_battle_s = time.monotonic() - t0
                    time.sleep(2.5)
                if drv is not None and not (run / "status").exists():
                    p2 = run / "shots" / "02_custom_battle_menu.png"
                    rgb2 = drv.screenshot(p2, shot_req)
                    if rgb2 is not None:
                        shots.append(str(p2))
                    if rgb1 is not None and rgb2 is not None:
                        menu_to_cb_diff = _frame_diff(rgb1, rgb2)
                    drv.click(*start_battle_xy)
                    # Wait for the battle scene to load & run a few seconds without crashing.
                    deadline_b = min(t0 + timeout, time.monotonic() + battle_settle_s)
                    while time.monotonic() < deadline_b and not (run / "status").exists():
                        time.sleep(0.2)
                    if not (run / "status").exists():
                        battle_started_s = time.monotonic() - t0
                        p3 = run / "shots" / "03_battle_scene.png"
                        rgb3 = drv.screenshot(p3, shot_req)
                        if rgb3 is not None:
                            shots.append(str(p3))
                        if rgb2 is not None and rgb3 is not None:
                            cb_to_battle_diff = _frame_diff(rgb2, rgb3)
            finally:
                if drv is not None:
                    drv.close()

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
    reached = (
        battle_started_s is not None and menu_to_cb_diff >= 10.0 and cb_to_battle_diff >= 10.0
        if scenario == "E2"
        else menu_s is not None
    )
    ok = reached and not crashed and status in (0, 128 + signal.SIGTERM)
    result = {
        "scenario": scenario,
        "ok": ok,
        "menu_s": round(menu_s, 2) if menu_s is not None else None,
        "custom_battle_s": round(custom_battle_s, 2) if custom_battle_s is not None else None,
        "battle_started_s": round(battle_started_s, 2) if battle_started_s is not None else None,
        "menu_to_cb_diff": round(menu_to_cb_diff, 1) if scenario == "E2" else None,
        "cb_to_battle_diff": round(cb_to_battle_diff, 1) if scenario == "E2" else None,
        "wall_s": round(time.monotonic() - t0, 2),
        "exit_status": status,
        "crashed": crashed,
        "crash": crash,
        "shots": shots,
        "hits": hits,
        "run_dir": str(run),
    }
    (run / "result.json").write_text(json.dumps(result, indent=1))
    return result


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("scenario", choices=["e1", "e2"])
    ap.add_argument("--wbre", default=str(ROOT / "build" / "wbre" / "libwbre.so"), help="path or 'none'")
    ap.add_argument("--env", action="append", default=[], metavar="K=V")
    ap.add_argument("--module", default="Native")
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument("--custom-battle-xy", default=f"{DEFAULT_CUSTOM_BATTLE_XY[0]},{DEFAULT_CUSTOM_BATTLE_XY[1]}")
    ap.add_argument("--start-battle-xy", default=f"{DEFAULT_START_BATTLE_XY[0]},{DEFAULT_START_BATTLE_XY[1]}")
    ap.add_argument("--battle-settle", type=float, default=6.0)
    ap.add_argument(
        "--keep", type=int, default=30, help="run dirs to keep under build/e2e/runs (incl. this one)"
    )
    a = ap.parse_args(argv)
    env = dict(kv.split("=", 1) for kv in a.env)
    wbre = None if a.wbre == "none" else Path(a.wbre)
    res = run_e1(
        wbre,
        env,
        a.module,
        a.timeout,
        name=a.scenario,
        keep=a.keep,
        scenario=a.scenario.upper(),
        custom_battle_xy=_parse_xy(a.custom_battle_xy),
        start_battle_xy=_parse_xy(a.start_battle_xy),
        battle_settle_s=a.battle_settle,
    )
    print(json.dumps(res, indent=1))
    return 0 if res["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
