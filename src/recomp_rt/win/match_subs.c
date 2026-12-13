/* Substitution opportunities in a match (subs_opportunity.h): the rule option substitution_opportunities (rules_list.h;
 * docs/specs/2026-12-14-2026-27-substitutions-spec.md; docs/research/2026-11-30-modern-subs.md, section "How substitutions are made").
 * Only while it is on: with it off no engine is followed, and every hook gives the original's value.
 *
 * Words: engine = CM3_MATCH_ENGINE. Its MATCH_MAN of side s is at engine +0x9032 + s*0xd0 (MATCH_MAN::init 0x6db500
 * is called on them at 0x6b8866 and 0x6b89b9). MATCH_MAN +0x17 is the substitutions left (set at 0x6dbaed, lowered
 * by make_substitutions 0x6e1500..0x6e1509 and Tactics_Screen::apply_substitution 0x8ac520..0x8ac530), +0x23 the
 * side's first match player (0x6db76e; rows of 0x1be bytes, as make_substitutions walks them at 0x6e11f7..0x6e1232),
 * +0x37 the fixture (0x6e11f4). The engine keeps its fixture at +0x4792 (init_match 0x6b7f4e), the clock at +0x8ed0,
 * the state at +0x8eb2, and byte +0 is set in a quick match (0x6b85ec..0x6b8604).
 *
 * A match in progress is never saved, so the count lives here, in host memory, for the life of the engine: the match
 * screen is pushed as a flagged screen (open_match_screen 0x718ac6..0x718adf, flag 1), and both save paths of
 * menubar_handle_command refuse while a flagged screen is open (ScreenManager::count_flagged_screens 0x803d50:
 * autosave 0x7616d8..0x7616e0, Save Game 0x762714..0x76274d, "Unable To Save" 0x99081c). Background matches are
 * played inside one call of the day's pass.
 *
 * - The start: init_match 0x6b7f20 (its wrap in season_match_grid.c) calls rt_subs_opp_match_start.
 * - The count: a fall of +0x17 across make_substitutions 0x6e1090 (the computer) or Tactics_Screen::apply_changes
 *   0x8a80d0 (the human, engine at screen +4 and side at +0xde9, 0x8a8259, 0x8a8279).
 * - The limit: with none left, the readers of +0x17 read 0 (rt_subs_opp_left, tools/recomp/subs_opportunity.py), so
 *   the original's own "no substitutions left" paths run.
 * - Extra time: rt_subs_opp_extra_time at the moves to 0x483 (0x6bdc88, 0x6bdd7e).
 * - The box on return to the match: rt_subs_opp_return_text (0x8a8939).
 * - The end: the wrap of the engine's destructor 0x6b97a0 prints the totals and frees the slot.
 *
 * RECOMP_MODERN_SUBS_LOG=1 prints the start, each opportunity, extra time and the totals of every match. */
#include "win.h"
#include "native.h"
#include "rules.h"
#include "subs_opportunity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENGINE_FIXTURE 0x4792u
#define ENGINE_STATE 0x8eb2u
#define ENGINE_CLOCK 0x8ed0u
#define ENGINE_MAN 0x9032u
#define MAN_BYTES 0xd0u
#define MAN_LEFT 0x17u
#define MAN_ROWS 0x23u
#define MAN_FIXTURE 0x37u
#define ROW_BYTES 0x1beu
#define TEXT_BYTES 0x2700u

typedef struct {
    uint32_t engine;          /* 0: free */
    uint32_t fixture;
    int extra_time;
    int limits;               /* substitution_opportunities on: the limits and the extra-time substitute apply */
    SubsOpp side[2];
} Match;

/* The watched match and the background matches of a day can have engines at once (MATCH_DAY::play_matches 0x6b4360
 * allocates at 0x6b4a48 and 0x6b52fe). A slot is taken at init_match and freed by the destructor. */
#define MATCHES 32
static Match matches[MATCHES];


static Match *match_of(uint32_t engine)
{
    if (!engine) return NULL;
    for (int i = 0; i < MATCHES; i++)
        if (matches[i].engine == engine) return &matches[i];
    return NULL;
}

/* A side's MATCH_MAN in an engine. */
static uint32_t man_of(uint32_t engine, int side) { return engine + ENGINE_MAN + (uint32_t)side * MAN_BYTES; }

/* The match and side of a MATCH_MAN. */
static Match *match_of_man(uint32_t man, int *side)
{
    for (int i = 0; i < MATCHES; i++) {
        uint32_t e = matches[i].engine;
        if (!e) continue;
        for (int s = 0; s < 2; s++)
            if (man == man_of(e, s)) {
                *side = s;
                return &matches[i];
            }
    }
    return NULL;
}

static int clock_of(uint32_t engine) { return (int16_t)rd16(g_mem, engine + ENGINE_CLOCK); }

static int in_break(uint32_t engine)
{
    return subs_opp_break(rd8(g_mem, engine) != 0, rd8(g_mem, engine + ENGINE_STATE), clock_of(engine));
}

static const char *side_name(const Match *m, int side)
{
    return rt_readable(m->fixture) ? rt_subs_club_name(rd32(g_mem, m->fixture + (side ? 0x20u : 0x1cu))) : "-";
}

/* The head of a log line about one side: "recomp: subs opportunity: <lead>A v B, side N (club)", the lead "" or
 * "injury, " or "total ". The caller finishes the line. */
static void log_side(const char *lead, const Match *m, int side)
{
    fprintf(stderr, "recomp: subs opportunity: %s%s v %s, side %d (%s)", lead, side_name(m, 0), side_name(m, 1), side,
            side_name(m, side));
}

void rt_subs_opp_match_start(uint32_t engine)
{
    Match *m = match_of(engine);
    if (m) m->engine = 0;
    int limits = rule_on(RULE_SUBSTITUTION_OPPORTUNITIES);
    /* With the rule option off the match is followed only for the call log (RECOMP_SUBS_CALL_FOLLOW, the measurement of
     * tests/smoke/modern_subs_run.py): no limit, no extra substitute, so the match plays as the original's. */
    if (rt_unwinding || !rt_readable(engine) || (!limits && !getenv("RECOMP_SUBS_CALL_FOLLOW"))) return;
    uint32_t fixture = rd32(g_mem, engine + ENGINE_FIXTURE);
    if (!rt_readable(fixture)) return;
    if (!m) {
        static int next;
        for (int i = 0; i < MATCHES && !m; i++)
            if (!matches[i].engine) m = &matches[i];
        if (!m) m = &matches[next++ % MATCHES];   /* an engine never destroyed: reuse the oldest slot */
    }
    /* The fixture's competition record is +0x14 (0x5c6166..0x5c616b; 0x55d29f); its substitutes used are bits 4
     * to 7 of +0x4d, after init_match's cap (0x6b8006..0x6b802a). A friendly has no limit, and so has a 'B' or Under
     * 21 International: ReserveComp::add_b_or_under21_fixture 0x7e6720 makes it beside a senior international and
     * copies the senior's word (0x7e6773..0x7e6785), so before a friendly it has the friendly's counts. The record ids
     * are [0x9cf794] and [0x9cf798] (compared with [rec] at 0x5aaac5..0x5aaad7, 0x76b63a). */
    uint32_t rec = rd32(g_mem, fixture + 0x14);
    uint32_t id = rt_readable(rec) ? rd32(g_mem, rec) : 0;
    int reserve = rt_readable(rec) && (id == rd32(g_mem, 0x9cf794) || id == rd32(g_mem, 0x9cf798));
    int friendly = rt_subs_friendly_record(rec) || reserve;
    int used = (rd16(g_mem, fixture + 0x4d) >> 4) & 0xf;
    SubsOpp side0 = subs_opp_start(friendly, used), side1 = subs_opp_start(friendly, used);
    if (!limits) side0.limit = side1.limit = 0;
    *m = (Match){engine, fixture, 0, limits, {side0, side1}};
    if (rt_subs_logging())
        fprintf(stderr, "recomp: subs opportunity: start %s v %s%s%s, used %d, limit %d, left %u and %u\n",
                side_name(m, 0), side_name(m, 1), reserve ? " (B or Under 21)" : friendly ? " (friendly)" : "",
                rd8(g_mem, engine) ? " (quick)" : "", used, m->side[0].limit,
                rd8(g_mem, man_of(engine, 0) + MAN_LEFT), rd8(g_mem, man_of(engine, 1) + MAN_LEFT));
}

/* For the wait step minute:N (waits.c): the clock of the one live match. The watched match is the only engine
 * alive while its match screen is up (background matches are played inside one call and freed), so with one
 * slot in use its clock is the watched match's. 0 when no engine is followed or more than one is alive. */
int rt_subs_live_clock(int *clock)
{
    int live = 0;
    uint32_t engine = 0;
    for (int i = 0; i < MATCHES; i++)
        if (matches[i].engine) {
            live++;
            engine = matches[i].engine;
        }
    if (live != 1) return 0;
    *clock = clock_of(engine);
    return 1;
}

/* The substitutions left that a reader of MATCH_MAN +0x17 sees: value, or 0 when the side has no opportunity left
 * outside a break. */
uint32_t rt_subs_opp_left(uint32_t man, uint32_t value)
{
    int side;
    Match *m = value ? match_of_man(man, &side) : NULL;
    if (!m) return value;
    return subs_opp_allowed(&m->side[side], in_break(m->engine), clock_of(m->engine)) ? value : 0;
}

/* A side's substitutions left went from before to now: count the opportunity. who: "computer" or "human". */
static void note(Match *m, int side, uint32_t before, const char *who)
{
    uint32_t engine = m->engine, now = rd8(g_mem, man_of(engine, side) + MAN_LEFT);
    if (now >= before) return;
    int clock = clock_of(engine), brk = in_break(engine);
    SubsOpp *o = &m->side[side];
    int new_one = subs_opp_note(o, brk, clock);
    if (rt_subs_logging()) {
        log_side("", m, side);
        fprintf(stderr, ", %s, minute %d (clock %d), %u on, %s, opportunity %d of %d%s\n", who, clock / 11, clock,
                before - now, brk ? "break" : new_one ? "play" : "play, same stoppage", o->used, o->limit,
                o->limit && o->used > o->limit ? " (over the limit)" : "");
    }
}

/* The injury call of make_substitutions: `call 0x6e1090` at 0x6d0e3f (in 0x6d0b60, after `push 0` and `lea ecx,
 * [esi+0x9032]`), so the return address is 0x6d0e44. A computer side's player is injured there. */
#define INJURY_FROM_MAKE 0x006d0e44u

/* The injury line of the measurement (RECOMP_MODERN_SUBS_LOG): the state of the side before the call, and what it made. */
static int unused_bench(uint32_t man);

static void injury_line(Match *m, int side, uint32_t before, uint32_t after, int brk, int allowed, int unused)
{
    const SubsOpp *o = &m->side[side];
    const char *state = !before ? "no substitutes left" : brk ? "break" : !o->limit ? "no limit" :
                        allowed ? "opportunity left" : "no opportunity left";
    log_side("injury, ", m, side);
    fprintf(stderr, ", minute %d (clock %d), %s, used %d of %d, left %u, unused bench %d, made %u\n",
            clock_of(m->engine) / 11, clock_of(m->engine), state, o->used, o->limit, before, unused,
            before > after ? before - after : 0);
}

/* One line per computer call (the picker check): who called, the minute, the substitutes left before and after, the
 * unused bench before the call, and how many came on. "none on" is a call that brought nobody on. */
static void call_line(Match *m, int side, uint32_t from, uint32_t before, uint32_t after, int bench, int clock)
{
    fprintf(stderr, "recomp: subs call: %s v %s, side %d (%s), minute %d (clock %d), from %#x, left %u -> %u, "
                    "unused bench %d, made %u%s\n",
            side_name(m, 0), side_name(m, 1), side, side_name(m, side), clock / 11, clock, from, before, after,
            bench, before > after ? before - after : 0, before == 0 ? " (none left)" : before == after ? " (none on)" : "");
}

/* MATCH_MAN::make_substitutions 0x6e1090, thiscall (flag), ret 4: the computer's substitutions (2.1 of the note). */
void o_006e1090(void);
static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args);   /* defined below */

/* The stoppage calls of CM3_MATCH_ENGINE::handle_stoppage 0x6c54a0: `call 0x6e1090` at 0x6c5854 (side 0) and 0x6c59f9
 * (side 1), so the return addresses are 0x6c5859 and 0x6c59fe. */
#define STOPPAGE_FROM_0 0x006c5859u
#define STOPPAGE_FROM_1 0x006c59feu

/* The computer's use of its substitutions under substitution_opportunities (balance of 2026-12-02, research note section
 * "Computer balance"). With 3 opportunities the computer brings on one player in 75% of its opportunities, so a side
 * allowed 5 mostly stops at 3, where the human can bring on two or three at once.
 *
 * Follow-up: after a stoppage call that brought someone on, while the side has more substitutes left than
 * opportunities left, make_substitutions runs again at the same clock, at most FOLLOW_UPS times. The same clock is the
 * same stoppage, so it uses no new opportunity (subs_opp_note), and the game's own picker still decides whether anyone
 * comes on: a follow-up that brings nobody on ends it. The nested call goes through this wrap, which counts it.
 *
 * Last opportunity: when that stoppage used the side's last opportunity at minute LAST_MINUTE or later, one more call at
 * the same clock gives each unused bench player LAST_BONUS in the picker's score (the scorer wrap below), so the picker
 * fills the places it weighs from the bench; it still chooses who fits which place. The picker's own lead for a player
 * already on the pitch is about 7000 to 12000; a player far out of position scores about -143000, so the bonus does not
 * put a bench goalkeeper in an outfield place (checked by last_call). */
#define FOLLOW_UPS 2
#define LAST_MINUTE 70
#define LAST_BONUS 30000
static int bonus_now;               /* LAST_BONUS during the last-opportunity call, else 0 */
static uint32_t bonus_rows;         /* the side's match rows (MATCH_MAN +0x23) of that call */
static int following;               /* 1 inside a follow-up: no follow-up of a follow-up */

/* The goalkeeper rating of the player of a match row: the row's staff (+0x69, as bench_record.c reads it), its player
 * data (staff +0x61, as the picker pushes it at 0x6e247c) and the rating at +0x0f. */
static int keeper_of(uint32_t rows, int r)
{
    uint32_t staff = rd32(g_mem, rows + (uint32_t)r * ROW_BYTES + 0x69);
    uint32_t data = rt_readable(staff) ? rd32(g_mem, staff + 0x61) : 0;
    return rt_readable(data) ? (int)rd8(g_mem, data + 0x0f) : 0;
}

/* The last-opportunity call. With RECOMP_MODERN_SUBS_LOG, one line "subs last:" with who came on and who went off, by
 * the rows' +0x19 (0xff unused, 0xfc off, as make_substitutions sets it at 0x6e15d5): a goalkeeper (rating 15 or more)
 * who comes on while no goalkeeper goes off has been put in an outfield place. */
static void last_call(Match *m, int side, uint32_t man, const uint32_t *args)
{
    uint32_t rows = rd32(g_mem, man + MAN_ROWS);
    if (!rt_readable(rows)) return;
    uint8_t state[26];
    for (int r = 0; r < 26; r++) state[r] = (uint8_t)rd8(g_mem, rows + (uint32_t)r * ROW_BYTES + 0x19);
    bonus_rows = rows;
    bonus_now = LAST_BONUS;
    native_hold_picker(1);              /* the picker's calls of the scorer go through its wrap */
    call_this(0x006e1090u, man, 1, args);
    native_hold_picker(0);
    bonus_now = 0;
    if (!rt_subs_logging() || rt_unwinding) return;
    int on = 0, off = 0, keepers_on = 0, keepers_off = 0;
    for (int r = 0; r < 26; r++) {
        uint32_t now = rd8(g_mem, rows + (uint32_t)r * ROW_BYTES + 0x19);
        if (state[r] == 0xff && now != 0xff) {
            on++;
            keepers_on += keeper_of(rows, r) >= 15;
        } else if (state[r] != 0xfc && now == 0xfc) {
            off++;
            keepers_off += keeper_of(rows, r) >= 15;
        }
    }
    fprintf(stderr, "recomp: subs last: %s v %s, side %d (%s), minute %d, on %d (goalkeepers %d), off %d "
                    "(goalkeepers %d)%s\n",
            side_name(m, 0), side_name(m, 1), side, side_name(m, side), clock_of(m->engine) / 11, on, keepers_on, off,
            keepers_off, keepers_on > keepers_off ? " (goalkeeper in an outfield place)" : "");
}

static void follow_up(Match *m, int side, uint32_t man, uint32_t flag)
{
    uint32_t args[1] = {flag};
    following = 1;
    for (int k = 0; k < FOLLOW_UPS && !rt_unwinding; k++) {
        uint32_t left = rd8(g_mem, man + MAN_LEFT);
        int opportunities = subs_opp_left(&m->side[side]);
        if (!left || opportunities < 0 || (int)left <= opportunities) break;
        call_this(0x006e1090u, man, 1, args);
        if (rd8(g_mem, man + MAN_LEFT) >= left) break;   /* the picker brought nobody on */
    }
    if (!rt_unwinding && rd8(g_mem, man + MAN_LEFT) && subs_opp_left(&m->side[side]) == 0 &&
        clock_of(m->engine) >= LAST_MINUTE * 11)
        last_call(m, side, man, args);
    following = 0;
}

RT_WRAP(006e1090, make_substitutions_count)
{
    uint32_t man = cpu.ecx, from = rd32(g_mem, cpu.esp);   /* at entry, [esp] is the return address */
    uint32_t flag = rt_arg(0);
    int side;
    Match *m = match_of_man(man, &side);
    uint32_t before = m ? rd8(g_mem, man + MAN_LEFT) : 0;
    int injury = m && from == INJURY_FROM_MAKE && rt_subs_logging();
    int brk = 0, allowed = 1, unused = 0;
    if (injury) {
        brk = in_break(m->engine);
        allowed = subs_opp_allowed(&m->side[side], brk, clock_of(m->engine));
        unused = unused_bench(man);
    }
    /* Every computer call of a followed match (RECOMP_MODERN_SUBS_LOG): the bench and the clock before the call; the
     * call may bring on nobody. */
    int call_log = m && !injury && rt_subs_logging();
    int bench_before = call_log ? unused_bench(man) : 0;
    int clock_before = call_log ? clock_of(m->engine) : 0;
    o_006e1090();
    if (m && !rt_unwinding) {
        note(m, side, before, "computer");
        if (injury) injury_line(m, side, before, rd8(g_mem, man + MAN_LEFT), brk, allowed, unused);
        if (call_log) call_line(m, side, from, before, rd8(g_mem, man + MAN_LEFT), bench_before, clock_before);
        /* The follow-up in the same stoppage (follow_up above): only for a stoppage call that brought someone on. */
        if (m->limits && !following && (from == STOPPAGE_FROM_0 || from == STOPPAGE_FROM_1) &&
            rd8(g_mem, man + MAN_LEFT) < before)
            follow_up(m, side, man, flag);
    }
}

/* The picker's scorer match_man_score_player_for_role 0x6e2f20 (cdecl, 15 arguments; the picker
 * match_man_assign_players_to_positions 0x6e2000 calls it at 0x6e2406 and 0x6e2482). During the last-opportunity call
 * (last_call) an unused bench player of the side gets LAST_BONUS: argument 0 is the candidate's staff, found as the
 * staff (+0x69) of a bench row (11 or later) whose +0x19 is 0xff, as make_substitutions tests it at 0x6e11f4..0x6e123d.
 * Outside that call the scorer runs unchanged. */
void o_006e2f20(void);
/* teamsel.c's wrap of 0x6e2f20 calls this first. 0 outside a last-opportunity call: the wrap goes on as it would.
 * Else it runs score (the recompiled or native function, never the memo: the bonus is not one of its arguments),
 * adds the bonus and gives 1. */
int rt_subs_score_bonus(void (*score)(void))
{
    int bonus = bonus_now, row = -1;
    if (!bonus) return 0;
    uint32_t player = rt_arg(0);
    if (bonus_rows)
        for (int r = 11; r < 26 && row < 0; r++)
            if (rd32(g_mem, bonus_rows + (uint32_t)r * ROW_BYTES + 0x69) == player) row = r;
    score();
    if (row >= 11 && rd8(g_mem, bonus_rows + (uint32_t)row * ROW_BYTES + 0x19) == 0xff) cpu.eax += (uint32_t)bonus;
    return 1;
}

/* Tactics_Screen::apply_changes 0x8a80d0, thiscall (), ret 0: the human's queued substitutions on return to the
 * match (0x8a8264..0x8a82e9, one apply_substitution 0x8ac3d0 a pair). */
void o_008a80d0(void);
RT_WRAP(008a80d0, apply_changes_count)
{
    uint32_t screen = cpu.ecx, engine = rt_readable(screen) ? rd32(g_mem, screen + 4) : 0;
    Match *m = match_of(engine);
    int side = m ? (int8_t)rd8(g_mem, screen + 0xde9) : -1;
    uint32_t man = man_of(engine, side);
    uint32_t before = side == 0 || side == 1 ? rd8(g_mem, man + MAN_LEFT) : 0;
    o_008a80d0();
    if (m && (side == 0 || side == 1) && !rt_unwinding) note(m, side, before, "human");
}

/* The players of a side's bench who have not played: rows 11 to 11 + the bench of the fixture whose +0x19 is 0xff,
 * as make_substitutions counts them (0x6e11f4..0x6e123d). */
static int unused_bench(uint32_t man)
{
    uint32_t rows = rd32(g_mem, man + MAN_ROWS), fixture = rd32(g_mem, man + MAN_FIXTURE);
    if (!rt_readable(rows) || !rt_readable(fixture)) return 0;
    int n = 0, last = 11 + (int)(rd8(g_mem, fixture + 0x4d) & 0xf);
    for (int r = 11; r < last; r++) n += rd8(g_mem, rows + (uint32_t)r * ROW_BYTES + 0x19) == 0xff;
    return n;
}

/* CM3_MATCH_ENGINE::period_completed 0x6bd930 at the move to extra time (end of the period 0x483: 0x6bdc88,
 * 0x6bdd7e): one more substitute, never past the unused bench, and one more opportunity. */
void rt_subs_opp_extra_time(uint32_t engine)
{
    Match *m = match_of(engine);
    if (!m || m->extra_time) return;
    m->extra_time = 1;
    for (int side = 0; side < 2; side++) {
        uint32_t man = man_of(engine, side);
        int left = rd8(g_mem, man + MAN_LEFT), unused = unused_bench(man);
        int more = m->limits ? subs_opp_extra_sub(left, unused) : left;
        if (more != left) wr8(g_mem, man + MAN_LEFT, (uint32_t)more);
        subs_opp_extra_time(&m->side[side]);
        if (rt_subs_logging()) {
            log_side("", m, side);
            fprintf(stderr, ", extra time: substitutions left %d -> %d (unused bench %d), opportunities used %d of %d\n",
                    left, more, unused, m->side[side].used, m->side[side].limit);
        }
    }
}

/* build_return_to_match_text 0x8a8630, at 0x8a8939 after the lines of the queued substitutions: screen is the
 * Tactics_Screen (ebp), text its box text [esp+0x1374] (paragraphs joined by "\n\n", 0x9ed918; the box at 0x8a8e9e
 * shows it when it is not empty). With substitutions queued (+0x4a1f) and a limit, a line with the opportunities left
 * after this return. The text buffer runs to the end of the frame: 0x3a74 - 0x1374 = 0x2700 bytes (0x8a8630). */
void rt_subs_opp_return_text(uint32_t screen, uint32_t text)
{
    if (!rt_readable(screen) || (int8_t)rd8(g_mem, screen + 0x4a1f) <= 0) return;
    uint32_t engine = rd32(g_mem, screen + 4);
    Match *m = match_of(engine);
    int side = m ? (int8_t)rd8(g_mem, screen + 0xde9) : -1;
    if ((side != 0 && side != 1) || !m->side[side].limit) return;
    int brk = in_break(engine);
    int left = subs_opp_left_after(&m->side[side], brk, clock_of(engine));
    char line[160];
    snprintf(line, sizeof line, "%sSubstitution opportunities left: %d.",
             brk ? "Substitutions at a break use no substitution opportunity. " : "", left);
    char *s = win_str(text);
    size_t n = strnlen(s, TEXT_BYTES);
    if (n + 2 + strlen(line) + 1 > TEXT_BYTES) return;
    if (n) {
        strcpy(s + n, "\n\n");
        n += 2;
    }
    strcpy(s + n, line);
}

/* CM3_MATCH_ENGINE::~CM3_MATCH_ENGINE 0x6b97a0, thiscall (), ret 0. */
void o_006b97a0(void);
RT_WRAP(006b97a0, engine_free_subs)
{
    Match *m = rt_unwinding ? NULL : match_of(cpu.ecx);
    if (m) {
        if (rt_subs_logging())
            for (int side = 0; side < 2; side++) {
                log_side("total ", m, side);
                fprintf(stderr, ": %d opportunities of %d%s, %d at breaks, substitutions left %u\n",
                        m->side[side].used, m->side[side].limit, m->extra_time ? " (extra time)" : "",
                        m->side[side].at_break, rd8(g_mem, man_of(m->engine, side) + MAN_LEFT));
            }
        m->engine = 0;
    }
    o_006b97a0();
}

/* --- The line on the tactics screen: "Opportunities left: N", left of the formation heading. --- */

#define SCREENS 0xb74450u           /* the screen manager (columns.c, compare.c): the display of each channel */
#define CHANNEL 0x382au             /* word: the current channel */
#define CHANNEL_DISPLAYS 0x7fcu     /* pointer per channel, a channel's stride 0x300 (0x803f30, 0x804100) */
#define DISPLAY_STRIDE 0x300u
#define WIDGET_CREATE 0x55f990u     /* Display::add_item, thiscall, 18 arguments */
#define TACTICS_SIDE 0xde9u         /* the side of the tactics screen, int8 (apply_changes 0x8a8279) */
#define LINE_X1 110                 /* 800x600 numbers; the widget create scales them. The heading row of the list, left of */
#define LINE_Y1 108                 /* the formation (4-4-2): in widescreen and classic the formation starts at x 261 */
#define LINE_X2 250
#define LINE_Y2 134
#define LINE_FONT 1
#define LINE_FLAGS 1                /* left */
#define LINE_TEXT 0xaebde8u         /* the text colour of the squad list's cells (best_xi.c LIST_TEXT) */
#define LINE_ROOM 40

static uint32_t line_text;          /* a game-memory buffer for the text, made once */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* The current channel's display: the screen manager's pointer for the channel (0x804100 reads it so). */
static uint32_t current_display(void)
{
    uint32_t channel = (uint32_t)(int32_t)(int16_t)rd16(g_mem, SCREENS + CHANNEL);
    return rd32(g_mem, SCREENS + CHANNEL_DISPLAYS + channel * DISPLAY_STRIDE);
}

/* Tactics_Screen (the builder's this, 0x899ea0): the engine at +4 and the side at +0xde9. Called after the screen is
 * built (columns.c). With a live match whose side has a limit, one text item of the screen's display: the
 * opportunities left now. The count is the one at the build: a substitution queued now counts on return (0x8a8630). */
void rt_subs_opp_tactics_line(uint32_t screen)
{
    if (!rt_readable(screen)) return;
    Match *m = match_of(rd32(g_mem, screen + 4));
    int side = (int8_t)rd8(g_mem, screen + TACTICS_SIDE);
    if (!m || (side != 0 && side != 1) || !m->side[side].limit) return;
    uint32_t display = current_display();
    if (!rt_readable(display)) return;
    if (!line_text) line_text = rt_alloc_str("Opportunities left: 00                ");
    int left = subs_opp_left(&m->side[side]);
    char text[LINE_ROOM];
    snprintf(text, sizeof text, "Opportunities left: %d", left);
    win_put_str(line_text, text, LINE_ROOM);
    uint32_t w[18] = {2, LINE_X1, LINE_Y1, LINE_X2, LINE_Y2, 0, 0, 0, 0, 0, LINE_FLAGS, LINE_FONT, LINE_TEXT,
                      line_text, 0, 0, 0, 0xffffffffu};
    call_this(WIDGET_CREATE, display, 18, w);
    if (rt_subs_logging())
        fprintf(stderr, "recomp: subs opportunity: tactics line, side %d, %d left\n", side, left);
}
