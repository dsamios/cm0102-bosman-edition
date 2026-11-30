"""The player's substitutes and bench options in friendlies (season_kind_subs.c, docs/specs/2026-11-26-bench-15-progress.md).

A competition's fixture gets its named substitutes and substitutes used from the competition's
set_fixture_substitutes (vtable +0x7c: Comp 0x48f2d0, AusNsl 0x4124e0, FraCup 0x5bb100, GreCup 0x5ea3d0), and
the wraps of season_kind_subs.c apply the options there. A friendly does not call it: every friendly fixture is
made by Friendly::process_friendly_reply 0x5c5f40, when the invited club accepts. That is so for the friendlies
the game arranges (Friendly::update_for_date 0x5c2460 answers the requests of its list +0x34d4 at 0x5c25fa: the
planned pre-season friendlies, 0x5c2c7d/0x5c2c89, and the tour matches, 0x5c4292/0x5c42a2), the international
friendlies (0x5cc233/0x5cc241), a friendly the human arranges (the dates screen 0x470fe0 adds the match at
0x47180e, the club screen action 0x482d10 sends the request at 0x482e64/0x482e74, and the reply comes at
0x5c25fa) and an invitation the human accepts (0x4746fc).

process_friendly_reply builds the fixture on its stack (base [esp+0x14] after the push of ebx at 0x5c5f80) and
writes the word +0x4d itself: 0x5c61a6 clears bits 8 to 10, and 0x5c625e..0x5c6272 sets the low byte to 0x99
(9 named substitutes in bits 0 to 3, 9 used in bits 4 to 7). The fixture goes to FIXTURE_MANAGER::add_fixture
0x5aa680 at 0x5c628b (pointer in edx since 0x5c6262; `push 1; push edx` at 0x5c626c/0x5c6271). ebp holds the
Friendly object there (0x5c5f65, restored at 0x5c6151).

After the write of the word at 0x5c6272 the hook rt_friendly_fixture_subs (win/season_kind_subs.c) applies the
same override as the four wraps. With the options at their defaults (competition, preset off) it writes nothing.
"""

PATCHES = {}
INSNS = {}

INSNS[0x5C6272] = ("mov word ptr [esp + 0x69], cx",
                   "ad = (uint32_t)(esp + 0x69u); W16(ad, (ecx & 0xffffu)); "
                   "{ extern void rt_friendly_fixture_subs(uint32_t, uint32_t); rt_friendly_fixture_subs(ebp, edx); }")

assert not set(PATCHES) & set(INSNS)
