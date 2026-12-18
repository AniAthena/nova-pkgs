#!/usr/bin/env python3
# Apply the -dynamicbase backport to a TinyCC tree as mescc-tools-extra's
# replace would: every occurrence, literally.  Fails where a match is missing,
# which replace does not.
import sys, os

root = sys.argv[1]
edits = [
    ("tcc.h", "unsigned pe_characteristics;",
     "unsigned pe_characteristics; unsigned pe_dll_characteristics;"),
    ("libtcc.c", "s->pe_characteristics |= 0x20;",
     's->pe_characteristics |= 0x20; } else if (link_option(&o, "dynamicbase")) { s->pe_dll_characteristics |= 0x40;'),
    ("tccpe.c", "pe_header.opthdr.Subsystem = pe->subsystem;",
     "pe_header.opthdr.Subsystem = pe->subsystem; pe_header.opthdr.DllCharacteristics = s1->pe_dll_characteristics;"),
    ("tccpe.c", "pe_header.filehdr.Characteristics |= s1->pe_characteristics;",
     "pe_header.filehdr.Characteristics |= s1->pe_characteristics; if (pe->reloc) pe_header.filehdr.Characteristics &= ~0x0001;"),
    ("tccpe.c", "if (PE_DLL == pe->type)\n        pe->reloc = new_section",
     "if (PE_DLL == pe->type || (s1->pe_dll_characteristics & 0x40))\n        pe->reloc = new_section"),
]
for name, old, new in edits:
    path = os.path.join(root, name)
    with open(path, "rb") as f:
        text = f.read().decode()
    n = text.count(old)
    if n != 1:
        sys.exit(f"{name}: {n} matches for {old!r}")
    with open(path, "wb") as f:
        f.write(text.replace(old, new).encode())
print("backport applied")
