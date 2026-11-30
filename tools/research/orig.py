"""Read the original cm0102.exe (clean 3.9.68) from the command line, for research notes.

    python3 tools/research/orig.py dis <addr> [count | end-addr] [regex]   one function (or a range); regex filters lines
    python3 tools/research/orig.py scan [--imm] <hex>...                    instructions with that displacement (or immediate)
    python3 tools/research/orig.py calls <hex>...                           direct calls and jumps to these addresses

Addresses are hex without 0x. Functions come from tools/recomp/functions.txt. The game is ../clean-3968/cm0102.exe
beside the repo, or $CM0102_EXE. Needs capstone (the build's Python, e.g. ~/.venvs/cm0102/bin/python).
"""
import bisect
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "recomp"))
import capstone                     # noqa: E402
from capstone import x86 as X       # noqa: E402
import pe                           # noqa: E402

EXE = os.environ.get("CM0102_EXE", os.path.join(os.path.dirname(ROOT), "clean-3968", "cm0102.exe"))


def functions():
    with open(os.path.join(ROOT, "tools", "recomp", "functions.txt")) as f:
        return sorted(int(line, 16) for line in f if line.strip())


def each_function(img, funcs, md):
    for i, f in enumerate(funcs):
        end = funcs[i + 1] if i + 1 < len(funcs) else f + 0x100
        for ins in md.disasm(img.read(f, end - f), f):
            yield f, ins


def main(argv):
    if len(argv) < 2 or argv[0] not in ("dis", "scan", "calls"):
        print(__doc__)
        return 2
    img, funcs = pe.Image(EXE), functions()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cmd, args = argv[0], argv[1:]
    if cmd == "dis":
        a = int(args[0], 16)
        i = bisect.bisect_right(funcs, a)
        end, n = (funcs[i] if i < len(funcs) else a + 0x1000), None
        if len(args) > 1 and args[1] != "-":
            if len(args[1]) > 4 or args[1].startswith("0x"):
                end = int(args[1], 16)
            else:
                n = int(args[1])
        pat = re.compile(args[2]) if len(args) > 2 else None
        for k, ins in enumerate(md.disasm(img.read(a, end - a), a)):
            if n is not None and k >= n:
                break
            line = f"{ins.address:x}  {ins.mnemonic} {ins.op_str}"
            if not pat or pat.search(line):
                print(line)
    elif cmd == "scan":
        md.detail = True
        imm = "--imm" in args
        want = {int(v, 16) for v in args if not v.startswith("--")}
        for f, ins in each_function(img, funcs, md):
            for op in ins.operands:
                if (op.type == X.X86_OP_MEM and op.mem.disp & 0xFFFFFFFF in want) or \
                        (imm and op.type == X.X86_OP_IMM and op.imm & 0xFFFFFFFF in want):
                    print(f"{f:x} {ins.address:x}  {ins.mnemonic} {ins.op_str}")
                    break
    else:
        want = {int(v, 16) for v in args}
        for f, ins in each_function(img, funcs, md):
            if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x") and int(ins.op_str, 16) in want:
                print(f"{int(ins.op_str, 16):x} <- {f:x} at {ins.address:x}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
