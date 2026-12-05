#!/usr/bin/env python3
"""Report one or more flaky WBRE_EQUIV functions and their failing seeds to mergeq.

`tools/mergeq.py` picks up queued reports, replays each reported seed against
`master`, and—if the failure reproduces—demotes the `WBRE_EQUIV` marker to
`WBRE_WIP` and pins the killer seed in `config/equiv_seeds.json`.

Usage:
  uv run tools/report_seed.py <symbol> <seed> [<symbol2> <seed2> ...] [--file PATH] [--detail TEXT]
  uv run tools/report_seed.py <symbol>=<seed> [<symbol2>=<seed2> ...]
  uv run tools/gate.py ... 2>&1 | uv run tools/report_seed.py --from-log -
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
import time
from pathlib import Path

_GATE_FAIL_RE = re.compile(
    r"^FAIL ([^:\s]+): (DIFF|ERROR) (\S+) @ 0x[0-9a-f]+ .*?seed=(0x[0-9a-f]+)",
    re.MULTILINE,
)


def report_dir() -> Path:
    if Path("/forge").is_dir():
        return Path("/forge/flake-reports")
    sb_home = Path(os.environ.get("WBRE_SANDBOX_HOME", Path.home() / ".local/share/wbre-sandbox"))
    return sb_home / "forge.git" / "flake-reports"


def _parse_seed(raw: str) -> str:
    s = raw.strip()
    if s.startswith("seed="):
        s = s.split("=", 1)[1]
    val = int(s, 0)
    if val < 0:
        raise ValueError(f"seed must be non-negative: {raw!r}")
    return f"{val:#x}"


def _parse_pairs(items: list[str], default_file: str | None, default_detail: str | None) -> list[dict]:
    out: list[dict] = []
    i = 0
    while i < len(items):
        tok = items[i]
        if "=" in tok:
            sym, seed_raw = tok.split("=", 1)
            i += 1
        elif i + 1 < len(items):
            sym, seed_raw = tok, items[i + 1]
            i += 2
        else:
            raise ValueError(
                f"missing seed for symbol {tok!r} (expected '<symbol> <seed>' or '<symbol>=<seed>')"
            )
        sym = sym.strip()
        if not sym:
            raise ValueError("empty symbol name")
        entry: dict[str, str] = {"symbol": sym, "seed": _parse_seed(seed_raw)}
        if default_file:
            entry["file"] = default_file
        if default_detail:
            entry["detail"] = default_detail
        out.append(entry)
    return out


def _parse_log(text: str) -> list[dict]:
    out: list[dict] = []
    lines = text.splitlines()
    for idx, line in enumerate(lines):
        m = _GATE_FAIL_RE.match(line)
        if not m:
            continue
        rel_path, status, sym, seed_hex = m.groups()
        detail = status
        if idx + 1 < len(lines) and lines[idx + 1].lstrip().startswith("problem:"):
            detail = lines[idx + 1].split("problem:", 1)[1].strip()
        out.append({"symbol": sym, "seed": _parse_seed(seed_hex), "file": rel_path, "detail": detail})
    return out


def enqueue_reports(reports: list[dict], *, out_dir: Path | None = None, reporter: str | None = None) -> Path:
    # Deduplicate by (symbol, seed) preserving order.
    deduped: list[dict] = []
    seen: set[tuple[str, str]] = set()
    for r in reports:
        key = (r["symbol"], r["seed"])
        if key not in seen:
            seen.add(key)
            deduped.append(r)

    target_dir = out_dir or report_dir()
    target_dir.mkdir(parents=True, exist_ok=True)
    who = reporter or os.environ.get("SANDBOX") or "host"
    ts = time.time()
    name = f"{int(ts * 1000)}-{re.sub(r'[^A-Za-z0-9._-]', '-', who)}-{os.getpid()}.json"
    payload = {"reporter": who, "ts": ts, "reports": deduped}
    tmp = target_dir / f".{name}.tmp"
    dest = target_dir / name
    tmp.write_text(json.dumps(payload, indent=2) + "\n")
    tmp.replace(dest)
    return dest


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument(
        "items", nargs="*", help="one or more '<symbol> <seed>' pairs or '<symbol>=<seed>' tokens"
    )
    ap.add_argument(
        "--file", help="optional repo-relative source file path (auto-detected by mergeq if omitted)"
    )
    ap.add_argument("--detail", help="optional short failure description")
    ap.add_argument("--from-log", help="parse gate.py FAIL lines from a file path (or '-' for stdin)")
    a = ap.parse_args(argv)

    reports: list[dict] = []
    try:
        if a.items:
            reports.extend(_parse_pairs(a.items, a.file, a.detail))
        if a.from_log:
            text = sys.stdin.read() if a.from_log == "-" else Path(a.from_log).read_text(errors="replace")
            reports.extend(_parse_log(text))
    except ValueError as e:
        print(f"report_seed: {e}", file=sys.stderr)
        return 2

    if not reports:
        print("report_seed: no flaky symbols/seeds found to report", file=sys.stderr)
        return 2

    dest = enqueue_reports(reports)
    summary = ", ".join(f"{r['symbol']}@{r['seed']}" for r in reports)
    print(f"reported {len(reports)} flaky seed(s) to {dest.name}: {summary}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
