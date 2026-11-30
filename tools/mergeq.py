"""Local merge queue: gate agent PRs from the sandbox forge, fast-forward master.

Agents in sandboxes (tools/sandbox.sh, `wbre-pr`) push branches to the forge
bare repo as refs/heads/pr/<sandbox>/<branch>. This loop fetches them into the
host repo (refs/wbre-pr/*) and, per new head, oldest first:

1. paths: the PR may touch only src/ and include/. Flags, lint rules, tools,
   tests and docs are human-only. No file over 256 KiB.
2. rebase onto master if needed (a conflict rejects the PR).
3. in a persistent worktree (build/mergeq/wt): tools/build_wbre.py (hook
   build + compile db), then tools/check.py: ruff, ty, clang-format, strict
   lint_src, clang-tidy, pytest including every src/ function MATCHing.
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

import build_wbre
import compare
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
    # Generated from the binary (same for every tree), and the rootless-docker user mapping.
    for n in ("units.json", "symbols.db", "toolchain/user_args"):
        if not (ROOT / "build" / n).exists():
            continue
        link = WT / "build" / n
        link.parent.mkdir(parents=True, exist_ok=True)
        if not link.is_symlink():
            link.unlink(missing_ok=True)
            link.symlink_to(ROOT / "build" / n)
    local = ROOT / "config" / "local.toml"
    if local.exists():
        (WT / "config" / "local.toml").write_bytes(local.read_bytes())


def checkout(rev: str) -> None:
    git("rebase", "--abort", cwd=WT, check=False)
    git("checkout", "-q", "-f", "--detach", rev, cwd=WT)
    git("clean", "-qfdx", "-e", ".venv", "-e", "build/", "-e", "config/local.toml", cwd=WT)


def gate(log: list[str], tgt: compare.Target) -> tuple[bool, set[str]]:
    """Run the checks in WT. Returns (passed, reconstructed functions)."""
    objs = WT / "build" / "tests" / "i4"
    for o in objs.glob("*.o"):
        o.unlink()
    env = {k: v for k, v in os.environ.items() if k not in ("WBRE_E2E", "VIRTUAL_ENV")}
    ok = True
    for cmd in (["uv", "run", "tools/build_wbre.py"], ["uv", "run", "tools/check.py"]):
        r = subprocess.run(cmd, cwd=WT, capture_output=True, text=True, check=False, env=env)
        log += [f"$ {' '.join(cmd)}  (exit {r.returncode})", r.stdout.rstrip(), r.stderr.rstrip()]
        if r.returncode:
            ok = False
            break
    funcs = {
        n for o in objs.glob("*.o") for n in build_wbre.defined_functions(o, weak=False) if tgt.locate(n)
    }
    n_src = len(list((WT / "src").rglob("*.cpp")))
    if ok and len(list(objs.glob("*.o"))) != n_src:
        log.append(f"gate: test_i4 compiled {len(list(objs.glob('*.o')))} of {n_src} src files (skipped?)")
        ok = False
    return ok, funcs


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


def refresh_master(st: dict, tgt: compare.Target) -> None:
    master = git("rev-parse", "refs/heads/master")
    if st["master"] == master:
        return
    print(f"master is {master[:12]}: computing its function set", flush=True)
    checkout(master)
    log: list[str] = []
    ok, funcs = gate(log, tgt)
    if not ok:
        print("warning: master itself fails the gate; every PR will fail until it is fixed", flush=True)
    st["master"], st["master_funcs"] = master, sorted(funcs)


def process(name: str, head: str, st: dict, tgt: compare.Target) -> None:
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
        ok, funcs = gate(log, tgt)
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
    except Reject as e:
        st["done"][name] = head
        write_status(name, f"FAIL {e}", head, log)


def tick(st: dict, tgt: compare.Target) -> None:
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
    refresh_master(st, tgt)
    for name, head in pending:
        process(name, head, st, tgt)
        STATE.write_text(json.dumps(st, indent=1))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--once", action="store_true", help="one pass, then exit")
    ap.add_argument("--interval", type=float, default=5.0)
    a = ap.parse_args(argv)
    Q.mkdir(parents=True, exist_ok=True)
    STATUS.mkdir(exist_ok=True)
    tgt = compare.Target(wbre_config.require_target(wbre_config.load()), ROOT / "build" / "units.json")
    st = load_state()
    print(f"merge queue: watching {FORGE} (pr/*), gating into {ROOT} master", flush=True)
    while True:
        tick(st, tgt)
        STATE.write_text(json.dumps(st, indent=1))
        if a.once:
            return 0
        time.sleep(a.interval)


if __name__ == "__main__":
    sys.exit(main())
