#!/usr/bin/env python3
"""Inventory bench expansion sites in generated C, validating every instruction against the original.

Usage: .venv/bin/python tools/recomp/bench_capacity_audit.py --exe ../clean-3968/cm0102.exe
       --generated build/recomp/gen --out build/bench-capacity-audit.json

This produces a review inventory, not patches. Small integers such as 20 also represent attributes,
minutes, stack cleanup and unrelated list sizes; their presence is never authorization to replace them.
The output keeps owning functions, machine bytes and local instruction context for manual review.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

import capstone
from capstone import x86_const as X
from pe import Image

FUNCTION = re.compile(r'^void [fo]_([0-9a-f]{8})\(void\)')
INSTRUCTION = re.compile(r'^    /\* ([0-9a-f]+): (.*?) \*/')
ANCHORS = {
    0x6b7e73: ('push', '0x28'),       # engine constructor: 40 match players
    0x6b7e75: ('lea', 'eax, [esi + 0x4796]'),
    0x6b7e7b: ('push', '0x1be'),      # match-player record stride
    0x6b7e96: ('lea', 'ecx, [esi + 0x9032]'),
    0x6b7ebb: ('lea', 'edx, [esi + 0x91e2]'),
    0x6b7feb: ('cmp', 'al, 9'),       # named substitutes cap
    0x6b800f: ('cmp', 'edx, 0x90'),  # substitutions-used cap, separate constraint
}


def geometry(bench):
    players = 11 + bench
    end = 0x4796 + 2 * players * 0x1be
    return {
        'bench': bench, 'players_per_team': players, 'match_players': 2 * players,
        'match_player_size': 0x1be, 'bank_start': 0x4796, 'bank_end': end,
        'team_player_stride': players * 0x1be,
        'legacy_bank_end': 0x8d46,
        'additional_player_bytes': end - 0x8d46,
        'legacy_following_subobjects': [0x9032, 0x91e2, 0xc3a8, 0xf5b2],
        'overlaps_legacy_subobjects': [p for p in [0x9032, 0x91e2, 0xc3a8, 0xf5b2]
                                      if 0x4796 <= p < end],
    }


def inventory(folder, image):
    functions, owners, instructions = {}, {}, {}
    for path in sorted(folder.glob('fn_*.c')):
        owner = None
        for line in path.open():
            match = FUNCTION.match(line)
            if match:
                owner = int(match[1], 16)
                functions.setdefault(owner, [])
            match = INSTRUCTION.match(line)
            if not match or owner is None:
                continue
            address, text = int(match[1], 16), match[2]
            if address in instructions and instructions[address] != text:
                raise ValueError(f'inconsistent generated instruction at {address:#x}')
            instructions[address] = text
            functions[owner].append(address)
            owners.setdefault(address, set()).add(owner)
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.detail = True
    decoded = {}
    for address, (mnemonic, operands) in ANCHORS.items():
        insn = next(decoder.disasm(image.read(address, 15), address, count=1), None)
        if not insn or (insn.mnemonic, insn.op_str) != (mnemonic, operands):
            raise ValueError(f'original anchor changed at {address:#x}')
        if address not in instructions:
            raise ValueError(f'generated code missing anchor {address:#x}')
    for address in instructions:
        # Limit decoding to instructions with a relevant structural constant. Full-byte validation
        # of each chosen site still prevents a stale inventory from referring to another executable.
        text = instructions[address]
        if not re.search(r'\b(?:0x(?:4796|22d8|45b0|1be|625|f63b|14|28|13|27)|20|40)\b', text):
            continue
        insn = next(decoder.disasm(image.read(address, 15), address, count=1), None)
        if insn:
            decoded[address] = insn
    bank_functions = set()
    for address, insn in decoded.items():
        for operand in insn.operands:
            if ((operand.type == X.X86_OP_MEM and operand.mem.disp == 0x4796) or
                (operand.type == X.X86_OP_IMM and operand.imm in (0x22d8, 0xf63b))):
                bank_functions.update(owners[address])
    candidates = []
    for address, insn in sorted(decoded.items()):
        tags = []
        for operand in insn.operands:
            if operand.type == X.X86_OP_MEM and operand.mem.disp == 0x4796:
                tags.append('match_player_bank_address')
            if operand.type == X.X86_OP_IMM:
                value = operand.imm
                if value == 0x22d8:
                    tags.append('candidate_twenty_player_stride')
                elif value == 0xf63b:
                    tags.append('candidate_engine_allocation_size')
                elif value == 0x625:
                    tags.append('candidate_team_summary_stride')
                elif value in (19, 20, 39, 40) and bank_functions.intersection(owners[address]):
                    # Exclude obvious stack adjustments. Remaining candidates still need review:
                    # e.g. a captain's score modulo 20 must keep its original arithmetic.
                    if insn.op_str.startswith(('esp,', 'ebp,')) and insn.mnemonic in ('add', 'sub'):
                        continue
                    tags.append('candidate_roster_bound_or_index')
        if not tags:
            continue
        owner = min(owners[address])
        sites = functions[owner]
        index = sites.index(address)
        context = [{'address': hex(a), 'instruction': instructions[a]}
                   for a in sites[max(0, index - 4):index + 5]]
        candidates.append({
            'address': hex(address), 'bytes': bytes(insn.bytes).hex(),
            'instruction': f'{insn.mnemonic} {insn.op_str}',
            'owners': [hex(f) for f in sorted(owners[address])],
            'categories': sorted(set(tags)), 'reviewed': False, 'context': context,
        })
    return candidates


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--generated', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    candidates = inventory(args.generated, Image(str(args.exe)))
    counts = Counter(tag for site in candidates for tag in site['categories'])
    report = {
        'status': 'review_inventory_only',
        'legacy': geometry(9), 'target': geometry(15),
        'anchors_validated': [hex(a) for a in ANCHORS],
        'category_counts': dict(sorted(counts.items())), 'sites': candidates,
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + '\n')
    print(f'{len(candidates)} candidate sites, anchors validated against the original; {args.out}')
    print('Growing the player bank in place overlaps legacy subobjects:',
          ', '.join(hex(p) for p in report['target']['overlaps_legacy_subobjects']))
    for category, count in sorted(counts.items()):
        print(f'{category}: {count}')


if __name__ == '__main__':
    main()
