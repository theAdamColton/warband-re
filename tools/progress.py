"""Draw docs/progress.svg (the README's progress charts) from a fresh gate run.

Counts named, in-scope functions of the original: no Havok, PLT, CRT or std:: functions.
WIP functions count as remaining.

Usage: uv run tools/progress.py
"""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from pathlib import Path

import tui

import wbre_config

OUT = wbre_config.ROOT / "docs" / "progress.svg"
LABELS = ("Matching", "Equivalent", "Remaining")
R = 30  # a circle of radius R with a stroke 2R wide is a full disc; dashes on it are pie slices
STYLE = """
text { font: 13px -apple-system, "Segoe UI", Helvetica, Arial, sans-serif; fill: #1f2328 }
.title { font-weight: 600; font-size: 14px }
.s0 { --c: #1a7f37 } .s1 { --c: #8250df } .s2 { --c: #d0d7de }
circle { fill: none; stroke: var(--c) } rect { fill: var(--c) }
@media (prefers-color-scheme: dark) {
  text { fill: #e6edf3 }
  .s0 { --c: #3fb950 } .s1 { --c: #a371f7 } .s2 { --c: #3d444d }
}
"""


def gate_result() -> dict:
    with tempfile.TemporaryDirectory() as d:
        out = Path(d) / "gate.json"
        subprocess.run(
            [sys.executable, str(wbre_config.ROOT / "tools" / "gate.py"), "--json", str(out)], check=True
        )
        return json.loads(out.read_text())


def pie(x: int, title: str, parts: list[int], amounts: list[str]) -> list[str]:
    total = sum(parts)
    svg = [f'<g transform="translate({x} 0)">', f'<text class="title" x="0" y="18">{title}</text>']
    start = 0.0
    for i, (n, label, amount) in enumerate(zip(parts, LABELS, amounts, strict=True)):
        pct = 100 * n / total
        svg.append(
            f'<circle class="s{i}" cx="60" cy="92" r="{R}" stroke-width="{2 * R}" pathLength="100" '
            f'stroke-dasharray="{pct:.2f} {100 - pct:.2f}" stroke-dashoffset="{-start:.2f}" '
            f'transform="rotate(-90 60 92)"/>'
        )
        y = 62 + 26 * i
        svg.append(f'<rect class="s{i}" x="140" y="{y - 10}" width="11" height="11" rx="2"/>')
        svg.append(f'<text x="158" y="{y}">{label} {pct:.1f}% ({amount})</text>')
        start += pct
    return [*svg, "</g>"]


def main() -> int:
    idx = tui.load_target_index()
    gate = gate_result()
    match, equiv = ({idx.sym_to_addr[s] for s in gate[k] if s in idx.sym_to_addr} for k in ("funcs", "equiv"))
    equiv -= match
    funcs = [len(match), len(equiv), idx.total_funcs - len(match) - len(equiv)]
    sizes = [sum(idx.addr_size[a] for a in group) for group in (match, equiv)]
    sizes.append(idx.total_bytes - sum(sizes))
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 740 164" width="740" height="164" role="img">',
        "<title>Progress by functions and by bytes</title>",
        f"<style>{STYLE}</style>",
        *pie(8, f"Functions ({idx.total_funcs:,})", funcs, [f"{n:,}" for n in funcs]),
        *pie(378, f"Code bytes ({tui.fmt_bytes(idx.total_bytes)})", sizes, [tui.fmt_bytes(n) for n in sizes]),
        "</svg>",
    ]
    OUT.write_text("\n".join(svg) + "\n")
    print(f"functions {funcs}, bytes {sizes} -> {OUT.relative_to(wbre_config.ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
