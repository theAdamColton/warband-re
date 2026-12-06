"""Binary-search a failing E2E scenario (crash or behavioral regression) via WBRE_ENABLE.

Usage:
  uv run tools/bisect_e2e.py e4 --wbre build/wbre/libwbre.so
  uv run tools/bisect_e2e.py e4 --wbre /path/to/libwbre.so --hits build/e2e/runs/.../hits.txt
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import e2e
import wbre_config

ROOT = wbre_config.ROOT


def _collect_equiv_syms(root: Path) -> set[str]:
    syms: set[str] = set()
    for d in ("src", "include"):
        base = root / d
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.suffix in (".h", ".hpp", ".cpp", ".inl"):
                for m in re.finditer(r"WBRE_EQUIV\s+(\S+)", p.read_text(errors="ignore")):
                    syms.add(m.group(1).rstrip(":"))
    return syms


def _load_hits(hits_path: Path, equiv_syms: set[str]) -> tuple[list[tuple[str, str]], list[tuple[str, str]]]:
    equiv_hits: list[tuple[str, str]] = []
    match_hits: list[tuple[str, str]] = []
    for line in hits_path.read_text().splitlines():
        addr, count, sym = line.split(" ", 2)
        if int(count) <= 0:
            continue
        if sym in equiv_syms:
            equiv_hits.append((addr, sym))
        else:
            match_hits.append((addr, sym))
    return equiv_hits, match_hits


def _run_subset(
    label: str,
    scenario: str,
    wbre: Path,
    items: list[tuple[str, str]],
    *,
    timeout: float,
    battle_settle: float | None,
) -> dict:
    enable = ",".join(addr for addr, _ in items)
    res = e2e.run_e1(
        wbre,
        {"WBRE_ENABLE": enable, "WBRE_QUIET": "1"},
        timeout=timeout,
        name=f"bisect-{scenario}-{label}",
        scenario=scenario.upper(),
        battle_settle_s=battle_settle,
    )
    status = "PASS" if res["ok"] else ("CRASH" if res["crashed"] else "FAIL")
    extra = ""
    if res.get("charge_ring_px") is not None:
        extra += f" charge_px={res['charge_ring_px']}"
    if res.get("crash"):
        extra += f" crash={res['crash'].splitlines()[0]}"
    print(
        f"[{label}] n={len(items)} -> {status} wall={res['wall_s']}s exit={res['exit_status']}{extra}",
        flush=True,
    )
    return res


def _bisect(
    name: str,
    scenario: str,
    wbre: Path,
    items: list[tuple[str, str]],
    *,
    timeout: float,
    battle_settle: float | None,
) -> list[tuple[str, str]]:
    cur = list(items)
    step = 0
    while len(cur) > 1:
        step += 1
        mid = len(cur) // 2
        left, right = cur[:mid], cur[mid:]
        r_left = _run_subset(
            f"{name}-s{step}-L", scenario, wbre, left, timeout=timeout, battle_settle=battle_settle
        )
        if not r_left["ok"]:
            cur = left
            continue
        r_right = _run_subset(
            f"{name}-s{step}-R", scenario, wbre, right, timeout=timeout, battle_settle=battle_settle
        )
        if not r_right["ok"]:
            cur = right
            continue
        print(f"Both halves passed at n={len(cur)} (multi-function interaction).", flush=True)
        return cur
    return cur


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("scenario", choices=["e1", "e2", "e3", "e4"])
    ap.add_argument("--wbre", default=str(ROOT / "build" / "wbre" / "libwbre.so"))
    ap.add_argument("--hits", type=Path, default=None, help="hits.txt from a previous failing full run")
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument("--battle-settle", type=float, default=None)
    ap.add_argument("--no-equiv-first", action="store_true", help="bisect all hit functions together")
    a = ap.parse_args(argv)

    wbre = Path(a.wbre).resolve()
    hits_path = a.hits
    if hits_path is None:
        print(f"Running full {a.scenario} to confirm failure and collect hit functions...", flush=True)
        r0 = e2e.run_e1(
            wbre,
            {"WBRE_QUIET": "1"},
            timeout=a.timeout,
            name=f"bisect-{a.scenario}-full",
            scenario=a.scenario.upper(),
            battle_settle_s=a.battle_settle,
        )
        print(
            f"[full] ok={r0['ok']} wall={r0['wall_s']}s charge_px={r0.get('charge_ring_px')} run={r0['run_dir']}",
            flush=True,
        )
        if r0["ok"]:
            print("Full run PASSED — nothing to bisect.", flush=True)
            return 0
        hits_path = Path(r0["run_dir"]) / "hits.txt"

    equiv_syms = _collect_equiv_syms(ROOT)
    equiv_hits, match_hits = _load_hits(hits_path, equiv_syms)
    print(
        f"Loaded {len(equiv_hits)} hit WBRE_EQUIV, {len(match_hits)} hit MATCH from {hits_path}", flush=True
    )

    if not a.no_equiv_first and equiv_hits:
        r_eq = _run_subset(
            "equiv-all", a.scenario, wbre, equiv_hits, timeout=a.timeout, battle_settle=a.battle_settle
        )
        if not r_eq["ok"]:
            culprit = _bisect(
                "equiv", a.scenario, wbre, equiv_hits, timeout=a.timeout, battle_settle=a.battle_settle
            )
        else:
            r_ma = _run_subset(
                "match-all", a.scenario, wbre, match_hits, timeout=a.timeout, battle_settle=a.battle_settle
            )
            if not r_ma["ok"]:
                culprit = _bisect(
                    "match", a.scenario, wbre, match_hits, timeout=a.timeout, battle_settle=a.battle_settle
                )
            else:
                print("Both equiv-only and match-only passed; bisecting combined set...", flush=True)
                culprit = _bisect(
                    "all",
                    a.scenario,
                    wbre,
                    equiv_hits + match_hits,
                    timeout=a.timeout,
                    battle_settle=a.battle_settle,
                )
    else:
        culprit = _bisect(
            "all", a.scenario, wbre, equiv_hits + match_hits, timeout=a.timeout, battle_settle=a.battle_settle
        )

    print("\n=== CULPRIT ===", flush=True)
    for addr, sym in culprit:
        print(f"  {addr} {sym}", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
