"""Simple, live terminal dashboard for warband-re decompilation progress and pi sandboxes.

Usage:
  uv run tools/tui.py                      # auto-discover pi sandboxes and live-refresh
  uv run tools/tui.py pi1 pi2              # monitor specific sandboxes
  uv run tools/tui.py --once               # render one frame to stdout and exit
  uv run tools/tui.py --interval 1.0       # custom refresh interval (seconds)

Keys:
  1..9   attach to sandbox N's tmux terminal (detach with C-a d to return)
  t      toggle live activity stream / raw tmux terminal view
  r      refresh immediately
  q      quit
"""

from __future__ import annotations

import argparse
import glob
import json
import os
import re
import select
import shutil
import signal
import subprocess
import sys
import termios
import time
import tty
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = Path(os.environ.get("WBRE_DATA", str(ROOT / "build")))
MERGEQ_STATE = ROOT / "build" / "mergeq" / "state.json"
MERGEQ_GATE = ROOT / "build" / "mergeq" / "gate.json"
MERGEQ_AUDIT = ROOT / "build" / "mergeq" / "equiv_audit.json"
EQUIV_SEEDS = ROOT / "config" / "equiv_seeds.json"
SBHOME = Path(os.environ.get("WBRE_SANDBOX_HOME", str(Path.home() / ".local" / "share" / "wbre-sandbox")))

OUT_OF_SCOPE = {"havok", "plt", "crt", "std"}
HAVOK_ADDR = 0x10F2CC0
SMALL_TIER_MAX = 300

# 24-bit ANSI TrueColor palette (no forced background, blends with host terminal)
RESET = "\x1b[0m"
BOLD = "\x1b[1m"
DIM = "\x1b[2m"
ITALIC = "\x1b[3m"


def fg(r: int, g: int, b: int) -> str:
    return f"\x1b[38;2;{r};{g};{b}m"


C_BORDER = fg(78, 88, 114)
C_BORDER_ACTIVE = fg(98, 114, 154)
C_BORDER_IDLE = fg(66, 72, 92)
C_TITLE = fg(125, 207, 255)
C_TEXT = fg(218, 224, 244)
C_MUTED = fg(134, 144, 172)
C_DIM = fg(92, 102, 128)
C_TRACK = fg(46, 52, 70)
C_GREEN = fg(52, 211, 153)
C_CYAN = fg(56, 189, 248)
C_INDIGO = fg(129, 140, 248)
C_AMBER = fg(251, 191, 36)
C_ROSE = fg(248, 113, 113)
C_PURPLE = fg(192, 132, 252)

ANSI_RE = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")
BLOCKS = " ▏▎▍▌▋▊▉█"
MATCH_RE = re.compile(r"^\s+MATCH\s+", re.MULTILINE)
EQUIV_RE = re.compile(r"^\s+EQUIV\s+", re.MULTILINE)
FAIL_RE = re.compile(r"^\s+FAIL\s+", re.MULTILINE)
WIP_RE = re.compile(r"^\s+WIP\s+", re.MULTILINE)
AREAS_RE = re.compile(r"--areas\s+([^\s]+)")
BATCH_RE = re.compile(r"batch #(\d+)")


def vis_len(s: str) -> int:
    return len(ANSI_RE.sub("", s))


def clip_ansi(s: str, width: int) -> str:
    """Truncate string containing ANSI CSI codes to at most `width` visible columns."""
    if width <= 0:
        return ""
    if vis_len(s) <= width:
        return s
    out: list[str] = []
    vis = 0
    limit = max(0, width - 1)
    i = 0
    n = len(s)
    has_ansi = False
    while i < n and vis < limit:
        if s[i] == "\x1b":
            m = ANSI_RE.match(s, i)
            if m:
                out.append(m.group(0))
                has_ansi = True
                i = m.end()
                continue
        out.append(s[i])
        vis += 1
        i += 1
    out.append("…")
    if has_ansi:
        out.append(RESET)
    return "".join(out)


def pad_ansi(s: str, width: int) -> str:
    clipped = clip_ansi(s, width)
    pad = width - vis_len(clipped)
    return clipped + (" " * pad if pad > 0 else "")


def lerp_rgb(a: tuple[int, int, int], b: tuple[int, int, int], t: float) -> tuple[int, int, int]:
    t = max(0.0, min(1.0, t))
    return (
        int(a[0] + (b[0] - a[0]) * t),
        int(a[1] + (b[1] - a[1]) * t),
        int(a[2] + (b[2] - a[2]) * t),
    )


def render_bar(
    ratio: float,
    width: int,
    c_start: tuple[int, int, int],
    c_end: tuple[int, int, int],
    *,
    equiv_ratio: float = 0.0,
    eq_start: tuple[int, int, int] = (168, 85, 247),
    eq_end: tuple[int, int, int] = (192, 132, 252),
) -> str:
    """Smooth fractional Unicode block progress bar with optional stacked EQUIV segment."""
    if width <= 0:
        return ""
    m_ratio = max(0.0, min(1.0, ratio))
    e_ratio = max(0.0, min(1.0 - m_ratio, equiv_ratio))
    if e_ratio <= 0.0:
        exact = m_ratio * width
        full = int(exact)
        rem = round((exact - full) * 8)
        if rem == 8:
            full += 1
            rem = 0
        parts: list[str] = []
        for i in range(min(full, width)):
            t = i / max(1, width - 1)
            r, g, b = lerp_rgb(c_start, c_end, t)
            parts.append(f"{fg(r, g, b)}█")
        used = min(full, width)
        if rem > 0 and used < width:
            t = used / max(1, width - 1)
            r, g, b = lerp_rgb(c_start, c_end, t)
            parts.append(f"{fg(r, g, b)}{BLOCKS[rem]}")
            used += 1
        if used < width:
            parts.append(f"{C_TRACK}{'░' * (width - used)}")
        parts.append(RESET)
        return "".join(parts)

    m_cells = min(width, int(m_ratio * width))
    t_exact = (m_ratio + e_ratio) * width
    t_full = min(width, int(t_exact))
    t_rem = round((t_exact - t_full) * 8)
    if t_rem == 8:
        t_full = min(width, t_full + 1)
        t_rem = 0
    if t_full == m_cells and t_rem == 0 and m_cells < width:
        t_rem = 1  # keep non-zero EQUIV visible as a sliver

    parts = []
    for i in range(m_cells):
        t = i / max(1, width - 1)
        r, g, b = lerp_rgb(c_start, c_end, t)
        parts.append(f"{fg(r, g, b)}█")
    eq_span = max(1, (t_full - m_cells) + (1 if t_rem > 0 else 0))
    for i in range(m_cells, t_full):
        t = (i - m_cells) / max(1, eq_span - 1)
        r, g, b = lerp_rgb(eq_start, eq_end, t)
        parts.append(f"{fg(r, g, b)}█")
    used = t_full
    if t_rem > 0 and used < width:
        t = (used - m_cells) / max(1, eq_span - 1)
        r, g, b = lerp_rgb(eq_start, eq_end, t)
        parts.append(f"{fg(r, g, b)}{BLOCKS[t_rem]}")
        used += 1
    if used < width:
        parts.append(f"{C_TRACK}{'░' * (width - used)}")
    parts.append(RESET)
    return "".join(parts)


def fmt_bytes(n: int) -> str:
    if n >= 1_000_000:
        return f"{n / 1_000_000:.2f} MB"
    if n >= 10_000:
        return f"{n / 1_000:.1f} KB"
    if n >= 1_000:
        return f"{n / 1_000:.2f} KB"
    return f"{n} B"


def fmt_age(seconds: float) -> str:
    s = max(0, int(seconds))
    if s < 60:
        return f"{s}s"
    m, s = divmod(s, 60)
    if m < 60:
        return f"{m}m{s:02d}s"
    h, m = divmod(m, 60)
    return f"{h}h{m:02d}m"


def fmt_tokens(n: int) -> str:
    if n <= 0:
        return "-"
    if n >= 1000:
        return f"{n / 1000:.0f}k"
    return str(n)


@dataclass
class TargetIndex:
    """Static index of all target in-scope named functions from units.json."""

    sym_to_addr: dict[str, int]
    addr_size: dict[int, int]
    total_funcs: int
    total_bytes: int
    small_funcs: int
    small_bytes: int


def load_target_index() -> TargetIndex:
    units = json.loads((DATA / "units.json").read_text())
    sym_to_addr: dict[str, int] = {}
    addr_size: dict[int, int] = {}
    total_funcs = 0
    total_bytes = 0
    small_funcs = 0
    small_bytes = 0
    for fn in units["functions"]:
        addr = int(fn["addr"], 16) if isinstance(fn["addr"], str) else int(fn["addr"])
        sz = int(fn["size"])
        sym = fn.get("symbol") or ""
        if fn["category"] in OUT_OF_SCOPE or addr >= HAVOK_ADDR or not sym:
            continue
        addr_size[addr] = sz
        sym_to_addr[sym] = addr
        for alias in fn.get("aliases", []):
            sym_to_addr[alias] = addr
        total_funcs += 1
        total_bytes += sz
        if sz <= SMALL_TIER_MAX:
            small_funcs += 1
            small_bytes += sz
    return TargetIndex(
        sym_to_addr=sym_to_addr,
        addr_size=addr_size,
        total_funcs=total_funcs,
        total_bytes=total_bytes,
        small_funcs=small_funcs,
        small_bytes=small_bytes,
    )


@dataclass
class ProgressSnapshot:
    master: str = "-------"
    matched_syms: int = 0
    matched_funcs: int = 0
    matched_bytes: int = 0
    small_matched_funcs: int = 0
    small_matched_bytes: int = 0
    equiv_syms: int = 0
    equiv_funcs: int = 0
    equiv_bytes: int = 0
    small_equiv_funcs: int = 0
    small_equiv_bytes: int = 0
    wip_count: int = 0
    audit_checked: int = 0
    audit_total: int = 0
    audit_failed: int = 0
    audit_demoted: int = 0
    audit_elapsed_s: float = 0.0
    pinned_seeds: int = 0
    mergeq_running: bool = False
    latest_commit: str = ""
    latest_commit_age: str = ""
    commits_1h: int = 0


def read_progress(idx: TargetIndex, prev: ProgressSnapshot | None = None) -> ProgressSnapshot:
    snap = ProgressSnapshot()
    matched_addrs: set[int] = set()
    if MERGEQ_STATE.exists():
        try:
            st = json.loads(MERGEQ_STATE.read_text())
            snap.master = str(st.get("master", ""))[:7] or "-------"
            syms = st.get("master_funcs", [])
            snap.matched_syms = len(syms)
            matched_addrs = {idx.sym_to_addr[s] for s in syms if s in idx.sym_to_addr}
            snap.matched_funcs = len(matched_addrs)
            snap.matched_bytes = sum(idx.addr_size[a] for a in matched_addrs)
            snap.small_matched_funcs = sum(1 for a in matched_addrs if idx.addr_size[a] <= SMALL_TIER_MAX)
            snap.small_matched_bytes = sum(
                idx.addr_size[a] for a in matched_addrs if idx.addr_size[a] <= SMALL_TIER_MAX
            )
        except (OSError, json.JSONDecodeError, KeyError):
            pass

    if MERGEQ_GATE.exists():
        try:
            g = json.loads(MERGEQ_GATE.read_text())
            # Prefer a passing gate.json; if a PR just failed gate, preserve previous master EQUIV/WIP counts.
            if g.get("ok") or prev is None:
                snap.wip_count = len(g.get("wip", []))
                eq_syms = g.get("equiv", [])
                snap.equiv_syms = len(eq_syms)
                eq_addrs = {idx.sym_to_addr[s] for s in eq_syms if s in idx.sym_to_addr} - matched_addrs
                snap.equiv_funcs = len(eq_addrs)
                snap.equiv_bytes = sum(idx.addr_size[a] for a in eq_addrs)
                snap.small_equiv_funcs = sum(1 for a in eq_addrs if idx.addr_size[a] <= SMALL_TIER_MAX)
                snap.small_equiv_bytes = sum(
                    idx.addr_size[a] for a in eq_addrs if idx.addr_size[a] <= SMALL_TIER_MAX
                )
            else:
                snap.wip_count = prev.wip_count
                snap.equiv_syms = prev.equiv_syms
                snap.equiv_funcs = prev.equiv_funcs
                snap.equiv_bytes = prev.equiv_bytes
                snap.small_equiv_funcs = prev.small_equiv_funcs
                snap.small_equiv_bytes = prev.small_equiv_bytes
        except (OSError, json.JSONDecodeError):
            pass

    if MERGEQ_AUDIT.exists():
        try:
            au = json.loads(MERGEQ_AUDIT.read_text())
            snap.audit_checked = int(au.get("checked", 0))
            snap.audit_total = int(au.get("total", 0))
            failed = au.get("failed", 0)
            demoted = au.get("demoted", 0)
            snap.audit_failed = len(failed) if isinstance(failed, list) else int(failed)
            snap.audit_demoted = len(demoted) if isinstance(demoted, list) else int(demoted)
            snap.audit_elapsed_s = float(au.get("elapsed_s", 0.0))
        except (OSError, json.JSONDecodeError, ValueError, TypeError):
            pass

    if EQUIV_SEEDS.exists():
        try:
            seeds = json.loads(EQUIV_SEEDS.read_text())
            if isinstance(seeds, dict):
                snap.pinned_seeds = sum(len(v) for v in seeds.values() if isinstance(v, list))
        except (OSError, json.JSONDecodeError):
            pass

    r = subprocess.run(["pgrep", "-f", "tools/mergeq.py"], capture_output=True, check=False)
    snap.mergeq_running = r.returncode == 0

    glog = subprocess.run(
        ["git", "log", "-n", "1", "--format=%h\t%ct\t%s"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    if glog.returncode == 0 and glog.stdout.strip():
        parts = glog.stdout.strip().split("\t", 2)
        if len(parts) == 3:
            sha, ts, subj = parts
            snap.latest_commit = f"{sha} {subj}"
            snap.latest_commit_age = fmt_age(time.time() - float(ts))

    g1h = subprocess.run(
        ["git", "rev-list", "--count", "--since=1 hour ago", "HEAD"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    if g1h.returncode == 0 and g1h.stdout.strip().isdigit():
        snap.commits_1h = int(g1h.stdout.strip())

    return snap


@dataclass
class WorkerView:
    name: str
    running: bool = False
    active: bool = False
    areas: str = ""
    batch_num: int = 0
    merged_prs: int = 0
    added_funcs: int = 0
    skipped: int = 0
    ctx_tokens: int = 0
    elapsed_s: float = 0.0
    pane_lines: list[str] = field(default_factory=list)
    raw_lines: list[str] = field(default_factory=list)
    events: list[str] = field(default_factory=list)


def discover_workers(explicit: list[str]) -> list[str]:
    if explicit:
        return explicit
    r = subprocess.run(
        ["docker", "ps", "--filter", "name=wbre-sb-", "--format", "{{.Names}}"],
        capture_output=True,
        text=True,
        check=False,
    )
    names = (
        [line.strip().removeprefix("wbre-sb-") for line in r.stdout.splitlines() if line.strip()]
        if r.returncode == 0
        else []
    )
    pi_names = sorted(
        n for n in names if n.startswith("pi") or (SBHOME / n / "autopilot_state.json").exists()
    )
    workers = pi_names or sorted(names)
    mq_up = (
        subprocess.run(["pgrep", "-f", "python.*tools/mergeq\\.py"], capture_output=True, check=False).returncode == 0
    )
    if mq_up or (ROOT / "build" / "mergeq" / "state.json").exists():
        workers.append("mergeq")
    return workers


def summarize_tool_result(tool_name: str, text: str, is_error: bool) -> str | None:
    if tool_name == "bash":
        matches = len(MATCH_RE.findall(text))
        equivs = len(EQUIV_RE.findall(text))
        fails = len(FAIL_RE.findall(text))
        wips = len(WIP_RE.findall(text))
        if matches or equivs or fails or wips:
            segs: list[str] = []
            if matches:
                segs.append(f"{C_GREEN}✓ {matches} MATCH{RESET}")
            if equivs:
                segs.append(f"{C_PURPLE}≈ {equivs} EQUIV{RESET}")
            if wips:
                segs.append(f"{C_AMBER}· {wips} WIP{RESET}")
            if fails:
                segs.append(f"{C_ROSE}✗ {fails} FAIL{RESET}")
            return "  " + "  ".join(segs)
        if "PASS" in text and not is_error:
            last = next((ln.strip() for ln in reversed(text.splitlines()) if ln.strip()), "PASS")
            return f"  {C_GREEN}✓ {last}{RESET}"
        if is_error:
            err_line = next(
                (ln.strip() for ln in text.splitlines() if "error:" in ln or "FAIL" in ln),
                "",
            )
            if err_line:
                return f"  {C_ROSE}✗ {err_line}{RESET}"
            return f"  {C_ROSE}✗ command failed{RESET}"
        return None
    if tool_name in ("edit", "write"):
        if is_error:
            first = next((ln.strip() for ln in text.splitlines() if ln.strip()), "edit failed")
            return f"  {C_ROSE}✗ {first}{RESET}"
        first = next((ln.strip() for ln in text.splitlines() if ln.strip()), "ok")
        m = re.match(r"Successfully replaced (\d+ block\(s\))", first)
        if m:
            return f"  {C_DIM}✓ replaced {m.group(1)}{RESET}"
        first = first.replace("/work/warband-re/", "")
        return f"  {C_DIM}✓ {first}{RESET}"
    return None


def parse_pi_session(ws: Path) -> tuple[int, float, float, list[str]]:
    """Return (ctx_tokens, elapsed_s, mtime, formatted_events) from newest pi-sessions JSONL."""
    sess_dir = ws / "pi-sessions"
    if not sess_dir.is_dir():
        return 0, 0.0, 0.0, []
    files = glob.glob(str(sess_dir / "*.jsonl"))
    if not files:
        return 0, 0.0, 0.0, []
    newest = max(files, key=os.path.getmtime)
    st = os.stat(newest)
    mtime = st.st_mtime
    # Read start timestamp from line 1, and tail bytes for recent events
    start_ts = st.st_ctime
    ctx_tokens = 0
    events: list[str] = []
    try:
        with open(newest, "rb") as f:
            first_line = f.readline()
            try:
                hdr = json.loads(first_line)
                if "timestamp" in hdr and isinstance(hdr["timestamp"], str):
                    # ISO-8601 UTC: 2026-12-01T23:32:46.167Z
                    ts_str = hdr["timestamp"].split(".")[0].rstrip("Z")
                    start_ts = time.mktime(time.strptime(ts_str, "%Y-%m-%dT%H:%M:%S")) - time.timezone
            except (json.JSONDecodeError, ValueError, KeyError):
                pass
            size = st.st_size
            tail_bytes = 262_144
            if size > tail_bytes:
                f.seek(size - tail_bytes)
                f.readline()  # discard partial line
            raw_lines = f.read().decode("utf-8", errors="replace").splitlines()
    except OSError:
        return 0, 0.0, mtime, []

    for line in raw_lines:
        try:
            d = json.loads(line)
        except json.JSONDecodeError:
            continue
        if d.get("type") != "message":
            continue
        msg = d.get("message") or {}
        role = msg.get("role")
        content = msg.get("content")
        if role == "assistant":
            usage = msg.get("usage") or {}
            if isinstance(usage.get("totalTokens"), int) and usage["totalTokens"] > 0:
                ctx_tokens = usage["totalTokens"]
            if isinstance(content, list):
                for blk in content:
                    btype = blk.get("type")
                    if btype == "text":
                        txt_lines = [ln.strip() for ln in blk.get("text", "").splitlines() if ln.strip()]
                        if txt_lines:
                            events.append(f"{C_MUTED}{ITALIC}› {txt_lines[-1]}{RESET}")
                    elif btype == "toolCall":
                        tname = str(blk.get("name") or "tool")
                        args = blk.get("arguments") or {}
                        if tname == "bash":
                            cmd_lines = str(args.get("command") or "").strip().splitlines()
                            cmd = cmd_lines[0] if cmd_lines else ""
                            cmd = cmd.replace("cd /work/warband-re && ", "")
                            events.append(f"{C_CYAN}▸ bash{RESET}  {C_TEXT}{cmd}{RESET}")
                        elif tname in ("edit", "write"):
                            p = str(args.get("path") or "").replace("/work/warband-re/", "")
                            events.append(f"{C_AMBER}▸ {tname:<4s}{RESET}  {C_TEXT}{p}{RESET}")
                        elif tname == "read":
                            p = str(args.get("path") or "").replace("/work/warband-re/", "")
                            off = args.get("offset")
                            loc = f":{off}" if off else ""
                            events.append(f"{C_PURPLE}▸ read{RESET}  {C_MUTED}{p}{loc}{RESET}")
                        else:
                            events.append(f"{C_CYAN}▸ {tname}{RESET}")
        elif role == "toolResult":
            tname = str(msg.get("toolName") or "")
            is_err = bool(msg.get("isError"))
            if isinstance(content, list):
                txt = "".join(b.get("text", "") for b in content if b.get("type") == "text")
            else:
                txt = str(content or "")
            summary = summarize_tool_result(tname, txt, is_err)
            if summary:
                events.append(summary)

    elapsed_s = max(0.0, time.time() - start_ts)
    return ctx_tokens, elapsed_s, mtime, events[-40:]


def colorize_autopilot_line(line: str) -> str:
    if "MERGED" in line or "PASS" in line:
        return f"{C_GREEN}{line}{RESET}"
    if "TIMEOUT" in line or "FAIL" in line or "REJECT" in line or "SKIP" in line:
        return f"{C_ROSE}{line}{RESET}"
    if "batch #" in line:
        return f"{C_TEXT}{line}{RESET}"
    return f"{C_MUTED}{line}{RESET}"


def _find_mergeq_tmux_pane() -> str | None:
    """Locate the host tmux pane running tools/mergeq.py (by pane title or process tree)."""
    r = subprocess.run(
        ["tmux", "list-panes", "-a", "-F", "#{pane_id}\t#{pane_pid}\t#{pane_title}"],
        capture_output=True,
        text=True,
        check=False,
    )
    if r.returncode != 0:
        return None
    panes = [ln.split("\t", 2) for ln in r.stdout.splitlines() if "\t" in ln]
    # First try matching by mergeq.py ancestor PID (match the python process itself, not shell commands)
    pg = subprocess.run(["pgrep", "-f", "python.*tools/mergeq\\.py"], capture_output=True, text=True, check=False)
    mq_pids = {p.strip() for p in pg.stdout.splitlines() if p.strip()}
    if mq_pids:
        ppid_map: dict[str, str] = {}
        ps = subprocess.run(["ps", "-eo", "pid=,ppid="], capture_output=True, text=True, check=False)
        for ln in ps.stdout.splitlines():
            parts = ln.split()
            if len(parts) == 2:
                ppid_map[parts[0]] = parts[1]
        ancestors: set[str] = set()
        for pid in mq_pids:
            cur = pid
            for _ in range(8):
                if not cur or cur in ancestors:
                    break
                ancestors.add(cur)
                cur = ppid_map.get(cur, "")
        for pid_id, ppid, _title in panes:
            if ppid in ancestors:
                return pid_id
    for pid_id, _ppid, title in panes:
        if "mergeq" in title:
            return pid_id
    return None


def fetch_mergeq_worker(raw_mode: bool) -> WorkerView:
    wv = WorkerView(name="mergeq", areas="queue")
    mq_dir = ROOT / "build" / "mergeq"
    wv.running = (
        subprocess.run(["pgrep", "-f", "python.*tools/mergeq\\.py"], capture_output=True, check=False).returncode == 0
    )
    state_file = mq_dir / "state.json"
    if state_file.exists():
        try:
            st = json.loads(state_file.read_text())
            wv.merged_prs = len(st.get("done") or {})
        except (OSError, json.JSONDecodeError):
            pass

    if wv.running:
        pane = _find_mergeq_tmux_pane()
        if pane:
            cap_flags = ["-e", "-p", "-J"] if raw_mode else ["-p", "-J"]
            cap = subprocess.run(
                ["tmux", "capture-pane", *cap_flags, "-t", pane, "-S", "-60"],
                capture_output=True,
                text=True,
                check=False,
            )
            if cap.returncode == 0:
                cleaned = [ln.rstrip() for ln in cap.stdout.splitlines()]
                while cleaned and not ANSI_RE.sub("", cleaned[-1]).strip():
                    cleaned.pop()
                if raw_mode:
                    wv.raw_lines = cleaned[-50:]
                else:
                    wv.pane_lines = [ln for ln in cleaned if ln.strip()][-20:]

    ctx, elapsed_s, mtime, events = parse_pi_session(mq_dir)
    if mtime > 0 and (time.time() - mtime < 180.0):
        wv.areas = "integrator"
        wv.ctx_tokens = ctx
        wv.elapsed_s = elapsed_s
        wv.events = events
    wv.active = wv.running
    return wv


def fetch_worker(name: str, raw_mode: bool) -> WorkerView:
    if name == "mergeq":
        return fetch_mergeq_worker(raw_mode)
    wv = WorkerView(name=name)
    ctr = f"wbre-sb-{name}"
    insp = subprocess.run(
        ["docker", "inspect", "-f", "{{.State.Running}}\n{{range .Config.Env}}{{.}}\n{{end}}", ctr],
        capture_output=True,
        text=True,
        check=False,
    )
    if insp.returncode == 0:
        lines = insp.stdout.splitlines()
        wv.running = bool(lines and lines[0].strip() == "true")
        for env_line in lines[1:]:
            if env_line.startswith("WBRE_AGENT_CMD="):
                m = AREAS_RE.search(env_line)
                if m:
                    areas = m.group(1).split(",")
                    wv.areas = "/".join(areas[:2]) + ("+" if len(areas) > 2 else "")

    ws = SBHOME / name
    state_file = ws / "autopilot_state.json"
    if state_file.exists():
        try:
            st = json.loads(state_file.read_text())
            stats = st.get("stats") or {}
            wv.batch_num = int(stats.get("batches", 0))
            wv.merged_prs = int(stats.get("merged_prs", 0))
            wv.added_funcs = int(stats.get("added_funcs", 0))
            wv.skipped = sum(len(v) for v in (st.get("skipped") or {}).values() if isinstance(v, list))
        except (OSError, json.JSONDecodeError, ValueError):
            pass

    if wv.running:
        cap_flags = ["-e", "-p", "-J"] if raw_mode else ["-p", "-J"]
        cap = subprocess.run(
            ["docker", "exec", ctr, "tmux", "capture-pane", *cap_flags, "-t", f"{name}:agent", "-S", "-60"],
            capture_output=True,
            text=True,
            check=False,
        )
        if cap.returncode == 0:
            cleaned = [ln.rstrip() for ln in cap.stdout.splitlines()]
            while cleaned and not ANSI_RE.sub("", cleaned[-1]).strip():
                cleaned.pop()
            if raw_mode:
                wv.raw_lines = cleaned[-50:]
            else:
                wv.pane_lines = [ln for ln in cleaned if ln.strip()][-20:]
                for ln in reversed(wv.pane_lines):
                    m = BATCH_RE.search(ln)
                    if m:
                        wv.batch_num = max(wv.batch_num, int(m.group(1)))
                        break

    ctx, elapsed_s, mtime, events = parse_pi_session(ws)
    wv.ctx_tokens = ctx
    wv.elapsed_s = elapsed_s
    wv.events = events
    wv.active = wv.running and (time.time() - mtime < 120.0 if mtime > 0 else True)
    return wv


def draw_box(
    title_left: str,
    title_right: str,
    body_lines: list[str],
    width: int,
    height: int,
    border_color: str,
) -> list[str]:
    """Render a rounded Unicode box with exact (width x height) cells."""
    inner_w = max(2, width - 2)
    inner_h = max(1, height - 2)

    # Top border: ╭─<left>─...─<right>─╮  (total inner chars == inner_w)
    left_seg = f" {title_left} " if title_left else ""
    right_seg = f" {title_right} " if title_right else ""
    lw = vis_len(left_seg)
    rw = vis_len(right_seg)
    min_dashes = 3 if right_seg else 2
    if lw + rw + min_dashes > inner_w:
        avail_r = inner_w - lw - 3
        if avail_r >= 4 and right_seg:
            right_seg = clip_ansi(right_seg, avail_r)
        else:
            right_seg = ""
        rw = vis_len(right_seg)
        min_dashes = 3 if right_seg else 2
        if lw + rw + min_dashes > inner_w:
            left_seg = clip_ansi(left_seg, max(0, inner_w - rw - min_dashes))
            lw = vis_len(left_seg)
    dash_mid = max(1, inner_w - 1 - lw - rw - (1 if right_seg else 0))
    top = (
        f"{border_color}╭─{RESET}"
        f"{left_seg}"
        f"{border_color}{'─' * dash_mid}{RESET}"
        f"{right_seg}"
        f"{border_color}{'─' if right_seg else ''}╮{RESET}"
    )

    rows = [top]
    content_w = max(1, inner_w - 2)
    padded = body_lines[:inner_h]
    while len(padded) < inner_h:
        padded.append("")
    for line in padded:
        rows.append(f"{border_color}│{RESET} {pad_ansi(line, content_w)} {border_color}│{RESET}")

    rows.append(f"{border_color}╰{'─' * inner_w}╯{RESET}")
    return rows


def render_hero(
    snap: ProgressSnapshot,
    idx: TargetIndex,
    session_start_funcs: int,
    session_start_equiv: int,
    width: int,
) -> list[str]:
    fn_m_pct = (snap.matched_funcs / idx.total_funcs) if idx.total_funcs else 0.0
    fn_e_pct = (snap.equiv_funcs / idx.total_funcs) if idx.total_funcs else 0.0
    fn_pct = fn_m_pct + fn_e_pct

    by_m_pct = (snap.matched_bytes / idx.total_bytes) if idx.total_bytes else 0.0
    by_e_pct = (snap.equiv_bytes / idx.total_bytes) if idx.total_bytes else 0.0
    by_pct = by_m_pct + by_e_pct

    sm_m_pct = (snap.small_matched_funcs / idx.small_funcs) if idx.small_funcs else 0.0
    sm_e_pct = (snap.small_equiv_funcs / idx.small_funcs) if idx.small_funcs else 0.0
    sm_pct = sm_m_pct + sm_e_pct
    sm_cov_bytes = snap.small_matched_bytes + snap.small_equiv_bytes
    sm_by_pct = (sm_cov_bytes / idx.small_bytes * 100.0) if idx.small_bytes else 0.0

    mq_dot = f"{C_GREEN}●{RESET}" if snap.mergeq_running else f"{C_ROSE}○{RESET}"
    clock = time.strftime("%H:%M:%S")
    title_l = f"{BOLD}{C_TITLE}WARBAND-RE{RESET}"
    title_r = (
        f"{C_MUTED}master {C_TEXT}{snap.master}{RESET}  "
        f"{C_DIM}·{RESET}  {C_MUTED}mergeq {mq_dot}  "
        f"{C_DIM}·{RESET}  {C_MUTED}{clock}{RESET}"
    )

    content_w = max(20, width - 4)
    label_w = 11
    fn_eq_s = f" +{snap.equiv_funcs:,d}" if snap.equiv_funcs else ""
    by_eq_s = f" +{fmt_bytes(snap.equiv_bytes)}" if snap.equiv_bytes else ""
    sm_eq_s = f" +{snap.small_equiv_funcs:,d}" if snap.small_equiv_funcs else ""

    fn_frac = (f"{snap.matched_funcs:,d}", fn_eq_s, f"{idx.total_funcs:,d}")
    by_frac = (fmt_bytes(snap.matched_bytes), by_eq_s, fmt_bytes(idx.total_bytes))
    sm_frac = (f"{snap.small_matched_funcs:,d}", sm_eq_s, f"{idx.small_funcs:,d}")

    def frac_len(t: tuple[str, str, str]) -> int:
        return len(t[0]) + len(t[1]) + 3 + len(t[2])

    frac_w = max(frac_len(fn_frac), frac_len(by_frac), frac_len(sm_frac))
    pct_w = 7  # " 16.77%"
    bar_w = max(10, content_w - label_w - 2 - 2 - frac_w - 2 - pct_w)

    fn_bar = render_bar(fn_m_pct, bar_w, (45, 212, 191), (52, 211, 153), equiv_ratio=fn_e_pct)
    by_bar = render_bar(by_m_pct, bar_w, (129, 140, 248), (56, 189, 248), equiv_ratio=by_e_pct)
    sm_bar = render_bar(sm_m_pct, bar_w, (251, 191, 36), (251, 146, 60), equiv_ratio=sm_e_pct)

    def fmt_frac(t: tuple[str, str, str]) -> str:
        num, eq_s, den = t
        pad = " " * max(0, frac_w - frac_len(t))
        eq_part = f"{C_PURPLE}{eq_s}{RESET}" if eq_s else ""
        return f"{pad}{C_TEXT}{num}{eq_part}{C_DIM} / {C_MUTED}{den}{RESET}"

    fn_stat = f"{fmt_frac(fn_frac)}  {BOLD}{C_GREEN}{fn_pct * 100:6.2f}%{RESET}"
    by_stat = f"{fmt_frac(by_frac)}  {BOLD}{C_CYAN}{by_pct * 100:6.2f}%{RESET}"
    sm_stat = f"{fmt_frac(sm_frac)}  {BOLD}{C_AMBER}{sm_pct * 100:6.2f}%{RESET}"

    meta_1 = (
        f"{C_GREEN}█{RESET} {C_MUTED}MATCH {C_TEXT}{snap.matched_syms:,d}{C_MUTED} "
        f"({fn_m_pct * 100:.2f}% fn, {by_m_pct * 100:.2f}% B){RESET}"
        f"  {C_DIM}·{RESET}  "
        f"{C_PURPLE}█{RESET} {C_MUTED}EQUIV {C_PURPLE}{snap.equiv_syms:,d}{C_MUTED} "
        f"({snap.equiv_funcs:,d} fn, {fmt_bytes(snap.equiv_bytes)}, +{by_e_pct * 100:.2f}% B){RESET}"
        f"  {C_DIM}·{RESET}  {C_AMBER}{snap.wip_count}{C_MUTED} WIP{RESET}"
    )

    audit_bits: list[str] = []
    if snap.audit_total > 0:
        if snap.audit_demoted > 0 or snap.audit_failed > 0:
            au_col = C_ROSE
            au_tag = f"{snap.audit_demoted} demoted" if snap.audit_demoted else f"{snap.audit_failed} fail"
        else:
            au_col = C_GREEN
            au_tag = "ok"
        audit_bits.append(
            f"{C_MUTED}audit {C_TEXT}{snap.audit_checked}/{snap.audit_total}{RESET} "
            f"{au_col}{au_tag}{RESET} {C_DIM}({snap.audit_elapsed_s:.1f}s){RESET}"
        )
    if snap.pinned_seeds > 0:
        seed_lbl = "seed" if snap.pinned_seeds == 1 else "seeds"
        audit_bits.append(f"{C_AMBER}{snap.pinned_seeds}{C_MUTED} pinned {seed_lbl}{RESET}")

    d_match = snap.matched_funcs - session_start_funcs
    d_equiv = snap.equiv_funcs - session_start_equiv
    delta_parts: list[str] = []
    if d_match > 0:
        delta_parts.append(f"{C_GREEN}+{d_match} MATCH{RESET}")
    if d_equiv > 0:
        delta_parts.append(f"{C_PURPLE}+{d_equiv} EQUIV{RESET}")
    elif d_equiv < 0 and d_match <= 0:
        delta_parts.append(f"{C_AMBER}{d_equiv} EQUIV{RESET}")
    delta_seg = (
        f"  {C_DIM}·{RESET}  {' '.join(delta_parts)} {C_MUTED}this session{RESET}" if delta_parts else ""
    )

    meta_2_parts = [
        *audit_bits,
        f"{C_MUTED}≤{SMALL_TIER_MAX}B {fmt_bytes(sm_cov_bytes)} / {fmt_bytes(idx.small_bytes)} ({sm_by_pct:.1f}%){RESET}",
        f"{C_MUTED}1h merges: {C_TEXT}{snap.commits_1h}{RESET}",
    ]
    meta_2 = f"  {C_DIM}·{RESET}  ".join(meta_2_parts) + delta_seg

    body = [
        f"{BOLD}{C_TEXT}{'Functions':<{label_w}}{RESET}  {fn_bar}  {fn_stat}",
        f"{BOLD}{C_TEXT}{'Bytes':<{label_w}}{RESET}  {by_bar}  {by_stat}",
        f"{C_MUTED}{'≤300B Sweep':<{label_w}}{RESET}  {sm_bar}  {sm_stat}",
        f"{C_DIM}{'─' * content_w}{RESET}",
        meta_1,
        meta_2,
    ]
    return draw_box(title_l, title_r, body, width, len(body) + 2, C_BORDER)


def render_worker_panel(
    wv: WorkerView,
    index: int,
    width: int,
    height: int,
    raw_mode: bool,
) -> list[str]:
    if not wv.running:
        dot = f"{C_ROSE}○{RESET}"
        border = C_BORDER_IDLE
    elif wv.active:
        dot = f"{C_GREEN}●{RESET}"
        border = C_BORDER_ACTIVE
    else:
        dot = f"{C_AMBER}●{RESET}"
        border = C_BORDER_IDLE

    area_part = f" {C_DIM}·{RESET} {C_MUTED}{wv.areas}{RESET}" if wv.areas else ""
    batch_part = f" {C_DIM}·{RESET} {C_MUTED}#{wv.batch_num}{RESET}" if wv.batch_num else ""
    title_l = f"{dot} {BOLD}{C_TEXT}{wv.name}{RESET}{area_part}{batch_part}"

    right_bits: list[str] = []
    if wv.added_funcs:
        right_bits.append(f"{C_GREEN}+{wv.added_funcs}{RESET}")
    if wv.ctx_tokens:
        right_bits.append(f"{C_MUTED}ctx {fmt_tokens(wv.ctx_tokens)}{RESET}")
    if wv.running and wv.elapsed_s > 0:
        right_bits.append(f"{C_MUTED}{fmt_age(wv.elapsed_s)}{RESET}")
    title_r = f" {C_DIM}·{RESET} ".join(right_bits) if right_bits else f"{C_DIM}[{index}]{RESET}"

    inner_h = max(1, height - 2)
    content_w = max(4, width - 4)

    body: list[str] = []
    if not wv.running:
        msg = "(mergeq.py is not running)" if wv.name == "mergeq" else f"(container wbre-sb-{wv.name} is not running)"
        body.append(f"{C_DIM}{msg}{RESET}")
    elif raw_mode:
        body = wv.raw_lines[-inner_h:]
    else:
        # Top section: compact autopilot batch header / log lines
        log_budget = min(3, max(1, inner_h // 5)) if wv.events else inner_h
        filtered_pane = [ln for ln in wv.pane_lines if "autopilot start:" not in ln] or wv.pane_lines
        top_lines = [colorize_autopilot_line(ln) for ln in filtered_pane[-log_budget:]]
        body.extend(top_lines)
        if wv.events and inner_h > len(top_lines) + 2:
            body.append(f"{C_DIM}{'─' * content_w}{RESET}")
            rem = inner_h - len(body)
            body.extend(wv.events[-rem:])
        elif not body:
            body.append(f"{C_DIM}waiting for output…{RESET}")

    return draw_box(title_l, title_r, body, width, height, border)


def render_frame(
    snap: ProgressSnapshot,
    idx: TargetIndex,
    workers: list[WorkerView],
    session_start_funcs: int,
    session_start_equiv: int,
    raw_mode: bool,
    cols: int,
    rows: int,
) -> str:
    width = max(50, cols)
    out: list[str] = []

    hero = render_hero(snap, idx, session_start_funcs, session_start_equiv, width)
    out.extend(hero)

    # Reserve 1 line for footer
    avail_h = max(5, rows - len(hero) - 1)

    if not workers:
        empty = draw_box(
            f"{C_MUTED}Workers{RESET}",
            "",
            [
                f"{C_MUTED}No running pi sandboxes found.{RESET}",
                f"{C_DIM}Start one with: WBRE_DETACH=1 tools/sandbox.sh pi1 autopilot --areas rgl,d3d,tinyxml,nv_dds{RESET}",
            ],
            width,
            avail_h,
            C_BORDER_IDLE,
        )
        out.extend(empty)
    elif len(workers) == 1 or width < 100:
        # Stacked vertically
        per_h = max(5, avail_h // len(workers))
        for i, wv in enumerate(workers):
            h = avail_h - per_h * (len(workers) - 1) if i == len(workers) - 1 else per_h
            out.extend(render_worker_panel(wv, i + 1, width, max(4, h), raw_mode))
    elif len(workers) <= 3:
        # Side-by-side columns
        n = len(workers)
        col_w = width // n
        rem_w = width - col_w * n
        panels = [
            render_worker_panel(wv, i + 1, col_w + (1 if i < rem_w else 0), avail_h, raw_mode)
            for i, wv in enumerate(workers)
        ]
        for line_parts in zip(*panels, strict=True):
            out.append("".join(line_parts))
    else:
        # 2-column grid for 4+ workers
        grid_rows = [workers[i : i + 2] for i in range(0, len(workers), 2)]
        row_h = max(5, avail_h // len(grid_rows))
        w_left = width // 2
        w_right = width - w_left
        for r_idx, pair in enumerate(grid_rows):
            h = avail_h - row_h * (len(grid_rows) - 1) if r_idx == len(grid_rows) - 1 else row_h
            if len(pair) == 2:
                p1 = render_worker_panel(pair[0], r_idx * 2 + 1, w_left, h, raw_mode)
                p2 = render_worker_panel(pair[1], r_idx * 2 + 2, w_right, h, raw_mode)
                for a, b in zip(p1, p2, strict=True):
                    out.append(a + b)
            else:
                out.extend(render_worker_panel(pair[0], r_idx * 2 + 1, width, h, raw_mode))

    # Footer bar
    attach_keys = "  ".join(f"{C_TEXT}[{i + 1}]{C_MUTED} {w.name}{RESET}" for i, w in enumerate(workers[:9]))
    mode_lbl = "raw tmux" if raw_mode else "live"
    keys_left = (
        f"  {attach_keys}  " if attach_keys else "  "
    ) + f"{C_TEXT}[t]{C_MUTED} {mode_lbl}  {C_TEXT}[r]{C_MUTED} refresh  {C_TEXT}[q]{C_MUTED} quit{RESET}"
    latest_right = (
        f"{C_DIM}latest:{RESET} {C_MUTED}{snap.latest_commit}{RESET} {C_DIM}({snap.latest_commit_age} ago){RESET}  "
        if snap.latest_commit
        else ""
    )
    lw = vis_len(keys_left)
    rw = vis_len(latest_right)
    if lw + rw + 2 <= width:
        footer = keys_left + (" " * (width - lw - rw)) + latest_right
    else:
        avail_r = max(0, width - lw - 2)
        if avail_r > 12:
            footer = keys_left + "  " + clip_ansi(latest_right, avail_r)
        else:
            footer = clip_ansi(keys_left, width)
    out.append(footer)

    return "\r\n".join(out[:rows])


def attach_worker(name: str, old_termios: list) -> None:
    """Temporarily leave alt screen, attach to worker's tmux session, then resume TUI."""
    sys.stdout.write("\x1b[?25h\x1b[?1049l")
    sys.stdout.flush()
    termios.tcsetattr(sys.stdin.fileno(), termios.TCSADRAIN, old_termios)
    try:
        subprocess.run([str(ROOT / "tools" / "sandbox.sh"), "attach", name], check=False)
    finally:
        tty.setcbreak(sys.stdin.fileno())
        sys.stdout.write("\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H")
        sys.stdout.flush()


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("workers", nargs="*", help="sandbox names (default: auto-discover running pi* sandboxes)")
    ap.add_argument("--interval", type=float, default=1.5, help="refresh interval in seconds (default: 1.5)")
    ap.add_argument("--raw", action="store_true", help="start in raw tmux capture view")
    ap.add_argument("--once", action="store_true", help="render a single frame and exit")
    args = ap.parse_args(argv)

    idx = load_target_index()
    raw_mode = args.raw

    prev_snap: ProgressSnapshot | None = None

    def collect() -> tuple[ProgressSnapshot, list[WorkerView]]:
        nonlocal prev_snap
        names = discover_workers(args.workers)
        with ThreadPoolExecutor(max_workers=max(2, len(names) + 1)) as pool:
            f_prog = pool.submit(read_progress, idx, prev_snap)
            f_workers = [pool.submit(fetch_worker, n, raw_mode) for n in names]
            res_snap = f_prog.result()
            prev_snap = res_snap
            return res_snap, [f.result() for f in f_workers]

    snap, workers = collect()
    session_start_funcs = snap.matched_funcs
    session_start_equiv = snap.equiv_funcs

    if args.once or not sys.stdin.isatty() or not sys.stdout.isatty():
        sz = shutil.get_terminal_size((120, 34))
        frame = render_frame(
            snap, idx, workers, session_start_funcs, session_start_equiv, raw_mode, sz.columns, sz.lines
        )
        sys.stdout.write(frame.replace("\r\n", "\n") + "\n")
        return 0

    resized = False

    def on_winch(_signum: int, _frame: object) -> None:
        nonlocal resized
        resized = True

    signal.signal(signal.SIGWINCH, on_winch)
    fd = sys.stdin.fileno()
    old_termios = termios.tcgetattr(fd)

    try:
        tty.setcbreak(fd)
        # Enter alternate screen, hide cursor
        sys.stdout.write("\x1b[?1049h\x1b[?25l")
        sys.stdout.flush()

        last_fetch = time.monotonic()
        need_draw = True

        while True:
            now = time.monotonic()
            if now - last_fetch >= args.interval:
                snap, workers = collect()
                last_fetch = time.monotonic()
                need_draw = True

            if need_draw or resized:
                resized = False
                need_draw = False
                sz = shutil.get_terminal_size((120, 34))
                frame = render_frame(
                    snap, idx, workers, session_start_funcs, session_start_equiv, raw_mode, sz.columns, sz.lines
                )
                # Synchronized output update (flicker-free in modern terminals)
                sys.stdout.write(f"\x1b[?2026h\x1b[H\x1b[2J{frame}\x1b[?2026l")
                sys.stdout.flush()

            wait = max(0.05, args.interval - (time.monotonic() - last_fetch))
            try:
                ready, _, _ = select.select([fd], [], [], min(wait, 0.25))
            except InterruptedError:
                continue

            if ready:
                ch = os.read(fd, 1).decode("utf-8", errors="ignore")
                if ch in ("q", "Q", "\x03"):
                    break
                if ch in ("r", "R"):
                    snap, workers = collect()
                    last_fetch = time.monotonic()
                    need_draw = True
                elif ch in ("t", "T"):
                    raw_mode = not raw_mode
                    snap, workers = collect()
                    last_fetch = time.monotonic()
                    need_draw = True
                elif ch.isdigit() and ch != "0":
                    i = int(ch) - 1
                    if 0 <= i < len(workers):
                        attach_worker(workers[i].name, old_termios)
                        snap, workers = collect()
                        last_fetch = time.monotonic()
                        need_draw = True
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_termios)
        sys.stdout.write("\x1b[?25h\x1b[?1049l")
        sys.stdout.flush()

    return 0


if __name__ == "__main__":
    sys.exit(main())
