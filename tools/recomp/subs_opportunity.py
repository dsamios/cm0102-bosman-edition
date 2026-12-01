"""Substitution opportunities (win/match_subs.c, win/subs_opportunity.h; docs/research/2026-11-30-modern-subs-plan.md,
Phase 5; docs/research/2026-11-30-modern-subs.md, section "Phase 4").

The readers of MATCH_MAN +0x17 (the substitutions left; MATCH_MAN of side s at engine +0x9032 + s*0xd0, so +0x17 is
engine +0x9049 + s*0xd0) that decide whether a side may bring on a player now. Each reads rt_subs_opp_left(man,
value): the value, or 0 when the side has no substitution opportunity left outside a break. Then the original's own
paths for "no substitutions left" run. With modern_substitutions off no engine is followed and every read is the
original's.

- 0x6e10a1 make_substitutions 0x6e1090 (esi = MATCH_MAN): 0 returns at once (0x6e10af).
- 0x6d0bff process_injured_players 0x6d0b60 (edi = engine, edx = side*0xd0): an injured player goes off as one who is
  replaced (-1) or not (-2), 0x6d0c06..0x6d0c10.
- 0x6d0e2d the same (esi = engine + side*0xd0): 0 skips the call 0x6d0e3f and takes reassign_positions 0x6d0e60.
- 0x6cdba2 send_off_player 0x6cda20 (eax = engine + side*0xd0): 0 skips the goalkeeper call 0x6cdbbc.
- 0x6d163b process_queued_fouls 0x6d1210 (edi = engine + side*0xd0): 0 skips the call 0x6d164d.
- 0x89cdfe tactics_screen_build 0x899ea0 (ecx = engine [edi+4] at 0x89cdda, eax = side*0xd0 from [edi+0xde9]):
  the drag test of a bench player (0x89cdfe..0x89ce09, with the fork's 0x89ce05 in bench_engine.py). 0 draws him as
  a name that cannot be dragged (0x89ce0f).

Extra time: period_completed 0x6bd930 sets the end of the period to 0x483 at the two moves to extra time (0x6bdc88,
0x6bdd7e, esi = engine); after it rt_subs_opp_extra_time gives each side one more substitute and opportunity.

The box on return to the match: build_return_to_match_text 0x8a8630 at 0x8a8939 (`xor bl, bl`, after the lines of
the queued substitutions; the flags it sets are not read before the call at 0x8a8948): rt_subs_opp_return_text adds
the opportunities left to the text at [esp+0x1374] (ebp = the Tactics_Screen).
"""

PATCHES = {}
INSNS = {}

_LEFT = ("{ extern uint32_t rt_subs_opp_left(uint32_t, uint32_t); "
         "%s = (%s & 0xffffff00u) | rt_subs_opp_left(%s, R8(%s)); }")


def _left(reg, man, byte):
    return _LEFT % (reg, reg, man, byte)


INSNS[0x6E10A1] = ("mov al, byte ptr [esi + 0x17]", _left("eax", "esi", "esi + 0x17u"))
INSNS[0x6D0BFF] = ("mov al, byte ptr [edx + edi + 0x9049]",
                   _left("eax", "edx + edi + 0x9032u", "edx + edi + 0x9049u"))
INSNS[0x6D0E2D] = ("mov al, byte ptr [esi + 0x9049]", _left("eax", "esi + 0x9032u", "esi + 0x9049u"))
INSNS[0x6CDBA2] = ("mov cl, byte ptr [eax + 0x9049]", _left("ecx", "eax + 0x9032u", "eax + 0x9049u"))
INSNS[0x6D163B] = ("mov al, byte ptr [edi + 0x9049]", _left("eax", "edi + 0x9032u", "edi + 0x9049u"))
# eax is both an address register and the destination: the address first.
INSNS[0x89CDFE] = ("mov al, byte ptr [eax + ecx + 0x9049]",
                   "{ extern uint32_t rt_subs_opp_left(uint32_t, uint32_t); uint32_t man = eax + ecx + 0x9032u; "
                   "eax = (eax & 0xffffff00u) | rt_subs_opp_left(man, R8(man + 0x17u)); }")

_ET = ("W16(esi + 0x8ed4u, 0x483u); "
       "{ extern void rt_subs_opp_extra_time(uint32_t); rt_subs_opp_extra_time(esi); }")
INSNS[0x6BDC88] = ("mov word ptr [esi + 0x8ed4], 0x483", _ET)
INSNS[0x6BDD7E] = ("mov word ptr [esi + 0x8ed4], 0x483", _ET)

INSNS[0x8A8939] = ("xor bl, bl",
                   "{ extern void rt_subs_opp_return_text(uint32_t, uint32_t); "
                   "rt_subs_opp_return_text(ebp, esp + 0x1374u); } ebx &= 0xffffff00u;")

assert not set(PATCHES) & set(INSNS)
