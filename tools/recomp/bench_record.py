"""Readers of the match record that walk into its extension rows (bench of 15; src/recomp_rt/win/bench_record.c).

The record keeps 20 rows a side (0x625-byte team blocks at +0x11f and +0x744, rows of 0x49 bytes from +0x190 and
+0x7b5). With more than 9 named substitutes the named substitutes past row 19 (with more than 9 substitutions,
those who came on beyond the 9th first, row +0x32 their minute; then the unused ones) have extension rows that
bench_record.c keeps for the record in memory. Each site below gives the original value while the record has no
extension rows, so a game with 9 or fewer named substitutes, or with the layouts off, runs the original's code.

Read in the original (clean 3.9.68 cm0102.exe):

- CONTRACT_MANAGER::update_after_match 0x4ca6d0 (thiscall fixture, record; ebp frame, record = [ebp+0xc], side =
  byte [esp+0xd]). The row loop 0x4ca8d5..0x4cad64 walks edi (the row), [esp+0x28] (row + 0x32) and [esp+0x40] (the
  header word at +0x35 + row*2; a zero word for rows 20.., end of file) for 20 rows (`cmp al, 0x14` at 0x4cad52),
  and removes each player it meets from a copy of the club's 50 squad slots (0x4cad09..0x4cad2b). The second loop
  0x4cae98..0x4cb074 treats each squad player left in that copy as left out of the squad:
  update_player_reputation_after_match 0x6d26b0, the omission count contract +0x3e (+1, 0x4cafdb), a move between
  first team and reserves (CONTRACT_MANAGER::toggle_squad_placement 0x4cbd20 at 8 or 14 omissions,
  0x4cafe7..0x4cb02b), morale -8 (0x4cb030..0x4cb051) and contract_manager_lower_match_morale 0x4cb250. A named
  substitute who did not come on and has a row goes through the playing-time path of the first loop instead (minutes
  0, 0x4ca9f2..0x4caa0d, 0x4cab2c..0x4cac64: +0x3e or +0x3f, morale -4 or raise/lower) and the result morale +-3
  (0x4cac6a..0x4cad06).
- Injury::apply_match_effects 0x62c080 (thiscall fixture, record = [esp+0x38]; side countdown [esp+0x24] 2, 1).
  Every row with staff (also an unused substitute: minutes 0, 0x62c108..0x62c111) goes to Injury::set_match_condition
  0x62bd10 with the row's condition word +0x36 (0x62c1c9..0x62c1d6). Row pointer edx = row + 0x30, `add edx, 0x49`
  0x62c2ad, `cmp cl, 0x14` 0x62c2b0.
- The cup final squads Staff_Records::add_cup_winners_record 0x86a800, add_cup_runners_up_record 0x86b0b0,
  add_cup_third_place_record 0x86b710 (from the competitions' result handlers, record = MATCH_DAY_ENTRY+0x5f
  through 0x6b60ad): every row with staff of the club's side gets the honour (0x58e340), unused substitutes too.
  Loops: edi = row 0 of the side, ebx = 20 counted down, `add edi, 0x49` (0x86acf4/0x86adc9, 0x86b519/0x86b5eb,
  0x86bb4c + 0x86bb6d/0x86bc45).
- The squad tab club_screen_draw_squad_tab 0x456900: the last match of the club in the global record 0xad9db8
  (read_match_record at 0x459c8c), side [esp+0x30] = 0 or 0x625 (0x45b013..0x45b02c); the row of the player
  (0x45b036..0x45b048, `add eax, 0x49` 0x45b042, `cmp dl, 0x14` 0x45b045) gives the starter's position or
  "SB%d" with row - 10 (0x45b07c, 0x98ea6c), else nothing.
- The Player Ratings view draw_player_ratings_panel 0x722ed0 (record [esp+0x14], fixture [esp+0x28], side loop
  [esp+0x10] 0..1, row ebp 0..19): an area of 20 rows (`push 0x14` 0x722f80), 7 widgets a row whose numbers the
  update refresh_player_ratings_rows 0x723350 counts from the screen param 0xd (set at side 0 row 0, 0x7230ad..
  0x7230c5) for 20 rows of each side (0x723854..0x723876). With extension rows the area has 20 + more rows and the
  side loop runs 4 passes (`cmp eax, 2` 0x72332d): passes 0 and 1 draw rows 0..19 of sides 0 and 1 as before,
  passes 2 and 3 draw rows 20.. of sides 0 and 1 after them, so the widget numbers of rows 0..19 stay those that
  0x723350 updates. The side is the pass & 1 where the loop reads it (0x722fb6, 0x7231fc, 0x723274); the param
  0xd is set only at pass 0 (0x7230ad tests the pass). Rows 20.. are drawn once (number, name; their cells start
  empty, as an unused substitute's row stays after 0x723350).

With more than 9 substitutions players who came on are in extension rows too (Phase 3 of
docs/specs/2026-11-27-subs-15-plan.md, at the end of this file): PlayerStats::record_match 0x7c0d70,
TRANSFER_MANAGER::update_appearance_clauses_after_match 0x8c39f0 (omissions are counted from the squad list,
0x8c3d05..0x8c3e16, so a named substitute who did not play counts the same with or without a row) and
RulingBody::process_match 0x7e7ff0 walk them; the contract word of rows 20.. (0x4ca9b7) is a zero word.

Other readers, read and left at 20 rows: they skip a row of index 11 and above whose +0x32 (came on) is 0xff, so an
unused substitute changes nothing there (with more than 9 substitutions, Phase 4):
fog_of_war_reveal_match_players 0x5afe00 (0x5afe95), MANAGER_MANAGER::update_board_after_match 0x695240
(0x6954ac), Comp_Stats::accumulate_match_player_totals 0x4a25f0 (0x4a26c2),
Club_Records::update_records_for_match 0x444930 (0x445e37), MONTH_RATINGS::record_match_ratings 0x767ee0,
NationalTeams::record_international_result 0x76b600 (0x76b6a5, 0x76b767, 0x76b864, 0x76ba2b),
YEAR_RATINGS::record_match_ratings 0x9315d0 (the eleven).
"""

PATCHES = {}
INSNS = {}


def _call(name, args, ret="uint32_t", params=None):
    """A call of a helper of bench_record.c with its declaration in a statement expression (the generated code
    sees only rt.h)."""
    params = params or ", ".join("uint32_t" for _ in args)
    return f"({{ extern {ret} {name}({params}); {name}({', '.join(args)}); }})"


def _rows(record, side):
    return _call("rt_bench_record_rows", [record, side])


def _step(record, p):
    return _call("rt_bench_record_step", [record, p])


# CONTRACT_MANAGER::update_after_match 0x4ca6d0.
_REC = "R32(ebp + 0xcu)"
INSNS.update({
    0x4CAD4C: ("add esi, 0x49", f"esi = {_step(_REC, 'esi')};"),
    0x4CAD4F: ("add edi, 0x49", f"edi = {_step(_REC, 'edi')};"),
})
PATCHES[0x4CAD52] = (0x14, _rows(_REC, "(uint32_t)R8(esp + 0xdu)"))       # cmp al, 0x14

# Injury::apply_match_effects 0x62c080.
INSNS[0x62C2AD] = ("add edx, 0x49", f"edx = {_step('R32(esp + 0x38u)', 'edx')};")
PATCHES[0x62C2B0] = (0x14, _rows("R32(esp + 0x38u)", "(2u - R32(esp + 0x24u))"))   # cmp cl, 0x14

# The cup final squads 0x86a800, 0x86b0b0, 0x86b710.
_ROWS_AT = _call("rt_bench_record_rows_at", ["edi"])
PATCHES[0x86ACF4] = (0x14, _ROWS_AT)                                     # mov ebx, 0x14 (edi = row 0)
PATCHES[0x86B519] = (0x14, _ROWS_AT)
INSNS[0x86BB6D] = ("lea edi, [ecx + edx*4 + 0x190]",
                   f"edi = ecx + edx * 4u + 0x190u; ebx = {_ROWS_AT};")  # ebx = 20 at 0x86bb4c, unused until here
for _at in (0x86ADC9, 0x86B5EB, 0x86BC45):
    INSNS[_at] = ("add edi, 0x49", f"edi = {_step('0u', 'edi')};")

# The squad tab 0x456900: the last match in the global record 0xad9db8.
INSNS[0x45B042] = ("add eax, 0x49", f"eax = {_step('0xad9db8u', 'eax')};")
PATCHES[0x45B045] = (0x14, _rows("0xad9db8u", "(R32(esp + 0x30u) != 0u)"))   # cmp dl, 0x14

# The Player Ratings view 0x722ed0.
_RAT = "R32(esp + 0x14u)"
PATCHES[0x722F80] = (0x14, _call("rt_bench_ratings_rows", ["R32(esp + 0x24u)"]))   # push 0x14 (four pushes)
INSNS.update({
    0x722FB6: ("mov ecx, eax", "eax &= 1u; ecx = eax;"),
    0x722FB8: ("xor ebp, ebp", "ebp = R32(esp + 0x10u) >= 2u ? 20u : 0u;"),
    0x723000: ("lea edi, [edx + eax + 0x190]",
               "edi = ebp < 20u ? edx + eax + 0x190u : "
               f"{_call('rt_bench_record_row_at', ['eax', 'R32(esp + 0x10u)', 'ebp'])};"),
    0x723007: ("mov al, byte ptr [edx + eax + 0x1ac]", "eax = (eax & 0xffffff00u) | R8(edi + 0x1cu);"),
    0x7231FC: ("mov eax, dword ptr [esp + 0x10]", "eax = R32(esp + 0x10u) & 1u;"),
    0x723274: ("mov edx, dword ptr [esp + 0x10]", "edx = R32(esp + 0x10u) & 1u;"),
})
PATCHES[0x72331F] = (0x14, f"(R32(esp + 0x10u) >= 2u ? {_rows(_RAT, '(R32(esp + 0x10u) & 1u)')} : 20u)")  # cmp ebp
PATCHES[0x72332D] = (2, _call("rt_bench_ratings_passes", [_RAT]))         # cmp eax, 2

# ---- More views of the record (read in the original): each again gives the original value without extension rows.

_EMPTY = _call("rt_bench_record_row_at", ["0u", "0u", "0xffu"])     # the empty row (id -1, +0x1d = 0xfb)


def _off(record, side, row):
    return _call("rt_bench_record_row_off", [record, side, row])


# Player Ratings, update refresh_player_ratings_rows 0x723350 (record ebp, 0x7233a2/0x7233b3; side offset ecx =
# [esp+0x28] in 0x625 steps to 0xc4a at 0x72386c; row offset eax = [esp+0x1c] in 0x49 steps to 0x5b4 at 0x723857;
# the row is [edi + ebp + 0x190 + field] with edi = ecx + eax (0x7233dc), the snapshot row ebx = snapshot + edi +
# 0x190 (0x7233e5); widget numbers from param 0xd, 7 a row, in the order of the loops). With extension rows the side
# loop runs 4 passes as the draw does (passes 2 and 3: rows 20.. of sides 0 and 1, at least one row each, so the
# widget numbers follow the draw's), and their rows are compared with the empty row, so they are always written.
INSNS.update({
    0x7233B7: ("mov dword ptr [esp + 0x2c], ebp",
               "W32(esp + 0x2cu, ebp); "
               "if (R32(esp + 0x3cu) == 0x71b08au || R32(esp + 0x3cu) == 0x71c0f8u) "
               + _call("rt_bench_ratings_check_order", ["ebp", "ebx"], ret="void") + ";"),
    0x7233DC: ("lea edi, [ecx + eax]",
               f"edi = ecx < 0xc4au ? ecx + eax : {_off('ebp', '((ecx / 0x625u) & 1u)', '(20u + eax / 0x49u)')};"),
    0x7233E5: ("lea ebx, [edi + eax + 0x190]", f"ebx = ecx < 0xc4au ? edi + eax + 0x190u : {_EMPTY};"),
})
PATCHES[0x723857] = (0x5B4, "(ecx < 0xc4au ? 0x5b4u : 0x49u * "
                     + _call("rt_bench_ratings_extra", ["ebp", "((ecx / 0x625u) & 1u)"]) + ")")   # cmp eax, 0x5b4
PATCHES[0x72386C] = (0xC4A, "(0x625u * " + _call("rt_bench_ratings_passes", ["ebp"]) + ")")          # cmp ecx, 0xc4a

# Team Stats, draw_team_stats_panel 0x7217a0: two areas of 0x15 rows over the same rect (the heading row, then
# 20 rows: 0x72195b, 0x721c17); fill_team_stats_rows 0x721cd0 (side param 0x1b, record ebp 0x721d34/0x721d53,
# side offset [esp+0x40], row [esp+0x18] to 0x14 at 0x722d40, 0x16 columns each; row offset ebx = side offset +
# row*0x49 (0x721daa), the row [ebx + ebp + 0x190 + field], the snapshot row [ebx + snapshot + 0x190] (0x721dc4)
# only read; widgets built at row + 1, or updated in order from param 0x1a). Rows 20.. continue both orders.
INSNS[0x721912] = ("push ebp", _call("rt_bench_team_stats_note", ["eax", "R32(esp + 0x44u)"], ret="void")
                   + "; esp -= 4; W32(esp, ebp);")              # eax: param 0, or param 0x20 (0x721881..0x72189f)
PATCHES[0x72195B] = (0x15, _call("rt_bench_team_stats_rows", [], params="void"))   # push 0x15
PATCHES[0x721C17] = (0x15, _call("rt_bench_team_stats_rows", [], params="void"))   # push 0x15
INSNS.update({
    0x721D7D: ("mov dword ptr [esp + 0x18], ecx", "W32(esp + 0x18u, ecx); "
               "if (R32(esp + 0x12cu) == 0u) "
               + _call("rt_bench_team_stats_check_order", ["ebp"], ret="void") + ";"),
    0x721DAA: ("lea ebx, [eax + edx*8]",
               f"ebx = ecx < 20u ? eax + edx * 8u : {_off('ebp', '(R32(esp + 0x40u) != 0u)', 'ecx')};"),
    0x721DC4: ("lea eax, [ebx + ecx + 0x190]", f"eax = R32(esp + 0x18u) < 20u ? ebx + ecx + 0x190u : {_EMPTY};"),
})
PATCHES[0x722D40] = (0x14, _rows("ebp", "(R32(esp + 0x40u) != 0u)"))      # cmp eax, 0x14

# The tactics screen of a saved match ([screen+0x10] > -1): the record is at screen + 0x18 (read by 0x8a75f6), row
# r of side s at screen + s*0x625 + r*0x49 + 0x1a8 (0x18 + 0x190). The shirt label 0x8aa200 (0x8aa292, 0x8aa299),
# 0x8aa550 (0x8aa606, 0x8aa60d) and get_staff_for_row 0x8ab480 (0x8ab4ee, 0x8ab4f5) read rows 20.. as extension
# rows; the row bound of a saved match is 26 with the layouts on (rt_bench_tactics_rows, bench_layout.h).
_FROM = "rt_bench_record_row_from"
INSNS.update({
    0x8AA292: ("lea ecx, [esi + edx + 0x1a8]", f"ecx = {_call(_FROM, ['edx + 0x1a8u', 'esi / 0x49u'])};"),
    0x8AA299: ("mov dl, byte ptr [esi + edx + 0x1c5]", "edx = (edx & 0xffffff00u) | R8(ecx + 0x1du);"),
    0x8AA606: ("lea eax, [ecx + edx + 0x1a8]", f"eax = {_call(_FROM, ['edx + 0x1a8u', 'ecx / 0x49u'])};"),
    0x8AA60D: ("mov cl, byte ptr [ecx + edx + 0x1c5]", "ecx = (ecx & 0xffffff00u) | R8(eax + 0x1du);"),
    0x8AB4EE: ("mov al, byte ptr [ecx + esi + 0x1c5]",
               f"eax = (eax & 0xffffff00u) | R8({_call(_FROM, ['esi + 0x1a8u', 'ecx / 0x49u'])} + 0x1du);"),
    0x8AB4F5: ("lea esi, [ecx + esi + 0x1a8]", f"esi = {_call(_FROM, ['esi + 0x1a8u', 'ecx / 0x49u'])};"),
})

# PLAYER_SEARCH::scout_match 0x7b5be0, the first walk 0x7b5ecc..0x7b5f3a: is a player of the scout's list named in
# either side (row offset esi to 0x5b4, side bl, record [esp+0x324]; 0x7f8d70 for each row with staff). The second
# walk (from 0x7b5f8e) skips a substitute who did not come on (0x7b5fa1), so it needs no extension rows.
INSNS[0x7B5EED] = ("lea eax, [eax + ecx + 0x190]",
                   f"eax = {_call('rt_bench_record_row_at', ['ecx', '(uint32_t)(int8_t)ebx', 'esi / 0x49u'])};")
PATCHES[0x7B5F2D] = (0x5B4, "(0x49u * " + _rows("R32(esp + 0x324u)", "(uint32_t)(int8_t)ebx") + ")")  # cmp esi, 0x5b4

# 0x723350 tells starters from substitutes by the row offset [esp+0x1c] (0x723634: below 11 rows, 0x723756: up to
# 10 rows). In passes 2 and 3 the offset counts from row 20, so there it reads as a substitute's.
PATCHES[0x723634] = (0x323, "(R32(esp + 0x28u) >= 0xc4au ? 0u : 0x323u)")            # cmp [esp + 0x1c], 0x323
PATCHES[0x723756] = (0x2DA, "(R32(esp + 0x28u) >= 0xc4au ? 0xffffffffu : 0x2dau)")    # cmp [esp + 0x1c], 0x2da

# ---- With more than 9 substitutions (docs/specs/2026-11-27-subs-15-plan.md, Phase 3): players who came on are in
# extension rows too, so these readers after a match walk them. RECOMP_SUBS15_LOG prints what each reader takes from
# an extension row (rt_bench_subs15_reader, bench_record.c); the calls run only for rows 20.., which exist only with
# extension rows.

def _reader(what, row, staff, a, b):
    return _call("rt_bench_subs15_reader", [what, row, staff, a, b], ret="void") + ";"


# PlayerStats::record_match 0x7c0d70 (ebp frame, record [ebp+0xc], side [esp+0x20] 0..1 (0x7c0e4a, 0x7c1333)). The
# row loop 0x7c0fbf..0x7c1329: row esi from record + side*0x625 + 0x190 (0x7c0fe9), index [esp+0x18] (edx), 20 rows
# (`cmp edx, 0x14` 0x7c1322). The index is only compared with 10 and 11 (0x7c0ff0 a substitute who did not come on
# (+0x32 = 0xff) is skipped; 0x7c1106 a substitute appearance; 0x7c11ee the minutes), so a row 20.. counts as a
# substitute's. The stats entry eax (0x7c3920 or 0x7c5d80): +0 appearances, +1 as substitute (0x7c10fe..0x7c110d),
# +0xb and +0xc the row's +0x2c and +0x2d (0x7c118a..0x7c119d), the word +0xe the sum of the row's rating +0x35
# (0x7c11ab..0x7c11b0). In a friendly the entry is the friendly kind (0x7c0e75..0x7c0e95), the walk is the same.
_PS = "R32(ebp + 0xcu)"
INSNS.update({
    0x7C11B0: ("add word ptr [eax + 0xe], dx",
               "W16(eax + 0xeu, R16(eax + 0xeu) + edx); if (R32(esp + 0x18u) >= 20u) "
               + _reader("0u", "R32(esp + 0x18u)", "R32(esi)", "eax", "esi")),
    0x7C131F: ("add esi, 0x49", f"esi = {_step(_PS, 'esi')};"),
})
PATCHES[0x7C1322] = (0x14, _rows(_PS, "R32(esp + 0x20u)"))                  # cmp edx, 0x14

# TRANSFER_MANAGER::update_appearance_clauses_after_match 0x8c39f0 (record [esp+0x1e0], side byte [esp+0x11], row
# byte [esp+0x13]). Each pass makes the row as ecx = record + side*0x625 + row*0x49 (0x8c3b18..0x8c3b2e) and reads
# [ecx+0x190] (staff), [ecx+0x1ad] and, for row 11 and up, [ecx+0x1c2] (+0x32, came on: 0x8c3b4c..0x8c3b58); a
# player who played counts an appearance for his clauses (0x8c3b5e..0x8c3cb2) and leaves the omission list
# [esp+0x48] (0x8c3cb7..0x8c3ccb). 20 rows (`cmp dl, 0x14` 0x8c3cd9).
_AC_ROW, _AC_SIDE = "(uint32_t)R8(esp + 0x13u)", "(uint32_t)R8(esp + 0x11u)"
INSNS.update({
    0x8C3B2E: ("add ecx, eax",
               f"ecx = {_AC_ROW} < 20u ? ecx + eax : ecx + {_off('ecx', _AC_SIDE, _AC_ROW)};"),
    0x8C3B5E: ("mov ecx, dword ptr [0xae23bc]",
               f"if ({_AC_ROW} >= 20u) " + _reader("1u", _AC_ROW, "eax", "0u", "0u")
               + " ecx = R32(0xae23bcu);"),
})
PATCHES[0x8C3CD9] = (0x14, _rows("R32(esp + 0x1e0u)", _AC_SIDE))           # cmp dl, 0x14

# RulingBody::process_match 0x7e7ff0 (thiscall; after 0x20 bytes of locals and pushes the fixture is [esp+0x24],
# the record [esp+0x28]; side byte [esp+0x13], row byte [esp+0x34]). edi = row + 0x32 from record + side*0x625 +
# 0x1c2 (0x7e81e3), ebp = the row (0x7e81ed), 20 rows (`add edi, 0x49` 0x7e82b2, `cmp dl, 0x14` 0x7e82b7). A
# substitute who did not come on is skipped (0x7e8203..0x7e820b). The row goes to Discipline::handle_referee_assault
# 0x55e300 and to the body's booking slot (vtable +8, 0x7e82a1..0x7e82ab; 30 forms, 0x7db150..0x7e4410 and 0x4011f0),
# which read only fields 0..0x48 of the row they get. In a friendly ([esp+0x1c] = 1, 0x7e8013..0x7e8027) only
# some offences reach the slot (0x7e8270..0x7e829f).
_RB = "R32(esp + 0x28u)"
INSNS.update({
    0x7E82A1: ("mov eax, dword ptr [esp + 0x24]",
               "if ((uint32_t)R8(esp + 0x34u) >= 20u) "
               + _reader("2u", "(uint32_t)R8(esp + 0x34u)", "R32(ebp)", "0u", "ebp")
               + " eax = R32(esp + 0x24u);"),
    0x7E82B2: ("add edi, 0x49", f"edi = {_step(_RB, 'edi')};"),
})
PATCHES[0x7E82B7] = (0x14, _rows(_RB, "(uint32_t)R8(esp + 0x13u)"))         # cmp dl, 0x14

# CONTRACT_MANAGER::update_after_match 0x4ca6d0 (above) also walks the word [esp+0x40] = block + 0x35 + row*2
# (0x4ca8c4, + 2 a row at 0x4cad49), read once at 0x4ca9b7: when it is 1 and the row's +0x22 is set, the bonus of
# contract +0x18 is paid (0x4ca9bb..0x4ca9da). fill_match_record writes the formation's 11 slot positions at block
# +0x35 and the 11 attacking positions at +0x4b (Formation::get_slot_position 0x5b2ae0, 0x72a711..0x72a743), so
# rows 0..10 read their slot's position and rows 11..19 the attacking positions of slots 0..8, as in the original.
# Rows 20.. have no slot (past +0x5f are other header fields: +0x61, +0x65, +0x69..), so they read a zero word.
INSNS[0x4CA9B7] = ("mov eax, dword ptr [esp + 0x40]",
                   "eax = " + _call("rt_bench_record_position_word", ["R32(esp + 0x40u)", "(uint32_t)R8(esp + 0xeu)"])
                   + ";")
