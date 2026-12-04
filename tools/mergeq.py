"""Local merge queue: gate agent PRs from the sandbox forge, fast-forward master.

Agents in sandboxes (tools/sandbox.sh, `wbre-pr`) push branches to the forge
bare repo as refs/heads/pr/<sandbox>/<branch>. This loop fetches them into the
host repo (refs/wbre-pr/*) and, per new head, oldest first:

1. paths: the PR may touch only src/ and include/. Flags, lint rules, tools,
   tests and docs are human-only. No file over 256 KiB.
2. rebase onto master if needed (a conflict rejects the PR).
3. in a persistent worktree (build/mergeq/wt): tools/gate.py (clang-format,
   strict lint_src, every src/ function MATCHes; cached per file, so a
   typical PR takes about a second).
4. no regression: every function master reconstructs must still be there.
5. fast-forward master. If master is checked out, uses `git merge --ff-only`,
   which refuses if your uncommitted edits touch the same files; retried later.

Nothing from a PR runs natively on the host: only src/ and include/ can
change, and those are compiled (docker toolchain) and parsed, never executed.
E2E on the game is not part of the gate.

Results go to build/mergeq/status/<sandbox>__<branch>.txt, which sandboxes see
as /mergeq (`wbre-pr status`).

  uv run tools/mergeq.py [--once] [--interval SECONDS]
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

import wbre_config

ROOT = wbre_config.ROOT
Q = ROOT / "build" / "mergeq"
WT = Q / "wt"
STATUS = Q / "status"
STATE = Q / "state.json"
FORGE = Path(os.environ.get("WBRE_SANDBOX_HOME", Path.home() / ".local/share/wbre-sandbox")) / "forge.git"
ALLOWED = ("src/", "include/")
MAX_FILE = 256 * 1024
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
    return {"done": {}, "blocked": {}, "master": "", "master_funcs": [], **s}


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
    git("rebase", "--abort", cwd=WT, check=False)
    git("checkout", "-q", "-f", "--detach", rev, cwd=WT)
    git("clean", "-qfdx", "-e", ".venv", "-e", "build/", cwd=WT)


def _wt_env() -> dict[str, str]:
    env = {k: v for k, v in os.environ.items() if k not in ("WBRE_E2E", "VIRTUAL_ENV")}
    # The host's generated data and paths (game dir) instead of copies in the worktree.
    env["WBRE_DATA"] = str(wbre_config.DATA)
    env |= {f"WBRE_PATHS_{k.upper()}": v for k, v in wbre_config.load()["paths"].items() if v}
    return env


def gate(log: list[str], base: str | None) -> tuple[bool, set[str]]:
    """Run tools/gate.py in WT. Returns (passed, matched functions)."""
    out = Q / "gate.json"
    out.unlink(missing_ok=True)
    jobs = os.environ.get("WBRE_JOBS", "6")
    cmd = ["uv", "run", "-q", "tools/gate.py", "-j", jobs, "--json", str(out), *(["--base", base] if base else [])]
    r = subprocess.run(cmd, cwd=WT, capture_output=True, text=True, check=False, env=_wt_env())
    log += [f"$ {' '.join(cmd[3:5])}{' --base ' + base[:12] if base else ''}  (exit {r.returncode})"]
    log += [r.stdout.rstrip(), r.stderr.rstrip()]
    if not out.exists():
        return False, set()
    res = json.loads(out.read_text())
    return r.returncode == 0 and res["ok"], set(res["funcs"])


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


def refresh_master(st: dict) -> None:
    master = git("rev-parse", "refs/heads/master")
    if st["master"] == master:
        return
    print(f"master is {master[:12]}: computing its function set", flush=True)
    checkout(master)
    log: list[str] = []
    ok, funcs = gate(log, None)
    if not ok:
        print("warning: master itself fails the gate; every PR will fail until it is fixed", flush=True)
    st["master"], st["master_funcs"] = master, sorted(funcs)


def audit_equiv(st: dict, max_seconds: float = 10.0) -> None:
    """Post-merge time-boxed random re-fuzz of WBRE_EQUIV functions on master.

    Runs only on the merge queue (never in the agent inner loop). If a fresh random seed
    exposes a bug in a previously accepted WBRE_EQUIV function, demotes it to WBRE_WIP,
    pins the killer seed in config/equiv_seeds.json, and commits the demotion to master
    provided the gate stays green.
    """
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
    ok, funcs = gate(log, master)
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
        print(f"equiv audit: committed demotion as {demote_sha[:12]}", flush=True)
    else:
        print("equiv audit: fast-forward blocked by host checkout edits; will retry next merge", flush=True)
        checkout(master)


def process(name: str, head: str, st: dict) -> None:
    master = st["master"]
    blocked = st["blocked"].get(name)
    if blocked and blocked[:2] == [head, master]:  # gate already passed; only the ff was refused
        if fast_forward(blocked[2], master):
            st["master"] = blocked[2]
            st["master_funcs"] = blocked[3]
            st["done"][name] = head
            del st["blocked"][name]
            write_status(name, f"PASS merged as {blocked[2][:12]} (after host checkout cleared)", head, [])
        return
    log: list[str] = []
    try:
        if is_ancestor(head, master):
            write_status(name, "MERGED (already in master)", head, [])
            st["done"][name] = head
            return
        check_paths(master, head)
        checkout(head)
        if not is_ancestor(master, head):
            r = subprocess.run(
                ["git", "rebase", "-q", master],
                cwd=WT,
                capture_output=True,
                text=True,
                check=False,
                env={**os.environ, **IDENT},
            )
            if r.returncode:
                raise Reject(
                    f"does not rebase cleanly onto master {master[:12]}; run `wbre-pr sync`\n{r.stdout}{r.stderr}"
                )
        cand = git("rev-parse", "HEAD", cwd=WT)
        check_paths(master, cand)
        ok, funcs = gate(log, master)
        if not ok:
            raise Reject("checks failed (log below)")
        lost = sorted(set(st["master_funcs"]) - funcs)
        if lost:
            raise Reject("regression: functions master reconstructs are gone:\n  " + "\n  ".join(lost))
        if not fast_forward(cand, master):
            st["blocked"][name] = [head, master, cand, sorted(funcs)]
            write_status(
                name,
                "BLOCKED gate passed, but the host checkout has local edits to these files; retrying",
                head,
                log,
            )
            return
        added = len(funcs - set(st["master_funcs"]))
        st["master"], st["master_funcs"] = cand, sorted(funcs)
        st["done"][name] = head
        write_status(
            name,
            f"PASS merged as {cand[:12]} ({len(funcs)} functions{f', +{added}' if added else ''})",
            head,
            log,
        )
        audit_equiv(st)
    except Reject as e:
        st["done"][name] = head
        write_status(name, f"FAIL {e}", head, log)


def tick(st: dict) -> None:
    if not FORGE.exists():
        return
    git("fetch", "-q", "--prune", str(FORGE), "+refs/heads/pr/*:refs/wbre-pr/*")
    refs = git(
        "for-each-ref", "--sort=committerdate", "--format=%(refname) %(objectname)", "refs/wbre-pr/"
    ).splitlines()
    pending = [(r.removeprefix("refs/wbre-pr/"), sha) for r, sha in (x.split() for x in refs)]
    pending = [(n, s) for n, s in pending if st["done"].get(n) != s]
    if not pending:
        return
    ensure_worktree()
    refresh_master(st)
    for name, head in pending:
        process(name, head, st)
        STATE.write_text(json.dumps(st, indent=1))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--once", action="store_true", help="one pass, then exit")
    ap.add_argument("--interval", type=float, default=5.0)
    a = ap.parse_args(argv)
    Q.mkdir(parents=True, exist_ok=True)
    STATUS.mkdir(exist_ok=True)
    st = load_state()
    print(f"merge queue: watching {FORGE} (pr/*), gating into {ROOT} master", flush=True)
    while True:
        tick(st)
        STATE.write_text(json.dumps(st, indent=1))
        if a.once:
            return 0
        time.sleep(a.interval)


if __name__ == "__main__":
    sys.exit(main())
