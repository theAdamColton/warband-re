"""Fast Unicorn-based behavioral equivalence checker (WBRE_EQUIV).

Compares a compiled function in a match-build .o against the original bytes in
mb_warband_linux by executing both side-by-side in isolated Unicorn x86_64
sandboxes across harvested constants, boundary/aliased inputs, and deterministic
fuzzed states.

- Zero per-instruction Python hooks: external calls trap via unmapped-fetch /
  int3, unmapped pointer dereferences lazily map deterministic shared pages,
  and dirty non-stack pages are diffed at C speed (`bytes == bytes`).
- Tolerates valid compiler differences: register allocation, spill slots,
  instruction scheduling, branch polarity / basic-block order, cmov vs branch,
  switch lowering, tail-call vs call+ret, and small inlined helpers.
- Catches semantic bugs: wrong operators/constants, wrong struct offsets,
  dropped/reordered writes, swapped/wrong call arguments, wrong vtable slots,
  and stubbed/missing bodies.

Usage:
  uv run tools/equiv.py OBJ SYMBOL [--target EXE] [--runs 64] [--json]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import re
import secrets
import shutil
import sqlite3
import struct
import subprocess
import sys
import threading
import time
from collections import deque
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, ClassVar, Self

from capstone import CS_ARCH_X86, CS_MODE_64, Cs
from unicorn import (
    UC_ARCH_X86,
    UC_HOOK_BLOCK,
    UC_HOOK_INTR,
    UC_HOOK_MEM_FETCH_PROT,
    UC_HOOK_MEM_FETCH_UNMAPPED,
    UC_HOOK_MEM_READ,
    UC_HOOK_MEM_READ_UNMAPPED,
    UC_HOOK_MEM_WRITE,
    UC_HOOK_MEM_WRITE_UNMAPPED,
    UC_MEM_FETCH_UNMAPPED,
    UC_MEM_WRITE_UNMAPPED,
    UC_MODE_64,
    UC_PROT_ALL,
    UC_PROT_EXEC,
    UC_PROT_READ,
    UC_PROT_WRITE,
)
from unicorn.unicorn import Uc, UcError
from unicorn.x86_const import (
    UC_X86_REG_FS_BASE,
    UC_X86_REG_R8,
    UC_X86_REG_R9,
    UC_X86_REG_R10,
    UC_X86_REG_R11,
    UC_X86_REG_R12,
    UC_X86_REG_R13,
    UC_X86_REG_R14,
    UC_X86_REG_R15,
    UC_X86_REG_RAX,
    UC_X86_REG_RBP,
    UC_X86_REG_RBX,
    UC_X86_REG_RCX,
    UC_X86_REG_RDI,
    UC_X86_REG_RDX,
    UC_X86_REG_RIP,
    UC_X86_REG_RSI,
    UC_X86_REG_RSP,
    UC_X86_REG_XMM0,
    UC_X86_REG_XMM1,
    UC_X86_REG_XMM2,
    UC_X86_REG_XMM3,
    UC_X86_REG_XMM4,
    UC_X86_REG_XMM5,
    UC_X86_REG_XMM6,
    UC_X86_REG_XMM7,
    UC_X86_REG_XMM8,
    UC_X86_REG_XMM9,
    UC_X86_REG_XMM10,
    UC_X86_REG_XMM11,
    UC_X86_REG_XMM12,
    UC_X86_REG_XMM13,
    UC_X86_REG_XMM14,
    UC_X86_REG_XMM15,
)

_TOOLS_DIR = str(Path(__file__).resolve().parent)
if _TOOLS_DIR not in sys.path:
    sys.path.insert(0, _TOOLS_DIR)

import build_wbre
import compare
import lint_src
import op_slice
import wbre_config

SEEDS_FILE = wbre_config.ROOT / "config" / "equiv_seeds.json"

CS = Cs(CS_ARCH_X86, CS_MODE_64)
PAGE = 0x1000
PAGE_MASK = ~(PAGE - 1)

# Fixed virtual address regions (chosen so mb_warband_linux < 0x0500_0000 and
# ours @ 0x7953_0000 stay within signed 32-bit PC-relative distance < 2GB,
# while placing ours code/data and FS outside [OBS_LO, OBS_HI] at non-round
# addresses that unaligned "small"/"float" synthetic reads cannot assemble).
ARG_HEAP_BASE = 0x3000_0000  # arg i at ARG_HEAP_BASE + i * 0x10_0000
ARG_HEAP_STRIDE = 0x0010_0000
SYNTH_PTR_BASE = 0x4000_0000
VEC_HEAP_BASE = 0x5800_0000  # deterministic bump allocator for modeled std::vector::_M_emplace_back_aux
VEC_HEAP_LIMIT = VEC_HEAP_BASE + 16 * PAGE
VTABLE_BASE = 0x6000_0000  # synthetic vtables (64 slots each, stride 0x1000)
VSLOT_BASE = 0x6800_0000  # synthetic vtable method targets (unmapped -> call trap)
VSLOT_END = 0x7000_0000
STACK_BASE = 0x7000_0000  # private stack (OUTSIDE [OBS_LO, OBS_HI]!)
STACK_SIZE = 0x0004_0000  # 256 KB stack
STACK_TOP = STACK_BASE + STACK_SIZE
OURS_CODE_BASE = 0x7953_0000  # ours .text (OUTSIDE [OBS_LO, OBS_HI], non-round)
OURS_DATA_BASE = 0x7B53_0000  # ours .rodata/.data/.bss (OUTSIDE [OBS_LO, OBS_HI], non-round)
FS_BASE = 0x7D53_0000  # private TLS/stack-canary page (OUTSIDE [OBS_LO, OBS_HI])
RET_ADDR = 0x7FFF_0000  # unmapped return sentinel
STACK_ARG_SLOTS = 16  # stack-argument slots reserved above the entry return address
STUB_CANARY = 0x5A5A_CAFE_BABE_0000

GPR_ARGS = [UC_X86_REG_RDI, UC_X86_REG_RSI, UC_X86_REG_RDX, UC_X86_REG_RCX, UC_X86_REG_R8, UC_X86_REG_R9]
XMM_ARGS = [
    UC_X86_REG_XMM0,
    UC_X86_REG_XMM1,
    UC_X86_REG_XMM2,
    UC_X86_REG_XMM3,
    UC_X86_REG_XMM4,
    UC_X86_REG_XMM5,
    UC_X86_REG_XMM6,
    UC_X86_REG_XMM7,
]
CALLEE_SAVED = [
    UC_X86_REG_RBX,
    UC_X86_REG_RBP,
    UC_X86_REG_R12,
    UC_X86_REG_R13,
    UC_X86_REG_R14,
    UC_X86_REG_R15,
]
SCRATCH_GPRS = [UC_X86_REG_RAX, UC_X86_REG_R10, UC_X86_REG_R11]
SCRATCH_XMMS = [
    UC_X86_REG_XMM8,
    UC_X86_REG_XMM9,
    UC_X86_REG_XMM10,
    UC_X86_REG_XMM11,
    UC_X86_REG_XMM12,
    UC_X86_REG_XMM13,
    UC_X86_REG_XMM14,
    UC_X86_REG_XMM15,
]
CALLER_SAVED_GPRS = [*GPR_ARGS, UC_X86_REG_R10, UC_X86_REG_R11]
CALLER_SAVED_XMMS = [*XMM_ARGS[1:], *SCRATCH_XMMS]

# Memory range where writes are considered observable side effects (exe data/bss + heap)
OBS_LO = 0x0140_0000
OBS_HI = 0x6000_0000

MAX_STEPS_PER_RUN = 15_000
MAX_INLINE_HELPER_SIZE = 768
MAX_CALLS_PER_RUN = 256
MAX_PAGES_PER_RUN = 64
DEFAULT_RUNS = 96
DEFAULT_BUDGET_MS = 280.0  # hard wall-clock budget per function (keeps every check well under 500ms)

# Target callees' pointer args that are write-only, proven from the target's own code: the
# callee stores the whole pointee before any read, so what the caller left there (often a stale
# value GCC put in a slot it reused) is not an input. Tuple indices count `this` as 0. Curated
# here, never from src/, and each entry cites the evidence.
WRITE_ONLY_ARGS: dict[str, frozenset[int]] = {
    # Item& horse item (param_16): first touches at +984/+1030 of the pseudo-C store item_id and
    # modifier; no load of it precedes them on any path
    "_ZN7Mission13add_agent_auxERK15rglMatrix_frameiiiiiRKiiS4_iiiPiiiR4ItemRKS6_i": frozenset({16}),
}

NULL_FREE_FUNCS = frozenset({"_ZdlPv", "_ZdaPv", "_ZdlPvm", "_ZdaPvm", "free"})

NORETURN_FUNCS = frozenset(
    {
        "__assert_fail",
        "__stack_chk_fail",
        "abort",
        "exit",
        "_exit",
        "_Exit",
        "__cxa_throw",
        "__cxa_rethrow",
        "_Unwind_Resume",
        "_ZSt20__throw_length_errorPKc",
        "_ZSt17__throw_bad_allocv",
        "_ZSt20__throw_out_of_rangePKc",
        "_ZSt24__throw_out_of_range_fmtPKcz",
    }
)


# ----------------------------------------------------------- signature parsing
@dataclass(frozen=True)
class ArgSpec:
    kind: str  # "ptr" | "i8" | "i16" | "i32" | "i64" | "f32" | "f64"
    reg: int  # Unicorn register id, or stack_slot(k) for the k-th 8-byte stack argument
    is_cstr: bool = False
    is_ref_scalar: int = 0  # byte size if const T& / T& scalar
    obj: tuple[
        tuple[int, int], ...
    ] = ()  # (offset, len) ranges of a known `const T&` object compared by content
    plain: bool = False  # points at a scalar / math type / string: no vtable pointer at offset 0
    # Non-const T& / T* of a scalar or math type: (offset, struct format) fields a callee stub stores
    # through, so a caller reading results back sees distinct values instead of its own stack fill
    out: tuple[tuple[int, str], ...] = ()
    # Non-const pointee (T& / T*, not char*): the callee may write it, so stale stack bytes a stub
    # stored there earlier are not part of the call's input (see _read_norm_ptr)
    mut: bool = False


class StaleBytes(bytes):
    """Stack bytes of a non-const pointee where `wild` marks positions still holding what a callee
    stub stored there: what the caller left in a slot it reuses for an output differs between
    compilers' slot layouts, so those positions match anything."""

    wild: frozenset[int]

    def __new__(cls, data: bytes, wild: frozenset[int]) -> Self:
        obj = super().__new__(cls, data)
        obj.wild = wild
        return obj

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, bytes) or len(other) != len(self):
            return False
        ow = other.wild if isinstance(other, StaleBytes) else frozenset()
        skip = self.wild | ow
        return all(a == b for i, (a, b) in enumerate(zip(self, other, strict=True)) if i not in skip)

    def __ne__(self, other: object) -> bool:
        return not self.__eq__(other)

    __hash__ = bytes.__hash__

    def __repr__(self) -> str:
        return "".join("??" if i in self.wild else f"{b:02x}" for i, b in enumerate(self))


def stack_slot(k: int) -> int:
    """Pseudo register id for the k-th stack-passed argument (at [rsp+8+8k] on entry)."""
    return -1 - k


def is_stack_slot(reg: int) -> bool:
    return reg < 0


# Engine math types: meaningful byte ranges (the w lane of rglVec3 rows is padding, often uninitialized).
OBJ_RANGES: dict[str, tuple[tuple[int, int], ...]] = {
    "rglVec2": ((0, 8),),
    "rglVec3": ((0, 12),),
    "rglTrueVec3": ((0, 12),),
    "rglQuat": ((0, 16),),
    "rglMat3": ((0, 12), (16, 12), (32, 12)),
    "rglMatrix_frame": ((0, 12), (16, 12), (32, 12), (48, 12)),
}
# By-value classes passed in SSE registers: per eightbyte, the kind compared.
BYVAL_SSE: dict[str, tuple[str, ...]] = {
    "rglVec2": ("f64",),
    "rglVec3": ("f64", "f32"),
    "rglTrueVec3": ("f64", "f32"),
    "rglQuat": ("f64", "f64"),
}
PRINTF_LIKE = frozenset(
    {
        "printf",
        "sprintf",
        "snprintf",
        "fprintf",
        "vsnprintf",
        "__printf_chk",
        "__sprintf_chk",
        "__snprintf_chk",
        "__fprintf_chk",
        "sscanf",
        "__isoc99_sscanf",
        "fscanf",
        "__isoc99_fscanf",
        "rgl_snprintf",
        "rgl_sprintf",
    }
)
_FMT_RE = re.compile(rb"%([-+ #0']*)(\*|\d+)?(?:\.(\*|\d+))?(hh|h|ll|l|z|j|t|L|q)?([diouxXcspfFeEgGaAn%])")


def _split_top_level(s: str) -> list[str]:
    parts: list[str] = []
    depth = 0
    cur: list[str] = []
    for ch in s:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth = max(0, depth - 1)
        elif ch == "," and depth == 0:
            p = "".join(cur).strip()
            if p:
                parts.append(p)
            cur = []
            continue
        cur.append(ch)
    p = "".join(cur).strip()
    if p:
        parts.append(p)
    return parts


# Common C / libc PLT signatures (not C++-mangled in symbols.db)
C_LIBC_SIGS: dict[str, list[tuple[str, bool]]] = {
    "free": [("ptr", False)],
    "malloc": [("i64", False)],
    "calloc": [("i64", False), ("i64", False)],
    "realloc": [("ptr", False), ("i64", False)],
    "strlen": [("ptr", True)],
    "strcmp": [("ptr", True), ("ptr", True)],
    "strncmp": [("ptr", True), ("ptr", True), ("i64", False)],
    "strcpy": [("ptr", False), ("ptr", True)],
    "strncpy": [("ptr", False), ("ptr", True), ("i64", False)],
    "memcpy": [("ptr", False), ("ptr", False), ("i64", False)],
    "memmove": [("ptr", False), ("ptr", False), ("i64", False)],
    "memset": [("ptr", False), ("i32", False), ("i64", False)],
    "memcmp": [("ptr", False), ("ptr", False), ("i64", False)],
    "fwrite": [("ptr", False), ("i64", False), ("i64", False), ("ptr", False)],
    "fread": [("ptr", False), ("i64", False), ("i64", False), ("ptr", False)],
    "fflush": [("ptr", False)],
    "fclose": [("ptr", False)],
    "fopen": [("ptr", True), ("ptr", True)],
    "fputs": [("ptr", True), ("ptr", False)],
    "puts": [("ptr", True)],
    "printf": [("ptr", True)],
    "__printf_chk": [("i32", False), ("ptr", True)],
    "__sprintf_chk": [("ptr", False), ("i32", False), ("i64", False), ("ptr", True)],
    "__snprintf_chk": [("ptr", False), ("i64", False), ("i32", False), ("i64", False), ("ptr", True)],
    "exit": [("i32", False)],
    "_exit": [("i32", False)],
    "abort": [],
    # libm single-precision (XMM args only — must NOT treat dead RDI as an arg)
    "sqrtf": [("f32", False)],
    "sinf": [("f32", False)],
    "cosf": [("f32", False)],
    "tanf": [("f32", False)],
    "asinf": [("f32", False)],
    "acosf": [("f32", False)],
    "atanf": [("f32", False)],
    "expf": [("f32", False)],
    "logf": [("f32", False)],
    "floorf": [("f32", False)],
    "ceilf": [("f32", False)],
    "cbrtf": [("f32", False)],
    "fabsf": [("f32", False)],
    "roundf": [("f32", False)],
    "truncf": [("f32", False)],
    "atan2f": [("f32", False), ("f32", False)],
    "__atan2f_finite": [("f32", False), ("f32", False)],
    "powf": [("f32", False), ("f32", False)],
    "__powf_finite": [("f32", False), ("f32", False)],
    "fmodf": [("f32", False), ("f32", False)],
    "sincosf": [("f32", False), ("ptr", False), ("ptr", False)],
    # libm double-precision
    "sqrt": [("f64", False)],
    "sin": [("f64", False)],
    "cos": [("f64", False)],
    "tan": [("f64", False)],
    "asin": [("f64", False)],
    "acos": [("f64", False)],
    "atan": [("f64", False)],
    "exp": [("f64", False)],
    "log": [("f64", False)],
    "floor": [("f64", False)],
    "ceil": [("f64", False)],
    "fabs": [("f64", False)],
    "atan2": [("f64", False), ("f64", False)],
    "pow": [("f64", False), ("f64", False)],
    "fmod": [("f64", False), ("f64", False)],
    "difftime": [("i64", False), ("i64", False)],
    # additional libc string / stdio / ctype
    "strcasecmp": [("ptr", True), ("ptr", True)],
    "strstr": [("ptr", True), ("ptr", True)],
    "strcat": [("ptr", False), ("ptr", True)],
    "strncat": [("ptr", False), ("ptr", True), ("i64", False)],
    "strtok": [("ptr", True), ("ptr", True)],
    "strchr": [("ptr", True), ("i32", False)],
    "strrchr": [("ptr", True), ("i32", False)],
    "strtod": [("ptr", True), ("ptr", False)],
    "strtol": [("ptr", True), ("ptr", False), ("i32", False)],
    "strtoll": [("ptr", True), ("ptr", False), ("i32", False)],
    "strtoul": [("ptr", True), ("ptr", False), ("i32", False)],
    "strtoull": [("ptr", True), ("ptr", False), ("i32", False)],
    "snprintf": [("ptr", False), ("i64", False), ("ptr", True)],
    "__fprintf_chk": [("ptr", False), ("i32", False), ("ptr", True)],
    "fseek": [("ptr", False), ("i64", False), ("i32", False)],
    "ftell": [("ptr", False)],
    "feof": [("ptr", False)],
    "ferror": [("ptr", False)],
    "fgetc": [("ptr", False)],
    "fputc": [("i32", False), ("ptr", False)],
    "_IO_putc": [("i32", False), ("ptr", False)],
    "fgets": [("ptr", False), ("i32", False), ("ptr", False)],
    "isalnum": [("i32", False)],
    "isalpha": [("i32", False)],
    "isspace": [("i32", False)],
    "isxdigit": [("i32", False)],
    "tolower": [("i32", False)],
    "time": [("ptr", False)],
    "clock": [],
}


# Pointee types that can't be polymorphic: their argument pages get no synthetic vtable pointer, so
# the first field reads the run's data (a `const float &angle` used to read a pointer's low half)
PLAIN_POINTEES = frozenset(
    {
        "bool",
        "char",
        "signed char",
        "unsigned char",
        "short",
        "unsigned short",
        "int",
        "unsigned int",
        "unsigned",
        "long",
        "unsigned long",
        "long long",
        "unsigned long long",
        "float",
        "double",
    }
)

# struct format a callee stub stores through a non-const T& / T* of each scalar type
OUT_FORMATS: dict[str, str] = {
    "bool": "?",
    "char": "b",
    "signed char": "b",
    "unsigned char": "B",
    "short": "h",
    "unsigned short": "H",
    "int": "i",
    "unsigned int": "I",
    "unsigned": "I",
    "long": "q",
    "unsigned long": "Q",
    "long long": "q",
    "unsigned long long": "Q",
    "float": "f",
    "double": "d",
}
_OUT_FLOATS = (0.0, 1.0, -1.0, 0.5, 2.0, -3.0, 10.0, 0.25)
# Small and non-negative: int outputs are mostly indices, and an out-of-range one indexes a caller's
# local array past its end, reading stack whose contents depend on each compiler's frame layout
_OUT_INTS = (0, 1, 2, 3, 4, 5, 6, 7)

# libm functions that return results through pointer args (sin, cos): emulated for real in call traps
LIBM_OUT_PARAMS = frozenset({"sincosf", "sincos"})


def parse_arg_specs(demangled: str | None, symbol: str = "") -> list[ArgSpec] | None:
    """Parse SysV AMD64 argument register assignment from a demangled C++ signature."""
    if not demangled or "(" not in demangled:
        if symbol and symbol in C_LIBC_SIGS:
            specs_c: list[ArgSpec] = []
            gi = xi = si = 0
            for k, is_c in C_LIBC_SIGS[symbol]:
                if k in ("f32", "f64") and xi < len(XMM_ARGS):
                    specs_c.append(ArgSpec(k, XMM_ARGS[xi], is_cstr=is_c))
                    xi += 1
                elif k not in ("f32", "f64") and gi < len(GPR_ARGS):
                    specs_c.append(ArgSpec(k, GPR_ARGS[gi], is_cstr=is_c))
                    gi += 1
                else:
                    specs_c.append(ArgSpec(k, stack_slot(si), is_cstr=is_c))
                    si += 1
            return specs_c
        return None
    # Strip trailing qualifiers like "const", "const volatile"
    m = re.match(r"^(.*)\((.*)\)\s*(?:const)?\s*$", demangled.strip())
    if not m:
        return None
    head, params_str = m.group(1).strip(), m.group(2).strip()
    # Member functions have :: in the name (excluding std:: free funcs/namespaces we detect via heuristic)
    # In Itanium mangling, nested names starting with _ZN... where class methods take `this` unless static.
    # For our codebase, `_ZN<class>...` without `static` almost always takes `this`; we treat
    # non-operator namespace functions cautiously.
    is_member = "::" in head and not head.startswith(("std::", "__gnu_cxx::", "nv_dds::"))
    # Handle C++ constructors/destructors and class methods in nv_dds::C* too
    if head.startswith("nv_dds::") and head.count("::") >= 2:
        is_member = True

    specs: list[ArgSpec] = []
    gi = 0
    xi = 0
    si = 0  # next stack slot: arguments past the 6 GPRs / 8 XMMs go on the stack, in order

    def gpr() -> int:
        nonlocal gi, si
        if gi < len(GPR_ARGS):
            gi += 1
            return GPR_ARGS[gi - 1]
        si += 1
        return stack_slot(si - 1)

    def xmm() -> int:
        nonlocal xi, si
        if xi < len(XMM_ARGS):
            xi += 1
            return XMM_ARGS[xi - 1]
        si += 1
        return stack_slot(si - 1)

    if is_member:
        # A non-const method may write *this: stale stub bytes in it are not an input (see mut)
        const_method = re.search(r"\)\s*const\s*$", demangled.strip()) is not None
        specs.append(ArgSpec("ptr", gpr(), mut=not const_method))

    if params_str and params_str != "void":
        for p in _split_top_level(params_str):
            if p == "...":
                break
            is_const = bool(re.search(r"\bconst\b", p))
            norm = re.sub(r"\bconst\b|\bvolatile\b|\brestrict\b", "", p).strip()
            norm = re.sub(r"\s+", " ", norm)
            if norm.endswith(("*", "&")):
                is_cstr = norm in ("char *", "char*")
                ref_sz = 0
                obj: tuple[tuple[int, int], ...] = ()
                base = norm[:-1].strip()
                if norm.endswith("&"):
                    if base in ("bool", "char", "unsigned char", "signed char"):
                        ref_sz = 1
                    elif base in ("short", "unsigned short"):
                        ref_sz = 2
                    elif base in ("int", "unsigned int", "float"):
                        ref_sz = 4
                    elif base in ("long", "unsigned long", "long long", "unsigned long long", "double"):
                        ref_sz = 8
                # A const object (by ref or pointer) must be fully initialized at the call: compare it
                if is_const and base in OBJ_RANGES:
                    obj = OBJ_RANGES[base]
                plain = is_cstr or base in PLAIN_POINTEES or base in OBJ_RANGES
                out: tuple[tuple[int, str], ...] = ()
                if not is_const and not (
                    norm.endswith("*") and base in ("char", "unsigned char", "signed char")
                ):
                    if base in OUT_FORMATS:
                        out = ((0, OUT_FORMATS[base]),)
                    elif base in OBJ_RANGES:
                        out = tuple((o + k, "f") for o, n in OBJ_RANGES[base] for k in range(0, n, 4))
                    elif base.endswith("*"):
                        out = ((0, "P"),)  # T** / T*&: the callee hands back a pointer
                mut = not is_const and not is_cstr
                specs.append(
                    ArgSpec(
                        "ptr",
                        gpr(),
                        is_cstr=is_cstr,
                        is_ref_scalar=ref_sz,
                        obj=obj,
                        plain=plain,
                        out=out,
                        mut=mut,
                    )
                )
            elif norm == "float":
                specs.append(ArgSpec("f32", xmm()))
            elif norm == "double":
                specs.append(ArgSpec("f64", xmm()))
            elif norm in BYVAL_SSE:
                lanes = BYVAL_SSE[norm]
                if xi + len(lanes) <= len(XMM_ARGS):
                    for k in lanes:
                        specs.append(ArgSpec(k, xmm()))
                else:  # no room in XMMs: the whole object goes on the stack
                    for k in lanes:
                        si += 1
                        specs.append(ArgSpec(k, stack_slot(si - 1)))
            elif norm in ("bool", "char", "unsigned char", "signed char"):
                specs.append(ArgSpec("i8", gpr()))
            elif norm in ("short", "unsigned short"):
                specs.append(ArgSpec("i16", gpr()))
            elif norm in ("long", "unsigned long", "long long", "unsigned long long"):
                specs.append(ArgSpec("i64", gpr()))
            elif norm in ("int", "unsigned int") or norm.startswith("_D3D") or "::" not in norm:
                # Plain ints, enums, small 32-bit values
                specs.append(ArgSpec("i32", gpr()))
            else:
                # Unknown by-value struct: conservatively assume the next GPR
                specs.append(ArgSpec("i64", gpr()))
    return specs


_REG_FAMILY: dict[str, set[str]] = {
    r32: {r64, r32, r16, r8, *extra}
    for r64, r32, r16, r8, *extra in (
        ("rax", "eax", "ax", "al", "ah"),
        ("rbx", "ebx", "bx", "bl", "bh"),
        ("rcx", "ecx", "cx", "cl", "ch"),
        ("rdx", "edx", "dx", "dl", "dh"),
        ("rsi", "esi", "si", "sil"),
        ("rdi", "edi", "di", "dil"),
        ("rbp", "ebp", "bp", "bpl"),
        *((f"r{n}", f"r{n}d", f"r{n}w", f"r{n}b") for n in range(8, 16)),
    )
}


_CALLEE_SAVED32 = frozenset(("ebx", "ebp", "r12d", "r13d", "r14d", "r15d"))


def infer_return_kind(
    symbol: str,
    target_code: bytes,
    ours_code: bytes,
    ghidra_rtype: str | None = None,
    scans: dict[str, set[str]] | None = None,
) -> tuple[str, bool]:
    """Infer (return_kind, ours_writes_i8) from code + symbol.

    In x86-64 SysV ABI, writing `eax` zero-extends into `rax` and is valid for
    i8/i16/i32/i64 (e.g. `xor eax, eax` for `return false`), whereas writing
    only `al` (`setcc al`) leaves bits 8..31 undefined and is ONLY emitted when
    the ABI return type is 8-bit (`bool`/`char`).
    """
    # Constructors and destructors always return void on x86_64 System V ABI
    if re.search(r"[CD][012]E", symbol):
        return "void", False

    rax_names = ("rax", "eax", "ax", "al", "ah")
    r32_to_r8 = {
        "eax": "al",
        "ebx": "bl",
        "ecx": "cl",
        "edx": "dl",
        "esi": "sil",
        "edi": "dil",
        "ebp": "bpl",
        "r8d": "r8b",
        "r9d": "r9b",
        "r10d": "r10b",
        "r11d": "r11b",
        "r12d": "r12b",
        "r13d": "r13b",
        "r14d": "r14b",
        "r15d": "r15b",
    }

    def _scan(code: bytes) -> set[str]:
        kinds: set[str] = set()
        # `repz ret` (GCC's AMD branch-target padding) is a plain ret
        insns = [
            (a, n, "ret" if m in ("repz ret", "rep ret") else m, o) for a, n, m, o in CS.disasm_lite(code, 0)
        ]
        at_idx = {a: k for k, (a, _n, _m, _o) in enumerate(insns)}
        # Jump sources per target index, so the backward walk can enter a shared epilogue from each branch
        jumps_to: dict[int, list[int]] = {}
        for k, (_a, _n, m, o) in enumerate(insns):
            if m.startswith("j"):
                try:
                    t = int(o, 16)
                except ValueError:
                    continue
                if t in at_idx:
                    jumps_to.setdefault(at_idx[t], []).append(k)

        # Stack-protector epilogue (`mov r,[rsp+x]; xor r,fs:[0x28]; jne fail`) writes a scratch register
        # that is not a return value: treat those instructions as no-ops.
        canary: set[int] = set()
        for k, (_a, _n, m, o) in enumerate(insns):
            if m == "mov" and "fs:" in o and "0x28" in o:
                # Prologue `mov rax, fs:[0x28]; mov [rsp+x], rax; xor eax, eax`: the scrub is not a return
                r = o.split(",", 1)[0].strip()
                canary.add(k)
                for k2 in range(k + 1, min(len(insns), k + 6)):
                    m2, o2 = insns[k2][2], insns[k2][3]
                    ops2 = [x.strip() for x in o2.split(",")]
                    if (
                        m2 == "xor"
                        and len(ops2) == 2
                        and ops2[0] == ops2[1]
                        and r in _REG_FAMILY.get(ops2[0], ())
                    ):
                        canary.add(k2)
                        break
                    if m2.startswith(("j", "call", "ret")):
                        break
            if m in ("xor", "sub", "cmp") and "fs:" in o and "0x28" in o:
                canary.add(k)
                r = o.split(",", 1)[0].strip()
                for k2 in range(k - 1, max(-1, k - 4), -1):
                    m2, o2 = insns[k2][2], insns[k2][3]
                    if m2 == "mov" and o2.split(",", 1)[0].strip() == r:
                        canary.add(k2)
                        break

        def _preds(j: int) -> list[int]:
            out = list(jumps_to.get(j, ()))
            if j > 0 and insns[j - 1][2] not in ("jmp", "ret", "ud2"):
                out.append(j - 1)
            return out

        def _setcc_feeds(j: int, r32: str) -> bool:
            """True if on some path into insn j the last write of r32 is a byte write of <r8> (GCC's bool idiom
            `setcc dl; ...; mov eax, edx`, where other paths may load 0/1 or merge from a branch)."""
            fam = _REG_FAMILY.get(r32, {r32})
            r8 = r32_to_r8[r32]
            todo = [(p, 0) for p in _preds(j)]
            seen_k: set[int] = set()
            while todo:
                k, d = todo.pop()
                if d > 64 or k in seen_k:
                    continue
                seen_k.add(k)
                _, _, km, ko = insns[k]
                if km == "ret" or km == "call" and r32 not in _CALLEE_SAVED32:
                    continue  # a call clobbers caller-saved registers; callee-saved ones survive it
                kdst = ko.split(",", 1)[0].strip() if ko else ""
                if kdst == r8 and not km.startswith(("cmp", "test")):
                    return True  # `setcc dl`, or `and dl, al` combining two bools: a byte value
                ksrc = ko.split(",", 1)[1].strip() if "," in ko else ""
                # movzx of the byte, or a logical combine (`or edx, eax` of two setcc bytes) keeps it a bool
                passthru = (km == "movzx" and ksrc == r8) or km in ("or", "and", "xor") and ksrc not in fam
                if kdst in fam and not passthru and not km.startswith(("j", "cmp", "test", "push")):
                    continue  # another write of the register ends this path
                todo.extend((p, d + 1) for p in _preds(k))
            return False

        for i, (_a, _n, mnem, _ops) in enumerate(insns):
            if mnem != "ret":
                continue
            # Walk back over every path into this ret (bounded); each path ends at the first write of
            # rax/xmm0 that is not read later. Conditional branches (canary check, early-outs) are crossed.
            # `found`: this path's rax/xmm0 return write is known; keep walking only to see whether xmm1
            # (second SSE eightbyte, e.g. rglVec3.z) is written earlier and still live at the ret.
            stack: list[tuple[int, bool, bool, bool, bool, int]] = [
                (p, False, False, False, False, 0) for p in _preds(i)
            ]
            seen: set[tuple[int, bool, bool, bool, bool]] = set()
            while stack:
                j, rax_read, xmm0_read, xmm1_read, found, depth = stack.pop()
                if depth > 48 or (j, rax_read, xmm0_read, xmm1_read, found) in seen:
                    continue
                seen.add((j, rax_read, xmm0_read, xmm1_read, found))
                _, _, m, o = insns[j]
                if m.startswith(("call", "ret")):
                    continue
                if m.startswith("j") or j in canary or m == "nop":
                    stack.extend((p, rax_read, xmm0_read, xmm1_read, found, depth + 1) for p in _preds(j))
                    continue
                parts = [p.strip() for p in o.split(",")] if o else []
                dst = parts[0] if parts else ""
                srcs = parts[1:] if len(parts) > 1 else []
                # Memory operand in dst (e.g. `mov [rax+8], edx`) READS the base register!
                dst_is_mem = "[" in dst
                # cmp/test/push/bt only read their first operand; a memory dst reads its base register
                dst_read = (
                    dst_is_mem or m in ("cmp", "test", "push", "bt") or m.startswith(("ucomis", "comis"))
                )
                read_text = " ".join(srcs) + (" " + dst if dst_read else "")
                done = False
                if found:
                    if xmm1_read:
                        continue
                    if (
                        not dst_is_mem
                        and dst == "xmm1"
                        and m not in ("ucomiss", "comiss", "ucomisd", "comisd")
                    ):
                        kinds.add("xmm1")
                        continue
                    if re.search(r"\bxmm1\b", read_text):
                        continue
                    stack.extend((p, rax_read, xmm0_read, xmm1_read, True, depth + 1) for p in _preds(j))
                    continue
                if not dst_is_mem:
                    if (
                        not xmm1_read
                        and dst == "xmm1"
                        and m not in ("ucomiss", "comiss", "ucomisd", "comisd")
                    ):
                        # xmm1 written and live out: second SSE eightbyte of a returned vector
                        kinds.add("xmm1")
                    if not xmm0_read and dst == "xmm0":
                        if m.startswith(
                            ("movsd", "addsd", "subsd", "mulsd", "divsd", "sqrtsd", "cvtsi2sd", "cvtss2sd")
                        ):
                            kinds.add("f64")
                            done = True
                        elif m.startswith(
                            (
                                "movss",
                                "addss",
                                "subss",
                                "mulss",
                                "divss",
                                "sqrtss",
                                "cvtsi2ss",
                                "cvtsd2ss",
                                "xorps",
                                "pxor",
                                "movaps",
                                "movups",
                                "movd",
                                "movq",
                                "movlps",
                                "unpcklps",
                                "shufps",
                                "insertps",
                            )
                        ):
                            kinds.add("f32")
                            if m in ("movq", "movlps", "unpcklps", "movaps", "movups", "shufps", "insertps"):
                                kinds.add("xmm0_64")
                            done = True
                    if not done and not rax_read and m not in ("cmp", "test"):
                        if dst == "al":
                            kinds.add("i8")
                            done = True
                        elif dst == "ax":
                            kinds.add("i16")
                            done = True
                        elif dst == "eax":
                            done = True
                            # Detect GCC bool idiom: `setcc <r8>; ...; mov eax, <r32>; ret`
                            is_bool = (
                                m == "mov"
                                and bool(srcs)
                                and srcs[0] in r32_to_r8
                                and _setcc_feeds(j, srcs[0])
                            )
                            kinds.add("i8" if is_bool else "i32")
                        elif dst == "rax":
                            kinds.add("i64")
                            done = True
                if done:
                    if not xmm1_read and dst == "xmm0":
                        stack.extend((p, rax_read, xmm0_read, xmm1_read, True, depth + 1) for p in _preds(j))
                    continue
                if any(re.search(rf"\b{r}\b", read_text) for r in rax_names):
                    rax_read = True
                if "xmm0" in read_text:
                    xmm0_read = True
                if "xmm1" in read_text and not re.search(r"xmm1\d", read_text):
                    xmm1_read = True
                stack.extend((p, rax_read, xmm0_read, xmm1_read, False, depth + 1) for p in _preds(j))
        return kinds

    tk = _scan(target_code)
    ok = _scan(ours_code)
    if scans is not None:
        scans["target"], scans["ours"] = tk, ok
    ours_i8 = "i8" in ok
    g = _ghidra_kind(ghidra_rtype)
    if g == "void":
        return "void", ours_i8
    # If target itself writes only `al`/`ax` on any return path, the ABI return width is strictly i8/i16.
    if "i8" in tk:
        return "i8", ours_i8
    if "i16" in tk:
        return "i16", ours_i8
    # Target is ground truth: never downgrade a non-empty target return to void when `ours` disagrees
    # (that would let a broken `bool`/`void` rewrite bypass return-value verification!).
    pool = (tk & ok) or tk or ok
    for k in ("f64", "f32", "i64", "i32", "i16", "i8"):
        if k in pool:
            if k in ("f32", "f64") and (("xmm1" in tk and g not in ("f32", "f64")) or g == "pair"):
                return "xmm01", ours_i8  # vector returned in xmm0:xmm1 (e.g. rglVec3)
            if k == "f32" and ("xmm0_64" in tk or g == "i64"):
                return "f64", ours_i8  # 8-byte SSE return (e.g. rglVec2): compare both lanes
            if k in ("i32", "i64") and g == "pair":
                return "raxrdx", ours_i8
            return k, ours_i8
    # No return path found by the scan (tail calls, unusual epilogues): trust Ghidra's declared type
    if g == "pair":
        return "raxrdx", ours_i8
    if g is not None and g != "void":
        return g, ours_i8
    return "void", ours_i8


def _ghidra_kind(rtype: str | None) -> str | None:
    """Map a Ghidra-declared return type to a return kind ("pair" = 16 bytes in two registers)."""
    if not rtype:
        return None
    t = rtype.strip()
    if t == "void":
        return "void"
    if "[16]" in t:
        return "pair"
    if t.endswith("*"):
        return "i64"
    return {
        "bool": "i8",
        "char": "i8",
        "byte": "i8",
        "uchar": "i8",
        "undefined1": "i8",
        "short": "i16",
        "ushort": "i16",
        "undefined2": "i16",
        "int": "i32",
        "uint": "i32",
        "undefined4": "i32",
        "long": "i64",
        "ulong": "i64",
        "longlong": "i64",
        "ulonglong": "i64",
        "undefined8": "i64",
        "float": "f32",
        "double": "f64",
    }.get(t)


# ----------------------------------------------------------- symbol database
class SymIndex:
    """Lightweight lookup of demangled signatures & sizes from symbols.db / units.json."""

    def __init__(self, tgt: compare.Target, data_dir: Path | None = None):
        self.tgt = tgt
        self.demangled_by_addr: dict[int, str] = {}
        self.demangled_by_sym: dict[str, str] = {}
        self.size_by_addr: dict[int, int] = {}
        self.plt_addrs: set[int] = set()
        self._arg_cache: dict[int, list[ArgSpec] | None] = {}
        self._data_dir = data_dir
        self._ghidra_dir = data_dir / "ghidra" / "export" if data_dir is not None else None
        self._ghidra_files: dict[int, str] | None = None
        self._rtype_cache: dict[int, str | None] = {}

        plt = tgt.img.sections.get(".plt")
        if plt is not None:
            self._plt_lo = plt["sh_addr"]
            self._plt_hi = plt["sh_addr"] + plt["sh_size"]
        else:
            self._plt_lo = self._plt_hi = 0

        if data_dir is not None:
            db = data_dir / "symbols.db"
            if db.exists():
                con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
                for addr, sz, sym, dem in con.execute("SELECT addr, size, symbol, demangled FROM functions"):
                    if sz:
                        self.size_by_addr[addr] = sz
                    if dem:
                        self.demangled_by_addr[addr] = dem
                        if sym:
                            self.demangled_by_sym[sym] = dem
                con.close()

    def size_at(self, addr: int) -> int | None:
        return self.tgt.size_at(addr) or self.size_by_addr.get(addr)

    def is_plt(self, addr: int) -> bool:
        return self._plt_lo <= addr < self._plt_hi

    _RET_FAMILIES: ClassVar[dict[str, re.Pattern[str]]] = {
        "rax": re.compile(r"\b(rax|eax|ax|al)\b"),
        "xmm0": re.compile(r"\bxmm0\b"),
        "xmm1": re.compile(r"\bxmm1\b"),
    }
    _RET_WRITE_ONLY = ("mov", "movzx", "movsx", "movsxd", "lea", "movss", "movsd", "movaps", "movd", "movq")

    def callers_reading_return(
        self, addr: int, limit: int = 64, families: tuple[str, ...] = ("rax", "xmm0"), strict: bool = False
    ) -> list[int]:
        """Call sites of `addr` whose code after the call reads one of the return register `families`
        (rax/eax/al, xmm0, xmm1) before overwriting it: the original's callers consume that value."""
        if self._data_dir is None:
            return []
        db = self._data_dir / "symbols.db"
        if not db.exists():
            return []
        con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
        try:
            sites = [
                r[0]
                for r in con.execute(
                    "SELECT src_insn FROM edges WHERE target_func = ? AND kind = 'call' LIMIT ?",
                    (addr, limit),
                )
            ]
        finally:
            con.close()
        out: list[int] = []
        for site in sites:
            code = self.tgt.img.read(site, 8)
            insns = list(CS.disasm_lite(code, site))
            if not insns or insns[0][2] != "call":
                continue
            live = {f: self._RET_FAMILIES[f] for f in families}
            after = site + insns[0][1]
            if strict:
                if self._strict_reads(after, live):
                    out.append(site)
            elif self._linear_reads(list(CS.disasm_lite(self.tgt.img.read(after, 96), after))[:23], live):
                out.append(site)
        return out

    _STRICT_INSN_BUDGET = 96

    def _strict_reads(self, start: int, live0: dict[str, re.Pattern[str]]) -> bool:
        """Sound variant of the read scan: follows direct jumps and both arms of conditional branches.
        A path that reaches `ret`, an indirect jump, a call while a vector family (an argument register)
        is live, or the instruction budget while anything is still live counts as a read."""
        work = [(start, dict(live0))]
        seen: set[tuple[int, frozenset[str]]] = set()
        budget = self._STRICT_INSN_BUDGET
        while work:
            pc, live = work.pop()
            while live:
                key = (pc, frozenset(live))
                if key in seen:
                    break  # this path state was already explored
                seen.add(key)
                budget -= 1
                if budget < 0:
                    return True
                insn = next(CS.disasm_lite(self.tgt.img.read(pc, 16), pc), None)
                if insn is None:
                    return True
                _a, n, m, o = insn
                nxt = pc + n
                if m == "ret":
                    return True  # handed to our caller
                if m.startswith("ud2") or m == "hlt":
                    break  # path ends without a read
                if m.startswith("j"):
                    try:
                        tgt = int(o, 16)
                    except ValueError:
                        return True  # indirect jump / tail call through memory
                    if m == "jmp":
                        pc = tgt
                    else:
                        work.append((tgt, dict(live)))
                        pc = nxt
                    continue
                if m == "call":
                    if any(f.startswith("xmm") for f in live):
                        return True  # xmm0/xmm1 are argument registers
                    break  # rax is clobbered by the call
                if self._linear_reads([insn], live):
                    return True
                pc = nxt
        return False

    def _linear_reads(self, insns: list[tuple[int, int, str, str]], live: dict[str, re.Pattern[str]]) -> bool:
        """Straight-line scan: True when an instruction reads a still-`live` family. Mutates `live`,
        dropping families an instruction overwrites. Stops (no read) at a call, ret or jmp."""
        for _a, _n, m, o in insns:
            if not live or m in ("call", "ret", "jmp") or m.startswith("ud2"):
                return False
            parts = [x.strip() for x in o.split(",")] if o else []
            dst = parts[0] if parts else ""
            if (
                m == "pop"
                or m in ("xor", "xorps", "pxor", "sub")
                and len(parts) == 2
                and parts[0] == parts[1]
            ):
                srcs = ""  # zeroing idiom: writes without reading
            elif m.startswith("nop"):
                continue  # multi-byte padding `nop [rax+0x0]` names rax without reading it
            elif m.startswith("set") and len(parts) == 1:
                srcs = dst if "[" in dst else ""  # setcc writes its byte operand without reading it
            elif m == "imul" and len(parts) == 3:
                srcs = parts[1]  # `imul dst, src, imm` writes dst without reading it
            elif m in self._RET_WRITE_ONLY and len(parts) >= 2:
                srcs = " ".join(parts[1:]) + (" " + dst if "[" in dst else "")
            else:
                srcs = o  # test/cmp/push/setcc or read-modify-write: every operand is read
            if any(rx.search(srcs) for rx in live.values()):
                return True
            partial = dst in ("ax", "al") or (
                m in ("movss", "movsd") and len(parts) == 2 and "[" not in parts[1]
            )  # merges into the old value: the rest of the return register stays readable
            for f in [f for f, rx in live.items() if rx.fullmatch(dst) and not partial]:
                del live[f]  # overwritten before any read
        return False

    def direct_callees(self, funcs: set[int]) -> set[int]:
        """Functions `funcs` call or tail-call directly (from the symbols.db call graph)."""
        if not funcs or self._data_dir is None or not (self._data_dir / "symbols.db").exists():
            return set()
        con = sqlite3.connect(f"file:{self._data_dir / 'symbols.db'}?mode=ro", uri=True)
        try:
            q = f"SELECT DISTINCT target_func FROM edges WHERE src_func IN ({','.join('?' * len(funcs))})"
            return {r[0] for r in con.execute(q, sorted(funcs)) if r[0] is not None}
        finally:
            con.close()

    _addr_refs: set[int] | None = None

    def _address_refs(self) -> set[int]:
        """Every address the image takes outside a direct call: RIP-relative `lea` targets in code and
        8-byte pointers in data (function pointers, callbacks). Built once per process."""
        if SymIndex._addr_refs is None:
            refs: set[int] = set()
            lea = re.compile(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]", re.DOTALL)
            for sec in self.tgt.img.section_list:
                base, flags = sec["sh_addr"], sec["sh_flags"]
                if not base or sec["sh_type"] != "SHT_PROGBITS" or not flags & 0x2:  # SHF_ALLOC
                    continue
                data = sec.data()
                if flags & 0x4:  # SHF_EXECINSTR
                    for m in lea.finditer(data):
                        end = m.end() + 4
                        refs.add(base + end + int.from_bytes(data[m.end() : end], "little", signed=True))
                else:
                    refs.update(struct.unpack_from(f"<{len(data) // 8}Q", data))
            SymIndex._addr_refs = refs
        return SymIndex._addr_refs

    def return_unused(self, addr: int, families: tuple[str, ...] = ("rax", "xmm0", "xmm1")) -> bool:
        """True when no code can observe `addr`'s return value: it has direct call sites, every one is a
        plain `call` (no tail-call `jmp`) that ignores rax/xmm0/xmm1, it is in no vtable, and its address
        is never taken. Then whatever the original leaves in a return register on its ret paths is dead."""
        if self._data_dir is None or not (self._data_dir / "symbols.db").exists():
            return False
        con = sqlite3.connect(f"file:{self._data_dir / 'symbols.db'}?mode=ro", uri=True)
        try:
            kinds = {
                k for (k,) in con.execute("SELECT DISTINCT kind FROM edges WHERE target_func = ?", (addr,))
            }
            virtual = con.execute(
                "SELECT 1 FROM vtable_slots WHERE target_func = ? LIMIT 1", (addr,)
            ).fetchone()
            n_sites = con.execute("SELECT count(*) FROM edges WHERE target_func = ?", (addr,)).fetchone()[0]
        finally:
            con.close()
        if kinds != {"call"} or virtual or n_sites > 256 or addr in self._address_refs():
            return False
        return not self.callers_reading_return(addr, limit=256, families=families, strict=True)

    def is_variadic(self, addr: int) -> bool:
        dem = self.demangled_by_addr.get(addr)
        if dem and re.search(r"\.\.\.\)\s*(?:const)?\s*$", dem):
            return True
        name = self.tgt.name_at(addr) or ""
        return name.split("@", 1)[0] in PRINTF_LIKE

    def ghidra_return_type(self, addr: int) -> str | None:
        """Return type from the Ghidra export's prototype line (None when unknown)."""
        if addr in self._rtype_cache:
            return self._rtype_cache[addr]
        rtype: str | None = None
        if self._ghidra_dir is not None:
            if self._ghidra_files is None:
                self._ghidra_files = {}
                idx = self._ghidra_dir / "index.tsv"
                if idx.is_file():
                    for line in idx.read_text(errors="replace").splitlines()[1:]:
                        cols = line.split("\t")
                        if len(cols) >= 4:
                            try:
                                self._ghidra_files[int(cols[0], 16)] = cols[3]
                            except ValueError:
                                pass
            rel = self._ghidra_files.get(addr)
            path = self._ghidra_dir / rel if rel else None
            if path is not None and path.is_file():
                lines = path.read_text(errors="replace").splitlines()
                for k, line in enumerate(lines):
                    if (
                        line.startswith("/* ")
                        and line.rstrip().endswith("*/")
                        and not line.startswith(("/* WARNING", "/* decompile"))
                    ):
                        # The prototype may wrap: `undefined8 __thiscall` / `Agent::f(Agent *this, ...)`
                        proto = ""
                        for x in lines[k + 1 : k + 6]:
                            if x.startswith("/* ") or x.strip() == "{":
                                break
                            proto += " " + x.strip()
                            if "(" in x:
                                break
                        pre = proto.split("(", 1)[0]
                        if "<" not in pre:
                            toks = [
                                t
                                for t in pre.split()
                                if t not in ("__thiscall", "__cdecl", "__stdcall", "__fastcall", "static")
                            ]
                            if len(toks) >= 2:
                                rtype = " ".join(toks[:-1])
                        break
        self._rtype_cache[addr] = rtype
        return rtype

    def arg_specs(self, addr: int) -> list[ArgSpec] | None:
        if addr not in self._arg_cache:
            dem = self.demangled_by_addr.get(addr)
            sym = self.tgt.name_at(addr)
            if dem is None and sym and sym.startswith("_Z"):
                try:
                    dem = subprocess.run(
                        ["c++filt", sym], capture_output=True, text=True, check=False
                    ).stdout.strip()
                    if dem == sym:
                        dem = None
                except OSError:
                    dem = None
                if dem:
                    self.demangled_by_addr[addr] = dem
            self._arg_cache[addr] = parse_arg_specs(dem, sym)
        return self._arg_cache[addr]


# ----------------------------------------------------------- .o relocation loader
@dataclass
class LoadedObj:
    entry: int
    code_lo: int
    code_hi: int
    sections: dict[int, tuple[int, bytes, int]]  # shndx -> (vaddr, patched_bytes, perms)
    rodata_ranges: list[tuple[int, int]]
    ext_callees: set[int]
    unresolved: list[str]
    all_code: bytes  # fn's own relocated code bytes (for constant harvesting)


# Stripped file-local globals/helpers in mb_warband_linux whose addresses are known
# from already-MATCHing TUs (e.g. src/game/script.cpp).
_KNOWN_STRIPPED_SYMS: dict[str, tuple[int, bool]] = {
    "script_error_flag": (0x44DF094, False),
    "num_script_errors": (0x44DF098, False),
    "current_operation_no": (0x44DF09C, False),
    "_Z17check_register_noi": (0x1029B40, True),
    "_Z14check_party_noi": (0x1029C20, True),
    "_Z21report_illegal_lvaluev": (0x1029CB0, True),
    "_Z21check_script_param_noiRKi": (0x1029BB0, True),
}


def load_obj_function(fn: compare.ObjFunc, tgt: compare.Target) -> LoadedObj:
    """Lay out fn + any local helpers/data sections it references in OURS_CODE_BASE/OURS_DATA_BASE."""
    obj = fn.obj
    # Track exact executable byte ranges needed (fn + any local functions it reaches)
    # so unrelated functions in the same .text section don't pull in unresolved relocs!
    exec_ranges: dict[int, list[tuple[int, int]]] = {fn.shndx: [(fn.offset, fn.offset + len(fn.code))]}
    needed_data: set[int] = set()
    visited_funcs: set[tuple[int, int]] = {(fn.shndx, fn.offset)}
    func_queue: list[compare.ObjFunc] = [fn]
    # Direct same-section calls to global/weak functions defined in the same TU: patch to target addr
    # so both target and ours trap them identically as external calls instead of executing locally!
    direct_ext_patches: dict[int, list[tuple[int, int, int]]] = {}  # shndx -> [(sec_off, width, target_addr)]

    while func_queue:
        cur = func_queue.pop()
        # Direct same-section branches (e.g. local .part/.isra or static helper without reloc)
        for off, w, _ins, sym_obj in compare._local_branches(cur):
            sym: Any = sym_obj
            s_sh = sym["st_shndx"]
            s_bind = sym["st_info"]["bind"]
            if (
                s_bind in ("STB_GLOBAL", "STB_WEAK")
                and sym.name != fn.name
                and sym.name in tgt.by_name
                and len(tgt.by_name[sym.name]) == 1
            ):
                t_addr = next(iter(tgt.by_name[sym.name]))
                direct_ext_patches.setdefault(cur.shndx, []).append((cur.offset + off, w, t_addr))
                continue
            if isinstance(s_sh, int) and (s_sh, sym["st_value"]) not in visited_funcs:
                sub = obj.func_at(s_sh, sym["st_value"])
                if sub is not None:
                    visited_funcs.add((s_sh, sym["st_value"]))
                    exec_ranges.setdefault(s_sh, []).append((sub.offset, sub.offset + len(sub.code)))
                    func_queue.append(sub)
        # Relocations inside cur's byte range
        lo, hi = cur.offset, cur.offset + len(cur.code)
        for r in obj.relocs.get(cur.shndx, []):
            if not (lo <= r["offset"] < hi):
                continue
            s = r["sym"]
            shndx = s["st_shndx"]
            if not (isinstance(shndx, int) and 0 < shndx < len(obj.secs)):
                continue
            sec = obj.secs[shndx]
            if not (sec["sh_flags"] & 0x2):  # SHF_ALLOC
                continue
            if sec["sh_flags"] & 0x4:  # SHF_EXECINSTR
                # Global/weak same-TU function present in target: will be relocated to target addr below
                if (
                    s["st_info"]["bind"] in ("STB_GLOBAL", "STB_WEAK")
                    and s["st_info"]["type"] == "STT_FUNC"
                    and s.name != fn.name
                    and s.name in tgt.by_name
                    and len(tgt.by_name[s.name]) == 1
                ):
                    continue
                # Local code target (e.g. .text.unlikely clone or static helper)
                s_off = s["st_value"] + (r["addend"] + 4 if r["type"] in compare.PC_RELATIVE else r["addend"])
                if s["st_info"]["type"] == "STT_FUNC":
                    s_off = s["st_value"]
                if (shndx, s_off) not in visited_funcs:
                    sub = obj.func_at(shndx, s_off)
                    if sub is not None:
                        visited_funcs.add((shndx, s_off))
                        exec_ranges.setdefault(shndx, []).append((sub.offset, sub.offset + len(sub.code)))
                        func_queue.append(sub)
            else:
                needed_data.add(shndx)

    # Also transitively include data sections referenced by data sections (e.g. jump tables -> .text, vtables)
    data_queue = list(needed_data)
    while data_queue:
        dsh = data_queue.pop()
        for r in obj.relocs.get(dsh, []):
            s = r["sym"]
            shndx = s["st_shndx"]
            if isinstance(shndx, int) and 0 < shndx < len(obj.secs) and shndx not in needed_data:
                sec = obj.secs[shndx]
                if (sec["sh_flags"] & 0x2) and not (sec["sh_flags"] & 0x4):
                    needed_data.add(shndx)
                    data_queue.append(shndx)

    needed = set(exec_ranges.keys()) | needed_data

    # Assign page-aligned base addresses: exec sections in OURS_CODE_BASE, data/rodata in OURS_DATA_BASE
    sec_base: dict[int, int] = {}
    code_cur = OURS_CODE_BASE
    data_cur = OURS_DATA_BASE
    rodata_ranges: list[tuple[int, int]] = []
    for sh in sorted(needed):
        sec = obj.secs[sh]
        sz = max(PAGE, (sec["sh_size"] + PAGE - 1) & PAGE_MASK)
        if sec["sh_flags"] & 0x4:  # SHF_EXECINSTR
            sec_base[sh] = code_cur
            code_cur += sz
        else:
            sec_base[sh] = data_cur
            if not (sec["sh_flags"] & 0x1):  # not SHF_WRITE -> rodata
                rodata_ranges.append((data_cur, data_cur + sec["sh_size"]))
            data_cur += sz

    entry = sec_base[fn.shndx] + fn.offset
    code_lo = entry
    code_hi = entry + len(fn.code)
    ext_callees: set[int] = set()
    unresolved: list[str] = []
    sections: dict[int, tuple[int, bytes, int]] = {}

    for sh in sorted(needed):
        sec = obj.secs[sh]
        is_exec = bool(sec["sh_flags"] & 0x4)
        is_write = bool(sec["sh_flags"] & 0x1)
        if is_exec:
            # Only copy the needed function ranges; fill everything else with 0xCC (int3)
            sec_bytes = sec.data()
            raw = bytearray(b"\xcc" * sec["sh_size"])
            ranges = exec_ranges[sh]
            for rlo, rhi in ranges:
                raw[rlo:rhi] = sec_bytes[rlo:rhi]
        else:
            raw = bytearray(b"\x00" * sec["sh_size"] if sec["sh_type"] == "SHT_NOBITS" else sec.data())
            ranges = [(0, sec["sh_size"])]
        base = sec_base[sh]

        for r in obj.relocs.get(sh, []):
            off = r["offset"]
            if is_exec and not any(rlo <= off < rhi for rlo, rhi in ranges):
                continue
            typ, sym, add = r["type"], r["sym"], r["addend"]
            s_sh = sym["st_shndx"]
            s_type = sym["st_info"]["type"]
            s_bind = sym["st_info"]["bind"]
            name = sym.name

            # Resolve target address
            target_val: int | None = None
            if name == fn.name and s_sh == fn.shndx:
                target_val = entry
            elif s_type == "STT_SECTION" or (
                s_bind == "STB_LOCAL" and isinstance(s_sh, int) and s_sh in sec_base
            ):
                target_val = sec_base[s_sh] + sym["st_value"]
            elif s_sh != "SHN_UNDEF" and isinstance(s_sh, int) and s_sh in sec_base and s_type == "STT_FUNC":
                # Prefer target addr for other global funcs so calls trap identically on both sides
                addrs = tgt.by_name.get(name)
                if addrs and len(addrs) == 1:
                    target_val = next(iter(addrs))
                    ext_callees.add(target_val)
                else:
                    target_val = sec_base[s_sh] + sym["st_value"]
            else:
                addrs = tgt.by_name.get(name)
                if addrs and len(addrs) == 1:
                    target_val = next(iter(addrs))
                    if s_type == "STT_FUNC" or typ == "R_X86_64_PLT32":
                        ext_callees.add(target_val)
                elif name in _KNOWN_STRIPPED_SYMS:
                    target_val, is_fn = _KNOWN_STRIPPED_SYMS[name]
                    if is_fn:
                        ext_callees.add(target_val)
                elif isinstance(s_sh, int) and s_sh in sec_base:
                    target_val = sec_base[s_sh] + sym["st_value"]
                elif not is_exec:
                    # Unreferenced vtable/data slot in a shared .rodata/.data section: leave 0
                    continue
                else:
                    unresolved.append(name or f"sec#{s_sh}")
                    continue

            loc = base + off
            val = target_val + add
            if typ in ("R_X86_64_PC32", "R_X86_64_PLT32"):
                rel = val - loc
                raw[off : off + 4] = struct.pack("<i", rel)
            elif typ == "R_X86_64_32":
                raw[off : off + 4] = struct.pack("<I", val & 0xFFFFFFFF)
            elif typ == "R_X86_64_32S":
                raw[off : off + 4] = struct.pack("<i", val)
            elif typ == "R_X86_64_64":
                raw[off : off + 8] = struct.pack("<Q", val & 0xFFFFFFFFFFFFFFFF)
            else:
                unresolved.append(f"reloc:{typ}")

        # Apply direct same-section patches to global/weak callees in target
        for p_off, p_w, t_addr in direct_ext_patches.get(sh, ()):
            if p_w == 4:
                rel = t_addr - (base + p_off + 4)
                raw[p_off : p_off + 4] = struct.pack("<i", rel)
                ext_callees.add(t_addr)

        perms = UC_PROT_ALL if is_exec else (UC_PROT_READ | UC_PROT_WRITE if is_write else UC_PROT_READ)
        pad_sz = max(PAGE, (len(raw) + PAGE - 1) & PAGE_MASK)
        padded = bytes(raw) + (b"\xcc" if is_exec else b"\x00") * (pad_sz - len(raw))
        sections[sh] = (base, padded, perms)

    fn_sec_bytes = sections[fn.shndx][1]
    all_code = fn_sec_bytes[fn.offset : fn.offset + len(fn.code)]
    return LoadedObj(entry, code_lo, code_hi, sections, rodata_ranges, ext_callees, unresolved, all_code)


def obj_fingerprint(fn: compare.ObjFunc, tgt: compare.Target, addr: int, size: int) -> str:
    """Content hash of everything Unicorn executes for `fn` (code, relocs, local helpers, data sections)."""
    loaded = load_obj_function(fn, tgt)
    h = hashlib.sha256()
    h.update(fn.name.encode())
    h.update(struct.pack("<QQQQQ", addr, size, loaded.entry, loaded.code_lo, loaded.code_hi))
    h.update(loaded.all_code)
    for base, patched, perms in sorted(loaded.sections.values(), key=lambda x: x[0]):
        h.update(struct.pack("<QIQ", base, perms, len(patched)))
        h.update(patched)
    for lo, hi in sorted(loaded.rodata_ranges):
        h.update(struct.pack("<QQ", lo, hi))
    for ext in sorted(loaded.ext_callees):
        h.update(struct.pack("<Q", ext))
    for u in sorted(loaded.unresolved):
        h.update(b"\0" + u.encode())
    return h.hexdigest()[:32]


# ----------------------------------------------------------- static harvesting
def harvest_constants(
    code: bytes, base: int, tgt: compare.Target
) -> tuple[list[int], list[float], set[int], set[int]]:
    """Scan disassembly for integer/float constants, direct external callees, and basic-block starts."""
    int_consts: set[int] = set()
    float_consts: set[float] = set()
    direct_callees: set[int] = set()
    bb_starts: set[int] = {base}
    end = base + len(code)
    next_is_bb = False

    for a, n, mnem, ops in CS.disasm_lite(code, base):
        if next_is_bb:
            bb_starts.add(a)
            next_is_bb = False
        if mnem.startswith(("j", "ret")):
            next_is_bb = True
            if mnem.startswith("j") and ops[:1].isdigit():
                t = int(ops, 0)
                if base <= t < end:
                    bb_starts.add(t)
                else:
                    direct_callees.add(t)
        elif mnem == "call" and ops[:1].isdigit():
            t = int(ops, 0)
            if not (base <= t < end):
                direct_callees.add(t)

        # Harvest immediates from cmp/sub/test/add/and
        if mnem in ("cmp", "sub", "test", "add", "and", "imul"):
            for tok in re.findall(r"(?<![a-zA-Z0-9_])(-?0x[0-9a-fA-F]+|-?\d+)\b", ops):
                v = int(tok, 0)
                if -0x100000 <= v <= 0x100000:
                    int_consts.add(v)
        # Harvest float constants from rip-relative or absolute loads from .rodata
        if mnem in ("movss", "ucomiss", "comiss", "addss", "subss", "mulss", "divss", "maxss", "minss"):
            m = re.search(r"rip \+ (0x[0-9a-fA-F]+|\d+)", ops)
            if m:
                ea = a + n + int(m.group(1), 0)
                b = tgt.img.read(ea, 4)
                if len(b) == 4:
                    f = struct.unpack("<f", b)[0]
                    if not math.isnan(f) and abs(f) < 1e15:
                        float_consts.add(f)

    return sorted(int_consts), sorted(float_consts), direct_callees, bb_starts


# ----------------------------------------------------------- deterministic memory
def _page_bytes(seed: int, page_addr: int, mode: str, int_pool: list[int], float_pool: list[float]) -> bytes:
    """Generate 4096 deterministic bytes for a synthetic page (fast, C-speed tiling)."""
    if mode == "zero":
        return b"\x00" * PAGE
    if mode == "eq1":
        # Uniform 32-bit 1s across all pages: satisfies both `a == b` cross-field guards and `x == 1`!
        return b"\x01\x00\x00\x00" * (PAGE // 4)
    h0 = hashlib.blake2b(struct.pack("<QQ", seed & 0xFFFFFFFFFFFFFFFF, page_addr), digest_size=64).digest()
    if mode == "small":
        vals = ([0, 1, 2, 3, -1, 4, 0, 1] + int_pool[:8])[:16]
        n = len(vals)
        # Build a 256-byte rotated block (64 ints) and tile 16x -> ~50x faster than 1024-iter Python loop
        blk = struct.pack("<64i", *(vals[(h0[k] + k) % n] for k in range(64)))
        return blk * 16
    if mode == "float":
        vals = ([0.0, 1.0, -1.0, 0.5, 2.0, 10.0, -0.5, 100.0] + float_pool[:8])[:16]
        n = len(vals)
        blk = struct.pack("<64f", *(vals[(h0[k] + k) % n] for k in range(64)))
        return blk * 16
    if mode == "ptr":
        blk = struct.pack(
            "<32Q",
            *(
                SYNTH_PTR_BASE + (((h0[k] + k * 7) & 0x3FF) * 0x2000) + ((k * 0x40) & 0x7F8)
                for k in range(32)
            ),
        )
        return blk * 16
    # Default "rand": high-entropy unique bytes per offset via 64-byte blake2b blocks (still ~0.04ms!)
    # Use 8 unique 64-byte digests (512 bytes, plenty for most structs) tiled 8x, with XOR-varied blocks
    b512 = b"".join(hashlib.blake2b(h0 + bytes((k,)), digest_size=64).digest() for k in range(8))
    return b512 * 8


def _vtable_page(obj_idx: int) -> bytes:
    """Synthetic vtable with 64 unique unmapped method target addresses."""
    buf = bytearray(PAGE)
    base = VSLOT_BASE + (obj_idx & 0xFF) * 0x1000
    for slot in range(64):
        struct.pack_into("<Q", buf, slot * 8, base + slot * 8)
    return bytes(buf)


# ----------------------------------------------------------- Unicorn runner
@dataclass
class RunTrace:
    stop: str  # "ret" | "steps" | "fault:0x..." | "err:..."
    ret_val: int  # masked return value (rax or xmm0 bits)
    calls: list[tuple[int, tuple]]
    dirty_pages: dict[int, bytes]
    callee_saved: tuple[int, ...]
    blocks: set[int]
    reads: list[tuple[int, int]]  # (addr, size) non-stack reads recorded when trace_reads=True


_BOOL_CALLEE_CACHE: dict[int, bool] = {}


def _callee_returns_bool(tgt: Any, addr: int) -> bool:
    """True when every `ret` of the target callee at `addr` returns a setcc/0/1 byte (a `bool`), so its stub
    must return 0/1: a caller may pass the byte through unchanged (`mov [x],al ... movzx eax,[x]`) where a
    rewrite normalises it, and a random non-0/1 "bool" would report a false DIFF."""
    hit = _BOOL_CALLEE_CACHE.get(addr)
    if hit is not None:
        return hit
    res = False
    size = tgt.size_at(addr) if hasattr(tgt, "size_at") else None
    if size and 0 < size <= 0x4000:
        insns = list(CS.disasm_lite(tgt.img.read(addr, size), 0))
        rets = [k for k, ins in enumerate(insns) if ins[2] in ("ret", "repz ret")]
        res = bool(rets)
        for k in rets:
            ok = False
            for j in range(k - 1, max(-1, k - 6), -1):
                m, o = insns[j][2], insns[j][3]
                dst = o.split(",", 1)[0].strip()
                if m.startswith("set") and dst == "al":
                    ok = True
                    break
                if m in ("xor", "sub") and o in ("eax, eax", "al, al"):
                    ok = True
                    break
                if (
                    m == "mov"
                    and dst in ("eax", "al")
                    and o.split(",", 1)[1].strip() in ("0", "1", "0x0", "0x1")
                ):
                    ok = True
                    break
                if m.startswith(("j", "call")) or (
                    dst in ("rax", "eax", "ax", "al") and m not in ("or", "and", "movzx")
                ):
                    break
            if not ok:
                res = False
                break
    _BOOL_CALLEE_CACHE[addr] = res
    return res


def _trap_pages(tgt: Any, p_lo: int, p_hi: int) -> bytearray:
    """Target pages [p_lo, p_hi) as 0xCC traps, keeping non-executable allocated sections (e.g. .rodata
    sharing a 4KB page with .text) so jump/lookup tables on those pages read their real bytes."""
    raw = bytearray(b"\xcc" * (p_hi - p_lo))
    for sec in tgt.img.sections.values():
        if not (sec["sh_flags"] & 0x2) or (sec["sh_flags"] & 0x4):
            continue
        s_lo = max(p_lo, sec["sh_addr"])
        s_hi = min(p_hi, sec["sh_addr"] + sec["sh_size"])
        if s_lo < s_hi:
            raw[s_lo - p_lo : s_hi - p_lo] = tgt.img.read(s_lo, s_hi - s_lo)
    return raw


class Sandbox:
    """Reusable Unicorn x86_64 sandbox for one function (target or ours)."""

    def __init__(
        self,
        *,
        entry: int,
        code_lo: int,
        code_hi: int,
        tgt: compare.Target,
        syms: SymIndex,
        inline_helpers: set[int],
        rodata_ranges: list[tuple[int, int]],
        is_ours: bool,
        guard: tuple[int, int] | None = None,
        loaded_obj: LoadedObj | None = None,
    ):
        self.entry = entry
        self.code_lo = code_lo
        self.code_hi = code_hi
        self.tgt = tgt
        self.syms = syms
        self.inline_helpers = inline_helpers
        self.rodata_ranges = rodata_ranges
        self.is_ours = is_ours
        self.plain_arg_pages: frozenset[int] = frozenset()  # arg object bases without a vtable pointer

        mu = Uc(UC_ARCH_X86, UC_MODE_64)
        self.mu = mu
        self.mapped_pages: set[int] = set()
        self.mapped_inline: set[int] = set()
        self.fixed_pages: set[int] = set()  # code/rodata/fs/stack (never evicted)

        # Map FS page (stack canary) and stack
        mu.mem_map(FS_BASE, PAGE, UC_PROT_READ | UC_PROT_WRITE)
        mu.mem_write(FS_BASE + 0x28, struct.pack("<Q", STUB_CANARY))
        self.fixed_pages.add(FS_BASE)

        mu.mem_map(STACK_BASE, STACK_SIZE, UC_PROT_READ | UC_PROT_WRITE)
        for p in range(STACK_BASE, STACK_TOP, PAGE):
            self.fixed_pages.add(p)
        self._stack_reset = 2 * PAGE

        # Map function code (and .o local sections if ours)
        self._writable_ours_sections: list[tuple[int, bytes]] = []
        if is_ours:
            assert loaded_obj is not None
            for base, data, perms in loaded_obj.sections.values():
                mu.mem_map(base, len(data), perms)
                mu.mem_write(base, data)
                if perms & UC_PROT_WRITE:
                    self._writable_ours_sections.append((base, data))
                for p in range(base, base + len(data), PAGE):
                    self.fixed_pages.add(p)
        # The target function's pages (int3 traps around its real bytes), mapped read/exec only so a
        # wild store cannot rewrite the code (and persist into later runs); the guard hook below
        # reports such a store as a fault. Ours maps the same bytes at the same address, so a wild
        # pointer that lands there (Unicorn truncates non-canonical addresses to 52 bits, e.g.
        # 0x0100000001014db4 -> 0x1014db4) reads the same data in both sandboxes.
        t_lo, t_hi = (code_lo, code_hi) if not is_ours else (guard if guard is not None else (0, 0))
        if t_hi > t_lo:
            p_lo = t_lo & PAGE_MASK
            p_hi = (t_hi + PAGE - 1) & PAGE_MASK
            if not is_ours or not any(p in self.fixed_pages for p in range(p_lo, p_hi, PAGE)):
                raw = _trap_pages(tgt, p_lo, p_hi)
                raw[t_lo - p_lo : t_hi - p_lo] = tgt.img.read(t_lo, t_hi - t_lo)
                mu.mem_map(p_lo, p_hi - p_lo, UC_PROT_READ | UC_PROT_EXEC)
                mu.mem_write(p_lo, bytes(raw))
                for p in range(p_lo, p_hi, PAGE):
                    self.fixed_pages.add(p)
                if is_ours:
                    # Ours entering these pages is a call into the target's code region (e.g.
                    # recursion): trap it like the target's int3 pages, never run target bytes.
                    mu.hook_add(UC_HOOK_BLOCK, self._on_guard_block, begin=p_lo, end=p_hi - 1)

        # Pre-map any allowed inlined helper functions from mb_warband_linux .text
        for h_addr in sorted(inline_helpers):
            h_sz = syms.size_at(h_addr)
            if not h_sz or h_sz > MAX_INLINE_HELPER_SIZE:
                continue
            h_lo = h_addr & PAGE_MASK
            h_hi = (h_addr + h_sz + PAGE - 1) & PAGE_MASK
            for p in range(h_lo, h_hi, PAGE):
                if p not in self.fixed_pages:
                    mu.mem_map(p, PAGE, UC_PROT_ALL)
                    mu.mem_write(p, bytes(_trap_pages(tgt, p, p + PAGE)))
                    self.fixed_pages.add(p)
            mu.mem_write(h_addr, tgt.img.read(h_addr, h_sz))
            self.mapped_inline.add(h_addr)

        # Size the per-run stack reset to cover the function's own stack frame (+ 2 pages margin),
        # so large-frame functions like Operation::run (sub rsp, 0x108d8) don't leak stale stack
        # bytes between runs or skip uninit_poison.
        try:
            prologue = bytes(mu.mem_read(entry, min(128, max(0, code_hi - entry))))
            frame_sz = 0
            for ins in CS.disasm(prologue, entry):
                if ins.mnemonic == "sub" and ins.op_str.startswith("rsp, "):
                    try:
                        frame_sz += int(ins.op_str.split(", ", 1)[1], 0)
                    except ValueError:
                        pass
            if frame_sz > 0:
                need = (frame_sz + 2 * PAGE + PAGE - 1) & PAGE_MASK
                self._stack_reset = min(STACK_SIZE, max(self._stack_reset, need))
        except UcError:
            pass

        # Per-run mutable state
        self._seed = 0
        self._mode = "rand"
        self._int_pool: list[int] = []
        self._float_pool: list[float] = []
        self._stop: str = ""
        self._calls: list[tuple[int, tuple]] = []
        self._stub_stack: dict[int, int] = {}  # stack byte -> value a callee stub stored there this run
        # stack byte -> value it held when handed to a stub as a mutable pointee the stub did not
        # store: the real callee defines it, so its earlier contents are not part of later inputs
        self._stub_handed: dict[int, int] = {}
        self._dirty: set[int] = set()
        self._run_pages: set[int] = set()
        self._this_run_faults = 0
        self._vec_bump = VEC_HEAP_BASE
        self._blocks: set[int] = set()
        self._reads: list[tuple[int, int]] = []
        self._reads_seen: set[int] = set()
        self._use_real_data = True
        self._mem_ov: dict[int, bytes] = {}  # addr -> override bytes (applied lazily on page fill too!)
        self._mem_ov_pages: dict[int, list[tuple[int, bytes]]] = {}
        self._call_ret_ov: dict[int, int] = {}  # call_idx -> forced return value (rax & xmm0)
        self._uninit_poison: int | None = None
        self._resume_rip: int | None = None
        self._in_call_trap = False

        # Observable write range: starts at lowest writable ELF section (handles both 64MB game
        # binary at ~0x17c0000 and small test executables at ~0x601000) up to OBS_HI.
        write_addrs = [
            s["sh_addr"]
            for s in tgt.img.sections.values()
            if (s["sh_flags"] & 0x3) == 0x3 and s["sh_addr"] > 0
        ]
        self._obs_lo = min(write_addrs) if write_addrs else OBS_LO

        # Install hooks (NO per-instruction UC_HOOK_CODE!)
        mu.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED | UC_HOOK_MEM_FETCH_PROT, self._on_fetch_unmapped)
        mu.hook_add(UC_HOOK_INTR, self._on_intr)
        mu.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._on_mem_unmapped)
        # Observed write ranges. A write is recorded only inside these, by the write hook AND by the
        # first-touch fault path, so both sandboxes track the same addresses whatever was mapped before.
        self._obs_ranges: list[tuple[int, int]] = [(self._obs_lo, OBS_HI)]
        if is_ours and loaded_obj is not None:
            # Also track writes to TU-local .data/.bss mapped under OURS_DATA_BASE so stray static
            # writes in our build are never hidden. Only the real sections: a wild pointer that lands
            # elsewhere in that window is untracked on both sides alike.
            for base, data, perms in loaded_obj.sections.values():
                if base >= OURS_DATA_BASE and perms & UC_PROT_WRITE and data:
                    self._obs_ranges.append((base & PAGE_MASK, (base + len(data) + PAGE - 1) & PAGE_MASK))
        for lo, hi in self._obs_ranges:
            mu.hook_add(UC_HOOK_MEM_WRITE, self._on_mem_write, begin=lo, end=hi - 1)
        # A store into the target function's address range: in the target it would rewrite its own
        # code, in ours it lands in plain memory. Stop it as the same fault in both sandboxes.
        if guard is not None:
            mu.hook_add(UC_HOOK_MEM_WRITE, self._on_guard_write, begin=guard[0], end=guard[1] - 1)
        self._block_hook = mu.hook_add(UC_HOOK_BLOCK, self._on_block, begin=code_lo, end=code_hi - 1)
        self._read_hook = None
        self._callsite_regs_cache: dict[int, frozenset[int]] = {}
        # Pre-disassemble this function's own code once for fast call-site argument register lookup
        self._own_insns: list[tuple[int, int, str, str]] = (
            list(CS.disasm_lite(loaded_obj.all_code, code_lo))
            if is_ours and loaded_obj is not None
            else list(CS.disasm_lite(tgt.img.read(code_lo, code_hi - code_lo), code_lo))
        )
        self._own_insn_idx: dict[int, int] = {
            a + n: idx for idx, (a, n, _m, _o) in enumerate(self._own_insns)
        }

    _ARG_REG_ALIASES: ClassVar[dict[str, int]] = {
        "rdi": 0,
        "edi": 0,
        "di": 0,
        "dil": 0,
        "rsi": 1,
        "esi": 1,
        "si": 1,
        "sil": 1,
        "rdx": 2,
        "edx": 2,
        "dx": 2,
        "dl": 2,
        "dh": 2,
        "rcx": 3,
        "ecx": 3,
        "cx": 3,
        "cl": 3,
        "ch": 3,
        "r8": 4,
        "r8d": 4,
        "r8w": 4,
        "r8b": 4,
        "r9": 5,
        "r9d": 5,
        "r9w": 5,
        "r9b": 5,
        "xmm0": 6,
        "xmm1": 7,
        "xmm2": 8,
        "xmm3": 9,
    }
    _UNK_ARG_REGS: ClassVar[tuple[int, ...]] = (
        UC_X86_REG_RDI,
        UC_X86_REG_RSI,
        UC_X86_REG_RDX,
        UC_X86_REG_RCX,
        UC_X86_REG_R8,
        UC_X86_REG_R9,
        UC_X86_REG_XMM0,
        UC_X86_REG_XMM1,
        UC_X86_REG_XMM2,
        UC_X86_REG_XMM3,
    )

    def _callsite_written_args(self, ret_pc: int) -> frozenset[int]:
        """Arg slots (indices into _UNK_ARG_REGS) written just before the call returning to ret_pc."""
        cached = self._callsite_regs_cache.get(ret_pc)
        if cached is not None:
            return cached
        idx = self._own_insn_idx.get(ret_pc)
        written: set[int] = {0}  # rdi (this / arg0) is always checked
        call_reg: int | None = None
        if idx is not None:
            # `call rdx`: the register holds the callee address (e.g. a speculatively devirtualised
            # vtable slot), not an argument; a callee taking rdx as an argument cannot be called via rdx.
            _a, _n, m, o = self._own_insns[idx]
            if m == "call" and o.strip() in self._ARG_REG_ALIASES:
                call_reg = self._ARG_REG_ALIASES[o.strip()]
        if idx is not None:
            # Walk back from the call instruction until the prior call/ret/branch (up to 16 insns)
            for j in range(idx - 1, max(-1, idx - 17), -1):
                _a, _n, m, o = self._own_insns[j]
                if m.startswith(("call", "ret", "j")):
                    break
                if m in ("cmp", "test", "nop"):
                    continue
                dst = o.split(",", 1)[0].strip() if o else ""
                if "[" not in dst and dst in self._ARG_REG_ALIASES:
                    written.add(self._ARG_REG_ALIASES[dst])
        if call_reg is not None and call_reg != 0:
            written.discard(call_reg)
        res = frozenset(written)
        self._callsite_regs_cache[ret_pc] = res
        return res

    def _on_block(self, _uc, addr: int, _size: int, _user) -> None:
        self._blocks.add(addr)

    def _on_mem_read(self, _uc, _access, addr: int, size: int, _val: int, _user) -> None:
        if addr not in self._reads_seen and len(self._reads) < 64:
            self._reads_seen.add(addr)
            self._reads.append((addr, size))

    def _on_mem_write(self, _uc, _access, addr: int, size: int, _val: int, _user) -> None:
        p0 = addr & PAGE_MASK
        self._dirty.add(p0)
        p1 = (addr + size - 1) & PAGE_MASK
        if p1 != p0:
            self._dirty.add(p1)

    def _is_rodata(self, addr: int) -> bool:
        for lo, hi in self.rodata_ranges:
            if lo <= addr < hi:
                return True
        s = self.tgt.img.section_of(addr)
        return s is not None and not (s["sh_flags"] & 0x1) and s.name in (".rodata", ".data.rel.ro")

    def _peek(self, addr: int, n: int) -> bytes:
        """Read memory as the code would see it, synthesizing pages that are not mapped yet."""
        out = bytearray()
        while n > 0:
            page = addr & PAGE_MASK
            k = min(n, page + PAGE - addr)
            try:
                out += bytes(self.mu.mem_read(addr, k))
            except UcError:
                if addr < 0x10000 or addr >= 0x0000_8000_0000_0000 or page in self.fixed_pages:
                    return bytes(out)
                out += self._fill_page(page)[addr - page : addr - page + k]
            addr += k
            n -= k
        return bytes(out)

    def _read_norm_ptr(self, ptr: int, spec: ArgSpec) -> object:
        """Normalize pointer arguments for call-trace comparison (stack/rodata by content, heap by addr+val)."""
        if ptr < 0x10000 or ptr >= 0x0000_8000_0000_0000:
            return ptr
        if spec.obj:
            # Known const object (vector/matrix): compare its meaningful bytes, wherever it lives
            sec = self.tgt.img.section_of(ptr)
            if sec is not None and not (sec["sh_flags"] & 0x1):
                content = b"".join(self.tgt.img.read(ptr + o, n) for o, n in spec.obj)
            else:
                content = b"".join(self._peek(ptr + o, n) for o, n in spec.obj)
            loc = "stack" if STACK_BASE <= ptr < STACK_TOP else ("rodata" if self._is_rodata(ptr) else ptr)
            return (loc, content)
        if STACK_BASE <= ptr < STACK_TOP:
            n = spec.is_ref_scalar or (32 if spec.is_cstr else 8)
            try:
                b = bytes(self.mu.mem_read(ptr, n))
                if spec.is_cstr:
                    b = b.split(b"\x00", 1)[0]
                elif self._stub_handed or (spec.mut and self._stub_stack):
                    wild = frozenset(
                        i
                        for i, v in enumerate(b)
                        if self._stub_handed.get(ptr + i, -1) == v
                        or (spec.mut and self._stub_stack.get(ptr + i, -1) == v)
                    )
                    if wild:
                        return ("stack", StaleBytes(b, wild))
                return ("stack", b)
            except UcError:
                return ("stack", b"")
        if self._is_rodata(ptr):
            n = 64 if spec.is_cstr else (spec.is_ref_scalar or 16)
            # Target .rodata may not be lazily mapped in Unicorn yet — read directly from ELF image!
            sec = self.tgt.img.section_of(ptr)
            if sec is not None and not (sec["sh_flags"] & 0x1):
                b = self.tgt.img.read(ptr, n)
            else:
                try:
                    b = bytes(self.mu.mem_read(ptr, n))
                except UcError:
                    b = b""
            if spec.is_cstr:
                b = b.split(b"\x00", 1)[0]
            return ("rodata", b)
        if spec.is_ref_scalar:
            # _peek, not mem_read: whether the page is mapped yet depends on which side touched
            # it first, which is not observable behaviour
            b = self._peek(ptr, spec.is_ref_scalar)
            return (ptr, b) if len(b) == spec.is_ref_scalar else ptr
        return ptr

    def _read_arg(self, reg: int, rsp: int) -> int:
        """Raw argument value at a call trap (rsp points at the pushed return address)."""
        if is_stack_slot(reg):
            try:
                return struct.unpack("<Q", self.mu.mem_read(rsp + 8 + 8 * (-1 - reg), 8))[0]
            except UcError:
                return 0
        return self.mu.reg_read(reg)

    def _read_cstr(self, ptr: int, n: int = 256) -> bytes | None:
        sec = self.tgt.img.section_of(ptr)
        if sec is not None and not (sec["sh_flags"] & 0x1):
            b = self.tgt.img.read(ptr, n)
        else:
            b = self._peek(ptr, n)
        return b.split(b"\x00", 1)[0]

    def _varargs(self, callee: int, specs: list[ArgSpec], rsp: int) -> tuple:
        """Capture printf/scanf-style variadic arguments as directed by the format string."""
        fmt_spec = next((sp for sp in reversed(specs) if sp.is_cstr), None)
        if fmt_spec is None:
            return ()
        fmt = self._read_cstr(self._read_arg(fmt_spec.reg, rsp))
        if fmt is None:
            return ()
        gi = sum(1 for sp in specs if sp.reg in GPR_ARGS)
        xi = sum(1 for sp in specs if sp.reg in XMM_ARGS)
        si = sum(1 for sp in specs if is_stack_slot(sp.reg))
        scanf = "scanf" in (self.tgt.name_at(callee) or "")

        def nxt(sse: bool) -> int:
            nonlocal gi, xi, si
            if sse and xi < len(XMM_ARGS):
                xi += 1
                return XMM_ARGS[xi - 1]
            if not sse and gi < len(GPR_ARGS):
                gi += 1
                return GPR_ARGS[gi - 1]
            si += 1
            return stack_slot(si - 1)

        out: list[object] = []
        for m in _FMT_RE.finditer(fmt):
            _flags, width, prec, length, conv = m.groups()
            if conv == b"%":
                continue
            for wp in (width, prec):
                if wp == b"*":
                    out.append(self._read_arg(nxt(False), rsp) & 0xFFFFFFFF)
            if scanf or conv in (b"n", b"p"):
                raw = self._read_arg(nxt(False), rsp)
                out.append(self._read_norm_ptr(raw, ArgSpec("ptr", 0)))
            elif conv == b"s":
                raw = self._read_arg(nxt(False), rsp)
                out.append(("str", self._read_cstr(raw, 512)) if raw >= 0x10000 else raw)
            elif conv in b"fFeEgGaA":
                out.append(self._read_arg(nxt(True), rsp) & 0xFFFFFFFFFFFFFFFF)
            else:
                v = self._read_arg(nxt(False), rsp)
                out.append(
                    v
                    & (0xFFFFFFFFFFFFFFFF if length in (b"l", b"ll", b"z", b"j", b"t", b"q") else 0xFFFFFFFF)
                )
            if len(out) > 32:
                break
        return tuple(out)

    def _store_outputs(self, callee: int, call_idx: int, specs: list[ArgSpec], rsp: int) -> None:
        """Store deterministic results through a stubbed callee's non-const scalar/math out-params.

        Values depend only on (seed, callee, call index, arg index), so both sides see the same
        results whichever stack slot or object they pass, and mixing up two outputs is a DIFF.
        """
        for a_idx, sp in enumerate(specs):
            if not sp.out:
                continue
            ptr = self._read_arg(sp.reg, rsp)
            if ptr < 0x10000 or ptr >= 0x0000_8000_0000_0000:
                continue
            h = hashlib.blake2b(
                struct.pack("<QQQQ", self._seed & 0xFFFFFFFFFFFFFFFF, callee, call_idx, a_idx), digest_size=16
            ).digest()
            for k, (off, fmt) in enumerate(sp.out):
                if fmt == "P":
                    # A pointer result: like a stubbed pointer return (zero/small/full by mode)
                    pv = struct.unpack_from("<Q", h, 8)[0]
                    val = 0 if self._mode == "zero" else (pv & 3 if self._mode == "small" else pv)
                    self._stub_store(ptr + off, struct.pack("<Q", val))
                    continue
                if self._mode == "zero":
                    val: object = False if fmt == "?" else 0
                elif fmt == "?":
                    val = bool(h[k] & 1)
                elif fmt in "fd":
                    val = _OUT_FLOATS[h[k] & 7] if h[k] & 0x80 else ((h[k] & 0x7F) - 64) / 4.0
                else:
                    val = _OUT_INTS[h[k] & 7]
                    if fmt in "BHIQ":
                        val &= (1 << (8 * struct.calcsize(fmt))) - 1
                self._stub_store(ptr + off, struct.pack("<" + fmt, val))

    def _note_handed(self, specs: list[ArgSpec], rsp: int) -> None:
        """Remember the compared bytes of each mutable stack pointee handed to a stubbed callee."""
        for sp in specs:
            if not sp.mut or sp.kind != "ptr":
                continue
            ptr = self._read_arg(sp.reg, rsp)
            if not (STACK_BASE <= ptr < STACK_TOP):
                continue
            n = sp.is_ref_scalar or 8
            try:
                b = bytes(self.mu.mem_read(ptr, n))
            except UcError:
                continue
            for i, v in enumerate(b):
                self._stub_handed[ptr + i] = v

    def _stub_store(self, addr: int, data: bytes) -> None:
        """A callee stub's store: maps a lazy page like a first touch would; never into code/rodata."""
        p = addr & PAGE_MASK
        if (addr + len(data) - 1) & PAGE_MASK != p:
            return  # straddles pages: rare, skip on both sides alike
        if p in self.fixed_pages and not (STACK_BASE <= addr < STACK_TOP):
            return
        if p not in self.mapped_pages and p not in self.fixed_pages:
            if p >= ARG_HEAP_BASE and self._this_run_faults >= MAX_PAGES_PER_RUN:
                return
            try:
                self.mu.mem_map(p, PAGE, UC_PROT_READ | UC_PROT_WRITE)
            except UcError:
                return
            if p >= ARG_HEAP_BASE:
                self._this_run_faults += 1
            self.mapped_pages.add(p)
            self.mu.mem_write(p, self._fill_page(p))
            self._run_pages.add(p)
        try:
            self.mu.mem_write(addr, data)
        except UcError:
            return
        if STACK_BASE <= addr < STACK_TOP:
            need = (STACK_TOP - addr + 2 * PAGE + PAGE - 1) & PAGE_MASK
            if need > self._stack_reset:
                self._stack_reset = min(STACK_SIZE, need)
            for i, v in enumerate(data):
                self._stub_stack[addr + i] = v
                self._stub_handed.pop(addr + i, None)
        if any(lo <= p < hi for lo, hi in self._obs_ranges):
            self._dirty.add(p)

    _VEC_EMPLACE_CACHE: ClassVar[dict[tuple[int, int], int | None]] = {}
    _VEC_TRIVIAL_CALLEES: ClassVar[frozenset[str]] = frozenset(
        {
            "_Znwm",
            "_ZdlPv",
            "memmove",
            "memcpy",
            "__cxa_begin_catch",
            "__cxa_rethrow",
            "__cxa_end_catch",
            "_Unwind_Resume",
        }
    )

    def _vec_emplace_elem_size(self, callee: int, cname: str) -> int | None:
        """Return sizeof(T) for a trivial-copy std::vector<T>::_M_emplace_back_aux, else None."""
        if "::_M_emplace_back_aux" not in cname and "19_M_emplace_back_aux" not in cname:
            return None
        ck = (id(self.tgt), callee)
        if ck in self._VEC_EMPLACE_CACHE:
            return self._VEC_EMPLACE_CACHE[ck]
        sz = self.tgt.size_at(callee)
        if not sz or sz > 1024:
            self._VEC_EMPLACE_CACHE[ck] = None
            return None
        insns = list(CS.disasm(self.tgt.img.read(callee, sz), callee))
        # Only model trivial-copy vectors (no non-trivial ctor/dtor calls inside _M_emplace_back_aux).
        for ins in insns:
            if ins.mnemonic == "call" and ins.op_str.startswith("0x"):
                tname = self.tgt.name_at(int(ins.op_str, 16)).removesuffix("@plt")
                if tname not in self._VEC_TRIVIAL_CALLEES and not tname.startswith("_ZSt17__throw_"):
                    self._VEC_EMPLACE_CACHE[ck] = None
                    return None
        # GCC 5.4's empty-vector path: `test %reg, %reg; je <empty>` where `<empty>` loads `mov <reg>, <elem_size>`.
        by_addr = {ins.address: ins for ins in insns}
        elem_size: int | None = None
        for ins in insns:
            if ins.mnemonic == "je" and ins.op_str.startswith("0x"):
                tgt_ins = by_addr.get(int(ins.op_str, 16))
                if tgt_ins is not None and tgt_ins.mnemonic == "mov" and "," in tgt_ins.op_str:
                    rhs = tgt_ins.op_str.split(",", 1)[1].strip()
                    try:
                        val = int(rhs, 0)
                    except ValueError:
                        continue
                    if 1 <= val <= 512:
                        elem_size = val
                        break
        self._VEC_EMPLACE_CACHE[ck] = elem_size
        return elem_size

    def _emulate_vec_emplace_back_aux(self, elem_size: int) -> bool:
        """Deterministically grow a valid/empty std::vector<T> on _M_emplace_back_aux so loops/heaps run."""
        vec_ptr = self.mu.reg_read(UC_X86_REG_RDI)
        elem_ptr = self.mu.reg_read(UC_X86_REG_RSI)
        try:
            begin, end, cap = struct.unpack("<QQQ", self.mu.mem_read(vec_ptr, 24))
            elem_bytes = bytes(self.mu.mem_read(elem_ptr, elem_size))
        except UcError:
            return False
        if begin == 0 and end == 0 and cap == 0:
            old_bytes = b""
        elif begin != 0 and end >= begin and (end - begin) <= 4096 and (end - begin) % elem_size == 0:
            try:
                old_bytes = bytes(self.mu.mem_read(begin, end - begin))
            except UcError:
                return False
        else:
            return False
        old_elems = len(old_bytes) // elem_size
        new_elems = old_elems + 1
        new_cap_elems = max(4, new_elems * 2)
        alloc_bytes = (new_cap_elems * elem_size + 15) & ~15
        buf = self._vec_bump
        if buf + alloc_bytes > VEC_HEAP_LIMIT:
            return False
        self._vec_bump = buf + alloc_bytes
        payload = old_bytes + elem_bytes
        # Write payload in page-safe chunks via _stub_store so dirty pages & lazy mapping stay consistent.
        off = 0
        while off < len(payload):
            cur = buf + off
            chunk = min(len(payload) - off, PAGE - (cur & (PAGE - 1)))
            self._stub_store(cur, payload[off : off + chunk])
            off += chunk
        # Write [begin, end, cap] to the vector header (split if it straddles a page).
        hdr = struct.pack("<QQQ", buf, buf + len(payload), buf + new_cap_elems * elem_size)
        for i in (0, 8, 16):
            self._stub_store(vec_ptr + i, hdr[i : i + 8])
        return True

    def _write_libm_outputs(self, cname: str) -> None:
        """Store the real results through a libm function's output pointers.

        A stub that leaves them unwritten makes every output read back the same stack fill, so
        mixing them up is invisible: sin/cos swapped in get_dir_from_orienation_look_dir merged
        as EQUIV and turned fired missiles 90 degrees.
        """
        fmt, size = ("<f", 4) if cname.endswith("f") else ("<d", 8)
        raw = self.mu.reg_read(UC_X86_REG_XMM0) & ((1 << (8 * size)) - 1)
        x = struct.unpack(fmt, raw.to_bytes(size, "little"))[0]
        try:
            outs = [math.sin(x), math.cos(x)]
        except (ValueError, OverflowError):  # inf/nan in: libm gives nan out
            outs = [math.nan, math.nan]
        for reg, val in zip((UC_X86_REG_RDI, UC_X86_REG_RSI), outs, strict=True):
            ptr = self.mu.reg_read(reg)
            try:
                self.mu.mem_write(ptr, struct.pack(fmt, val))
            except (UcError, OverflowError, struct.error):
                pass  # unmapped or wild pointer: leave memory as is (both sides alike)

    def _handle_call_trap(self, callee: int) -> bool:
        if callee == RET_ADDR:
            self._stop = "ret"
            self.mu.emu_stop()
            return True
        if len(self._calls) >= MAX_CALLS_PER_RUN:
            self._stop = "calls"
            self.mu.emu_stop()
            return True

        # Read return PC first so unknown/virtual calls can inspect which arg regs this call site set up
        rsp = self.mu.reg_read(UC_X86_REG_RSP)
        ret_pc = struct.unpack("<Q", self.mu.mem_read(rsp, 8))[0]

        # Capture live arguments for this callee
        cname = self.tgt.name_at(callee)
        specs = self.syms.arg_specs(callee)
        if cname == "__assert_fail":
            # Compare only the assertion expression string (arg 0), ignoring __FILE__/__LINE__/__func__
            expr_raw = self.mu.reg_read(UC_X86_REG_RDI)
            args_t: tuple = (self._read_norm_ptr(expr_raw, ArgSpec("ptr", UC_X86_REG_RDI, is_cstr=True)),)
        elif specs is None:
            # Unknown / virtual call: capture normalized integer + SSE arg registers with the call-site
            # written mask so dead scratch registers (e.g. unused rdx/xmm0 on a 1-arg virtual method)
            # aren't compared.
            norm_vals: list[object] = []
            for reg in self._UNK_ARG_REGS:
                raw = self.mu.reg_read(reg)
                if reg in XMM_ARGS:
                    norm_vals.append(raw & 0xFFFFFFFFFFFFFFFF)
                elif self._is_rodata(raw) or (STACK_BASE <= raw < STACK_TOP):
                    norm_vals.append(self._read_norm_ptr(raw, ArgSpec("ptr", reg, is_cstr=True)))
                else:
                    norm_vals.append(raw)
            args_t = ("__unk__", self._callsite_written_args(ret_pc), tuple(norm_vals))
        else:
            vals = []
            for sp in specs:
                raw = self._read_arg(sp.reg, rsp)
                if sp.kind == "ptr":
                    vals.append(self._read_norm_ptr(raw, sp))
                elif sp.kind == "i8":
                    vals.append(raw & 0xFF)
                elif sp.kind == "i16":
                    vals.append(raw & 0xFFFF)
                elif sp.kind == "i32":
                    vals.append(raw & 0xFFFFFFFF)
                elif sp.kind == "i64":
                    vals.append(raw & 0xFFFFFFFFFFFFFFFF)
                elif sp.kind == "f32":
                    vals.append(raw & 0xFFFFFFFF)
                elif sp.kind == "f64":
                    vals.append(raw & 0xFFFFFFFFFFFFFFFF)
            if self.syms.is_variadic(callee):
                vals.append(("varargs", self._varargs(callee, specs, rsp)))
            wo = WRITE_ONLY_ARGS.get(cname)
            if wo:
                vals = [("write-only",) if i in wo else v for i, v in enumerate(vals)]
            args_t = tuple(vals)

        # Freeing a null pointer does nothing, and GCC drops or keeps the null test
        # depending on what it can prove (e.g. after memmove's nonnull source), so
        # such a call is left out of the trace on both sides.
        null_free = cname in NULL_FREE_FUNCS and isinstance(args_t, tuple) and args_t[:1] == (0,)
        call_idx = len(self._calls)
        if not null_free:
            self._calls.append((callee, args_t))
        if null_free:
            pass
        elif cname in LIBM_OUT_PARAMS:
            self._write_libm_outputs(cname)
        elif (
            vec_esz := self._vec_emplace_elem_size(callee, cname)
        ) is not None and self._emulate_vec_emplace_back_aux(vec_esz):
            pass
        elif specs is not None and cname not in NORETURN_FUNCS:
            self._note_handed(specs, rsp)
            self._store_outputs(callee, call_idx, specs, rsp)

        # Noreturn callees (__assert_fail, abort, __stack_chk_fail, throw) never return!
        if cname in NORETURN_FUNCS:
            self._stop = f"noreturn:{cname}"
            self._resume_rip = None
            self.mu.emu_stop()
            return True

        # Deterministic return value from callee + call index + seed (or forced override)
        h = hashlib.blake2b(
            struct.pack("<QQQ", self._seed & 0xFFFFFFFFFFFFFFFF, callee, call_idx), digest_size=32
        ).digest()
        ret_i, ret_f_bits, ret_i2, ret_f2_bits = struct.unpack("<QQQQ", h)
        is_bool = _callee_returns_bool(self.tgt, callee)
        if call_idx in self._call_ret_ov:
            ret_i = self._call_ret_ov[call_idx]
            if is_bool:
                ret_i = 1 if ret_i else 0
            ret_f_bits = ret_i
        elif is_bool and self._mode != "zero":
            ret_i &= 1
        if call_idx in self._call_ret_ov:
            pass
        elif self._mode == "zero":
            ret_i = ret_f_bits = ret_i2 = ret_f2_bits = 0
        elif self._mode == "small":
            ret_i = ret_i & 0x3
            ret_f_bits = struct.unpack("<I", struct.pack("<f", float(ret_i)))[0]
            ret_i2 = ret_i2 & 0x3
            ret_f2_bits = struct.unpack("<I", struct.pack("<f", float(ret_i2)))[0]

        self.mu.reg_write(UC_X86_REG_RAX, ret_i)
        self.mu.reg_write(UC_X86_REG_XMM0, ret_f_bits)
        # During uninit-taint poison runs, clobber caller-saved regs per SysV ABI so
        # post-call reads of uninitialized registers (e.g. rglVec3::w) stay tainted.
        if self._uninit_poison is not None:
            p64 = int.from_bytes(bytes([self._uninit_poison & 0xFF]) * 8, "little")
            p128 = (p64 << 64) | p64
            for r in CALLER_SAVED_GPRS:
                self.mu.reg_write(r, p64)
            for r in CALLER_SAVED_XMMS:
                self.mu.reg_write(r, p128)
        # Second return eightbytes (rdx / xmm1: 16-byte structs, rglVec3) are deterministic too, so a
        # caller consuming them is compared rather than reading leftover scratch.
        self.mu.reg_write(UC_X86_REG_RDX, ret_i2)
        self.mu.reg_write(UC_X86_REG_XMM1, ret_f2_bits)

        self.mu.reg_write(UC_X86_REG_RSP, rsp + 8)
        if ret_pc == RET_ADDR:
            self._stop = "ret"
            self._resume_rip = None
            self.mu.emu_stop()
            return True
        # Stop cleanly and resume from ret_pc in the outer emu_start loop so Unicorn
        # never throws UC_ERR_MAP for the unmapped callee target address!
        self._resume_rip = ret_pc
        self.mu.emu_stop()
        return True

    def _on_fetch_unmapped(self, _uc, access: int, addr: int, _size: int, _val: int, _user) -> bool:
        if access == UC_MEM_FETCH_UNMAPPED and (
            addr == RET_ADDR or (0x0040_0000 <= addr < 0x0150_0000) or (VSLOT_BASE <= addr < VSLOT_END)
        ):
            self._handle_call_trap(addr)
            return False  # outer loop resumes at self._resume_rip cleanly without UC_ERR_MAP
        self._stop = f"fault_fetch:{addr:#x}"
        self._resume_rip = None
        self.mu.emu_stop()
        return False

    def _on_intr(self, _uc, intno: int, _user) -> None:
        if intno == 3:
            rip = self.mu.reg_read(UC_X86_REG_RIP) - 1  # int3 advances RIP by 1
            self._handle_call_trap(rip)
            return
        self._stop = f"intr:{intno}"
        self._resume_rip = None
        self.mu.emu_stop()

    def _fill_page(self, page_addr: int) -> bytes:
        # Synthetic vtable pages
        if VTABLE_BASE <= page_addr < VSLOT_BASE:
            return _vtable_page((page_addr - VTABLE_BASE) // PAGE)
        # Target binary sections (.rodata / .data.rel.ro / .data / .bss)
        # A page can span several sections (.text tail + .rodata head): copy every qualifying one.
        img_secs = [
            (lo, hi, sec)
            for lo, hi, sec in self.tgt.img._ranges
            if lo < page_addr + PAGE
            and hi > page_addr
            and (not (sec["sh_flags"] & 0x1) or sec.name == ".data.rel.ro" or self._use_real_data)
        ]
        if img_secs:
            data = bytearray(PAGE)
            for lo, hi, sec in img_secs:
                a = max(lo, page_addr)
                n = min(hi, page_addr + PAGE) - a
                # .text reads as int3 like the pre-mapped trap pages (_trap_pages): a wild data
                # pointer into code must see the same bytes in both sandboxes, and the target's
                # own function page is traps outside the function
                chunk = b"\xcc" * n if sec["sh_flags"] & 0x4 else self.tgt.img.read(a, n)
                data[a - page_addr : a - page_addr + len(chunk)] = chunk
        else:
            data = bytearray(_page_bytes(self._seed, page_addr, self._mode, self._int_pool, self._float_pool))
            # Place synthetic vtable pointer at offset 0 of arg/synth object bases (skip on "zero" mode
            # for non-`this` args so plain structs like UserStatsReceived_t start cleanly zeroed!)
            if (
                ARG_HEAP_BASE <= page_addr < VTABLE_BASE
                and (page_addr & 0xFFFF) == 0
                and (self._mode != "zero" or page_addr == ARG_HEAP_BASE)
                and page_addr not in self.plain_arg_pages
            ):
                obj_idx = ((page_addr - ARG_HEAP_BASE) >> 16) & 0xFF
                struct.pack_into("<Q", data, 0, VTABLE_BASE + obj_idx * PAGE)
        # Apply any targeted coverage-guided field overrides on this page
        for off, ov_bytes in self._mem_ov_pages.get(page_addr, ()):
            end = min(PAGE, off + len(ov_bytes))
            data[off:end] = ov_bytes[: end - off]
        return bytes(data)

    def _on_guard_block(self, _uc, addr: int, _size: int, _user) -> None:
        self._handle_call_trap(addr)

    def _on_guard_write(self, _uc, _access: int, addr: int, _size: int, _val: int, _user) -> None:
        if not self._stop:
            self._stop = f"fault:{addr:#x}"
        self._resume_rip = None
        self.mu.emu_stop()

    def _on_mem_unmapped(self, _uc, access: int, addr: int, size: int, _val: int, _user) -> bool:
        # Null / wild non-canonical pointer dereference -> stop cleanly as fault
        if addr < 0x10000 or addr >= 0x0000_8000_0000_0000:
            self._stop = f"fault:{addr:#x}"
            self.mu.emu_stop()
            return False
        p0 = addr & PAGE_MASK
        p1 = (addr + max(1, size) - 1) & PAGE_MASK
        for p in (p0, p1) if p1 != p0 else (p0,):
            if p in self.fixed_pages:
                self._stop = f"fault_prot:{addr:#x}"
                self.mu.emu_stop()
                return False
            if p not in self.mapped_pages:
                if p >= ARG_HEAP_BASE:
                    if self._this_run_faults >= MAX_PAGES_PER_RUN:
                        self._stop = "pages"
                        self.mu.emu_stop()
                        return False
                    self._this_run_faults += 1
                self.mu.mem_map(p, PAGE, UC_PROT_READ | UC_PROT_WRITE)
                self.mapped_pages.add(p)
            self.mu.mem_write(p, self._fill_page(p))
            self._run_pages.add(p)
            if access == UC_MEM_WRITE_UNMAPPED and any(lo <= p < hi for lo, hi in self._obs_ranges):
                self._dirty.add(p)
        return True

    def run(
        self,
        *,
        seed: int,
        mode: str,
        use_real_data: bool,
        regs: dict[int, int],
        int_pool: list[int],
        float_pool: list[float],
        ret_kind: str,
        mem_overrides: dict[int, bytes] | None = None,
        call_ret_overrides: dict[int, int] | None = None,
        trace_reads: bool = False,
        uninit_poison: int | None = None,
        live_arg_regs: frozenset[int] | None = None,
    ) -> RunTrace:
        mu = self.mu
        self._seed = seed
        self._mode = mode
        self._use_real_data = use_real_data
        self._int_pool = int_pool
        self._float_pool = float_pool
        self._stop: str = ""
        self._calls = []
        self._stub_stack = {}
        self._stub_handed = {}
        self._dirty = set()
        self._blocks = set()
        self._reads = []
        self._reads_seen = set()
        self._call_ret_ov = call_ret_overrides or {}
        self._uninit_poison = uninit_poison
        self._mem_ov = mem_overrides or {}
        ov_pages: dict[int, list[tuple[int, bytes]]] = {}
        for a, b in self._mem_ov.items():
            p0 = a & PAGE_MASK
            ov_pages.setdefault(p0, []).append((a - p0, b))
            if (a + len(b) - 1) & PAGE_MASK != p0:
                p1 = p0 + PAGE
                split = p1 - a
                ov_pages.setdefault(p1, []).append((0, b[split:]))
        self._mem_ov_pages = ov_pages

        # Evict excess dynamic pages if a prior strided loop grew the working set too large
        if len(self.mapped_pages) > MAX_PAGES_PER_RUN * 2:
            for p in list(self.mapped_pages):
                mu.mem_unmap(p, PAGE)
            self.mapped_pages.clear()
            self._run_pages.clear()
        self._this_run_faults = 0
        self._vec_bump = VEC_HEAP_BASE

        # Refresh previously mapped dynamic pages with this run's deterministic seed + overrides
        for p in self._run_pages:
            mu.mem_write(p, self._fill_page(p))
        for base, data in self._writable_ours_sections:
            mu.mem_write(base, data)
        mu.mem_write(FS_BASE + 0x28, struct.pack("<Q", STUB_CANARY))

        # Reset stack frame (+ margin); poison runs fill the full reset window.
        stack_fill = bytes([uninit_poison & 0xFF]) if uninit_poison is not None else b"\x00"
        reset_sz = self._stack_reset
        mu.mem_write(STACK_TOP - reset_sz, stack_fill * reset_sz)
        rsp = STACK_TOP - 8 - 8 * STACK_ARG_SLOTS
        mu.mem_write(rsp, struct.pack("<Q", RET_ADDR))
        # Stack-passed arguments (7th+ integer / 9th+ SSE) live just above the return address
        for r, v in regs.items():
            if is_stack_slot(r) and -1 - r < STACK_ARG_SLOTS:
                mu.mem_write(rsp + 8 + 8 * (-1 - r), struct.pack("<Q", v & 0xFFFFFFFFFFFFFFFF))
        mu.reg_write(UC_X86_REG_RSP, rsp)
        mu.reg_write(UC_X86_REG_FS_BASE, FS_BASE)

        # Sentinel callee-saved regs so we verify ABI preservation (keep upper 32 bits zero on
        # normal runs so GCC's `and reg, 0xffffffff00000000` on uninit float padding stays quiet,
        # and flip all bytes during poison runs to taint-detect uninitialized reads).
        if uninit_poison is not None:
            p64 = int.from_bytes(stack_fill * 8, "little")
            p128 = (p64 << 64) | p64
            for idx, r in enumerate(CALLEE_SAVED):
                mu.reg_write(r, (p64 & ~0xFFFF) | (0x5A00 + idx))
            for r in SCRATCH_GPRS:
                mu.reg_write(r, p64)
            for r in SCRATCH_XMMS:
                mu.reg_write(r, p128)
            for r in GPR_ARGS:
                if live_arg_regs is None or r in live_arg_regs:
                    mu.reg_write(r, regs.get(r, 0))
                else:
                    mu.reg_write(r, p64)
            for r in XMM_ARGS:
                if live_arg_regs is None or r in live_arg_regs:
                    mu.reg_write(r, regs.get(r, 0))
                else:
                    mu.reg_write(r, p128)
        else:
            for idx, r in enumerate(CALLEE_SAVED):
                mu.reg_write(r, 0x0000_0000_CAFE_0000 + idx)
            for r in SCRATCH_GPRS:
                mu.reg_write(r, 0)
            for r in SCRATCH_XMMS:
                mu.reg_write(r, 0)
            for r in GPR_ARGS:
                mu.reg_write(r, regs.get(r, 0))
            for r in XMM_ARGS:
                mu.reg_write(r, regs.get(r, 0))

        if trace_reads:
            self._read_hook = mu.hook_add(UC_HOOK_MEM_READ, self._on_mem_read, begin=self._obs_lo, end=OBS_HI)
        cur_rip = self.entry
        resumes = 0
        try:
            while resumes <= MAX_CALLS_PER_RUN + 4:
                self._resume_rip = None
                try:
                    mu.emu_start(cur_rip, RET_ADDR, count=MAX_STEPS_PER_RUN)
                except UcError as e:
                    if self._resume_rip is None and not self._stop:  # ty: ignore[redundant-condition]
                        self._stop = f"err:{e}"
                if self._resume_rip is not None:
                    cur_rip = self._resume_rip
                    resumes += 1
                    continue
                break
        finally:
            if self._read_hook is not None:
                mu.hook_del(self._read_hook)
                self._read_hook = None

        if not self._stop:
            rip = mu.reg_read(UC_X86_REG_RIP)
            self._stop = "ret" if rip == RET_ADDR else "steps"

        # Extract return value according to ret_kind
        if ret_kind == "void":
            ret_val = 0
        elif ret_kind == "i8":
            ret_val = mu.reg_read(UC_X86_REG_RAX) & 0xFF
        elif ret_kind == "i16":
            ret_val = mu.reg_read(UC_X86_REG_RAX) & 0xFFFF
        elif ret_kind == "i32":
            ret_val = mu.reg_read(UC_X86_REG_RAX) & 0xFFFFFFFF
        elif ret_kind == "i64":
            ret_val = mu.reg_read(UC_X86_REG_RAX) & 0xFFFFFFFFFFFFFFFF
        elif ret_kind == "f32":
            ret_val = mu.reg_read(UC_X86_REG_XMM0) & 0xFFFFFFFF
        elif ret_kind == "f64":
            ret_val = mu.reg_read(UC_X86_REG_XMM0) & 0xFFFFFFFFFFFFFFFF
        elif ret_kind == "xmm01":
            ret_val = (mu.reg_read(UC_X86_REG_XMM0) & 0xFFFFFFFFFFFFFFFF) | (
                (mu.reg_read(UC_X86_REG_XMM1) & 0xFFFFFFFF) << 64
            )
        elif ret_kind == "raxrdx":
            ret_val = (mu.reg_read(UC_X86_REG_RAX) & 0xFFFFFFFFFFFFFFFF) | (
                (mu.reg_read(UC_X86_REG_RDX) & 0xFFFFFFFFFFFFFFFF) << 64
            )
        else:
            ret_val = mu.reg_read(UC_X86_REG_RAX) & 0xFFFFFFFFFFFFFFFF

        saved = tuple(mu.reg_read(r) for r in CALLEE_SAVED) + (mu.reg_read(UC_X86_REG_RSP),)
        dirty_snap: dict[int, bytes] = {}
        for p in sorted(self._dirty):
            try:
                dirty_snap[p] = bytes(mu.mem_read(p, PAGE))
            except UcError:
                pass
        return RunTrace(self._stop, ret_val, self._calls, dirty_snap, saved, self._blocks, self._reads)


# ----------------------------------------------------------- input generator
def _f32_bits(f: float) -> int:
    return struct.unpack("<I", struct.pack("<f", f))[0]


def _f64_bits(f: float) -> int:
    return struct.unpack("<Q", struct.pack("<d", f))[0]


def generate_inputs(
    arg_specs: list[ArgSpec] | None,
    int_consts: list[int],
    float_consts: list[float],
    runs: int,
    seed_base: int = 0x1000,
) -> list[tuple[int, str, bool, dict[int, int]]]:
    """Build (seed, mem_mode, use_real_data, regs) schedule from seed_base."""
    # Expand harvested constants with c-1, c, c+1 + classic boundaries
    int_pool = [0, 1, -1, 2, -2, 3, 4, 8, 16, 100, 0x7FFFFFFF, -0x80000000]
    for c in int_consts:
        for v in (c - 1, c, c + 1):
            if v not in int_pool:
                int_pool.append(v)
    float_pool = [0.0, 1.0, -1.0, 0.5, -0.5, 2.0, 10.0, 100.0]
    for f in float_consts:
        for v in (f - 0.5, f, f + 0.5):
            if v not in float_pool:
                float_pool.append(v)

    specs = arg_specs or [
        ArgSpec("ptr", GPR_ARGS[0]),
        ArgSpec("i32", GPR_ARGS[1]),
        ArgSpec("i32", GPR_ARGS[2]),
    ]
    modes = ["eq1", "small", "rand", "float", "ptr", "zero"]
    out: list[tuple[int, str, bool, dict[int, int]]] = []

    # Pre-build diverse small-integer tuples so multi-arg linear combinations (e.g. a+b == c) hit exact boundaries
    small_vals = [0, 1, -1, 2, 3, -2, 4]
    int_specs_count = sum(1 for sp in specs if sp.kind in ("i8", "i16", "i32", "i64"))
    pair_sched: list[tuple[int, ...]] = []
    if int_specs_count >= 2:
        for v in int_pool[:8]:
            pair_sched.append((v, 0) + (0,) * (int_specs_count - 2))
            pair_sched.append((0, v) + (0,) * (int_specs_count - 2))
        for a in small_vals[:4]:
            for b in small_vals[:4]:
                pair_sched.append((a, b) + (0,) * (int_specs_count - 2))

    for i in range(runs):
        seed = (seed_base + i * 0x9E37_79B9_7F4A_7C15) & 0xFFFFFFFFFFFFFFFF
        mode = "zero" if i == 0 else modes[i % len(modes)]
        use_real_data = (i % 2) == 0
        regs: dict[int, int] = {}

        ptr_idx = 0
        int_idx = 0
        for s_idx, sp in enumerate(specs):
            h = hashlib.blake2b(struct.pack("<QQ", seed, s_idx), digest_size=8).digest()
            r64 = struct.unpack("<Q", h)[0]
            if sp.kind == "ptr":
                # Test aliased pointer on run 5, nullptr on run 6 (for non-this args)
                if i == 5 and ptr_idx > 0:
                    regs[sp.reg] = ARG_HEAP_BASE
                elif i == 6 and ptr_idx > 0:
                    regs[sp.reg] = 0
                else:
                    regs[sp.reg] = ARG_HEAP_BASE + ptr_idx * ARG_HEAP_STRIDE
                ptr_idx += 1
            elif sp.kind in ("i8", "i16", "i32", "i64"):
                if pair_sched and 1 <= i <= len(pair_sched):
                    v = pair_sched[i - 1][int_idx]
                elif i < len(int_pool):
                    v = int_pool[(i + s_idx) % len(int_pool)]
                elif i % 3 == 0:
                    v = int_pool[r64 % len(int_pool)]
                else:
                    v = r64
                int_idx += 1
                if sp.kind == "i8":
                    regs[sp.reg] = v & 0xFF
                elif sp.kind == "i16":
                    regs[sp.reg] = v & 0xFFFF
                elif sp.kind == "i32":
                    regs[sp.reg] = v & 0xFFFFFFFF
                else:
                    regs[sp.reg] = v & 0xFFFFFFFFFFFFFFFF
            elif sp.kind == "f32":
                f = (
                    float_pool[(i + s_idx) % len(float_pool)]
                    if i < len(float_pool) * 2
                    else float((r64 % 2000) - 1000) / 10.0
                )
                regs[sp.reg] = _f32_bits(f)
            elif sp.kind == "f64":
                f = (
                    float_pool[(i + s_idx) % len(float_pool)]
                    if i < len(float_pool) * 2
                    else float((r64 % 2000) - 1000) / 10.0
                )
                regs[sp.reg] = _f64_bits(f)

        out.append((seed, mode, use_real_data, regs))
    return out


# ----------------------------------------------------------- top-level API
@dataclass
class EquivResult:
    symbol: str
    target_addr: int
    status: str = "EQUIV"  # "EQUIV" | "DIFF" | "ERROR"
    runs: int = 0
    elapsed_ms: float = 0.0
    ret_kind: str = ""
    seed_base: int = 0
    target_blocks: tuple[int, int] = (0, 0)  # (covered, total)
    ours_blocks: tuple[int, int] = (0, 0)
    problems: list[str] = field(default_factory=list)


def _parse_pin(raw: str | int) -> tuple[int, int | None]:
    """A pin is `0xSEED` or `0xSEED@N`: N is the index of the run that failed (replayed up to N)."""
    if isinstance(raw, int):
        return raw, None
    seed, _, run = raw.partition("@")
    return int(seed, 0), (int(run) if run else None)


def load_regression_pins(path: Path = SEEDS_FILE) -> dict[str, list[tuple[int, int | None]]]:
    """Load pinned killer seeds {symbol: [(seed, failing_run_index_or_None), ...]}."""
    if not path.is_file():
        return {}
    return {sym: [_parse_pin(s) for s in seeds] for sym, seeds in json.loads(path.read_text()).items()}


def load_regression_seeds(path: Path = SEEDS_FILE) -> dict[str, list[int]]:
    """Load pinned killer seeds {symbol: [seed_int, ...]} from config/equiv_seeds.json."""
    return {sym: [s for s, _ in pins] for sym, pins in load_regression_pins(path).items()}


_RUN_IDX_RE = re.compile(r"\brun #(\d+)\b")


def record_regression_seed(symbol: str, seed_base: int, path: Path = SEEDS_FILE, detail: str = "") -> None:
    """Persist a failing seed_base for symbol so future checks always replay it first.

    `detail` is the failure message: its `run #N` is kept so the replay runs far enough to reach
    that run regardless of the per-function time budget.
    """
    data = load_regression_pins(path)
    m = _RUN_IDX_RE.search(detail)
    run = int(m.group(1)) if m else None
    existing = data.setdefault(symbol, [])
    old = next((i for i, (sd, _) in enumerate(existing) if sd == seed_base), None)
    if old is None:
        existing.append((seed_base, run))
    elif run is not None:
        old_run = existing[old][1]
        if old_run is None or old_run < run:
            existing[old] = (seed_base, run)
    path.parent.mkdir(parents=True, exist_ok=True)
    formatted = {
        sym: [f"{sd:#x}" + (f"@{r}" if r is not None else "") for sd, r in pins]
        for sym, pins in sorted(data.items())
    }
    path.write_text(json.dumps(formatted, indent=2) + "\n")


def demote_equiv_marker(src: Path, symbol: str, seed_base: int, detail: str) -> bool:
    """Rewrite `// WBRE_EQUIV <symbol>: <reason>` to `// WBRE_WIP <symbol>: <reason> [demoted ...]`."""
    text = src.read_text(errors="replace")
    short = detail.splitlines()[0].strip()[:120]
    pat = re.compile(
        rf"^([ \t]*//[ \t]*)WBRE_EQUIV([ \t]+{re.escape(symbol)}[ \t]*:[ \t]*[^\n]*?)[ \t]*$",
        re.MULTILINE,
    )
    new_text, n = pat.subn(
        lambda m: f"{m.group(1)}WBRE_WIP{m.group(2)} [demoted seed={seed_base:#x}: {short}]",
        text,
        count=1,
    )
    if n == 0:
        return False
    src.write_text(new_text)
    return True


@dataclass
class _Case:
    seed: int
    mode: str
    use_real_data: bool
    regs: dict[int, int]
    mem_ov: dict[int, bytes]
    call_ret_ov: dict[int, int]
    label: str


def _calls_equal(ct: tuple[int, tuple], co: tuple[int, tuple]) -> bool:
    """Compare two call trace entries, handling unknown/virtual calls via written-arg intersection."""
    if ct[0] != co[0]:
        return False
    at, ao = ct[1], co[1]
    if at and ao and at[0] == "__unk__" and ao[0] == "__unk__":
        common = (at[1] & ao[1]) | {0}
        vt, vo = at[2], ao[2]
        return all(vt[k] == vo[k] for k in common)
    return at == ao


def _compare_traces(
    idx: int,
    case: _Case,
    tr_t: RunTrace,
    tr_o: RunTrace,
    tgt: compare.Target,
    rk: str,
    ours_writes_i8: bool = False,
    target_poison: RunTrace | None = None,
) -> str | None:
    if tr_t.stop.startswith("err:") or tr_o.stop.startswith("err:"):
        return f"run #{idx} ({case.label}): emulator error: target={tr_t.stop} vs ours={tr_o.stop}"
    # Stop reason: both faulting on random garbage pointers in opposite eval order is UB,
    # NOT a semantic diff; one faulting while the other succeeds IS always a diff!
    budget_stops = ("steps", "pages", "calls")
    both_truncated = tr_t.stop in budget_stops and tr_o.stop in budget_stops
    if tr_t.stop != tr_o.stop and not both_truncated:
        both_wild_fault = (
            tr_t.stop.startswith("fault:") and tr_o.stop.startswith("fault:") and 0 not in case.regs.values()
        )
        if not both_wild_fault:
            return f"run #{idx} ({case.label}): stop mismatch: target={tr_t.stop} vs ours={tr_o.stop}"
        return None
    if tr_t.stop.startswith("fault:"):
        # Both faulted at the exact same address: still check prior calls
        if len(tr_t.calls) != len(tr_o.calls) or any(
            not _calls_equal(ct, co) for ct, co in zip(tr_t.calls, tr_o.calls, strict=True)
        ):
            for ci in range(max(len(tr_t.calls), len(tr_o.calls))):
                ct = tr_t.calls[ci] if ci < len(tr_t.calls) else None
                co = tr_o.calls[ci] if ci < len(tr_o.calls) else None
                if ct is None or co is None or not _calls_equal(ct, co):
                    tn = f"{tgt.name_at(ct[0])}({ct[1]})" if ct else "<none>"
                    on = f"{tgt.name_at(co[0])}({co[1]})" if co else "<none>"
                    return f"run #{idx} ({case.label}): call #{ci} before fault differs: target={tn} vs ours={on}"
        return None
    if both_truncated:
        # Both truncated by an execution budget mid-loop (which limit trips first depends on
        # codegen, e.g. instructions per iteration vs pages touched): verify the common call prefix
        n = min(len(tr_t.calls), len(tr_o.calls))
        for ci in range(n):
            if not _calls_equal(tr_t.calls[ci], tr_o.calls[ci]):
                ct, co = tr_t.calls[ci], tr_o.calls[ci]
                tn = f"{tgt.name_at(ct[0])}({ct[1]})"
                on = f"{tgt.name_at(co[0])}({co[1]})"
                return f"run #{idx} ({case.label}): call #{ci} before {tr_t.stop} differs: target={tn} vs ours={on}"
        return None
    # External call sequence + live arguments
    if len(tr_t.calls) != len(tr_o.calls) or any(
        not _calls_equal(ct, co) for ct, co in zip(tr_t.calls, tr_o.calls, strict=True)
    ):
        for ci in range(max(len(tr_t.calls), len(tr_o.calls))):
            ct = tr_t.calls[ci] if ci < len(tr_t.calls) else None
            co = tr_o.calls[ci] if ci < len(tr_o.calls) else None
            if ct is None or co is None or not _calls_equal(ct, co):
                tn = f"{tgt.name_at(ct[0])}({ct[1]})" if ct else "<none>"
                on = f"{tgt.name_at(co[0])}({co[1]})" if co else "<none>"
                return f"run #{idx} ({case.label}): call #{ci} differs: target={tn} vs ours={on}"
    # Observable memory writes
    if tr_t.dirty_pages.keys() != tr_o.dirty_pages.keys():
        only_t = sorted(tr_t.dirty_pages.keys() - tr_o.dirty_pages.keys())
        only_o = sorted(tr_o.dirty_pages.keys() - tr_t.dirty_pages.keys())
        return (
            f"run #{idx} ({case.label}): written pages differ: "
            f"target_only={[hex(p) for p in only_t[:4]]} ours_only={[hex(p) for p in only_o[:4]]}"
        )
    poison_valid = (
        target_poison is not None
        and target_poison.stop == tr_t.stop
        and len(target_poison.calls) == len(tr_t.calls)
        and all(_calls_equal(ct, cp) for ct, cp in zip(tr_t.calls, target_poison.calls, strict=True))
        and target_poison.dirty_pages.keys() == tr_t.dirty_pages.keys()
    )
    for p, bt in tr_t.dirty_pages.items():
        bo = tr_o.dirty_pages[p]
        if bt != bo:
            bt_p = target_poison.dirty_pages[p] if poison_valid and target_poison is not None else None
            off = next(
                (k for k in range(PAGE) if bt[k] != bo[k] and (bt_p is None or bt[k] == bt_p[k])),
                None,
            )
            if off is not None:
                return (
                    f"run #{idx} ({case.label}): memory write differs at {p + off:#x}: "
                    f"target={bt[off : off + 8].hex()} vs ours={bo[off : off + 8].hex()}"
                )
    # Return value & ABI preservation on normal return
    if tr_t.stop == "ret":
        ret_match = tr_t.ret_val == tr_o.ret_val
        # If target returned a bool/byte zero-extended into eax (0..255) while ours used `setcc al`
        # (leaving upper 24 bits of eax dirty), compare the low byte ONLY when target fits in 0..255
        # (cannot be cheated for an int return because any target value >255 or <0 immediately fails!).
        if not ret_match and rk == "i32" and ours_writes_i8 and 0 <= tr_t.ret_val <= 0xFF:
            ret_match = (tr_t.ret_val & 0xFF) == (tr_o.ret_val & 0xFF)
        if not ret_match:
            return (
                f"run #{idx} ({case.label}): return ({rk}) differs: "
                f"target={tr_t.ret_val:#x} vs ours={tr_o.ret_val:#x}"
            )
        if tr_t.callee_saved != tr_o.callee_saved:
            return f"run #{idx} ({case.label}): callee-saved/rsp mismatch"
    return None


_TARGET_CONST_CACHE: dict[tuple[int, int], tuple[list[int], list[float], set[int], set[int]]] = {}
_FN_PREP_CACHE: dict[tuple, tuple] = {}
_SANDBOX_TLS = threading.local()


def _check_equiv_once(
    fn: compare.ObjFunc,
    tgt: compare.Target,
    addr: int,
    size: int,
    *,
    syms: SymIndex,
    runs: int,
    budget_ms: float,
    ret_kind: str | None,
    seed_base: int,
    opcode: int | None = None,
) -> EquivResult:
    t0 = time.perf_counter()
    res = EquivResult(fn.name, addr, seed_base=seed_base)

    prep_k = (id(tgt), fn.name, addr, size, len(fn.code), hash(fn.code))
    cached_prep = _FN_PREP_CACHE.get(prep_k)
    if cached_prep is not None:
        (
            loaded,
            t_ints,
            t_floats,
            t_bbs,
            o_ints,
            o_floats,
            o_bbs,
            t_inline,
            o_inline,
            inferred_rk,
            ours_writes_i8,
            scans,
            readers,
        ) = cached_prep
    else:
        loaded = load_obj_function(fn, tgt)
        if loaded.unresolved:
            res.status = "ERROR"
            res.problems.append(
                f"unresolved relocations in .o: {', '.join(sorted(set(loaded.unresolved))[:8])}"
            )
            res.elapsed_ms = (time.perf_counter() - t0) * 1000
            return res

        target_code = tgt.img.read(addr, size)
        if len(target_code) != size:
            res.status = "ERROR"
            res.problems.append(f"could not read {size} bytes at {addr:#x}")
            res.elapsed_ms = (time.perf_counter() - t0) * 1000
            return res

        ck = (addr, size)
        cached_t = _TARGET_CONST_CACHE.get(ck)
        if cached_t is None:
            cached_t = harvest_constants(target_code, addr, tgt)
            _TARGET_CONST_CACHE[ck] = cached_t
        t_ints, t_floats, t_callees, t_bbs = cached_t
        o_ints, o_floats, o_direct_callees, o_bbs = harvest_constants(loaded.all_code, loaded.entry, tgt)
        o_callees = loaded.ext_callees | o_direct_callees

        # Allow stepping into small internal .text helpers that only ONE side calls (inlining diff)
        # Never inline PLT / external library calls!
        text_sec = tgt.img.sections.get(".text")
        text_lo = text_sec["sh_addr"] if text_sec else 0
        text_hi = text_lo + text_sec["sh_size"] if text_sec else 0

        def _inlineable(cands: set[int]) -> set[int]:
            out: set[int] = set()
            for c in cands:
                if not syms.is_plt(c) and text_lo <= c < text_hi:
                    sz = syms.size_at(c)
                    if sz and sz <= MAX_INLINE_HELPER_SIZE:
                        out.add(c)
            return out

        t_inline = _inlineable(t_callees - o_callees)
        o_inline = _inlineable(o_callees - t_callees)
        # A helper one side steps into may itself call what the other side calls directly (target calls
        # vector::push_back, which calls _M_emplace_back_aux; ours inlines push_back and calls
        # _M_emplace_back_aux): that callee is the same call one level deeper, so neither side may step
        # into it, or ours runs its body (operator new on garbage) where the target traps the call.
        o_inline -= syms.direct_callees(t_inline)
        t_inline -= syms.direct_callees(o_inline)
        # If ours calls a t_inline helper indirectly via a hardcoded address constant
        # (e.g. `((bool (*)(int))0x9de0ec)(x)` -> `mov eax, 0x9de0ec; call rax`), harvest_constants
        # only saw it in t_callees, not o_callees; map t_inline in sb_o too so both sides step into it.
        o_inline |= t_inline

        scans = {}
        ghidra_rtype = syms.ghidra_return_type(addr)
        inferred_rk, ours_writes_i8 = infer_return_kind(
            fn.name, target_code, loaded.all_code, ghidra_rtype, scans
        )
        value_kinds = {"i8", "i16", "i32", "i64", "f32", "f64"}
        readers = None
        if inferred_rk == "void" and ghidra_rtype == "void" and scans.get("target", set()) & value_kinds:
            # Ghidra often types float/vector returns as `void` (e.g. Agent::get_weapon_quality). When the
            # original's ret paths write a return register and its callers read it, the code wins.
            readers = syms.callers_reading_return(addr)
            if readers:
                inferred_rk, ours_writes_i8 = infer_return_kind(
                    fn.name, target_code, loaded.all_code, None, scans
                )
                if inferred_rk in ("xmm01", "f64") and not syms.callers_reading_return(
                    addr, families=("xmm1",)
                ):
                    # xmm1 is scratch on the ret path, not the second half of a vector: a scalar return
                    inferred_rk = "f32" if "f32" in scans["target"] else "f64"
        elif (
            inferred_rk in ("i8", "i16", "i32", "i64", "f32", "f64", "xmm01")
            and (
                ghidra_rtype in (None, "void") or ghidra_rtype.startswith("undefined")
            )  # undefinedN: a Ghidra guess
            and syms.return_unused(addr, ("rax",) if inferred_rk.startswith("i") else ("xmm0", "xmm1"))
        ):
            # e.g. rglScene::get_neighbour_ai_mesh_face_for_position_aux: rax holds a leftover pointer on
            # the ret path, but no caller reads it, so it is not part of the behaviour
            inferred_rk = "void"
        if len(_FN_PREP_CACHE) >= 16:
            _FN_PREP_CACHE.clear()
        _FN_PREP_CACHE[prep_k] = (
            loaded,
            t_ints,
            t_floats,
            t_bbs,
            o_ints,
            o_floats,
            o_bbs,
            t_inline,
            o_inline,
            inferred_rk,
            ours_writes_i8,
            scans,
            readers,
        )
    value_kinds = {"i8", "i16", "i32", "i64", "f32", "f64"}
    rk = ret_kind or inferred_rk
    res.ret_kind = rk
    # Static ABI check, independent of coverage: the original's callers read its return register and
    # its own ret paths write one, but no ret path of ours does (e.g. a `bool` reconstructed as `void`:
    # ours returns whatever the last call left in eax, which only a run down the right path exposes).
    if (
        rk != "void"
        and scans.get("target", set()) & value_kinds
        and not scans.get("ours", set()) & value_kinds
    ):
        if readers is None:
            readers = syms.callers_reading_return(addr)
        if readers:
            res.status = "DIFF"
            res.problems.append(
                f"return value missing: the original returns {rk} on its ret paths and its callers read it "
                f"(e.g. call site {readers[0]:#x}), but ours writes no return register: declare the real return type"
            )
            res.elapsed_ms = (time.perf_counter() - t0) * 1000
            return res
    arg_specs = syms.arg_specs(addr)
    live_arg_regs = frozenset(sp.reg for sp in arg_specs) if arg_specs is not None else None
    all_ints = sorted(set(t_ints) | set(o_ints))
    all_floats = sorted(set(t_floats) | set(o_floats))

    # Phase 1: diverse seed batch; Phase 2: coverage-guided field/call-return mutations!
    seed_runs = min(runs, max(16, runs // 3))
    seed_sched = generate_inputs(arg_specs, all_ints, all_floats, seed_runs, seed_base=seed_base)

    # Reuse Sandbox instances on the same thread across repeated trials / per-opcode checks
    # of the exact same (fn, target) pair (avoids remapping 200KB+ of code & 256KB stack).
    sb_key = (prep_k, id(syms))
    cached_sb = getattr(_SANDBOX_TLS, "entry", None)
    if cached_sb is not None and cached_sb[0] == sb_key:
        sb_t, sb_o = cached_sb[1]
    else:
        sb_t = Sandbox(
            entry=addr,
            code_lo=addr,
            code_hi=addr + size,
            tgt=tgt,
            syms=syms,
            inline_helpers=t_inline,
            rodata_ranges=[],
            is_ours=False,
            guard=(addr, addr + size),
        )
        sb_o = Sandbox(
            entry=loaded.entry,
            code_lo=loaded.code_lo,
            code_hi=loaded.code_hi,
            tgt=tgt,
            syms=syms,
            inline_helpers=o_inline,
            rodata_ranges=loaded.rodata_ranges,
            is_ours=True,
            loaded_obj=loaded,
            guard=(addr, addr + size),
        )
        _SANDBOX_TLS.entry = (sb_key, (sb_t, sb_o))

    # Same base assignment as generate_inputs: the i-th pointer arg lives at ARG_HEAP_BASE + i * stride
    ptr_specs = [sp for sp in (arg_specs or []) if sp.kind == "ptr"]
    plain_pages = frozenset(ARG_HEAP_BASE + i * ARG_HEAP_STRIDE for i, sp in enumerate(ptr_specs) if sp.plain)
    sb_t.plain_arg_pages = sb_o.plain_arg_pages = plain_pages

    cov_t: set[int] = set()
    cov_o: set[int] = set()
    init_cases: list[_Case] = []
    for s_idx, (seed, mode, use_real_data, regs) in enumerate(seed_sched):
        init_ov: dict[int, bytes] = {}
        if opcode is not None:
            rdi_val = regs.get(UC_X86_REG_RDI, 0)
            if rdi_val:
                flags = (0, 0x40000000, 0x80000000, 0xC0000000)[s_idx & 3]
                n_params = (2, 3, 4, 5, 0, 1, 6, 4)[s_idx & 7]
                err_flag = 1 if s_idx == len(seed_sched) - 1 else 0
                init_ov[rdi_val] = struct.pack("<I", flags | opcode)
                init_ov[rdi_val + 8] = struct.pack("<i", n_params)
                init_ov[0x44DF094] = struct.pack("<i", err_flag)
        init_cases.append(_Case(seed, mode, use_real_data, regs, init_ov, {}, mode))
    seed_queue: deque[_Case] = deque(init_cases)
    mut_queue: deque[_Case] = deque()  # LIFO frontier mutations so deep new reads aren't starved!
    mutated_keys: set[tuple] = set()
    seen_read_addrs: set[int] = set()
    next_ptr_slot = 0
    idx = 0

    def _enqueue_mutations(base_case: _Case, tr_t: RunTrace) -> None:
        nonlocal next_ptr_slot
        # Prioritize newly discovered read addresses first so deep guards get cracked immediately!
        new_reads = [r for r in tr_t.reads if r[0] not in seen_read_addrs]
        old_reads = [r for r in tr_t.reads if r[0] in seen_read_addrs]
        for r_addr, _ in new_reads:
            seen_read_addrs.add(r_addr)
        ordered_reads = (new_reads + old_reads)[:20]

        const_4b = [0, 1, -1, 2] + [c for c in all_ints[:6] if -0x7FFFFFFF <= c <= 0x7FFFFFFF]
        added: list[_Case] = []
        for r_addr, r_sz in ordered_reads:
            if sb_t._is_rodata(r_addr):
                continue
            if opcode is not None:
                rdi_val = base_case.regs.get(UC_X86_REG_RDI, 0)
                if rdi_val and (rdi_val <= r_addr < rdi_val + 12):
                    continue
            vals: list[tuple[dict[int, bytes], str]] = []
            if r_sz == 1:
                for v in (0, 1, 2):
                    vals.append(({r_addr: bytes((v,))}, f"m1:{r_addr:#x}={v}"))
            elif r_sz == 2:
                for v in (0, 1, 0xFFFF):
                    vals.append(({r_addr: struct.pack("<H", v)}, f"m2:{r_addr:#x}={v}"))
            elif r_sz == 4:
                for v in const_4b[:6]:
                    vals.append(({r_addr: struct.pack("<i", v)}, f"m4:{r_addr:#x}={v}"))
                if all_floats:
                    vals.append(({r_addr: struct.pack("<f", all_floats[0])}, f"mf:{r_addr:#x}"))
            elif r_sz == 8:
                next_ptr_slot += 1
                vp = SYNTH_PTR_BASE + 0x0800_0000 + (next_ptr_slot & 0x3FF) * 0x2000
                vals.append(({r_addr: struct.pack("<Q", 0)}, f"m8:{r_addr:#x}=0"))
                vals.append(({r_addr: struct.pack("<Q", vp)}, f"m8:{r_addr:#x}=ptr"))
                # std::vector [begin, end] pair (2 elements of 8B or 4 elements of 4B -> unlocks vector loops!)
                vals.append(
                    (
                        {r_addr: struct.pack("<QQ", vp, vp + 16)},
                        f"mvec:{r_addr:#x}",
                    )
                )
            for delta, tag in vals:
                k = (len(base_case.mem_ov), tag)
                if k in mutated_keys:
                    continue
                mutated_keys.add(k)
                merged = dict(base_case.mem_ov)
                merged.update(delta)
                added.append(
                    _Case(
                        base_case.seed,
                        base_case.mode,
                        base_case.use_real_data,
                        base_case.regs,
                        merged,
                        base_case.call_ret_ov,
                        tag,
                    )
                )
        # Mutate call return values from this frontier run (unlocks `if (callee() == 0)` guards!)
        for ci in range(min(len(tr_t.calls), 8)):
            if ci in base_case.call_ret_ov:
                continue
            next_ptr_slot += 1
            vp = SYNTH_PTR_BASE + 0x0C00_0000 + (next_ptr_slot & 0x3FF) * 0x2000
            for rv, rname in ((0, "0"), (1, "1"), (0xFFFFFFFFFFFFFFFF, "-1"), (vp, "ptr")):
                k = ("call", ci, rname, len(base_case.call_ret_ov))
                if k in mutated_keys:
                    continue
                mutated_keys.add(k)
                new_cr = dict(base_case.call_ret_ov)
                new_cr[ci] = rv
                added.append(
                    _Case(
                        base_case.seed,
                        base_case.mode,
                        base_case.use_real_data,
                        base_case.regs,
                        base_case.mem_ov,
                        new_cr,
                        f"cret#{ci}={rname}",
                    )
                )
        # Push newly discovered frontier mutations to the front (keeping their internal priority order)
        for mc in reversed(added):
            mut_queue.appendleft(mc)

    while (seed_queue or mut_queue) and idx < runs:
        elapsed = (time.perf_counter() - t0) * 1000
        if idx >= 16 and elapsed >= budget_ms:
            # Under load the budget can run out before any path past the entry is found (the
            # coverage guard below would then flake ERROR): give a starved run up to 8x longer.
            starved = len(t_bbs) >= 4 and len(cov_t & t_bbs) <= 1
            if not starved or elapsed >= budget_ms * 8:
                break
        # Run initial diverse seeds first, then LIFO frontier mutations
        case = seed_queue.popleft() if seed_queue else mut_queue.popleft()
        # Trace memory reads on initial seeds and while coverage is incomplete
        need_cov = len(cov_t & t_bbs) < len(t_bbs)
        tr_t = sb_t.run(
            seed=case.seed,
            mode=case.mode,
            use_real_data=case.use_real_data,
            regs=case.regs,
            int_pool=all_ints,
            float_pool=all_floats,
            ret_kind=rk,
            mem_overrides=case.mem_ov,
            call_ret_overrides=case.call_ret_ov,
            trace_reads=need_cov and idx < (runs * 3) // 4,
        )
        tr_o = sb_o.run(
            seed=case.seed,
            mode=case.mode,
            use_real_data=case.use_real_data,
            regs=case.regs,
            int_pool=all_ints,
            float_pool=all_floats,
            ret_kind=rk,
            mem_overrides=case.mem_ov,
            call_ret_overrides=case.call_ret_ov,
            trace_reads=False,
        )
        new_blocks = (tr_t.blocks & t_bbs) - cov_t
        cov_t |= tr_t.blocks
        cov_o |= tr_o.blocks
        idx += 1
        res.runs = idx

        err = _compare_traces(idx - 1, case, tr_t, tr_o, tgt, rk, ours_writes_i8)
        if err is not None and "memory write differs at " in err and tr_t.stop == "ret":
            # Only on a memory-write diff: re-run target with poisoned uninitialized ABI state
            # (stack, non-arg regs, callee-saved regs, post-call scratch). Any byte where target
            # itself changes between 0x00 and 0xA5 is proven uninitialized (e.g. rglVec3::w padding).
            tr_t_p = sb_t.run(
                seed=case.seed,
                mode=case.mode,
                use_real_data=case.use_real_data,
                regs=case.regs,
                int_pool=all_ints,
                float_pool=all_floats,
                ret_kind=rk,
                mem_overrides=case.mem_ov,
                call_ret_overrides=case.call_ret_ov,
                trace_reads=False,
                uninit_poison=0xA5,
                live_arg_regs=live_arg_regs,
            )
            err = _compare_traces(idx - 1, case, tr_t, tr_o, tgt, rk, ours_writes_i8, target_poison=tr_t_p)
        if err is not None:
            res.status = "DIFF"
            res.problems.append(err)
            break

        # Frontier expansion: whenever a run discovers new target blocks, schedule targeted mutations!
        if new_blocks and need_cov:
            _enqueue_mutations(case, tr_t)

    res.target_blocks = (len(cov_t & t_bbs), len(t_bbs))
    res.ours_blocks = (len(cov_o & o_bbs), len(o_bbs))
    # Anti-cheat guard: refuse EQUIV if a multi-block function only ever executed a single basic block
    if res.status == "EQUIV" and res.target_blocks[1] >= 4 and res.target_blocks[0] <= 1:
        res.status = "ERROR"
        res.problems.append(
            f"insufficient coverage: only {res.target_blocks[0]}/{res.target_blocks[1]} target blocks executed"
        )
    res.elapsed_ms = (time.perf_counter() - t0) * 1000
    return res


def check_equiv(
    fn: compare.ObjFunc,
    tgt: compare.Target,
    addr: int,
    size: int,
    *,
    syms: SymIndex | None = None,
    runs: int = DEFAULT_RUNS,
    budget_ms: float = DEFAULT_BUDGET_MS,
    ret_kind: str | None = None,
    seed_base: int | None = None,
    seeds_file: Path | None = SEEDS_FILE,
    trials: int = 1,
    opcode: int | None = None,
) -> EquivResult:
    """Verify behavioral equivalence using pinned regression seeds (if any) + fresh random seed(s).

    Pass an explicit `seed_base` to reproduce a specific run deterministically; omit it
    to draw `trials` fresh cryptographic random 64-bit seeds on every call.
    """
    if syms is None:
        syms = SymIndex(tgt, wbre_config.DATA)

    # Replay any pinned regression seeds first so a previously demoted bug can never sneak back in.
    if seed_base is None and seeds_file is not None:
        seed_key = f"{fn.name}#op={opcode}" if opcode is not None else fn.name
        pinned = load_regression_pins(seeds_file).get(seed_key, [])
        for p_seed, p_run in pinned:
            # A pin with a run index replays at least up to that run, ignoring the time budget.
            r = _check_equiv_once(
                fn,
                tgt,
                addr,
                size,
                syms=syms,
                runs=runs if p_run is None else max(runs, p_run + 1),
                budget_ms=budget_ms if p_run is None else float("inf"),
                ret_kind=ret_kind,
                seed_base=p_seed,
                opcode=opcode,
            )
            if r.status != "EQUIV":
                return r

    if seed_base is not None:
        return _check_equiv_once(
            fn,
            tgt,
            addr,
            size,
            syms=syms,
            runs=runs,
            budget_ms=budget_ms,
            ret_kind=ret_kind,
            seed_base=seed_base & 0xFFFFFFFFFFFFFFFF,
            opcode=opcode,
        )

    n_trials = max(1, trials)
    last: EquivResult | None = None
    total_ms = 0.0
    total_runs = 0
    for _ in range(n_trials):
        r = _check_equiv_once(
            fn,
            tgt,
            addr,
            size,
            syms=syms,
            runs=runs,
            budget_ms=budget_ms,
            ret_kind=ret_kind,
            seed_base=secrets.randbits(64),
            opcode=opcode,
        )
        total_ms += r.elapsed_ms
        total_runs += r.runs
        if r.status != "EQUIV":
            return r
        last = r
    assert last is not None
    last.elapsed_ms = total_ms
    last.runs = total_runs
    return last


def render(res: EquivResult) -> str:
    tb_c, tb_n = res.target_blocks
    ob_c, ob_n = res.ours_blocks
    lines = [
        (
            f"{res.status} {res.symbol} @ {res.target_addr:#x}  "
            f"({res.runs} runs, {res.elapsed_ms:.1f}ms, ret={res.ret_kind}, "
            f"seed={res.seed_base:#x}, cov target={tb_c}/{tb_n} ours={ob_c}/{ob_n})"
        )
    ]
    lines += [f"  problem: {p}" for p in res.problems]
    return "\n".join(lines)


def audit_repo(
    root: Path = wbre_config.ROOT,
    *,
    target_path: Path | None = None,
    units_path: Path | None = None,
    demote: bool = False,
    max_seconds: float = 10.0,
    runs: int = 128,
    budget_ms: float = 400.0,
    jobs: int | None = None,
    seeds_file: Path | None = None,
) -> dict:
    """Re-fuzz WBRE_EQUIV functions in `root` with fresh random seeds within a wall-clock budget.

    Shuffles files so repeated post-merge audits rotate across the whole codebase even when
    hundreds of WBRE_EQUIV functions exist. With `demote=True`, any failing function is
    rewritten to `WBRE_WIP` and its killer seed is pinned in `config/equiv_seeds.json`.
    """
    t0 = time.perf_counter()
    deadline = t0 + max_seconds
    seeds_path = seeds_file or (root / "config" / "equiv_seeds.json")

    cxx_files = sorted((root / "src").rglob("*.cpp")) + [
        f for f in lint_src.files([root / "src", root / "include"]) if f.suffix in build_wbre.HEADER_SUFFIXES
    ]
    by_file: list[tuple[Path, list[str]]] = []
    total_marked = 0
    for p in cxx_files:
        syms_in_file = sorted(lint_src.equiv_markers(p.read_text(errors="replace")))
        if syms_in_file:
            by_file.append((p, syms_in_file))
            total_marked += len(syms_in_file)

    if not by_file:
        return {
            "ok": True,
            "total": 0,
            "checked": 0,
            "passed": 0,
            "failed": [],
            "demoted": [],
            "elapsed_s": round(time.perf_counter() - t0, 3),
        }

    secrets.SystemRandom().shuffle(by_file)
    cfg = build_wbre.load_build_config()
    u_path = units_path or (wbre_config.DATA / "units.json")
    t_path = target_path or wbre_config.require_target(wbre_config.load())
    tgt = compare.Target(t_path, u_path)
    syms_idx = SymIndex(tgt, wbre_config.DATA)
    gxx = str(wbre_config.ROOT / "tools" / "bin" / "wbre-g++")
    n_jobs = jobs or min(6, os.cpu_count() or 4)

    work_dir = root / "build" / f"equiv_audit_{os.getpid()}"
    work_dir.mkdir(parents=True, exist_ok=True)
    checked = 0
    passed = 0
    failed: list[dict] = []
    demoted: list[str] = []

    def _compile_one(item: tuple[Path, list[str]]) -> tuple[Path, list[str], Path | None]:
        p, syms_list = item
        if time.perf_counter() >= deadline:
            return p, syms_list, None
        header = p.suffix not in {".c", ".cc", ".cpp", ".cxx"}
        flags = [
            *cfg["flags"]["src"],
            *build_wbre.tu_flags(cfg, p),
            *(build_wbre.HEADER_FLAGS if header else []),
        ]
        rel_tag = p.relative_to(root).as_posix().replace("/", "_").replace(".", "_")
        obj = work_dir / f"{rel_tag}.o"
        r = subprocess.run(
            [gxx, *flags, "-c", str(p), "-o", str(obj)],
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
        )
        return p, syms_list, obj if r.returncode == 0 else None

    try:
        # Compile and fuzz in small waves so compilation never starves fuzzing as the number of
        # WBRE_EQUIV files grows (O(wave_size) compile overhead before the first function is checked).
        wave_size = min(n_jobs, 6)
        with ThreadPoolExecutor(max_workers=n_jobs) as ex:
            for i in range(0, len(by_file), wave_size):
                if time.perf_counter() >= deadline:
                    break
                compiled = list(ex.map(_compile_one, by_file[i : i + wave_size]))
                tasks: list[tuple[Path, compare.ObjFile, str, int, int]] = []
                for p, syms_list, obj_path in compiled:
                    if obj_path is None:
                        continue
                    of = compare.ObjFile(obj_path)
                    for sym in syms_list:
                        loc = tgt.locate(sym)
                        if loc is not None:
                            tasks.append((p, of, sym, loc[0], loc[1]))
                secrets.SystemRandom().shuffle(tasks)

                for p, of, sym, ea, sz in tasks:
                    if time.perf_counter() >= deadline:
                        break
                    try:
                        fn = of.func(sym)
                    except KeyError:
                        continue
                    rem_ms = max(50.0, min(budget_ms, (deadline - time.perf_counter()) * 1000.0))
                    if sym == "_ZN9Operation3runEPxRKiRi":
                        impl_ops = list(op_slice.implemented_opcodes(root))
                        secrets.SystemRandom().shuffle(impl_ops)
                        for op in impl_ops[:6]:
                            if time.perf_counter() >= deadline:
                                break
                            rem_ms = max(50.0, min(budget_ms, (deadline - time.perf_counter()) * 1000.0))
                            seed_key = f"{sym}#op={op}"
                            res = check_equiv(
                                fn,
                                tgt,
                                ea,
                                sz,
                                syms=syms_idx,
                                runs=runs,
                                budget_ms=rem_ms,
                                seed_base=None,
                                seeds_file=seeds_path,
                                opcode=op,
                            )
                            checked += 1
                            if res.status == "EQUIV":
                                passed += 1
                            else:
                                prob = res.problems[0] if res.problems else res.status
                                failed.append(
                                    {
                                        "file": p.relative_to(root).as_posix(),
                                        "symbol": seed_key,
                                        "status": res.status,
                                        "seed": f"{res.seed_base:#x}",
                                        "problem": prob,
                                    }
                                )
                                if demote and res.status in ("DIFF", "ERROR"):
                                    record_regression_seed(seed_key, res.seed_base, seeds_path, prob)
                        continue
                    res = check_equiv(
                        fn,
                        tgt,
                        ea,
                        sz,
                        syms=syms_idx,
                        runs=runs,
                        budget_ms=rem_ms,
                        seed_base=None,
                        seeds_file=seeds_path,
                    )
                    checked += 1
                    if res.status == "EQUIV":
                        passed += 1
                    else:
                        prob = res.problems[0] if res.problems else res.status
                        failed.append(
                            {
                                "file": p.relative_to(root).as_posix(),
                                "symbol": sym,
                                "status": res.status,
                                "seed": f"{res.seed_base:#x}",
                                "problem": prob,
                            }
                        )
                        if (
                            demote
                            and res.status in ("DIFF", "ERROR")
                            and demote_equiv_marker(p, sym, res.seed_base, prob)
                        ):
                            record_regression_seed(sym, res.seed_base, seeds_path, prob)
                            demoted.append(sym)
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)

    return {
        "ok": not failed,
        "total": total_marked,
        "checked": checked,
        "passed": passed,
        "failed": failed,
        "demoted": sorted(demoted),
        "elapsed_s": round(time.perf_counter() - t0, 3),
    }


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj", nargs="?", type=Path)
    ap.add_argument("symbol", nargs="?", help="mangled function name in the object")
    ap.add_argument("--target", type=Path, help="linked executable (default: pinned game binary)")
    ap.add_argument("--units", type=Path, default=wbre_config.DATA / "units.json")
    ap.add_argument("--runs", type=int, default=DEFAULT_RUNS)
    ap.add_argument("--budget-ms", type=float, default=DEFAULT_BUDGET_MS)
    ap.add_argument("--seed", help="explicit 64-bit seed (hex or int) to reproduce a run deterministically")
    ap.add_argument("--opcode", help="pin Operation::run opcode (int/hex) for per-opcode EQUIV check")
    ap.add_argument("--ret", help="override return kind (void|i8|i16|i32|i64|f32|f64)")
    ap.add_argument(
        "--audit", action="store_true", help="fuzz WBRE_EQUIV functions in the repo with fresh seeds"
    )
    ap.add_argument(
        "--demote", action="store_true", help="with --audit: demote failing WBRE_EQUIV -> WBRE_WIP"
    )
    ap.add_argument(
        "--max-seconds", type=float, default=10.0, help="with --audit: wall-clock cap (default: 10s)"
    )
    ap.add_argument("--root", type=Path, default=wbre_config.ROOT, help="with --audit: repo root")
    ap.add_argument("-j", "--jobs", type=int, default=None, help="with --audit: parallel compile workers")
    ap.add_argument("--json", type=Path, nargs="?", const=Path("-"), help="write JSON (stdout if no path)")
    a = ap.parse_args(argv)

    if a.audit:
        report = audit_repo(
            a.root.resolve(),
            target_path=a.target,
            units_path=a.units if a.target is None else None,
            demote=a.demote,
            max_seconds=a.max_seconds,
            runs=max(a.runs, 128),
            budget_ms=max(a.budget_ms, 400.0),
            jobs=a.jobs,
        )
        if a.json is not None:
            payload = json.dumps(report, indent=1)
            if str(a.json) == "-":
                print(payload)
            else:
                a.json.write_text(payload)
        else:
            print(
                f"equiv audit: {'PASS' if report['ok'] else 'FAIL'}  "
                f"{report['checked']}/{report['total']} checked, {report['passed']} EQUIV, "
                f"{len(report['failed'])} failed, {len(report['demoted'])} demoted ({report['elapsed_s']:.1f}s)"
            )
            for item in report["failed"]:
                print(
                    f"  {item['status']} {item['symbol']} ({item['file']}) "
                    f"seed={item['seed']}: {item['problem']}"
                )
        return 0 if report["ok"] else 1

    if a.obj is None or a.symbol is None:
        ap.error("obj and symbol are required unless --audit is specified")

    target = a.target or wbre_config.require_target(wbre_config.load())
    tgt = compare.Target(target, a.units if a.target is None else None)
    fn = compare.ObjFile(a.obj).func(a.symbol)
    loc = tgt.locate(a.symbol)
    if loc is None:
        raise SystemExit(f"{a.symbol!r} not found in target")
    seed_val = int(a.seed, 0) if a.seed is not None else None
    op_val = int(a.opcode, 0) if a.opcode is not None else None
    res = check_equiv(
        fn,
        tgt,
        *loc,
        runs=a.runs,
        budget_ms=a.budget_ms,
        ret_kind=a.ret,
        seed_base=seed_val,
        opcode=op_val,
    )
    if a.json is not None:
        payload = json.dumps(res.__dict__, indent=1)
        if str(a.json) == "-":
            print(payload)
        else:
            a.json.write_text(payload)
    else:
        print(render(res))
    return 0 if res.status == "EQUIV" else 1


if __name__ == "__main__":
    sys.exit(main())
