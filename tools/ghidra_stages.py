"""Ghidra-side stages for tools/ghidra_export.py. Importing this needs a started JVM (pyghidra.start())."""

from __future__ import annotations

import sqlite3
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import pyghidra
from ghidra.app.decompiler import DecompileOptions, DecompInterface
from ghidra.program.model.address import AddressSet
from ghidra.program.model.data import (
    CategoryPath,
    DataTypeConflictHandler,
    FunctionDefinitionDataType,
    PointerDataType,
    StructureDataType,
)
from ghidra.program.model.listing import Function, ParameterImpl, VariableUtilities
from ghidra.program.model.symbol import SourceType
from java.io import File

CAT_CLASSES = CategoryPath("/wbre/classes")
CAT_VTBL = CategoryPath("/wbre/vtables")


def import_program(project, target: Path, name: str) -> None:
    data = project.getProjectData()
    old = data.getFile("/" + name)
    if old is not None:
        old.delete()
    monitor = pyghidra.task_monitor()
    with pyghidra.program_loader().project(project).source(File(str(target))).name(name).load() as res:
        res.save(monitor)


def analyze(program) -> None:
    with pyghidra.transaction(program, "analyze"):
        pyghidra.analyze(program, pyghidra.task_monitor())


def _addr(program, a: int):
    return program.getAddressFactory().getDefaultAddressSpace().getAddress(a)


def _class_of(demangled: str) -> str | None:
    """'vtable for A::B<int>' -> 'A::B<int>'."""
    return demangled.removeprefix("vtable for ") if demangled.startswith("vtable for ") else None


def _short(dem: str) -> str:
    """Method name from a demangled symbol: 'A::b(int) const' -> 'b'."""
    depth = 0
    cut = len(dem)
    for i in range(len(dem) - 1, -1, -1):  # strip the parameter list (last top-level '(...)')
        c = dem[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if depth == 0:
                cut = i
                break
    head = dem[:cut]
    depth = 0
    for i in range(len(head) - 1, 0, -1):
        c = head[i]
        if c in ">)":
            depth += 1
        elif c in "<(":
            depth -= 1
        elif depth == 0 and head[i - 1 : i + 1] == "::":
            return head[i + 1 :]
    return head


def _ident(s: str) -> str:
    out = "".join(c if c.isalnum() or c == "_" else "_" for c in s)
    return out if out and not out[0].isdigit() else "_" + out


def apply_types(program, symdb: Path, units: list[dict]) -> None:
    db = sqlite3.connect(symdb)
    fm = program.getFunctionManager()
    dtm = program.getDataTypeManager()
    ptr = dtm.resolve(PointerDataType(dtm), None)
    sizes = {int(u["addr"], 16): u["size"] for u in units}
    with pyghidra.transaction(program, "wbre functions"):
        # A function at every unit (.eh_frame FDE) start; where analysis merged a unit into the
        # preceding function, trim that one to its own FDE range first. Symbolized ones get
        # their dynsym name if Ghidra left a FUN_ name.
        for u in units:
            if u["section"] == ".plt":
                continue
            start = int(u["addr"], 16)
            a = _addr(program, start)
            f = fm.getFunctionAt(a)
            if f is None:
                outer = fm.getFunctionContaining(a)
                if outer is not None:
                    o = outer.getEntryPoint().getOffset()
                    if o in sizes:
                        try:
                            outer.setBody(_body(program, outer.getEntryPoint(), sizes[o]))
                        except Exception as e:  # noqa: BLE001
                            print(f"  could not trim {o:#x}: {e}")
                name = u["symbol"] or f"FUN_{start:08x}"
                try:
                    f = fm.createFunction(name, a, _body(program, a, u["size"]), SourceType.IMPORTED)
                except Exception as e:  # noqa: BLE001 - overlapping bodies etc.
                    print(f"  no function at {u['addr']}: {e}")
                    continue
            if u["symbol"] and f.getName().startswith("FUN_"):
                f.setName(u["symbol"], SourceType.IMPORTED)

    funcs = {
        addr: (sym, dem) for addr, sym, dem in db.execute("select addr, symbol, demangled from functions")
    }
    vtables = list(db.execute("select addr, demangled from vtables order by addr"))
    raw: dict[int, list[tuple[int, int, int | None]]] = {}
    for vt, idx, value, tf in db.execute(
        "select vtable, idx, value, target_func from vtable_slots order by idx"
    ):
        raw.setdefault(vt, []).append((idx, value, tf))
    db.close()

    with pyghidra.transaction(program, "wbre class types"):
        # Start from no /wbre types and add with the default handler: REPLACE_HANDLER also
        # re-replaces the built-in pointer each time, which rescans every code unit.
        wbre = dtm.getCategory(CategoryPath("/wbre"))
        if wbre is not None:
            for sub in list(wbre.getCategories()):
                wbre.removeCategory(sub.getName(), pyghidra.task_monitor())
        handler = DataTypeConflictHandler.DEFAULT_HANDLER
        for vt_addr, dem in vtables:
            cls = _class_of(dem or "")
            if not cls:
                continue
            cname = _ident(cls.replace("::", "__"))
            vtbl = StructureDataType(CAT_VTBL, cname + "_vtbl", 0, dtm)
            used: set[str] = set()
            for idx, tf in _primary(raw.get(vt_addr, [])):
                f = fm.getFunctionAt(_addr(program, tf)) if tf else None
                fname = _short(funcs[tf][1] or funcs[tf][0] or "") if tf in funcs and funcs[tf][0] else ""
                fname = _ident(fname) if fname else f"slot{idx}"
                if fname in used:
                    fname = f"{fname}_{idx}"
                used.add(fname)
                ftype = ptr
                if f is not None:
                    fd = FunctionDefinitionDataType(f, True)
                    fd.setCategoryPath(CAT_VTBL)
                    fd.setName(f"{cname}_{fname}_t")
                    ftype = PointerDataType(fd, dtm)
                vtbl.add(ftype, 8, fname, f"slot {idx} -> {hex(tf) if tf else 'null'}")
            vtbl_dt = dtm.addDataType(vtbl, handler)
            st = StructureDataType(CAT_CLASSES, cname, 0, dtm)
            st.add(PointerDataType(vtbl_dt, dtm), 8, "_vptr", None)
            st.setDescription(cls)
            dtm.addDataType(st, handler)

        # `this` as X * for methods of classes that have a struct.
        filled: set[str] = set()
        classes = {}
        for dt in dtm.getCategory(CAT_CLASSES).getDataTypes() if dtm.getCategory(CAT_CLASSES) else []:
            classes[dt.getDescription()] = dt
        for addr, (_sym, dem) in funcs.items():
            if not dem or "::" not in dem:
                continue
            owner = _owner(dem)
            st = classes.get(owner)
            if st is None:
                continue
            f = fm.getFunctionAt(_addr(program, addr))
            if f is None:
                continue
            _set_this(f, PointerDataType(st, dtm), filled)


def _primary(rows: list[tuple[int, int, int | None]]) -> list[tuple[int, int | None]]:
    """Virtual-function slots of the primary vtable: [0] offset-to-top, [1] typeinfo, then slots
    until a secondary vtable's (offset-to-top, typeinfo) pair. Returns (slot index from the vptr, target)."""
    if len(rows) < 3:
        return []
    ti = rows[1][1]
    out: list[tuple[int, int | None]] = []
    for i, (_idx, value, tf) in enumerate(rows[2:]):
        if ti and value == ti:
            out = out[:-1]  # the entry before it was the secondary offset-to-top
            break
        out.append((i, tf if tf is not None else (value or None)))
    return out


def _owner(dem: str) -> str:
    """'A::B<int>::m(int)' -> 'A::B<int>'."""
    name = _short(dem)
    head = dem[: dem.find(name + "(")] if name + "(" in dem else ""
    return head[:-2] if head.endswith("::") else ""


def _set_this(f, ptype, filled: set[str]) -> None:
    try:
        params = list(f.getParameters())
        if params and params[0].isAutoParameter():
            # __thiscall: Ghidra types `this` from its own class struct (/<namespace>/X); give
            # that struct our layout once per class.
            ours = ptype.getDataType()
            if ours.getDescription() not in filled:
                filled.add(ours.getDescription())
                auto = VariableUtilities.findOrCreateClassStruct(f)
                if auto is not None and auto.getUniversalID() != ours.getUniversalID():
                    auto.replaceWith(ours)
            return
        if params and params[0].getName() == "this":
            params[0].setDataType(ptype, SourceType.ANALYSIS)
            return
        if f.getCallingConventionName() == "__thiscall":
            return
        # Non-static method: first argument (rdi) is this.
        if params:
            params[0].setName("this", SourceType.ANALYSIS)
            params[0].setDataType(ptype, SourceType.ANALYSIS)
        else:
            f.replaceParameters(
                Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
                True,
                SourceType.ANALYSIS,
                [ParameterImpl("this", ptype, f.getProgram())],
            )
    except Exception as e:  # noqa: BLE001 - locked or odd signatures: skip
        print(f"  this type not applied to {f.getName()}: {e}")


def _body(program, a, size: int):
    return AddressSet(a, a.add(max(size, 1) - 1))


def decompile_all(program, addrs: list[int], jobs: int) -> dict[int, tuple[str, str | None]]:
    fm = program.getFunctionManager()
    local = threading.local()
    ifaces = []

    def iface():
        d = getattr(local, "d", None)
        if d is None:
            d = DecompInterface()
            opts = DecompileOptions()
            opts.setMaxPayloadMBytes(256)
            opts.grabFromProgram(program)
            d.setOptions(opts)
            d.toggleCCode(True)
            d.openProgram(program)
            local.d = d
            ifaces.append(d)
        return d

    monitor = pyghidra.task_monitor()

    def one(a: int) -> tuple[int, tuple[str, str | None]]:
        f = fm.getFunctionAt(_addr(program, a))
        if f is None:
            return a, ("", "no Ghidra function at this address")
        r = iface().decompileFunction(f, 300, monitor)
        if r is None or not r.decompileCompleted():
            return a, ("", (r.getErrorMessage() if r else "no result").strip() or "incomplete")
        return a, (str(r.getDecompiledFunction().getC()), None)

    with ThreadPoolExecutor(jobs) as ex:
        out = dict(ex.map(one, addrs))
    for d in ifaces:
        d.dispose()
    return out
