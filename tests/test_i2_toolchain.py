"""I2 checks: the containerised compiler is the one that built the binary.

Needs docker and the image from `tools/compilers.sh build`; skips otherwise.
"""

import os
import shutil
import subprocess

import pytest
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection

import wbre_config

BIN = wbre_config.ROOT / "tools" / "bin"
IMAGE = os.environ.get("WBRE_TOOLCHAIN_IMAGE", "wbre-gcc54")


def _image_present() -> bool:
    if not shutil.which("docker"):
        return False
    r = subprocess.run(["docker", "image", "inspect", IMAGE], check=False, capture_output=True)
    return r.returncode == 0


pytestmark = pytest.mark.skipif(not _image_present(), reason="run `tools/compilers.sh build` first")


def _comment(path) -> list[str]:
    with open(path, "rb") as f:
        sec = ELFFile(f).get_section_by_name(".comment")
        assert sec is not None
        return [s.decode() for s in sec.data().split(b"\0") if s]


def _compile(tmp_path, tool: str, name: str, src: str, *flags: str):
    (tmp_path / name).write_text(src)
    subprocess.run([str(BIN / tool), *flags, "-c", name, "-o", "out.o"], cwd=tmp_path, check=True)
    return tmp_path / "out.o"


def test_comment_matches_binary(tmp_path):
    binary = wbre_config.require_target(wbre_config.load())
    want = [c for c in _comment(binary) if "5.4.0" in c]
    assert want, "binary has no GCC 5.4.0 .comment"
    obj = _compile(tmp_path, "wbre-gcc", "t.c", "int f(int x) { return x + 1; }\n")
    assert _comment(obj) == want


def test_output_owned_by_user(tmp_path):
    obj = _compile(tmp_path, "wbre-gcc", "t.c", "int f(void) { return 0; }\n")
    assert obj.stat().st_uid == os.getuid()


@pytest.mark.parametrize(("abi", "expect_cxx11"), [("1", True), ("0", False)])
def test_cxx11_abi_switch(tmp_path, abi, expect_cxx11):
    src = "#include <string>\nstd::string g(const std::string& s) { return s + 'x'; }\n"
    obj = _compile(tmp_path, "wbre-g++", "t.cpp", src, "-O2", f"-D_GLIBCXX_USE_CXX11_ABI={abi}")
    with open(obj, "rb") as f:
        syms = ELFFile(f).get_section_by_name(".symtab")
        assert isinstance(syms, SymbolTableSection)
        names = [s.name for s in syms.iter_symbols()]
    assert any("cxx11" in n for n in names) == expect_cxx11
