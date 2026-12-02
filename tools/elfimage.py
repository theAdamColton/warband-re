"""Shared ELF access for the tools: section lookup by address and PLT names."""

from __future__ import annotations

from bisect import bisect_right
from pathlib import Path
from threading import Lock

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection


class Image:
    def __init__(self, path: Path):
        self.f = path.open("rb")
        self.elf = ELFFile(self.f)
        self.section_list = list(self.elf.iter_sections())
        self.sections = {s.name: s for s in self.section_list}
        self.exec_sections = [
            s for s in self.section_list if s["sh_flags"] & 0x4 and s["sh_type"] == "SHT_PROGBITS"
        ]
        self._ranges = sorted(
            (s["sh_addr"], s["sh_addr"] + s["sh_size"], s)
            for s in self.section_list
            if s["sh_addr"] and s["sh_type"] != "SHT_NOBITS"
        )
        self._range_starts = [r[0] for r in self._ranges]
        self._data: dict[str, bytes] = {}
        self._lock = Lock()

    def data(self, name: str) -> bytes:
        d = self._data.get(name)
        if d is None:
            with self._lock:
                d = self._data.get(name)
                if d is None:
                    d = self.sections[name].data()
                    self._data[name] = d
        return d

    def section_of(self, addr: int):
        i = bisect_right(self._range_starts, addr) - 1
        if i >= 0 and addr < self._ranges[i][1]:
            return self._ranges[i][2]
        return None

    def read(self, addr: int, n: int) -> bytes:
        s = self.section_of(addr)
        if s is None:
            return b""
        off = addr - s["sh_addr"]
        return self.data(s.name)[off : off + n]


def plt_names(img: Image) -> dict[int, str]:
    """PLT slot i+1 corresponds to .rela.plt entry i (lazy-binding layout)."""
    rela = img.sections.get(".rela.plt")
    plt = img.sections.get(".plt")
    if not isinstance(rela, RelocationSection) or plt is None:
        return {}
    symtab = img.elf.get_section(rela["sh_link"])
    if not isinstance(symtab, SymbolTableSection):
        return {}
    names = {}
    for i, r in enumerate(rela.iter_relocations()):
        sym = symtab.get_symbol(r["r_info_sym"])
        names[plt["sh_addr"] + 16 * (i + 1)] = sym.name
    return names
