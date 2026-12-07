"""Local merge queue: batch-gate agent PRs from the sandbox forge, fast-forward master.

Agents in sandboxes (tools/sandbox.sh, `wbre-pr`) push branches to the forge
bare repo as refs/heads/pr/<sandbox>/<branch>. Contributors verify their PR
passes `gate.py` against their own base commit and fire-and-forget; this loop
owns integration onto latest `master`:

1. Fetch all pending `refs/wbre-pr/*` (oldest first, up to `--batch-size`).
2. Check paths: only `src/` and `include/`, no file over 256 KiB.
3. Stack PRs onto `master` in `build/mergeq/wt` via `git cherry-pick`:
   - On a merge conflict inside `src/` or `include/`, invoke a 1-shot time-boxed
     integrator agent (`pi`) to resolve the conflict and verify the conflicted files.
4. Run `tools/gate.py` ONCE for the stacked batch (no regression on MATCH or EQUIV).
   - If the batch passes, fast-forward `master` and mark all PRs PASS.
   - If the batch fails, bisect to merge the good PRs and reject only the bad one(s).
5. Run a time-boxed post-merge `equiv.py --audit --demote` once per merged batch.

Results go to build/mergeq/status/<sandbox>__<branch>.txt, which sandboxes see
as /mergeq (`wbre-pr status`).

  uv run tools/mergeq.py [--once] [--interval SECONDS] [--batch-size N]
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

import equiv as equiv_mod
import wbre_config

ROOT = wbre_config.ROOT
Q = ROOT / "build" / "mergeq"
WT = Q / "wt"
STATUS = Q / "status"
STATE = Q / "state.json"
FORGE = Path(os.environ.get("WBRE_SANDBOX_HOME", Path.home() / ".local/share/wbre-sandbox")) / "forge.git"
FLAKE_REPORTS = FORGE / "flake-reports"
ALLOWED = ("src/", "include/")
MAX_FILE = 256 * 1024
DEFAULT_INTEGRATOR_MODEL = "local/qwen4-35b-a3b"
IDENT = {
    "GIT_COMMITTER_NAME": "wbre-mergeq",
    "GIT_COMMITTER_EMAIL": "mergeq@wbre.local",
}


class Reject(Exception):
    pass


def git(*args: str, cwd: Path = ROOT, check: bool = True) -> str:
    r = subprocess.run(
        ["git", *args], cwd=cwd, capture_output=True, text=True, check=False, env={**os.environ, **IDENT}
    )
    if check and r.returncode:
        raise Reject(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip()


def is_ancestor(a: str, b: str) -> bool:
    return subprocess.run(["git", "merge-base", "--is-ancestor", a, b], cwd=ROOT, check=False).returncode == 0


def load_state() -> dict:
    s = json.loads(STATE.read_text()) if STATE.exists() else {}
    return {"done": {}, "blocked": {}, "master": "", "master_funcs": [], "master_equiv": [], **s}


def check_paths(base: str, head: str) -> None:
    changed = git("diff", "--name-only", f"{base}...{head}").splitlines()
    bad = [p for p in changed if not p.startswith(ALLOWED)]
    if bad:
        raise Reject("touches paths outside src/ and include/ (human-only):\n  " + "\n  ".join(bad))
    for p in changed:
        size = git("cat-file", "-s", f"{head}:{p}", check=False)
        if size and int(size) > MAX_FILE:
            raise Reject(f"{p}: {int(size)} bytes > {MAX_FILE} (no binary or extracted data)")


def ensure_worktree() -> None:
    if not (WT / ".git").exists():
        git("worktree", "prune")
        git("worktree", "add", "-q", "--detach", str(WT), "master")


def checkout(rev: str) -> None:
    git("cherry-pick", "--abort", cwd=WT, check=False)
    git("rebase", "--abort", cwd=WT, check=False)
    git("checkout", "-q", "-f", "--detach", rev, cwd=WT)
    git("clean", "-qfdx", "-e", ".venv", "-e", "build/", cwd=WT)


def _wt_env() -> dict[str, str]:
    env = {k: v for k, v in os.environ.items() if k not in ("WBRE_E2E", "VIRTUAL_ENV")}
    # The host's generated data and paths (game dir) instead of copies in the worktree.
    env["WBRE_DATA"] = str(wbre_config.DATA)
    env |= {f"WBRE_PATHS_{k.upper()}": v for k, v in wbre_config.load()["paths"].items() if v}
    return env


def gate(log: list[str], base: str | None) -> tuple[bool, set[str], set[str]]:
    """Run tools/gate.py in WT. Returns (passed, matched funcs, equiv funcs)."""
    out = Q / "gate.json"
    out.unlink(missing_ok=True)
    jobs = os.environ.get("WBRE_JOBS", "6")
    cmd = [
        "uv",
        "run",
        "-q",
        "tools/gate.py",
        "-j",
        jobs,
        "--equiv-trials",
        "3",
        "--json",
        str(out),
        *(["--base", base] if base else []),
    ]
    r = subprocess.run(cmd, cwd=WT, capture_output=True, text=True, check=False, env=_wt_env())
    log += [f"$ {' '.join(cmd[3:5])}{' --base ' + base[:12] if base else ''}  (exit {r.returncode})"]
    log += [r.stdout.rstrip(), r.stderr.rstrip()]
    if not out.exists():
        return False, set(), set()
    res = json.loads(out.read_text())
    return r.returncode == 0 and res["ok"], set(res["funcs"]), set(res.get("equiv", []))


def regressions(st: dict, funcs: set[str], equiv: set[str]) -> list[str]:
    """Lost MATCH or EQUIV symbols (upgrading EQUIV -> MATCH is allowed)."""
    lost_m = set(st["master_funcs"]) - funcs
    lost_e = set(st.get("master_equiv", [])) - (equiv | funcs)
    return sorted(lost_m | lost_e)


def write_status(name: str, verdict: str, head: str, log: list[str]) -> None:
    STATUS.mkdir(parents=True, exist_ok=True)
    stamp = time.strftime("%Y-%m-%d %H:%M:%S")
    body = f"{verdict}\npr/{name} @ {head[:12]}   {stamp}\n---\n" + "\n".join(x for x in log if x) + "\n"
    (STATUS / (re.sub(r"[^A-Za-z0-9._-]", "-", name.replace("/", "__", 1)) + ".txt")).write_text(body)
    print(f"{stamp}  {name:40s} {verdict.splitlines()[0]}", flush=True)


def fast_forward(cand: str, master: str) -> bool:
    head = git("symbolic-ref", "-q", "HEAD", check=False)
    if head == "refs/heads/master":
        r = subprocess.run(
            ["git", "merge", "-q", "--ff-only", cand], cwd=ROOT, capture_output=True, check=False
        )
    else:
        r = subprocess.run(["git", "update-ref", "refs/heads/master", cand, master], cwd=ROOT, check=False)
    return r.returncode == 0


def write_master_snapshot(st: dict) -> None:
    """Publish master's verified function sets to STATUS/_master.json so sandboxes skip master gate."""
    STATUS.mkdir(parents=True, exist_ok=True)
    wip: list[str] = []
    gj = Q / "gate.json"
    if gj.exists():
        try:
            wip = sorted(json.loads(gj.read_text()).get("wip", []))
        except (OSError, ValueError):
            pass
    if wip:
        st["master_wip"] = wip
    payload = {
        "master": st.get("master", ""),
        "funcs": st.get("master_funcs", []),
        "equiv": st.get("master_equiv", []),
        "wip": st.get("master_wip", []),
    }
    tmp = STATUS / "_master.json.tmp"
    tmp.write_text(json.dumps(payload))
    tmp.replace(STATUS / "_master.json")


def refresh_master(st: dict) -> None:
    master = git("rev-parse", "refs/heads/master")
    if st["master"] == master and "master_equiv" in st and (st["master_funcs"] or st["master_equiv"]):
        if not (STATUS / "_master.json").exists():
            write_master_snapshot(st)
        return
    print(f"master is {master[:12]}: computing its function set", flush=True)
    checkout(master)
    log: list[str] = []
    ok, funcs, equiv = gate(log, None)
    if not ok:
        print("warning: master itself fails the gate; every PR will fail until it is fixed", flush=True)
    st["master"] = master
    st["master_funcs"] = sorted(funcs)
    st["master_equiv"] = sorted(equiv)
    write_master_snapshot(st)


def audit_equiv(st: dict, max_seconds: float = 10.0) -> None:
    """Post-merge time-boxed random re-fuzz of WBRE_EQUIV functions on master."""
    master = st["master"]
    out = Q / "equiv_audit.json"
    out.unlink(missing_ok=True)
    checkout(master)
    r = subprocess.run(
        [
            "uv",
            "run",
            "-q",
            "tools/equiv.py",
            "--audit",
            "--demote",
            "--max-seconds",
            str(max_seconds),
            "--root",
            str(WT),
            "--json",
            str(out),
        ],
        cwd=WT,
        capture_output=True,
        text=True,
        check=False,
        env=_wt_env(),
    )
    if not out.exists():
        if r.returncode:
            print(f"equiv audit error:\n{r.stderr.strip()[-500:]}", flush=True)
        return
    rep = json.loads(out.read_text())
    demoted: list[str] = rep.get("demoted", [])
    if not demoted:
        if rep.get("checked", 0):
            print(
                f"equiv audit: {rep['checked']}/{rep['total']} EQUIV checked OK ({rep['elapsed_s']:.1f}s)",
                flush=True,
            )
        return

    print(f"equiv audit: demoting {len(demoted)} failing WBRE_EQUIV: {', '.join(demoted)}", flush=True)
    log: list[str] = []
    ok, funcs, equiv = gate(log, master)
    lost = sorted(set(st["master_funcs"]) - funcs)
    if not ok or lost:
        detail = "\n".join(log[-10:]).strip()
        print(
            f"equiv audit: demotion kept uncommitted because gate would fail (ok={ok}, lost={lost})"
            + (f"\n{detail}" if detail else ""),
            flush=True,
        )
        checkout(master)
        return
    git("add", "--", "src", "include", "config/equiv_seeds.json", cwd=WT)
    summary = ", ".join(demoted[:3]) + (f" (+{len(demoted) - 3})" if len(demoted) > 3 else "")
    subprocess.run(
        ["git", "commit", "-q", "-m", f"equiv: demote failing WBRE_EQUIV ({summary})"],
        cwd=WT,
        check=True,
        env={**os.environ, **IDENT},
    )
    demote_sha = git("rev-parse", "HEAD", cwd=WT)
    if fast_forward(demote_sha, master):
        st["master"] = demote_sha
        st["master_funcs"] = sorted(funcs)
        st["master_equiv"] = sorted(equiv)
        write_master_snapshot(st)
        print(f"equiv audit: committed demotion as {demote_sha[:12]}", flush=True)
    else:
        print("equiv audit: fast-forward blocked by host checkout edits; will retry next merge", flush=True)
        checkout(master)


_GATE_EQUIV_FAIL = re.compile(
    r"^FAIL ([^:\s]+): (DIFF|ERROR) (\S+) @ 0x[0-9a-f]+ .*?seed=(0x[0-9a-f]+)",
    re.MULTILINE,
)


def demote_master_flakes(st: dict, gate_log: list[str], touched: set[str]) -> bool:
    """If gate failed on pre-existing master WBRE_EQUIV symbol(s) in untouched files, demote them on master."""
    master = st["master"]
    master_equiv = set(st.get("master_equiv", []))
    text = "\n".join(gate_log)
    flakes: dict[str, tuple[str, int, str]] = {}
    lines = text.splitlines()
    for idx, line in enumerate(lines):
        m = _GATE_EQUIV_FAIL.match(line)
        if not m:
            continue
        rel_path, status, sym, seed_hex = m.groups()
        if sym not in master_equiv or rel_path in touched:
            continue
        detail = status
        if idx + 1 < len(lines) and lines[idx + 1].lstrip().startswith("problem:"):
            detail = lines[idx + 1].split("problem:", 1)[1].strip()
        flakes[sym] = (rel_path, int(seed_hex, 16), detail)
    if not flakes:
        return False

    checkout(master)
    seeds_path = WT / "config" / "equiv_seeds.json"
    demoted: list[str] = []
    for sym, (rel_path, seed_val, detail) in sorted(flakes.items()):
        p = WT / rel_path
        if p.exists() and equiv_mod.demote_equiv_marker(p, sym, seed_val, detail):
            equiv_mod.record_regression_seed(sym, seed_val, seeds_path, detail)
            demoted.append(sym)
    if not demoted:
        return False

    print(f"master flake: demoting {len(demoted)} flaky WBRE_EQUIV: {', '.join(demoted)}", flush=True)
    log: list[str] = []
    ok, funcs, equiv = gate(log, master)
    lost = sorted(set(st["master_funcs"]) - funcs)
    if not ok or lost:
        print(f"master flake: demotion aborted (ok={ok}, lost={lost})", flush=True)
        checkout(master)
        return False
    git("add", "--", "src", "include", "config/equiv_seeds.json", cwd=WT)
    summary = ", ".join(demoted[:3]) + (f" (+{len(demoted) - 3})" if len(demoted) > 3 else "")
    subprocess.run(
        ["git", "commit", "-q", "-m", f"equiv: demote flaky master WBRE_EQUIV ({summary})"],
        cwd=WT,
        check=True,
        env={**os.environ, **IDENT},
    )
    demote_sha = git("rev-parse", "HEAD", cwd=WT)
    if fast_forward(demote_sha, master):
        st["master"] = demote_sha
        st["master_funcs"] = sorted(funcs)
        st["master_equiv"] = sorted(equiv)
        write_master_snapshot(st)
        print(f"master flake: committed demotion as {demote_sha[:12]}; will retry PR(s)", flush=True)
        return True
    print("master flake: fast-forward blocked by host checkout edits", flush=True)
    checkout(master)
    return False


def _find_equiv_file(wt: Path, sym: str, hint: str | None) -> str | None:
    """Locate the repo-relative source file containing `// WBRE_EQUIV <sym>:`."""
    pat = re.compile(rf"^[ \t]*//[ \t]*WBRE_EQUIV[ \t]+{re.escape(sym)}[ \t]*:", re.MULTILINE)
    if hint and hint.startswith(ALLOWED):
        p = wt / hint
        if p.is_file() and pat.search(p.read_text(errors="replace")):
            return hint
    for root_name in ("src", "include"):
        base = wt / root_name
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.suffix not in (".cpp", ".h", ".hpp") or not p.is_file():
                continue
            if pat.search(p.read_text(errors="replace")):
                return p.relative_to(wt).as_posix()
    return None


def process_flake_reports(st: dict) -> None:
    """Consume agent flake reports from FLAKE_REPORTS, verify on master, and demote confirmed flakes."""
    if not FLAKE_REPORTS.is_dir():
        return
    files = sorted(p for p in FLAKE_REPORTS.glob("*.json") if not p.name.startswith("."))
    if not files:
        return

    # Consume all queued report files immediately so bad/stale reports never loop.
    candidates: dict[str, list[tuple[int, str | None, str]]] = {}
    reporters: set[str] = set()
    for rf in files:
        try:
            data = json.loads(rf.read_text())
        except (OSError, ValueError):
            rf.unlink(missing_ok=True)
            continue
        rf.unlink(missing_ok=True)
        if data.get("reporter"):
            reporters.add(str(data["reporter"]))
        for item in data.get("reports", []):
            sym = str(item.get("symbol", "")).strip()
            seed_raw = item.get("seed")
            if not sym or seed_raw is None:
                continue
            try:
                seed_val = int(seed_raw, 0) if isinstance(seed_raw, str) else int(seed_raw)
            except (TypeError, ValueError):
                continue
            hint = item.get("file")
            detail = str(item.get("detail") or "")
            candidates.setdefault(sym, []).append((seed_val, str(hint) if hint else None, detail))

    if not candidates:
        return

    ensure_worktree()
    refresh_master(st)
    master = st["master"]
    master_equiv = set(st.get("master_equiv", []))
    checkout(master)

    # Resolve files for symbols that are still WBRE_EQUIV on master.
    to_verify: dict[str, tuple[str, list[tuple[int, str]]]] = {}
    for sym, entries in sorted(candidates.items()):
        if sym not in master_equiv:
            continue
        hint = next((h for _, h, _ in entries if h), None)
        rel_path = _find_equiv_file(WT, sym, hint)
        if not rel_path:
            continue
        seeds = list({s: (s, d) for s, _, d in reversed(entries)}.values())
        to_verify[sym] = (rel_path, seeds)

    if not to_verify:
        print(
            f"flake report ({', '.join(sorted(reporters)) or 'agent'}): "
            f"{len(candidates)} symbol(s) not WBRE_EQUIV on master (ignored)",
            flush=True,
        )
        return

    # Temporarily record reported seeds in WT and run gate.py on affected files to verify.
    seeds_path = WT / "config" / "equiv_seeds.json"
    affected_files = sorted({rel for rel, _ in to_verify.values()})
    for sym, (_, seeds) in to_verify.items():
        for seed_val, seed_detail in seeds:
            equiv_mod.record_regression_seed(sym, seed_val, seeds_path, seed_detail or "")

    r = subprocess.run(
        ["uv", "run", "-q", "tools/gate.py", "--equiv-trials", "1", *affected_files],
        cwd=WT,
        capture_output=True,
        text=True,
        check=False,
        env=_wt_env(),
    )
    out = (r.stdout + "\n" + r.stderr).strip()
    verified: dict[str, tuple[str, int, str]] = {}
    lines = out.splitlines()
    for idx, line in enumerate(lines):
        m = _GATE_EQUIV_FAIL.match(line)
        if not m:
            continue
        rel_path, status, sym, seed_hex = m.groups()
        if sym not in master_equiv:
            continue
        detail = status
        if idx + 1 < len(lines) and lines[idx + 1].lstrip().startswith("problem:"):
            detail = lines[idx + 1].split("problem:", 1)[1].strip()
        verified[sym] = (rel_path, int(seed_hex, 16), detail)

    checkout(master)
    if not verified:
        print(
            f"flake report ({', '.join(sorted(reporters)) or 'agent'}): "
            f"{len(to_verify)} reported symbol(s) passed on master (ignored)",
            flush=True,
        )
        return

    demoted: list[str] = []
    for sym, (rel_path, seed_val, detail) in sorted(verified.items()):
        p = WT / rel_path
        if p.exists() and equiv_mod.demote_equiv_marker(p, sym, seed_val, detail):
            equiv_mod.record_regression_seed(sym, seed_val, seeds_path, detail)
            demoted.append(sym)
    if not demoted:
        return

    who = ", ".join(sorted(reporters)) or "agent"
    print(
        f"flake report ({who}): demoting {len(demoted)} verified WBRE_EQUIV: {', '.join(demoted)}", flush=True
    )
    log: list[str] = []
    ok, funcs, equiv = gate(log, master)
    lost = sorted(set(st["master_funcs"]) - funcs)
    if not ok or lost:
        print(f"flake report: demotion aborted (ok={ok}, lost={lost})", flush=True)
        checkout(master)
        return

    git("add", "--", "src", "include", "config/equiv_seeds.json", cwd=WT)
    summary = ", ".join(demoted[:3]) + (f" (+{len(demoted) - 3})" if len(demoted) > 3 else "")
    subprocess.run(
        ["git", "commit", "-q", "-m", f"equiv: demote reported flaky WBRE_EQUIV ({summary})"],
        cwd=WT,
        check=True,
        env={**os.environ, **IDENT},
    )
    demote_sha = git("rev-parse", "HEAD", cwd=WT)
    if fast_forward(demote_sha, master):
        st["master"] = demote_sha
        st["master_funcs"] = sorted(funcs)
        st["master_equiv"] = sorted(equiv)
        write_master_snapshot(st)
        STATE.write_text(json.dumps(st, indent=1))
        print(f"flake report: committed demotion as {demote_sha[:12]}", flush=True)
    else:
        print("flake report: fast-forward blocked by host checkout edits", flush=True)
        checkout(master)


def resolve_conflict(
    name: str,
    conflicted: list[str],
    log: list[str],
    *,
    model: str,
    timeout: int,
) -> bool:
    """1-shot time-boxed integrator agent to resolve cherry-pick conflicts in WT."""
    if not conflicted or any(not p.startswith(ALLOWED) for p in conflicted):
        return False
    files_str = " ".join(conflicted)
    prompt = (
        f"You are resolving a git cherry-pick conflict for PR `{name}` in `{WT}`.\n"
        f"Conflicted file(s): {', '.join(conflicted)}\n\n"
        "Rules:\n"
        "1. Resolve ALL `<<<<<<<` / `=======` / `>>>>>>>` conflict markers in the conflicted file(s).\n"
        "2. Keep BOTH sides' new methods, declarations, and struct fields.\n"
        "3. If both sides added a struct field at the same offset with different names, keep HEAD's name "
        "and update the incoming code to use HEAD's name.\n"
        "4. Touch ONLY files under `src/` and `include/`. Do NOT run `git commit` or `git cherry-pick --continue`.\n"
        f"5. Verify with `uv run tools/gate.py --fix {files_str}` (must print `gate: PASS`), then `git add {files_str}` and STOP."
    )
    print(f"  integrator: resolving {len(conflicted)} conflicted file(s) for {name}...", flush=True)
    sess_dir = Q / "pi-sessions"
    sess_dir.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    try:
        r = subprocess.run(
            [
                "pi",
                "-p",
                "--no-extensions",
                "--model",
                model,
                "--thinking",
                "low",
                "--session-dir",
                str(sess_dir),
                prompt,
            ],
            cwd=WT,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
            env=_wt_env(),
        )
        tail = ((r.stdout or "") + "\n" + (r.stderr or "")).strip().splitlines()[-3:]
        log.append(f"integrator ({time.time() - t0:.0f}s, rc={r.returncode}): {' | '.join(tail)[:200]}")
    except (subprocess.TimeoutExpired, OSError) as e:
        log.append(f"integrator failed: {e}")
        return False

    # Verify clean resolution strictly within ALLOWED paths
    unmerged = git("diff", "--name-only", "--diff-filter=U", cwd=WT, check=False).splitlines()
    if unmerged:
        log.append(f"integrator left unmerged files: {unmerged}")
        return False
    changed = git("status", "--porcelain", cwd=WT, check=False).splitlines()
    for line in changed:
        path = line[3:].split(" -> ")[-1].strip()
        if path and not path.startswith(ALLOWED):
            log.append(f"integrator touched disallowed path: {path}")
            return False
    for p in conflicted:
        fp = WT / p
        if fp.exists() and ("<<<<<<<" in fp.read_text(errors="replace")):
            log.append(f"integrator left conflict markers in {p}")
            return False
    git("add", "--", *conflicted, cwd=WT, check=False)
    cont = subprocess.run(
        ["git", "-c", "core.editor=true", "cherry-pick", "--continue"],
        cwd=WT,
        capture_output=True,
        text=True,
        check=False,
        env={**os.environ, **IDENT},
    )
    if cont.returncode != 0:
        log.append(f"cherry-pick --continue failed: {cont.stderr.strip()[:200]}")
        return False
    return True


def apply_pr(
    name: str,
    head: str,
    master: str,
    log: list[str],
    *,
    integrator_model: str | None,
    integrator_timeout: int,
) -> bool:
    """Cherry-pick PR `name` onto current WT HEAD. Returns False if already merged; raises Reject on failure."""
    if is_ancestor(head, master):
        return False
    check_paths(master, head)
    mb = git("merge-base", master, head)
    if mb == head:
        return False
    r = subprocess.run(
        ["git", "cherry-pick", f"{mb}..{head}"],
        cwd=WT,
        capture_output=True,
        text=True,
        check=False,
        env={**os.environ, **IDENT},
    )
    if r.returncode != 0:
        unmerged = git("diff", "--name-only", "--diff-filter=U", cwd=WT, check=False).splitlines()
        resolved = False
        if unmerged and integrator_model:
            resolved = resolve_conflict(
                name, unmerged, log, model=integrator_model, timeout=integrator_timeout
            )
        if not resolved:
            git("cherry-pick", "--abort", cwd=WT, check=False)
            raise Reject(f"conflict cherry-picking onto {master[:12]}\n{r.stdout}{r.stderr}".strip())
    cand = git("rev-parse", "HEAD", cwd=WT)
    check_paths(master, cand)
    return True


def process_batch(
    batch: list[tuple[str, str]],
    st: dict,
    *,
    integrator_model: str | None,
    integrator_timeout: int,
    run_audit_equiv: bool = False,
) -> None:
    """Stack up to N PRs, run ONE gate, and bisect only on failure."""
    if not batch:
        return
    master = st["master"]
    checkout(master)
    applied: list[tuple[str, str, list[str]]] = []

    for name, head in batch:
        log: list[str] = []
        try:
            picked = apply_pr(
                name,
                head,
                master,
                log,
                integrator_model=integrator_model,
                integrator_timeout=integrator_timeout,
            )
            if not picked:
                write_status(name, "MERGED (already in master)", head, [])
                st["done"][name] = head
                continue
            applied.append((name, head, log))
        except Reject as e:
            st["done"][name] = head
            write_status(name, f"FAIL {e}", head, log)

    if not applied:
        return

    cand = git("rev-parse", "HEAD", cwd=WT)
    gate_log: list[str] = []
    ok, funcs, equiv = gate(gate_log, master)
    lost = regressions(st, funcs, equiv)

    if ok and not lost:
        if not fast_forward(cand, master):
            for name, head, log in applied:
                write_status(
                    name,
                    "BLOCKED gate passed, but the host checkout has local edits; retrying",
                    head,
                    log + gate_log,
                )
            return
        added_m = len(funcs - set(st["master_funcs"]))
        added_e = len(equiv - set(st.get("master_equiv", [])))
        st["master"] = cand
        st["master_funcs"] = sorted(funcs)
        st["master_equiv"] = sorted(equiv)
        write_master_snapshot(st)
        batch_note = f" (batch of {len(applied)})" if len(applied) > 1 else ""
        delta_parts = []
        if added_m:
            delta_parts.append(f"+{added_m} MATCH")
        if added_e:
            delta_parts.append(f"+{added_e} EQUIV")
        delta = f", {', '.join(delta_parts)}" if delta_parts else ""
        for name, head, log in applied:
            st["done"][name] = head
            write_status(
                name,
                f"PASS merged as {cand[:12]} ({len(funcs)} MATCH, {len(equiv)} EQUIV{delta}){batch_note}",
                head,
                log + gate_log,
            )
        if run_audit_equiv:
            audit_equiv(st)
        return

    # Failure path: first check if an untouched master WBRE_EQUIV symbol flaked; if so, demote it and retry.
    touched = set(git("diff", "--name-only", f"{master}..{cand}", cwd=WT).splitlines())
    if not ok and demote_master_flakes(st, gate_log, touched):
        return

    # Otherwise: if single PR, reject it; if batch > 1, bisect cleanly.
    if len(applied) == 1:
        name, head, log = applied[0]
        reason = (
            "regression: functions master reconstructs are gone:\n  " + "\n  ".join(lost)
            if ok and lost
            else "checks failed (log below)"
        )
        st["done"][name] = head
        write_status(name, f"FAIL {reason}", head, log + gate_log)
        return

    print(
        f"batch of {len(applied)} failed gate (ok={ok}, lost={len(lost)}); bisecting...",
        flush=True,
    )
    mid = len(applied) // 2
    left = [(n, h) for n, h, _ in applied[:mid]]
    right = [(n, h) for n, h, _ in applied[mid:]]
    process_batch(
        left,
        st,
        integrator_model=integrator_model,
        integrator_timeout=integrator_timeout,
        run_audit_equiv=run_audit_equiv,
    )
    process_batch(
        right,
        st,
        integrator_model=integrator_model,
        integrator_timeout=integrator_timeout,
        run_audit_equiv=run_audit_equiv,
    )


def tick(
    st: dict,
    *,
    batch_size: int = 4,
    integrator_model: str | None = DEFAULT_INTEGRATOR_MODEL,
    integrator_timeout: int = 300,
    run_audit_equiv: bool = False,
) -> None:
    if not FORGE.exists():
        return
    if run_audit_equiv:
        process_flake_reports(st)
    git("fetch", "-q", "--prune", str(FORGE), "+refs/heads/pr/*:refs/wbre-pr/*")
    refs = git(
        "for-each-ref", "--sort=committerdate", "--format=%(refname) %(objectname)", "refs/wbre-pr/"
    ).splitlines()
    pending = [(r.removeprefix("refs/wbre-pr/"), sha) for r, sha in (x.split() for x in refs)]
    pending = [(n, s) for n, s in pending if st["done"].get(n) != s]
    # Refresh even when idle: a direct push to master must republish _master.json, or every worker
    # diffs its gate against a stale baseline and discards good batches as "regressions".
    ensure_worktree()
    refresh_master(st)
    if not pending:
        return
    for i in range(0, len(pending), max(1, batch_size)):
        process_batch(
            pending[i : i + max(1, batch_size)],
            st,
            integrator_model=integrator_model,
            integrator_timeout=integrator_timeout,
            run_audit_equiv=run_audit_equiv,
        )
        STATE.write_text(json.dumps(st, indent=1))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--once", action="store_true", help="one pass, then exit")
    ap.add_argument("--interval", type=float, default=5.0)
    ap.add_argument("--batch-size", type=int, default=4, help="max PRs stacked per gate run (default 4)")
    ap.add_argument(
        "--audit-equiv",
        action="store_true",
        help="run post-merge Unicorn equiv audit (off by default to save CPU)",
    )
    ap.add_argument(
        "--integrator-model",
        default=DEFAULT_INTEGRATOR_MODEL,
        help="pi --model for 1-shot conflict resolution (empty string disables)",
    )
    ap.add_argument(
        "--integrator-timeout",
        type=int,
        default=300,
        help="seconds allowed for 1-shot conflict resolution (default 300)",
    )
    a = ap.parse_args(argv)
    Q.mkdir(parents=True, exist_ok=True)
    STATUS.mkdir(exist_ok=True)
    st = load_state()
    model = a.integrator_model or None
    print(
        f"merge queue: watching {FORGE} (pr/*), batch={a.batch_size}, integrator={model or 'off'}, "
        f"audit_equiv={'on' if a.audit_equiv else 'off'}",
        flush=True,
    )
    while True:
        tick(
            st,
            batch_size=a.batch_size,
            integrator_model=model,
            integrator_timeout=a.integrator_timeout,
            run_audit_equiv=a.audit_equiv,
        )
        STATE.write_text(json.dumps(st, indent=1))
        if a.once:
            return 0
        time.sleep(a.interval)


if __name__ == "__main__":
    sys.exit(main())
