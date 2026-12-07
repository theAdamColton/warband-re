"""Gate checks on the original's shape: header-inline (weak) vs out-of-line (global) definitions.

Needs the I2 toolchain, the pinned binary and build/units.json (with "binding").
"""

import json

import pytest

import compare
import gate
import wbre_config

ROOT = wbre_config.ROOT
UNITS = wbre_config.DATA / "units.json"
FLAGS = ["-O2", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2"]
CLASS = """
#include <cstring>
class rglIO_binary_stream
{
  public:
    rglIO_binary_stream &operator>>(long long &v)%s
    rglIO_binary_stream &operator>>(unsigned long long &v)%s
  private:
    char pad_0[0xb0];
    int pos;
    char *buffer;
};
"""
BODY = " { memcpy(&v, buffer + pos, sizeof v); pos += sizeof v; return *this; }"
OUT_OF_LINE = f"""
rglIO_binary_stream &rglIO_binary_stream::operator>>(long long &v){BODY}
rglIO_binary_stream &rglIO_binary_stream::operator>>(unsigned long long &v){BODY}
"""
X, Y = "_ZN19rglIO_binary_streamrsERx", "_ZN19rglIO_binary_streamrsERy"

pytestmark = pytest.mark.skipif(
    wbre_config.toolchain_missing() is not None, reason=wbre_config.toolchain_missing() or ""
)


@pytest.fixture(scope="module")
def env():
    if not UNITS.exists() or "binding" not in json.loads(UNITS.read_text())["functions"][0]:
        pytest.skip("build/units.json missing or old: run `uv run tools/symbols.py`")
    tgt = compare.Target(wbre_config.require_target(wbre_config.load()), UNITS)
    units = {int(u["addr"], 16): u for u in json.loads(UNITS.read_text())["functions"]}
    return tgt, units


@pytest.fixture
def scratch():
    d = ROOT / "build" / "test_gate"  # inside the repo: the toolchain container mounts only the repo
    d.mkdir(parents=True, exist_ok=True)
    return d


def _check(path, text, env):
    path.write_text(text)
    return gate.check_file(path, FLAGS, path.stem, *env)


def test_inline_in_header_matches(env, scratch):
    res = _check(scratch / "inline.h", CLASS % (BODY, BODY), env)
    assert res["ok"], res["error"]
    assert res["funcs"] == [X, Y]


def test_out_of_line_definition_of_weak_function_fails(env, scratch):
    # Out of line in one .cpp, GCC's -fipa-icf folds the two identical bodies, and the
    # binding differs from the original anyway: the gate names the shape to use.
    res = _check(scratch / "outline.cpp", CLASS % (";", ";") + OUT_OF_LINE, env)
    assert not res["ok"]
    assert "ours is global, the original weak" in res["error"]


def test_header_without_functions_is_fine(env, scratch):
    res = _check(scratch / "decls.h", CLASS % (";", ";"), env)
    assert res["ok"] and res["funcs"] == [] and res["error"] == ""


def test_non_inline_function_in_header_fails(env, scratch):
    res = _check(scratch / "bad.h", CLASS % (";", ";") + OUT_OF_LINE, env)
    assert not res["ok"]
    assert "non-inline function defined in a header" in res["error"]


WRONG = " { memcpy(&v, buffer + pos, 4); pos += 4; return *this; }"  # doesn't match


def test_wip_function_is_compiled_but_not_counted(env, scratch):
    text = f"// WBRE_WIP {Y}: reads 4 bytes\n" + CLASS % (BODY, WRONG)
    res = _check(scratch / "wip.h", text, env)
    assert res["ok"], res["error"]
    assert res["funcs"] == [X]
    assert res["wip"] == [Y]


def test_wip_marker_in_an_include_applies(env, scratch):
    (scratch / "wip_inc.h").write_text(f"// WBRE_WIP {Y}: reads 4 bytes\n")
    res = _check(scratch / "wip_user.h", '#include "wip_inc.h"\n' + CLASS % (BODY, WRONG), env)
    assert res["ok"], res["error"]
    assert res["wip"] == [Y]


def test_matching_wip_function_fails(env, scratch):
    res = _check(scratch / "wip_done.h", f"// WBRE_WIP {Y}: x\n" + CLASS % (BODY, BODY), env)
    assert not res["ok"]
    assert "remove its WBRE_WIP marker" in res["error"]


def test_wip_marker_for_undefined_function_fails(env, scratch):
    res = _check(scratch / "wip_stale.h", "// WBRE_WIP _Z5nowayv: x\n" + CLASS % (BODY, BODY), env)
    assert not res["ok"]
    assert "doesn't define" in res["error"]


def test_cpp_with_only_wip_functions_fails(env, scratch):
    text = f"// WBRE_WIP {X}: x\n// WBRE_WIP {Y}: x\n" + CLASS % (";", ";")
    text += OUT_OF_LINE.replace(BODY, WRONG)
    res = _check(scratch / "wip_only.cpp", text, env)
    assert not res["ok"]


# Equivalent to BODY (reads 8 bytes, advances pos by 8) but different machine bytes (byte-by-byte copy).
EQUIV_BODY = (
    " { unsigned char *d = reinterpret_cast<unsigned char *>(&v); "
    "for (int i = 0; i < 8; ++i) d[i] = static_cast<unsigned char>(buffer[pos + i]); "
    "pos += 8; return *this; }"
)


def test_equiv_function_passes_and_is_counted(env, scratch):
    text = f"// WBRE_EQUIV {Y}: byte-loop copy\n" + CLASS % (BODY, EQUIV_BODY)
    res = _check(scratch / "equiv_ok.h", text, env)
    assert res["ok"], res["error"]
    assert res["funcs"] == [X]
    assert res["equiv"] == [Y]


def test_equiv_function_with_bug_fails(env, scratch):
    text = f"// WBRE_EQUIV {Y}: reads only 4 bytes\n" + CLASS % (BODY, WRONG)
    res = _check(scratch / "equiv_bad.h", text, env)
    assert not res["ok"]
    assert "DIFF" in res["error"]


def test_matching_equiv_function_fails(env, scratch):
    res = _check(scratch / "equiv_done.h", f"// WBRE_EQUIV {Y}: x\n" + CLASS % (BODY, BODY), env)
    assert not res["ok"]
    assert "remove its WBRE_EQUIV marker" in res["error"]


def test_equiv_marker_for_undefined_function_fails(env, scratch):
    res = _check(scratch / "equiv_stale.h", "// WBRE_EQUIV _Z5nowayv: x\n" + CLASS % (BODY, BODY), env)
    assert not res["ok"]
    assert "doesn't define" in res["error"]


def test_equiv_allowlist_rejects_new_marker(env, scratch):
    src = scratch / "equiv_blocked.h"
    src.write_text(f"// WBRE_EQUIV {Y}: byte-loop copy\n" + CLASS % (BODY, EQUIV_BODY))
    res = gate.check_file(src, FLAGS, src.stem, *env, equiv_allowlist=set())
    assert not res["ok"]
    assert "prohibited" in res["error"]


def test_equiv_allowlist_grandfathers_without_fuzzing(env, scratch):
    src = scratch / "equiv_gf.h"
    src.write_text(f"// WBRE_EQUIV {Y}: grandfathered\n" + CLASS % (BODY, WRONG))
    res = gate.check_file(
        src,
        FLAGS,
        src.stem,
        *env,
        equiv_allowlist={Y},
        check_equiv_grandfathered=False,
    )
    assert res["ok"], res["error"]
    assert res["equiv"] == [Y]
    assert any("grandfathered" in line for line in res["lines"])
