"""Deterministic small-batch decompilation loop for local models (pi).

Runs inside a normal sandbox container (/work/warband-re) with zero symlinks or
worktrees. Each iteration:
  1. Syncs clean to origin/master and computes truly unmatched functions via gate.py.
  2. Picks one cohesive class batch (smallest functions first, tiered by size).
  3. Pre-renders annotated disassembly + Ghidra pseudo-C + existing file hints.
  4. Runs `pi -p --no-extensions --thinking low` with a strict wall-clock cap.
  5. Auto-salvages/submits via `wbre-pr`, handles concurrent master advances via
     `wbre-pr sync`, waits for mergeq PASS/FAIL, records skipped functions, and loops.

Usage:
  uv run tools/autopilot.py --areas rgl,d3d,tinyxml,nv_dds
  uv run tools/autopilot.py --areas game --thinking low --timeout 600
  uv run tools/autopilot.py --once --dry-run
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from collections import defaultdict
from pathlib import Path

import diff_fn

import compare
import inspect_fn
import op_slice
import wbre_config

ROOT = wbre_config.ROOT
DEFAULT_STATE = (
    Path("/work/autopilot_state.json") if Path("/work").exists() else ROOT / "build" / "autopilot_state.json"
)
DEFAULT_SESSIONS = Path("/work/pi-sessions") if Path("/work").exists() else ROOT / "build" / "pi-sessions"
DEFAULT_LEASES = Path("/forge/leases") if Path("/forge").exists() else ROOT / "build" / "mergeq" / "leases"
LEASE_TTL = 1200  # seconds (20 min > 900s batch timeout)


def sh(
    cmd: list[str],
    *,
    cwd: Path = ROOT,
    timeout: int | None = None,
    check: bool = False,
) -> subprocess.CompletedProcess[str]:
    return subprocess.run(cmd, cwd=cwd, text=True, capture_output=True, timeout=timeout, check=check)


def log(msg: str) -> None:
    ts = time.strftime("%H:%M:%S")
    print(f"[{ts}] {msg}", flush=True)


def load_state(path: Path) -> dict:
    if path.exists():
        try:
            d = json.loads(path.read_text())
            d.setdefault("skipped", {})
            d.setdefault("trunc_retries", {})
            d.setdefault("in_flight", {})
            d.setdefault("stats", {"batches": 0, "merged_prs": 0, "added_funcs": 0})
            return d
        except (OSError, json.JSONDecodeError) as e:
            log(f"warning: resetting unreadable state {path}: {e}")
    return {
        "skipped": {},
        "trunc_retries": {},
        "in_flight": {},
        "stats": {"batches": 0, "merged_prs": 0, "added_funcs": 0},
    }


def _lease_path(lease_dir: Path, area: str, cls: str) -> Path:
    key = re.sub(r"[^A-Za-z0-9._-]+", "_", f"{area}__{cls}")[:120]
    return lease_dir / f"{key}.lock"


def active_leases(lease_dir: Path, worker: str) -> tuple[set[str], set[str]]:
    """Return `(leased_classes, leased_syms)` held by other workers, pruning expired locks."""
    if not lease_dir.is_dir():
        return set(), set()
    now = time.time()
    taken_cls: set[str] = set()
    taken_syms: set[str] = set()
    for p in lease_dir.glob("*.lock"):
        try:
            info = json.loads(p.read_text())
            if info.get("expires", 0) <= now:
                p.unlink(missing_ok=True)
                continue
            if info.get("worker") != worker:
                if info.get("key"):
                    taken_cls.add(info["key"])
                for s in info.get("syms") or ():
                    taken_syms.add(s)
        except (OSError, json.JSONDecodeError):
            # Prune corrupt/stale files older than LEASE_TTL
            try:
                if now - p.stat().st_mtime > LEASE_TTL:
                    p.unlink(missing_ok=True)
            except OSError:
                pass
    return taken_cls, taken_syms


def active_leased_classes(lease_dir: Path, worker: str) -> set[str]:
    """Return `f"{area}:{cls}"` keys currently leased by other workers, pruning expired locks."""
    return active_leases(lease_dir, worker)[0]


def acquire_lease(
    lease_dir: Path,
    area: str,
    cls: str,
    worker: str,
    ttl: int = LEASE_TTL,
    syms: list[str] | None = None,
) -> Path | None:
    """Atomically claim a class lease lockfile; returns path on success or None if already taken."""
    lease_dir.mkdir(parents=True, exist_ok=True)
    p = _lease_path(lease_dir, area, cls)
    payload = (
        json.dumps(
            {"worker": worker, "key": f"{area}:{cls}", "syms": list(syms or ()), "expires": time.time() + ttl}
        )
        + "\n"
    )
    for _ in range(2):
        try:
            fd = os.open(str(p), os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o644)
            with os.fdopen(fd, "w") as fh:
                fh.write(payload)
            return p
        except FileExistsError:
            try:
                info = json.loads(p.read_text())
                if info.get("expires", 0) <= time.time() or info.get("worker") == worker:
                    p.unlink(missing_ok=True)
                    continue
            except (OSError, json.JSONDecodeError):
                p.unlink(missing_ok=True)
                continue
            return None
        except OSError:
            return None
    return None


def acquire_func_lease(
    lease_dir: Path,
    area: str,
    cls: str,
    worker: str,
    syms: list[str],
    ttl: int = LEASE_TTL,
) -> Path | None:
    """Write a per-worker function-level lease when sharing a busy class across workers."""
    lease_dir.mkdir(parents=True, exist_ok=True)
    key = re.sub(r"[^A-Za-z0-9._-]+", "_", f"fn__{worker}__{area}__{cls}")[:120]
    p = lease_dir / f"{key}.lock"
    payload = (
        json.dumps(
            {"worker": worker, "key": f"{area}:{cls}", "syms": list(syms), "expires": time.time() + ttl}
        )
        + "\n"
    )
    try:
        p.write_text(payload)
        return p
    except OSError:
        return None


def release_lease(path: Path | None) -> None:
    if path is not None:
        try:
            path.unlink(missing_ok=True)
        except OSError:
            pass


def reconcile_in_flight(st: dict, base_done: set[str], worker: str) -> tuple[set[str], int]:
    """Check previously submitted fire-and-forget PRs against master and /mergeq status.

    Returns (still_in_flight_syms, newly_merged_funcs_count).
    """
    in_flight: dict[str, dict] = st.get("in_flight", {})
    now = time.time()
    newly_merged = 0
    still_syms: set[str] = set()
    status_root = Path("/mergeq") if Path("/mergeq").is_dir() else ROOT / "build" / "mergeq" / "status"

    for br in list(in_flight.keys()):
        entry = in_flight[br]
        syms = entry.get("syms", [])
        tier = str(entry.get("tier", "0"))
        submitted_at = float(entry.get("ts", 0))
        safe_br = re.sub(r"[^A-Za-z0-9._-]", "-", br)
        st_file = status_root / f"{worker}__{safe_br}.txt"
        verdict = ""
        if st_file.exists():
            try:
                verdict = st_file.read_text(errors="replace").splitlines()[0]
            except (OSError, IndexError):
                pass

        if verdict.startswith(("PASS", "MERGED")) or (syms and all(s in base_done for s in syms)):
            in_flight.pop(br, None)
            st["stats"]["merged_prs"] += 1
            st["stats"]["added_funcs"] += len(syms)
            newly_merged += len(syms)
            log(f"  mergeq confirmed PASS for {br} (+{len(syms)} funcs)")
            # The published master snapshot can lag the PASS verdict; keep excluding these symbols
            # until they show up in it, or the next batch re-picks the functions just merged.
            if not all(s in base_done for s in syms):
                st.setdefault("merged_lag", {})[br] = {"syms": syms, "ts": now}
        elif verdict.startswith("FAIL"):
            in_flight.pop(br, None)
            tier_skips = set(st["skipped"].get(tier, []))
            tier_skips.update(syms)
            st["skipped"][tier] = sorted(tier_skips)
            log(f"  mergeq reported FAIL for {br}: {verdict[:120]}")
        elif now - submitted_at > 1800:
            # Stale (>30 min with no status) — drop from in_flight so symbols aren't stuck forever.
            in_flight.pop(br, None)
        else:
            still_syms.update(syms)
    lag: dict[str, dict] = st.setdefault("merged_lag", {})
    for br in list(lag):
        ent = lag[br]
        if all(s in base_done for s in ent["syms"]) or now - float(ent["ts"]) > 1800:
            lag.pop(br)
        else:
            still_syms.update(ent["syms"])
    return still_syms, newly_merged


def save_state(path: Path, st: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(st, indent=2) + "\n")


def reset_to_master() -> str:
    """Fetch origin/master and hard-reset working tree cleanly (preserving build/ and .venv/)."""
    sh(["git", "rebase", "--abort"])
    for attempt in range(5):
        r = sh(["git", "fetch", "-q", "origin", "master"])
        if r.returncode == 0:
            break
        if attempt == 4:
            raise subprocess.CalledProcessError(r.returncode, r.args, r.stdout, r.stderr)
        log(f"warning: git fetch failed (attempt {attempt + 1}/5): {r.stderr.strip()[:120]}; retrying...")
        time.sleep(2 * (attempt + 1))
    sh(["git", "checkout", "-q", "-f", "-B", "master", "origin/master"], check=True)
    sh(["git", "clean", "-qfdx", "-e", ".venv", "-e", "build/"])
    # Prune old local autopilot branches to avoid clutter
    brs = sh(["git", "branch", "--list", "ap-*"]).stdout.splitlines()
    for b in brs:
        b = b.strip().lstrip("* ")
        if b:
            sh(["git", "branch", "-D", b])
    return sh(["git", "rev-parse", "--short", "HEAD"], check=True).stdout.strip()


def run_full_gate(
    fix: bool = False, files: list[str] | None = None
) -> tuple[bool, set[str], set[str], set[str], str]:
    with tempfile.NamedTemporaryFile(suffix=".json", delete=False) as tf:
        out = Path(tf.name)
    try:
        cmd = ["uv", "run", "-q", "tools/gate.py", "--json", str(out)]
        if fix:
            cmd.append("--fix")
        if files:
            cmd.extend(files)
        r = sh(cmd)
        if out.exists() and out.stat().st_size > 0:
            d = json.loads(out.read_text())
            return (
                r.returncode == 0 and bool(d.get("ok")),
                set(d.get("funcs", [])),
                set(d.get("equiv", [])),
                set(d.get("wip", [])),
                (r.stdout + "\n" + r.stderr).strip(),
            )
        return False, set(), set(), set(), (r.stdout + "\n" + r.stderr).strip()
    finally:
        out.unlink(missing_ok=True)


def changed_cxx_files(merge_base: str) -> list[str]:
    """Return all modified or untracked src/ and include/ files relative to merge_base."""
    a = sh(["git", "diff", "--name-only", merge_base, "--", "src", "include"]).stdout.splitlines()
    b = sh(["git", "ls-files", "--others", "--exclude-standard", "--", "src", "include"]).stdout.splitlines()
    out = sorted({p.strip() for p in a + b if p.strip() and (ROOT / p.strip()).is_file()})
    return out


def run_changed_gate(
    merge_base: str, fix: bool = True
) -> tuple[bool, set[str], set[str], set[str], str, bool]:
    """Hybrid worker-side gate: touched-files only for .cpp edits, full gate if any header changed.

    Returns (ok, funcs, equiv, wip, output, is_full).
    """
    files = changed_cxx_files(merge_base)
    if not files:
        return True, set(), set(), set(), "", False
    touched_header = any(Path(f).suffix not in {".c", ".cc", ".cpp", ".cxx"} for f in files)
    if touched_header:
        ok, funcs, eq, wip, out = run_full_gate(fix=fix)
        return ok, funcs, eq, wip, out, True
    ok, funcs, eq, wip, out = run_full_gate(fix=fix, files=files)
    return ok, funcs, eq, wip, out, False


def load_master_snapshot() -> tuple[bool, set[str], set[str], set[str], str]:
    """Read mergeq's published _master.json snapshot (0.5ms) instead of gating master in every worker."""
    for p in (Path("/mergeq/_master.json"), ROOT / "build" / "mergeq" / "status" / "_master.json"):
        if p.exists():
            try:
                d = json.loads(p.read_text())
                funcs = set(d.get("funcs", []))
                eq = set(d.get("equiv", []))
                wip = set(d.get("wip", []))
                if funcs or eq:
                    return True, funcs, eq, wip, ""
            except (OSError, ValueError):
                pass
    return run_full_gate(fix=False)


def find_mb_ref() -> Path | None:
    """Locate optional read-only mountandblade-decomp reference checkout."""
    for cand in (
        os.environ.get("WBRE_MB_DECOMP"),
        "/ref/mountandblade-decomp",
        str(ROOT.parent / "mountandblade-decomp"),
    ):
        if cand:
            p = Path(cand)
            if (p / "src").is_dir():
                return p
    return None


def find_ref_files(cls: str, area: str, ref_root: Path | None) -> list[str]:
    """Find matching read-only reference files in mountandblade-decomp for `cls`."""
    if ref_root is None:
        return []
    src_root = ref_root / "src"
    if area == "tinyxml":
        d = src_root / "third_party" / "tinyxml"
        if d.is_dir():
            return sorted(str(p) for p in d.iterdir() if p.is_file())[:6]
    if area == "d3d":
        d = src_root / "platform" / "dxframework"
        if d.is_dir():
            base_cls = cls.split("<", 1)[0].split("::", 1)[0]
            r = sh(["rg", "-l", "--fixed-strings", base_cls, str(d)])
            hits = sorted(line.strip() for line in r.stdout.splitlines() if line.strip())
            if hits:
                return hits[:6]
            return sorted(str(p) for p in d.iterdir() if p.is_file())[:6]
    if cls == "<free>":
        return []
    # For packed multi-class names ("A+B+C"), search the first class name
    first_cls = cls.split("+", 1)[0].split("<", 1)[0].split("::", 1)[0]
    if len(first_cls) < 3:
        return []
    r = sh(["rg", "-l", "--fixed-strings", first_cls, str(src_root)])
    files = sorted(line.strip() for line in r.stdout.splitlines() if line.strip())
    if files:
        return files[:6]
    # mountandblade-decomp uses lowercase/rgl-stripped provisional names (e.g. rglWidget_base -> widget_base, rglString -> tstring)
    if first_cls.startswith("rgl") and len(first_cls) > 3:
        stem = "tstring" if first_cls == "rglString" else first_cls[3:].lower()
        name_hits = sorted(str(p) for p in src_root.rglob("*") if p.is_file() and stem in p.stem.lower())
        if name_hits:
            return name_hits[:6]
        r2 = sh(["rg", "-l", "--fixed-strings", stem, str(src_root)])
        return sorted(line.strip() for line in r2.stdout.splitlines() if line.strip())[:6]
    return []


def find_existing_files(cls: str, area: str) -> list[str]:
    """Find existing src/ and include/ files likely relevant to `cls`."""
    if cls == "<free>":
        return []
    base_cls = cls.split("<", 1)[0].split("::", 1)[0]
    if len(base_cls) < 3:
        return []
    r = sh(["rg", "-l", "--fixed-strings", base_cls, "src", "include"])
    files = sorted(line.strip() for line in r.stdout.splitlines() if line.strip())
    return files[:8]


def slot_matches(key: str, slot: tuple[int, int] | None) -> bool:
    if slot is None:
        return True
    idx, total = slot
    h = int(hashlib.blake2b(key.encode(), digest_size=4).hexdigest(), 16)
    return (h % total) == idx


def pick_batch(
    units: list[dict],
    matched: set[str],
    wip: set[str],
    *,
    areas: set[str] | None,
    tiers: list[int],
    min_size: int = 0,
    skipped_by_tier: dict[str, list[str]],
    trunc_retries: dict[str, int] | None = None,
    batch_size: int | None,
    slot: tuple[int, int] | None,
    leased: set[str] | None = None,
    leased_syms: set[str] | None = None,
    prefer_existing: bool = True,
    allow_equiv: bool = False,
) -> tuple[int, str, str, list[dict], list[str]] | None:
    """Return (tier_max_size, area, cls, funcs, existing_files) or None if queue is empty."""
    retries = trunc_retries or {}
    taken = leased or set()
    taken_syms = leased_syms or set()
    # Accumulate skips across all tiers so a function skipped at a lower tier is not
    # re-attempted on every higher tier until the user passes --reset-skips.
    all_skipped = {sym for syms in skipped_by_tier.values() for sym in syms}
    for max_sz in tiers:
        pend = [
            u
            for u in inspect_fn.pending_functions(units, matched, wip, areas=areas, max_size=max_sz)
            if u["size"] >= min_size and u["symbol"] not in all_skipped and u["symbol"] not in taken_syms
        ]
        if not pend:
            continue
        by_cls: dict[tuple[str, str], list[dict]] = defaultdict(list)
        for u in pend:
            dem = u.get("demangled") or u["symbol"]
            ar = inspect_fn.area_of(dem, u["symbol"])
            cl = inspect_fn.class_of(dem, u["symbol"])
            if not slot_matches(f"{ar}:{cl}", slot):
                continue
            if cl != "<free>" and f"{ar}:{cl}" in taken:
                continue
            by_cls[(ar, cl)].append(u)
        if not by_cls:
            continue

        # Adaptive batch size by tier if not explicitly overridden
        if batch_size:
            bsz = batch_size
        elif allow_equiv:
            bsz = (
                10
                if max_sz <= 60
                else (
                    8
                    if max_sz <= 150
                    else (6 if max_sz <= 300 else (4 if max_sz <= 600 else (2 if max_sz <= 1200 else 1)))
                )
            )
        else:
            bsz = 10 if max_sz <= 60 else (6 if max_sz <= 150 else (2 if max_sz <= 300 else 1))

        scored = []
        for (ar, cl), fns in by_cls.items():
            fns.sort(key=lambda u: (u["size"], int(u["addr"], 16)))
            existing = find_existing_files(cl, ar)
            has_exact = (
                bool(existing)
                and cl != "<free>"
                and any(
                    cl.split("<", 1)[0].split("::", 1)[0].lower().replace("_", "")
                    in Path(p).stem.lower().replace("_", "")
                    for p in existing
                )
            )
            # Priority:
            #   0. non-<free> before <free>
            #   1. classes with existing source files first (when prefer_existing)
            #   2. multi-function clusters (>=4) before tiny 1-3 function stragglers
            #   3. smaller median function size
            #   4. larger cluster count (more bang per header/layout setup)
            is_free = 1 if cl == "<free>" else 0
            exist_rank = (
                0 if (prefer_existing and has_exact) else (1 if (prefer_existing and existing) else 2)
            )
            eff_bsz = max(1, bsz // 2) if retries.get(f"{max_sz}:{ar}:{cl}", 0) > 0 else bsz
            sample = fns[:eff_bsz]
            med_sz = sample[len(sample) // 2]["size"]
            is_tiny = 0 if len(sample) >= 4 else 1
            scored.append(
                ((is_free, exist_rank, is_tiny, med_sz, -len(sample), cl), ar, cl, sample, existing)
            )

        scored.sort(key=lambda x: x[0])
        _, ar, cl, sample, existing = scored[0]
        # If the chosen class is tiny (<3 funcs), pack at most 1 other small class from the
        # same area with matching header-existence status so batches stay focused (never 4-class
        # mega-prompts that cause overthinking timeouts).
        pack_cap = min(bsz, 4 if max_sz <= 150 else 2)
        if len(sample) < min(3, pack_cap) and cl != "<free>" and retries.get(f"{max_sz}:{ar}:{cl}", 0) == 0:
            classes = [cl]
            seen_files = set(existing)
            all_existing = list(existing)
            first_exist = bool(existing)
            for _, ar2, cl2, sample2, existing2 in scored[1:]:
                if ar2 != ar or cl2 == "<free>" or len(sample) + len(sample2) > pack_cap:
                    continue
                if bool(existing2) != first_exist:
                    continue
                if len(sample2) > 2:
                    continue
                sample.extend(sample2)
                classes.append(cl2)
                for p in existing2:
                    if p not in seen_files:
                        seen_files.add(p)
                        all_existing.append(p)
                if len(classes) >= 2 or len(sample) >= pack_cap:
                    break
            cl = "+".join(classes)
            existing = all_existing[:8]
        return max_sz, ar, cl, sample, existing
    return None


def find_marker_locations(syms: set[str]) -> dict[str, tuple[str, int]]:
    """Find `file:line` for any WBRE_EQUIV or WBRE_WIP marker matching `syms`."""
    if not syms:
        return {}
    found: dict[str, tuple[str, int]] = {}
    for root_dir in (ROOT / "src", ROOT / "include"):
        if not root_dir.is_dir():
            continue
        for p in sorted(root_dir.rglob("*")):
            if p.suffix not in (".cpp", ".h", ".hpp", ".cc", ".inc"):
                continue
            try:
                txt = p.read_text(errors="replace")
            except OSError:
                continue
            if "WBRE_EQUIV" not in txt and "WBRE_WIP" not in txt:
                continue
            rel = str(p.relative_to(ROOT))
            for lineno, line in enumerate(txt.splitlines(), 1):
                if "WBRE_EQUIV" not in line and "WBRE_WIP" not in line:
                    continue
                for sym in syms:
                    if sym not in found and sym in line:
                        found[sym] = (rel, lineno)
            if len(found) == len(syms):
                return found
    return found


def build_equiv_diff_section(
    funcs: list[dict],
    marker_locs: dict[str, tuple[str, int]],
    tgt: compare.Target | None,
    units: dict[int, dict] | None,
) -> str:
    """Pre-compute compact sequence-aligned diffs for existing WBRE_EQUIV/WBRE_WIP targets."""
    if not marker_locs:
        return ""
    blocks: list[str] = []
    for u in funcs:
        sym = u["symbol"]
        loc = marker_locs.get(sym)
        if not loc:
            continue
        rel, lineno = loc
        src_path = ROOT / rel
        if src_path.suffix not in (".cpp", ".h", ".hpp", ".cc"):
            continue
        try:
            _rc, txt = diff_fn.diff_symbol(src_path, sym, tgt=tgt, units=units, context=4, max_lines=55)
        except (OSError, ValueError, RuntimeError) as exc:
            log(f"  diff_fn skipped for {sym}: {exc}")
            continue
        blocks.append(f"### `{u.get('demangled') or sym}` ({rel}:{lineno})\n```text\n{txt}\n```")
        if len(blocks) >= 3:
            break
    if not blocks:
        return ""
    return (
        "\n## Current Diffs for Existing WBRE_EQUIV / WBRE_WIP Targets (Turn-0 Head Start)\n"
        + "\n\n".join(blocks)
        + "\n"
    )


def build_prompt(
    *,
    branch: str,
    tier: int,
    area: str,
    cls: str,
    funcs: list[dict],
    existing_files: list[str],
    ref_root: Path | None,
    ref_files: list[str],
    vtable_section: str,
    packet: str,
    allow_equiv: bool = False,
    wip: set[str] | None = None,
    equiv: set[str] | None = None,
    marker_locs: dict[str, tuple[str, int]] | None = None,
    diff_section: str = "",
) -> str:
    file_hint = (
        "Existing related files (read these FIRST to reuse class layouts and conventions):\n"
        + "\n".join(f"  - {p}" for p in existing_files)
        if existing_files
        else f"No existing file found for `{cls}`; place new files in `src/{area}/` (or `include/` for shared game headers) following existing repo conventions."
    )
    ref_hint = ""
    if ref_files:
        ref_hint = (
            "\nOptional read-only reference (M&B 1.011 Windows decomp — useful for logic, field names, TinyXML/D3D/RGL idioms; "
            "Warband 1.174 x86_64 GCC 5.4 differs in offsets/additions, so disassembly below is ALWAYS ground truth):\n"
            + "\n".join(f"  - {p}" for p in ref_files)
            + "\n"
        )
    elif ref_root is not None:
        ref_hint = (
            f"\nOptional read-only reference: `{ref_root}/src` (M&B 1.011 Windows decomp; "
            "query via `uv run tools/inspect_fn.py --ref <Class::method>`, though Warband 1.174 disassembly below is ALWAYS ground truth).\n"
        )

    def _loc_hint(sym: str) -> str:
        if marker_locs and sym in marker_locs:
            rel, lineno = marker_locs[sym]
            return f"at `{rel}:{lineno}`"
        return f"(`rg -n {sym} src include`)"

    fn_list = "\n".join(
        f"  {i + 1}. `{u.get('demangled') or u['symbol']}` ({u['size']}B, {u.get('binding')}, {u['addr']})"
        + (
            (
                f" — ALREADY HAS a `// WBRE_WIP {u['symbol']}: ...` body {_loc_hint(u['symbol'])}: read its "
                "reason, fix the real semantic difference it describes (or confirm it is codegen-only), then flip the "
                "marker to `WBRE_EQUIV`/remove it once the gate passes. If it still fails, leave it as WIP untouched."
                if allow_equiv
                else f" — ALREADY HAS a `// WBRE_WIP {u['symbol']}: ...` body {_loc_hint(u['symbol'])}: read its "
                "current diff below, match its bytes exactly, and remove the `WBRE_WIP` marker once it `MATCH`es. "
                "If it still fails after 10 tries, leave it as WIP untouched."
            )
            if wip and u["symbol"] in wip
            else (
                f" — ALREADY HAS a `// WBRE_EQUIV {u['symbol']}: ...` body {_loc_hint(u['symbol'])}: read "
                "its existing body and current diff below, tighten it to exact byte `MATCH`, and remove the `WBRE_EQUIV` "
                "marker once it `MATCH`es (if it still doesn't `MATCH` after 10 tries, leave it untouched)."
                if equiv and u["symbol"] in equiv
                else ""
            )
        )
        for i, u in enumerate(funcs)
    )
    vt_block = f"\n## Class Vtable(s)\n{vtable_section}\n" if vtable_section else ""
    if allow_equiv:
        rule4 = (
            "4. **EQUIV-FIRST RULE (critical for speed):** Our goal is behavioral equivalence (`MATCH` or `WBRE_EQUIV`). "
            "Write clean, faithful C++ matching the disassembly (exact calls, field offsets, types, branches, edge cases) "
            "and run `uv run tools/gate.py --fix <changed_files>`. If it already `MATCH`es, move immediately to the next "
            "function! If it `MISMATCH`es ONLY due to compiler codegen (register allocation, instruction scheduling, frame "
            "layout, branch polarity, cmov vs branch, or inlining) and you verified the logic is identical, **immediately "
            "add `// WBRE_EQUIV <mangled_sym>: <concise reason>`** above the definition on your very next turn and run "
            "`uv run tools/gate.py --fix <changed_files>` (5 random Unicorn fuzz trials). Do NOT burn turns chasing exact "
            "byte-MATCH register allocation! **NEVER re-run `gate.py`/`equiv.py` hoping for a lucky seed** and **NEVER hack "
            "code to game the fuzzer**. If `EQUIV` reports `DIFF`, fix the real semantic bug (at most 2 tries), otherwise "
            "remove the body and move on. EQUIV code ships into the running game, so it must be *correct*, not just "
            "fuzzer-passing: declare the real return type (if the original leaves a value in eax/xmm0 that callers use, "
            "return it), and never define a local copy of a global the binary owns (declare it `extern` or address the "
            "binary's object) — a local copy compiles and silently desyncs the game. "
            "If an unrelated pre-existing `WBRE_EQUIV` function on `master` flakes during "
            "`gate.py`, report it via `uv run tools/report_seed.py <mangled_sym> <seed> [...]` so `mergeq` verifies and "
            "demotes it on `master`."
        )
        guide_block = ""
    else:
        rule4 = (
            "4. **EXACT MATCH ONLY + 10-STRIKE RULE (critical):** New `WBRE_EQUIV` markers are PROHIBITED and "
            "rejected by `gate.py` — only exact byte `MATCH` is accepted. If a function does not `MATCH` after "
            "**10** edit-diff iterations, STOP fighting it immediately — revert/remove its body (leave declared-only "
            "if new, or leave its existing `WBRE_EQUIV`/`WBRE_WIP` body untouched) and move to the next function. "
            "Never burn turns writing brute-force scripts or inspecting compiler/tool internals."
        )
        guide_block = """
## GCC 5.4.0 -O2 Matching Field Guide (check in order)
- **Fix the first divergence first:** later register/scheduling diffs almost always cascade from the earliest mismatch.
- **Float vs double:** `0.0f`/`1.0f` vs `0.0`/`1.0` (`cvtss2sd`/`cvtsi2sd`), `xorps` vs `.LC` load, `minss`/`maxss` operand order (`x < m ? x : m` vs `std::min` vs `if (x < m) m = x`).
- **Integer width & signedness:** `int` vs `unsigned`/`size_t`/`long` (`cdqe`/`movsxd` vs 32-bit zero-extend, `sar` vs `shr`).
- **Containers & loops:** for `rglVector`/`rglHash_vector`/`std::vector`, test index loop `for (int i = 0; i < (int)v.size(); ++i)` vs hoisted `int n = v.size()` vs pointer/iterator loop.
- **Branches vs `cmov`:** `?:` vs `if/else`, combined `if (a && b)` vs nested `if (a) if (b)`, early `return` vs `else`.
- **Frame & regalloc:** local declaration order, `const`/ref vs value copy, loading a member into a local vs reloading through `this` (pointer aliasing).
- **Inlining:** if target inlines a helper, ensure it is `inline` in the header or `static` in the same TU.
"""
    return f"""You are a fast, focused decompilation worker on branch `{branch}` (already created from latest `master`).

## Target batch: `{cls}` (area `{area}`, tier <= {tier}B, {len(funcs)} functions)
{fn_list}

{file_hint}
{ref_hint}

## Hard Rules (follow strictly for maximum speed)
1. **Work ONE function at a time (smallest first) and edit early.** Read existing files for `{cls}` first, then implement/edit function #1 within your first 2-3 turns — do NOT plan the whole batch in your head before compiling (let GCC give you real diffs fast). Never move, delete, or break already-MATCHing or already-`WBRE_EQUIV` methods (only add missing fields/declarations; if an edit upgrades an existing `WBRE_EQUIV` into a `MATCH`, remove its `WBRE_EQUIV` marker).
2. **Binding rule:** `weak` -> inline in a header (headers compile standalone: include what you use); `global` -> out-of-line in a `.cpp`.
3. **Fast inner loop & checkpoints:**
   - While iterating on a single function, run **`uv run tools/diff_fn.py <file> <mangled_sym>`** — it compiles just that file, ignores `WBRE_EQUIV`/`WBRE_WIP` markers, and prints a compact sequence-aligned diff for ONLY that symbol (never run `gate.py` repeatedly just to `sed`/`grep` one diff, and never invoke `wbre-g++` manually).
   - As soon as `diff_fn.py` prints `MATCH`, remove any `WBRE_EQUIV`/`WBRE_WIP` marker on that function, run **`uv run tools/gate.py --fix <changed_files>`** to format + verify the TU prints `gate: PASS`, and checkpoint immediately with `git add src include && git commit -m "wip: match <func>"` before starting the next function.
{rule4}
5. **No `WBRE_WIP`** unless a function is needed by a matching caller in the same TU and is ~99% done. Default for non-matching functions: leave declared-only / omitted.
6. **Use the fast CLI tools (do NOT write ad-hoc python/objdump/sqlite3/grep loops):**
   - **Struct offset -> field name:** `uv run tools/struct_layout.py <TypeName> [0xoffset ...]` (exact GCC 5.4.0 offsets, types, sizes, and `header:line` in <1s — use this instead of grepping headers!).
   - **Single-symbol aligned diff:** `uv run tools/diff_fn.py <file> <symbol> [--full]`
   - **Callee / vtable / 1.011 ref:** `uv run tools/inspect_fn.py <name_or_0xaddr> --limit 3`, `--vtable <Class>`, or `--ref <Class::method>`.
7. **Ship early & clean (CRITICAL):** The driver **DISCARDS uncommitted edits** if `uv run tools/gate.py --fix <changed_files>` exits non-zero for **ANY** symbol (including compiler-generated side-effect `D1`/`D2` destructors). Before stopping, revert/remove every non-matching definition (or mark an unavoidable side-effect symbol with `// WBRE_WIP <mangled_sym>: <reason>`) and verify `uv run tools/gate.py --fix <changed_files>` prints `gate: PASS` (exit 0) — do NOT run full-repo `gate.py` without file arguments (the merge queue handles full transitive verification). Then STOP immediately and print a 2-line summary (matched list, skipped list). Do NOT run `wbre-pr` or `wbre-pr sync` — the driver automatically squashes checkpoints and submits your PR.
{guide_block}{vt_block}{diff_section}
## Ground-Truth Function Packet (annotated disassembly + Ghidra reading aid)
{packet}
"""


def session_saw_target_match(
    session_dir: Path, since_ts: float, target_syms: set[str], allow_equiv: bool = False
) -> set[str]:
    """Scan session JSONLs modified since `since_ts` for any target symbol that printed MATCH (or EQUIV)."""
    if not target_syms or not session_dir.is_dir():
        return set()
    hits: set[str] = set()
    pat = re.compile(r"^\s*(?:MATCH|EQUIV)\s+(\S+)") if allow_equiv else re.compile(r"^\s*MATCH\s+(\S+)")
    for p in session_dir.glob("*.jsonl"):
        try:
            if p.stat().st_mtime < since_ts - 1.0:
                continue
            with p.open() as fh:
                for line in fh:
                    if "MATCH " not in line and not (allow_equiv and "EQUIV " in line):
                        continue
                    try:
                        d = json.loads(line)
                    except json.JSONDecodeError:
                        continue
                    if d.get("type") != "message":
                        continue
                    msg = d.get("message", {})
                    if msg.get("role") != "toolResult":
                        continue
                    content = msg.get("content", "")
                    if isinstance(content, str):
                        txt = content
                    elif isinstance(content, list):
                        txt = "\n".join(x.get("text", "") for x in content if isinstance(x, dict))
                    else:
                        continue
                    for tl in txt.splitlines():
                        m = pat.match(tl)
                        if m and m.group(1) in target_syms:
                            hits.add(m.group(1))
        except OSError:
            continue
    return hits


def gate_regressions(
    base_funcs: set[str], base_equiv: set[str], new_funcs: set[str], new_equiv: set[str]
) -> set[str]:
    """Return lost MATCH or EQUIV symbols (upgrading EQUIV -> MATCH is NOT a regression)."""
    return (base_funcs - new_funcs) | (base_equiv - (new_equiv | new_funcs))


def recover_last_clean_checkpoint(
    merge_base: str, base_funcs: set[str], base_equiv: set[str], allow_equiv: bool = False
) -> tuple[bool, set[str], set[str], str] | None:
    """Discard dirty edits and walk back checkpoint commits until one passes gate cleanly."""
    ahead = int(sh(["git", "rev-list", "--count", f"{merge_base}..HEAD"]).stdout.strip() or "0")
    if ahead <= 0:
        return None
    # First discard only dirty working-tree changes to test HEAD.
    sh(["git", "checkout", "--", "."])
    sh(["git", "clean", "-fd", "--", "src", "include"])
    for step in range(ahead):
        if step > 0:
            sh(["git", "reset", "--hard", "HEAD~1"])
            sh(["git", "clean", "-fd", "--", "src", "include"])
        ok, new_f, new_eq, _, err, is_full = run_changed_gate(merge_base, fix=True)
        has_progress = bool(new_f - base_funcs) or (allow_equiv and bool(new_eq - base_equiv))
        regs = gate_regressions(base_funcs, base_equiv, new_f, new_eq) if is_full else set()
        if ok and has_progress and not regs:
            n_m = len(new_f - base_funcs)
            n_e = len(new_eq - base_equiv)
            log(f"  checkpoint recovery: restored HEAD~{step} with +{n_m} MATCH, +{n_e} EQUIV")
            return ok, new_f, new_eq, err
    return None


def extract_gate_failures(gate_out: str, limit: int = 15) -> str:
    """Pull concise FAIL/MISMATCH/error lines from gate.py output for salvage prompts."""
    hits = [
        line
        for line in gate_out.splitlines()
        if line.startswith(("FAIL ", "MISMATCH ", "gate: FAIL")) or ": error:" in line
    ]
    if not hits:
        hits = gate_out.splitlines()[-limit:]
    return "\n".join(hits[:limit])


def wait_for_mergeq(branch: str, timeout_s: int = 75) -> tuple[str, str]:
    """Poll `wbre-pr status <branch>` until PASS/FAIL/MERGED or timeout."""
    deadline = time.time() + timeout_s
    last = ""
    while time.time() < deadline:
        r = sh(["wbre-pr", "status", branch])
        txt = (r.stdout or "").strip()
        if txt and not txt.startswith("no result yet"):
            first = txt.splitlines()[0]
            if first.startswith("PASS"):
                return "PASS", first
            if first.startswith("MERGED"):
                return "MERGED", first
            if first.startswith("FAIL"):
                return "FAIL", txt[:400]
            if first.startswith("BLOCKED"):
                last = first
        time.sleep(2)
    return "TIMEOUT", last or "no result from mergeq within timeout"


def try_submit_pr(branch: str, commit_msg: str) -> tuple[bool, str]:
    """Squash any wip checkpoints + uncommitted edits into one commit and push fire-and-forget via `wbre-pr`."""
    dirty = sh(["git", "status", "--porcelain", "--", "src", "include"]).stdout.strip()
    merge_base = sh(["git", "merge-base", "origin/master", "HEAD"]).stdout.strip()
    ahead = int(sh(["git", "rev-list", "--count", f"{merge_base}..HEAD"]).stdout.strip() or "0")
    if not dirty and ahead == 0:
        return False, "no changes ahead of origin/master"

    # Squash checkpoint commits (if any) + working-tree edits into a single clean commit.
    if ahead > 0:
        sh(["git", "reset", "--soft", merge_base])
    sh(["git", "add", "--", "src", "include"])
    if sh(["git", "diff", "--cached", "--quiet", "--", "src", "include"]).returncode == 0:
        return False, "no staged changes in src/ or include/"
    r = sh(["git", "commit", "-m", commit_msg])
    if r.returncode != 0:
        return False, f"git commit failed: {r.stderr.strip()}"

    r = sh(["wbre-pr"])
    if r.returncode == 0:
        return True, r.stdout.strip().splitlines()[0]
    err = (r.stderr + "\n" + r.stdout).strip()
    return False, err[:300]


def slugify(s: str) -> str:
    s = re.sub(r"[^A-Za-z0-9]+", "-", s).strip("-").lower()
    return s[:28] or "batch"


def run_ops_loop(a: argparse.Namespace, st: dict, worker: str, lease_dir: Path) -> int:
    """Dedicated loop for grinding Operation::run opcodes in src/game/ops/<shard>.inc."""
    rows = op_slice.parse_jump_table()
    exe = wbre_config.require_target(wbre_config.load())
    syms = op_slice._load_sym_map()
    want_shards = None if a.ops_shard == "all" else {s.strip() for s in a.ops_shard.split(",") if s.strip()}
    max_batches = 1 if a.once else a.max_batches
    batch_sz = a.batch_size or 6
    skipped_ops: set[int] = {int(k) for k in st.get("skipped_ops", [])}
    in_flight_ops: set[int] = set()
    batches_this_run = 0

    while max_batches == 0 or batches_this_run < max_batches:
        head = (
            sh(["git", "rev-parse", "--short", "HEAD"], check=True).stdout.strip()
            if a.dry_run
            else reset_to_master()
        )
        base_impl = op_slice.implemented_opcodes(ROOT)
        in_flight_ops -= set(base_impl)
        leased = active_leased_classes(lease_dir, worker) if not a.dry_run else set()

        # Group remaining opcodes by shard, smallest first.
        by_shard: dict[str, list[dict]] = {}
        for r in rows:
            op = r["opcode"]
            if op in base_impl or op in skipped_ops or op in in_flight_ops:
                continue
            if want_shards and r["shard"] not in want_shards:
                continue
            if a.min_size and r["est_size"] < a.min_size:
                continue
            by_shard.setdefault(r["shard"], []).append(r)

        chosen_shard: str | None = None
        chosen_ops: list[dict] = []
        for shard, cand in sorted(by_shard.items(), key=lambda kv: min(x["est_size"] for x in kv[1])):
            if ("ops", shard) in leased:
                continue
            cand.sort(key=lambda x: (x["est_size"], x["opcode"]))
            chosen_shard = shard
            chosen_ops = cand[:batch_sz]
            break

        if not chosen_shard:
            if leased and by_shard:
                log("ops: all remaining shards leased; sleeping 15s...")
                if a.once or a.dry_run:
                    return 0
                time.sleep(15)
                continue
            log(f"ops DONE: all matching opcodes drained ({len(base_impl)}/{len(rows)} implemented)")
            return 0

        lp = None if a.dry_run else acquire_lease(lease_dir, "ops", chosen_shard, worker)
        if not a.dry_run and lp is None:
            time.sleep(1)
            continue

        inc_rel = f"src/game/ops/{chosen_shard}.inc"
        op_ids = [r["opcode"] for r in chosen_ops]
        log(
            f"ops batch #{st['stats']['batches'] + 1} [master {head}, {len(base_impl)}/{len(rows)} ops]: "
            f"{chosen_shard} ({len(chosen_ops)} ops: {op_ids}, {chosen_ops[0]['est_size']}..{chosen_ops[-1]['est_size']}B)"
        )

        f_exe, read_va = op_slice._load_elf_reader(exe)
        try:
            parts = []
            for r in chosen_ops:
                blk = [f"### opcode {r['opcode']} ({r['opcode']:#x}), ~{r['est_size']}B @ {r['addr']}"]
                blk.append("```asm\n" + op_slice.disassemble_case(r, read_va, syms) + "\n```")
                ref = op_slice._find_1011_case(r["opcode"])
                if ref:
                    blk.append("1.011 ref:\n```cpp\n" + ref + "\n```")
                parts.append("\n".join(blk))
        finally:
            f_exe.close()

        branch = f"ap-{slugify(chosen_shard)}-{st['stats']['batches'] + 1}"
        prompt = f"""You are implementing `Operation::run` opcodes on branch `{branch}` in `{inc_rel}`.

## Target opcodes ({len(chosen_ops)}): {op_ids}

## Context (`src/game/operation_run.cpp`)
Available locals inside `switch (op)` in `{inc_rel}`:
- `this` (`Operation*`, `r14`), `local_variables` (`long long*`, `r15`), `context` (`const int&`, `r12`), `error` (`int&`, `[rbp-0x108c0]`)
- `vals[0..15]` (`long long`, `[rbp-0x107e0+i*8]` — already evaluated via `evaluate_param`)
- `param_types[0..15]` (`int`, `[rbp-0x10820+i*4]`)
- `bool res = true;` (set `res = ...;` for condition opcodes; epilogue handles `neg`/`this_or_next`/`error`)
- `set_param(local_variables, value)` stores into operand 0.

## Rules
1. Add `case <opcode>:` blocks ONLY to `{inc_rel}` (and add missing `#include`s to `src/game/operation_run.cpp` if needed).
2. Work ONE opcode at a time; after each edit run `uv run tools/gate.py --fix {inc_rel}` (verifies every implemented opcode via Unicorn in <1s).
3. If an opcode fails `gate.py` after 2 tries, remove that `case` and move to the next opcode.
4. Before stopping, verify `uv run tools/gate.py --fix {inc_rel}` prints `gate: PASS`. Do NOT run `wbre-pr`.

## Disassembly & 1.011 Reference
{chr(10).join(parts)}
"""
        if a.dry_run:
            print(prompt[:3000])
            return 0

        try:
            r_start = sh(["wbre-pr", "start", branch])
            if r_start.returncode != 0:
                log(f"  wbre-pr start failed: {r_start.stderr.strip()}")
                time.sleep(10)
                continue
            st["stats"]["batches"] += 1
            batches_this_run += 1
            save_state(a.state, st)
            b_t0 = time.time()
            pi_cmd = [
                "pi",
                "-p",
                "--no-extensions",
                "--model",
                a.model,
                "--thinking",
                a.thinking,
                "--session-dir",
                str(a.session_dir),
                prompt,
            ]
            timed_out = False
            rc = -1
            try:
                proc = subprocess.run(
                    pi_cmd, cwd=ROOT, text=True, capture_output=True, timeout=a.timeout, check=False
                )
                rc = proc.returncode
            except subprocess.TimeoutExpired:
                timed_out = True
            log(f"  pi finished in {time.time() - b_t0:.0f}s (rc={rc}, timeout={timed_out})")
            new_impl = set(op_slice.implemented_opcodes(ROOT)) - set(base_impl)
            if new_impl:
                rg = sh(["uv", "run", "tools/gate.py", "--fix", "src/game/operation_run.cpp"])
                if rg.returncode == 0:
                    cmsg = f"ops({chosen_shard}): add {len(new_impl)} opcode(s) ({sorted(new_impl)[:4]})"
                    ok_sub, msg_sub = try_submit_pr(branch, cmsg)
                    if ok_sub:
                        in_flight_ops.update(new_impl)
                        log(f"  submitted {branch} (+{len(new_impl)} ops): {msg_sub}")
                    else:
                        log(f"  submit fail: {msg_sub}")
                        new_impl = set()
                else:
                    log(f"  ops gate FAIL; discarding edits:\n{(rg.stdout + rg.stderr)[-300:]}")
                    new_impl = set()
            for op in op_ids:
                if op not in new_impl:
                    skipped_ops.add(op)
            st["skipped_ops"] = sorted(skipped_ops)
            save_state(a.state, st)
        finally:
            if lp is not None:
                release_lease(lp)
    return 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--areas", default="rgl,d3d,tinyxml,nv_dds,game", help="comma-separated areas to work")
    ap.add_argument("--tiers", default="60,150,300", help="size tiers in bytes, processed in order")
    ap.add_argument("--min-size", type=int, default=0, help="minimum function size in bytes (default 0)")
    ap.add_argument("--batch-size", type=int, default=None, help="override functions per batch")
    ap.add_argument("--slot", help="optional shard K/N (0-indexed, e.g. 0/2 or 1/2) by class hash")
    ap.add_argument("--model", default="local/qwen3.8-27b", help="pi --model value")
    ap.add_argument("--thinking", default="low", help="pi --thinking level (off|minimal|low|medium|high)")
    ap.add_argument(
        "--timeout", type=int, default=900, help="hard timeout per batch in seconds (default 900)"
    )
    ap.add_argument("--max-batches", type=int, default=0, help="stop after N batches (0 = run until drained)")
    ap.add_argument("--state", type=Path, default=DEFAULT_STATE)
    ap.add_argument("--session-dir", type=Path, default=DEFAULT_SESSIONS)
    ap.add_argument("--once", action="store_true", help="run exactly 1 batch and exit")
    ap.add_argument("--dry-run", action="store_true", help="show next batch and exit without running pi")
    ap.add_argument("--reset-skips", action="store_true", help="clear skipped list before starting")
    ap.add_argument(
        "--allow-equiv",
        action="store_true",
        help="allow WBRE_EQUIV fallback after 3 byte-MATCH attempts and ship new EQUIV functions",
    )
    ap.add_argument(
        "--include-wip",
        action="store_true",
        help="also queue functions that have a WBRE_WIP body (repair them into MATCH/EQUIV)",
    )
    ap.add_argument(
        "--ops-shard",
        default=None,
        help="work Operation::run opcodes instead of functions: shard name (e.g. ops_core) or 'all'",
    )
    a = ap.parse_args(argv)

    areas = {x.strip() for x in a.areas.split(",") if x.strip()}
    tiers = [int(x.strip()) for x in a.tiers.split(",") if x.strip()]
    slot: tuple[int, int] | None = None
    if a.slot:
        k_s, n_s = a.slot.split("/", 1)
        slot = (int(k_s), int(n_s))

    st = load_state(a.state)
    if a.reset_skips:
        st["skipped"] = {}
        save_state(a.state, st)

    a.session_dir.mkdir(parents=True, exist_ok=True)
    insp = inspect_fn.Inspector()
    ref_root = find_mb_ref()
    t_start = time.time()
    max_batches = 1 if a.once else a.max_batches

    log(
        f"autopilot start: sandbox={os.environ.get('SANDBOX', 'host')} areas={sorted(areas)} "
        f"tiers={tiers} min_size={a.min_size} model={a.model} thinking={a.thinking} "
        f"allow_equiv={a.allow_equiv} timeout={a.timeout}s slot={slot} ref={ref_root}"
    )

    worker = os.environ.get("SANDBOX", f"host-{os.getpid()}")
    lease_dir = DEFAULT_LEASES
    if a.ops_shard:
        return run_ops_loop(a, st, worker, lease_dir)
    batches_this_run = 0
    added_this_run = 0
    diff_tgt: compare.Target | None = None
    diff_units: dict[int, dict] | None = None
    while max_batches == 0 or batches_this_run < max_batches:
        head = (
            sh(["git", "rev-parse", "--short", "HEAD"], check=True).stdout.strip()
            if a.dry_run
            else reset_to_master()
        )
        ok, base_funcs, base_equiv, base_wip, g_out = load_master_snapshot()
        if not ok:
            log(f"ERROR: master {head} fails gate; sleeping 30s before retry...\n{g_out[-400:]}")
            if a.once or a.dry_run:
                return 1
            time.sleep(30)
            continue

        done_syms = (base_funcs | base_equiv) if a.allow_equiv else base_funcs
        in_flight_syms, newly_merged = reconcile_in_flight(
            st, done_syms | (set() if a.include_wip else base_wip), worker
        )
        if newly_merged:
            added_this_run += newly_merged
            save_state(a.state, st)

        leased_cls, leased_syms = active_leases(lease_dir, worker) if not a.dry_run else (set(), set())
        pick_kw = dict(
            areas=areas,
            tiers=tiers,
            min_size=a.min_size,
            skipped_by_tier=st["skipped"],
            trunc_retries=st["trunc_retries"],
            batch_size=a.batch_size,
            leased_syms=leased_syms,
            allow_equiv=a.allow_equiv,
        )
        shared_cls = False
        # 1) Own slot, unleased class; 2) steal unleased class from any slot;
        # 3) share a busy class at function granularity (excluding leased_syms).
        choice = pick_batch(
            insp.units,
            done_syms | in_flight_syms,
            set() if a.include_wip else base_wip,
            slot=slot,
            leased=leased_cls,
            **pick_kw,
        )
        if choice is None and slot is not None:
            choice = pick_batch(
                insp.units,
                done_syms | in_flight_syms,
                set() if a.include_wip else base_wip,
                slot=None,
                leased=leased_cls,
                **pick_kw,
            )
        if choice is None and leased_cls:
            choice = pick_batch(
                insp.units,
                done_syms | in_flight_syms,
                set() if a.include_wip else base_wip,
                slot=None,
                leased=None,
                **pick_kw,
            )
            shared_cls = choice is not None
        if choice is None and st["skipped"]:
            n_sk = sum(len(v) for v in st["skipped"].values())
            log(f"all tiers drained; clearing {n_sk} skipped function(s) for a fresh pass")
            st["skipped"] = {}
            save_state(a.state, st)
            continue
        if choice is None and (leased_syms or leased_cls):
            # Literally every remaining function is currently being worked on by another worker.
            log(
                f"all remaining functions are leased by other workers ({len(leased_syms)} funcs); sleeping 15s..."
            )
            if a.once or a.dry_run:
                return 0
            time.sleep(15)
            continue
        if choice is None:
            log(
                f"DONE: all tiers {tiers} in areas {sorted(areas)} drained! (master has {len(base_funcs)} MATCH)"
            )
            return 0

        tier, area, cls, funcs, existing_files = choice
        lease_paths: list[Path] = []
        batch_syms = [u["symbol"] for u in funcs]
        if not a.dry_run:
            if shared_cls or cls == "<free>":
                lp = acquire_func_lease(lease_dir, area, cls, worker, batch_syms)
                if lp is not None:
                    lease_paths.append(lp)
            else:
                # Claim class lease; if another worker raced us, fall back to a function-level lease
                # only if no unleased class exists, otherwise re-pick on the next tick.
                cls_names = cls.split("+")
                raced = False
                for cn in cls_names:
                    lp = acquire_lease(lease_dir, area, cn, worker, syms=batch_syms)
                    if lp is None:
                        raced = True
                        break
                    lease_paths.append(lp)
                if raced:
                    for lp in lease_paths:
                        release_lease(lp)
                    time.sleep(1)
                    continue
        sizes = [u["size"] for u in funcs]
        log(
            f"batch #{st['stats']['batches'] + 1} [master {head}, {len(base_funcs)} MATCH]: "
            f"{area}/{cls} ({len(funcs)} funcs, {min(sizes)}..{max(sizes)}B, tier<={tier}B)"
        )

        # Render compact vtable summary for up to 3 distinct classes in this batch
        batch_classes: list[str] = []
        for u in funcs:
            c = inspect_fn.class_of(u.get("demangled") or u["symbol"], u["symbol"])
            if c != "<free>" and c not in batch_classes:
                batch_classes.append(c)
        vt_blocks = [vt for c in batch_classes[:3] if (vt := insp.render_vtable(c))]
        vtable_section = "\n\n".join(vt_blocks)

        packet = "\n\n".join(insp.render_function(u, show_ghidra=True, max_ghidra_lines=40) for u in funcs)
        ref_files = find_ref_files(cls, area, ref_root)
        marked_syms = {
            u["symbol"]
            for u in funcs
            if (not a.allow_equiv and u["symbol"] in base_equiv)
            or (a.include_wip and u["symbol"] in base_wip)
        }
        marker_locs = find_marker_locations(marked_syms)
        diff_section = ""
        if marker_locs:
            if diff_tgt is None:
                units_path = wbre_config.DATA / "units.json"
                diff_tgt = compare.Target(wbre_config.require_target(wbre_config.load()), units_path)
                diff_units = {int(u["addr"], 16): u for u in json.loads(units_path.read_text())["functions"]}
            diff_section = build_equiv_diff_section(funcs, marker_locs, diff_tgt, diff_units)
        branch = f"ap-{slugify(cls)}-{st['stats']['batches'] + 1}"
        prompt = build_prompt(
            branch=branch,
            tier=tier,
            area=area,
            cls=cls,
            funcs=funcs,
            existing_files=existing_files,
            ref_root=ref_root,
            ref_files=ref_files,
            vtable_section=vtable_section,
            packet=packet,
            allow_equiv=a.allow_equiv,
            wip=base_wip if a.include_wip else None,
            equiv=base_equiv if not a.allow_equiv else None,
            marker_locs=marker_locs,
            diff_section=diff_section,
        )

        if a.dry_run:
            print("--- DRY RUN PROMPT (first 3500 chars) ---")
            print(prompt[:3500])
            print(f"--- total prompt chars: {len(prompt)} ---")
            return 0

        r_start = sh(["wbre-pr", "start", branch])
        if r_start.returncode != 0:
            for lp in lease_paths:
                release_lease(lp)
            log(f"ERROR: wbre-pr start {branch} failed: {r_start.stderr.strip()}")
            time.sleep(10)
            continue

        b_t0 = time.time()
        prompt_arg = prompt
        prompt_file: Path | None = None
        if len(prompt.encode("utf-8", errors="replace")) > 96_000:
            prompt_file = a.session_dir / f"prompt_{branch}.md"
            prompt_file.write_text(prompt)
            prompt_arg = f"@{prompt_file}"
        pi_cmd = [
            "pi",
            "-p",
            "--no-extensions",
            "--model",
            a.model,
            "--thinking",
            a.thinking,
            "--session-dir",
            str(a.session_dir),
            prompt_arg,
        ]
        timed_out = False
        pi_rc = -1
        pi_full_out = ""
        try:
            proc = subprocess.run(
                pi_cmd,
                cwd=ROOT,
                text=True,
                capture_output=True,
                timeout=a.timeout,
                check=False,
            )
            pi_rc = proc.returncode
            pi_full_out = (proc.stdout or "") + "\n" + (proc.stderr or "")
            pi_tail = pi_full_out.strip().splitlines()[-3:]
        except subprocess.TimeoutExpired:
            timed_out = True
            pi_tail = [f"TIMEOUT after {a.timeout}s"]
        finally:
            if prompt_file is not None:
                prompt_file.unlink(missing_ok=True)

        dur = time.time() - b_t0
        out_lo = pi_full_out.lower()
        truncated = (pi_rc != 0) and any(
            k in out_lo for k in ("output token limit", "response was truncated")
        )
        log(f"  pi finished in {dur:.0f}s (rc={pi_rc}, timeout={timed_out}): {' | '.join(pi_tail)[:180]}")

        # Detect provider/credit/auth/transient API failures: never burn `skipped` entries on them.
        dirty_now = sh(["git", "status", "--porcelain", "--", "src", "include"]).stdout.strip()
        if pi_rc != 0 and not timed_out and not truncated and not dirty_now:
            credit_err = any(
                k in out_lo
                for k in (
                    "402:",
                    '"code":402',
                    "more credits",
                    "available credits",
                    "insufficient credits",
                    "401:",
                    "unauthorized",
                    "invalid api key",
                )
            )
            transient_err = (
                credit_err
                or dur < 5.0
                or any(
                    k in out_lo
                    for k in (
                        "429:",
                        "rate limit",
                        "too many requests",
                        "502:",
                        "503:",
                        "504:",
                        "overloaded",
                        "econnreset",
                        "connection refused",
                        "etimedout",
                    )
                )
            )
            if transient_err:
                for lp in lease_paths:
                    release_lease(lp)
                wait_s = 300 if credit_err else 60
                kind = "credit/auth error" if credit_err else "transient API/startup error"
                log(f"  {kind} — NOT skipping {area}/{cls}; sleeping {wait_s}s before retry...")
                if a.once:
                    return 1
                time.sleep(wait_s)
                continue

        # Inspect current tree & gate status
        # Only check mergeq early if pi already committed & pushed with a clean tree
        pre_st, pre_msg = ("", "") if dirty_now else wait_for_mergeq(branch, timeout_s=3)
        merged = False
        added = 0
        submitted = False
        submitted_syms: set[str] = set()

        if pre_st in ("PASS", "MERGED"):
            merged = True
            submitted = True
            submitted_syms = {u["symbol"] for u in funcs}
            m_plus = re.search(r"\+(\d+)", pre_msg)
            added = int(m_plus.group(1)) if m_plus else 0
            log(f"  MERGED (by pi): {pre_msg}")
        else:
            # Hybrid gate: .cpp-only checks touched files (~2s); header edits run full gate once
            # so cross-file regressions trigger auto-salvage before submitting.
            merge_base = sh(["git", "merge-base", "origin/master", "HEAD"]).stdout.strip()
            g_ok, new_funcs, new_equiv, _, g_err, is_full = run_changed_gate(merge_base, fix=True)
            new_matches = new_funcs - base_funcs
            new_equivs = new_equiv - base_equiv
            has_progress = bool(new_matches) or (a.allow_equiv and bool(new_equivs))
            regressions = gate_regressions(base_funcs, base_equiv, new_funcs, new_equiv) if is_full else set()
            ckpt_count = int(sh(["git", "rev-list", "--count", f"{merge_base}..HEAD"]).stdout.strip() or "0")

            # Fast path on timeout: if pi already checkpointed clean commits and dirty work
            # has no visible new progress (e.g. broke compile on next function), immediately
            # roll back dirty edits to the last clean checkpoint instead of discarding everything.
            if (not g_ok or regressions) and timed_out and ckpt_count > 0 and not has_progress:
                rec = recover_last_clean_checkpoint(
                    merge_base, base_funcs, base_equiv, allow_equiv=a.allow_equiv
                )
                if rec is not None:
                    g_ok, new_funcs, new_equiv, g_err = rec
                    new_matches = new_funcs - base_funcs
                    new_equivs = new_equiv - base_equiv
                    has_progress = bool(new_matches) or (a.allow_equiv and bool(new_equivs))
                    regressions = set()

            # 1-shot auto-salvage: if gate failed (or regressed), resume once to drop ONLY the
            # broken/incomplete edits when we have evidence of completed work:
            #   - gate already sees >=1 new MATCH (or EQUIV when allowed) (normal exit OR timeout), OR
            #   - pi timed out with dirty edits after matching/equiving >=1 target symbol in its session.
            dirty_src = bool(sh(["git", "status", "--porcelain", "--", "src", "include"]).stdout.strip())
            saw_target = (
                session_saw_target_match(
                    a.session_dir, b_t0, {u["symbol"] for u in funcs}, allow_equiv=a.allow_equiv
                )
                if (timed_out and dirty_src and not has_progress)
                else set()
            )
            should_salvage = (not g_ok or regressions) and (
                (has_progress and (timed_out or pi_rc == 0)) or (timed_out and dirty_src and bool(saw_target))
            )
            if should_salvage:
                fail_summary = extract_gate_failures(g_err)
                reg_note = (
                    f"\nRegressions ({len(regressions)} previously-MATCHing/EQUIV symbols broken)."
                    if regressions
                    else ""
                )
                prog_parts = []
                if new_matches:
                    prog_parts.append(f"{len(new_matches)} new MATCH(es)")
                if a.allow_equiv and new_equivs:
                    prog_parts.append(f"{len(new_equivs)} new EQUIV(s)")
                matched_note = (
                    f"your {' and '.join(prog_parts)}"
                    if prog_parts
                    else f"the target symbol(s) you already solved ({', '.join(sorted(saw_target)[:4])})"
                )
                cause_note = (
                    "You hit the batch timeout mid-edit, leaving a gate failure"
                    if timed_out
                    else "Full `uv run tools/gate.py --fix` FAILED"
                )
                salvage_prompt = (
                    f"{cause_note}, so {matched_note} will be DISCARDED unless you clean this up now.{reg_note}\n\n"
                    f"Failing gate lines:\n{fail_summary}\n\n"
                    "Remove/revert ONLY the incomplete or failing definition(s) (or undo the edit causing regressions; "
                    "do NOT try to match anything new now). If a compiler-generated side-effect destructor (D1/D2) "
                    "is failing, either remove the destructor body or mark it `// WBRE_WIP <mangled_sym>: <reason>`. "
                    "Verify `uv run tools/gate.py --fix <changed_files>` prints `gate: PASS` (exit 0), then STOP immediately."
                )
                log(
                    f"  salvage: {'timeout ' if timed_out else ''}gate FAIL "
                    f"(new_matches={len(new_matches)}, new_equivs={len(new_equivs)}, "
                    f"saw_target={len(saw_target)}, regressions={len(regressions)}); "
                    "resuming session for 1 cleanup pass..."
                )
                s_t0 = time.time()
                salvage_cmd = [
                    "pi",
                    "-p",
                    "--no-extensions",
                    "--model",
                    a.model,
                    "--thinking",
                    a.thinking,
                    "--session-dir",
                    str(a.session_dir),
                    "--continue",
                    salvage_prompt,
                ]
                try:
                    s_proc = subprocess.run(
                        salvage_cmd,
                        cwd=ROOT,
                        text=True,
                        capture_output=True,
                        timeout=min(120, a.timeout),
                        check=False,
                    )
                    s_tail = ((s_proc.stdout or "") + "\n" + (s_proc.stderr or "")).strip().splitlines()[-2:]
                    log(
                        f"  salvage finished in {time.time() - s_t0:.0f}s (rc={s_proc.returncode}): {' | '.join(s_tail)[:160]}"
                    )
                except subprocess.TimeoutExpired:
                    log(f"  salvage timed out after {min(120, a.timeout)}s")
                g_ok, new_funcs, new_equiv, _, g_err, is_full = run_changed_gate(merge_base, fix=True)
                new_matches = new_funcs - base_funcs
                new_equivs = new_equiv - base_equiv
                has_progress = bool(new_matches) or (a.allow_equiv and bool(new_equivs))
                regressions = (
                    gate_regressions(base_funcs, base_equiv, new_funcs, new_equiv) if is_full else set()
                )

            # Final safety net: if gate still fails after salvage (or salvage didn't run),
            # fall back to the last clean checkpoint commit if pi made any.
            if (not g_ok or regressions) and ckpt_count > 0:
                rec = recover_last_clean_checkpoint(
                    merge_base, base_funcs, base_equiv, allow_equiv=a.allow_equiv
                )
                if rec is not None:
                    g_ok, new_funcs, new_equiv, g_err = rec
                    new_matches = new_funcs - base_funcs
                    new_equivs = new_equiv - base_equiv
                    has_progress = bool(new_matches) or (a.allow_equiv and bool(new_equivs))
                    regressions = set()

            if g_ok and has_progress and not regressions:
                if new_matches and a.allow_equiv and new_equivs:
                    pr_msg = f"{area}: {cls} (+{len(new_matches)} MATCH, +{len(new_equivs)} EQUIV)"
                    local_desc = f"+{len(new_matches)} MATCH, +{len(new_equivs)} EQUIV"
                elif new_matches:
                    pr_msg = f"{area}: match {cls} (+{len(new_matches)} funcs)"
                    local_desc = f"+{len(new_matches)} local"
                else:
                    pr_msg = f"{area}: equiv {cls} (+{len(new_equivs)} EQUIV)"
                    local_desc = f"+{len(new_equivs)} EQUIV"
                sub_ok, sub_msg = try_submit_pr(branch, pr_msg)
                if sub_ok:
                    submitted = True
                    submitted_syms = new_matches | (new_equivs if a.allow_equiv else set())
                    st["in_flight"][branch] = {
                        "syms": sorted(submitted_syms),
                        "tier": tier,
                        "ts": time.time(),
                    }
                    log(f"  submitted {branch} ({local_desc}, fire-and-forget): {sub_msg}")
                else:
                    log(f"  submit skipped/failed: {sub_msg}")
            else:
                reason = (
                    "no new matches"
                    if g_ok and not has_progress
                    else (f"regressions: {len(regressions)}" if regressions else g_err.splitlines()[-1][:140])
                )
                log(f"  no shippable result ({reason}); discarding batch edits")

        for lp in lease_paths:
            release_lease(lp)

        still_unmatched = [
            u["symbol"]
            for u in funcs
            if u["symbol"] not in submitted_syms
            and u["symbol"] not in base_funcs
            and (not a.allow_equiv or u["symbol"] not in base_equiv)
            and (a.include_wip or u["symbol"] not in base_wip)
        ]
        # Don't permanently skip untouched functions when a timed-out batch still shipped
        # partial progress, or on a first output-token truncation (retry once with halved batch size).
        tkeys = [f"{tier}:{area}:{c}" for c in (batch_classes or [cls])]
        if timed_out and (merged or submitted):
            log(
                f"  partial timeout submit (+{len(submitted_syms)}); leaving {len(still_unmatched)} remaining function(s) unskipped"
            )
        elif (
            truncated and not (merged or submitted) and all(st["trunc_retries"].get(k, 0) == 0 for k in tkeys)
        ):
            for k in tkeys:
                st["trunc_retries"][k] = 1
            log(
                f"  output truncated on {area}/{cls}; deferring skip and retrying once with halved batch size"
            )
        else:
            for k in tkeys:
                st["trunc_retries"].pop(k, None)
            tier_skips = set(st["skipped"].get(str(tier), []))
            tier_skips.update(still_unmatched)
            st["skipped"][str(tier)] = sorted(tier_skips)

        st["stats"]["batches"] += 1
        if merged:
            st["stats"]["merged_prs"] += 1
            st["stats"]["added_funcs"] += added
            added_this_run += added
        save_state(a.state, st)

        batches_this_run += 1
        elapsed_hr = max(1e-3, (time.time() - t_start) / 3600.0)
        log(
            f"  totals: batches={batches_this_run} merged_prs={st['stats']['merged_prs']} "
            f"in_flight={len(st['in_flight'])} +{added_this_run} confirmed ({added_this_run / elapsed_hr:.1f} funcs/hr) | "
            f"master={len(base_funcs)} MATCH | skipped_in_batch={len(still_unmatched)}/{len(funcs)}"
        )

    return 0


if __name__ == "__main__":
    sys.exit(main())
