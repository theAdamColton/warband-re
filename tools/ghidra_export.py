"""Export Ghidra pseudo-C for every in-scope function, as a reading aid.

  uv run --group ghidra tools/ghidra_export.py [--only ADDR,...] [--jobs N]

Stages (each cached in the Ghidra project build/ghidra/wbre.gpr, keyed by the
pinned binary's hash and STAGES below):

1. import + Ghidra auto-analysis (~7 min, once)
2. types: one struct per class with a vtable (`X`, first field `_vptr`
   -> `X_vtbl`, slots named and typed after their target functions, from
   build/symbols.db), `this` typed as `X *` on every method of X, and every
   symbolized function named after its dynsym symbol
3. export (~1-2 min): build/ghidra/export/<category>/<name>@<addr>.c, one file
   per in-scope unit (non-Havok, non-PLT, non-CRT .text), plus index.tsv

Each file has a header (address, size, symbol, demangled name, callers and
callees from symbols.db) and Ghidra's pseudo-C. Pseudo-C is a reading aid, not
source: it doesn't compile and doesn't preserve codegen. Output stays in build/
(derived from the binary; never committed).

Needs Ghidra 12 (paths.ghidra_dir in config/template.yaml) and a JDK.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import sqlite3
import sys
import time

import wbre_config

ROOT = wbre_config.ROOT
GH = wbre_config.DATA / "ghidra"
OUT = GH / "export"
PROG = "mb_warband_linux"
STAMP = GH / "stages.json"
STAGES = {"analyze": 1, "types": 4}  # bump a value to redo that stage (and the ones after it)
OUT_OF_SCOPE = {"havok", "plt", "crt"}
MAX_NAME = 180
SHAPE = {  # where the definition lives, from the symbol's binding
    "weak": "  (weak: inline in the class body/a header, or a template)",
    "global": "  (global: out of line in a .cpp)",
}
OPS = dict(
    zip(
        "<>=!+-*/%&|^~[](),",
        [
            "lt",
            "gt",
            "eq",
            "not",
            "plus",
            "minus",
            "star",
            "div",
            "mod",
            "amp",
            "or",
            "xor",
            "tilde",
            "idx",
            "",
            "call",
            "",
            "comma",
        ],
        strict=True,
    )
)


def in_scope(u: dict) -> bool:
    return u["section"] == ".text" and u["category"] not in OUT_OF_SCOPE


def file_name(u: dict) -> str:
    """`<demangled, shell-safe>@<addr>.c`; unnamed units use their category."""
    addr = int(u["addr"], 16)
    base = u["demangled"] or u["symbol"] or ("static_init" if u["category"] == "static_init" else "unnamed")
    base = base.replace("operator()", "operator_call")
    base = re.sub(
        r"operator([^A-Za-z0-9_ (]+)", lambda m: "operator_" + "".join(OPS[c] for c in m.group(1)), base
    )
    base = re.sub(r"_+", "_", re.sub(r"[^A-Za-z0-9_~.:-]", "_", base)).strip("_")
    if len(base) > MAX_NAME:
        base = base[:MAX_NAME] + "_" + hashlib.sha1(base.encode()).hexdigest()[:8]
    return f"{u['category']}/{base}@{addr:08x}.c"


def log(msg: str) -> None:
    print(f"{time.strftime('%H:%M:%S')}  {msg}", flush=True)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", help="comma list of hex addresses (export only these; no cleanup)")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) // 2))
    ap.add_argument("--stage", choices=["analyze", "types", "export"], default="export", help="stop after")
    a = ap.parse_args(argv)

    cfg = wbre_config.load()
    if not cfg["paths"]["ghidra_dir"]:
        sys.exit("Ghidra not found: set paths.ghidra_dir in config/config.yaml")
    os.environ["GHIDRA_INSTALL_DIR"] = cfg["paths"]["ghidra_dir"]
    target = wbre_config.require_target(cfg)
    units = json.loads((wbre_config.DATA / "units.json").read_text())["functions"]
    sha = hashlib.sha256(target.read_bytes()).hexdigest()

    import pyghidra  # noqa: PLC0415 - optional dependency group, heavy JVM start

    pyghidra.start()
    import ghidra_stages  # noqa: PLC0415 - imports Java classes, needs the JVM

    GH.mkdir(parents=True, exist_ok=True)
    stamp: dict[str, object] = json.loads(STAMP.read_text()) if STAMP.exists() else {}
    if stamp.get("sha") != sha:
        stamp = {"sha": sha}
    with pyghidra.open_project(GH, "wbre", create=True) as project:
        prog_path = "/" + PROG
        if project.getProjectData().getFile(prog_path) is None or stamp.get("analyze") != STAGES["analyze"]:
            stamp = {"sha": sha}
            ghidra_stages.import_program(project, target, PROG)
        with pyghidra.program_context(project, prog_path) as program:
            for stage, fn in (
                ("analyze", ghidra_stages.analyze),
                ("types", lambda p: ghidra_stages.apply_types(p, wbre_config.DATA / "symbols.db", units)),
            ):
                if stamp.get(stage) != STAGES[stage]:
                    log(f"stage {stage} ...")
                    t = time.time()
                    fn(program)
                    program.save(f"wbre {stage}", pyghidra.task_monitor())
                    stamp[stage] = STAGES[stage]
                    for later in list(STAGES)[list(STAGES).index(stage) + 1 :]:
                        stamp.pop(later, None)
                    STAMP.write_text(json.dumps(stamp, indent=1))
                    log(f"stage {stage} done in {time.time() - t:.0f}s")
                if a.stage == stage:
                    return 0
            export(program, units, a, ghidra_stages)
    return 0


def export(program, units: list[dict], a: argparse.Namespace, stages) -> None:
    scope = [u for u in units if in_scope(u)]
    if a.only:
        want = {int(x, 16) for x in a.only.split(",")}
        scope = [u for u in scope if int(u["addr"], 16) in want]
    else:
        shutil.rmtree(OUT, ignore_errors=True)
    db = sqlite3.connect(wbre_config.DATA / "symbols.db")
    names = {
        addr: dem or sym for addr, sym, dem in db.execute("select addr, symbol, demangled from functions")
    }

    plt = dict(db.execute("select addr, name from plt"))
    callees: dict[int, set[str]] = {}
    callers: dict[int, set[str]] = {}
    for src, target, tf in db.execute("select src_func, target, target_func from edges"):
        callee = f"{plt[target]}@plt" if target in plt else (names.get(tf) or f"sub_{tf:x}") if tf else None
        if callee:
            callees.setdefault(src, set()).add(callee)
        if tf is not None and target not in plt:
            callers.setdefault(tf, set()).add(names.get(src) or f"sub_{src:x}")
    rel = {
        int(u["addr"], 16): (
            sorted(callees.get(int(u["addr"], 16), ())),
            sorted(callers.get(int(u["addr"], 16), ())),
        )
        for u in scope
    }
    db.close()

    log(f"decompiling {len(scope)} functions with {a.jobs} decompilers ...")
    t = time.time()
    results = stages.decompile_all(program, [int(u["addr"], 16) for u in scope], a.jobs)
    log(f"decompiled in {time.time() - t:.0f}s")

    index = ["addr\tsize\tcategory\tfile\tsymbol\tdemangled"]
    failed = 0
    for u in scope:
        addr = int(u["addr"], 16)
        code, err = results[addr]
        failed += bool(err)
        out_calls, in_calls = rel[addr]
        name = file_name(u)
        hdr = [
            f"// {u['demangled'] or u['symbol'] or '(no symbol)'}",
            f"// address 0x{addr:x}  size {u['size']}  category {u['category']}  hookable {'yes' if u['hookable'] else 'no: ' + ', '.join(u['unhookable_reasons'])}",
            f"// symbol  {u['symbol'] or '-'}{SHAPE.get(u.get('binding') or '', '')}",
        ]
        if u["aliases"]:
            hdr.append(f"// aliases {' '.join(u['aliases'])}")
        hdr += _wrap("callees", out_calls) + _wrap("callers", in_calls)
        hdr.append("// Ghidra 12 pseudo-C of mb_warband_linux 1.174: a reading aid, not source.")
        body = code if not err else f"/* decompile failed: {err} */\n"
        p = OUT / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("\n".join(hdr) + "\n\n" + body)
        index.append(
            f"{addr:#x}\t{u['size']}\t{u['category']}\t{name}\t{u['symbol'] or ''}\t{u['demangled'] or ''}"
        )
    if not a.only:
        (OUT / "index.tsv").write_text("\n".join(index) + "\n")
    log(f"wrote {len(scope)} files to {OUT} ({failed} decompile failures)")


def _wrap(label: str, items: list[str], limit: int = 40) -> list[str]:
    if not items:
        return []
    more = f" ... (+{len(items) - limit})" if len(items) > limit else ""
    return [f"// {label}: " + "; ".join(items[:limit]) + more]


if __name__ == "__main__":
    sys.exit(main())
