/* Substitution opportunities in a match (subs_opportunity.h; docs/specs/2026-11-30-modern-subs-plan.md, Phase 5;
 * docs/research/2026-11-30-modern-subs.md, section "Phase 4"). Only while modern_substitutions is on: with it off no
 * engine is followed, and every hook gives the original's value.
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
#include "options.h"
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

int rt_subs_friendly_record(uint32_t rec);   /* season_kind_subs.c: Friendly::is_friendly_competition 0x5c6710 */

typedef struct {
    uint32_t engine;          /* 0: free */
    uint32_t fixture;
    int extra_time;
    SubsOpp side[2];
} Match;

/* The watched match and the background matches of a day can have engines at once (MATCH_DAY::play_matches 0x6b4360
 * allocates at 0x6b4a48 and 0x6b52fe). A slot is taken at init_match and freed by the destructor. */
#define MATCHES 32
static Match matches[MATCHES];

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_MODERN_SUBS_LOG") && *getenv("RECOMP_MODERN_SUBS_LOG");
    return on;
}

static Match *match_of(uint32_t engine)
{
    if (!engine) return NULL;
    for (int i = 0; i < MATCHES; i++)
        if (matches[i].engine == engine) return &matches[i];
    return NULL;
}

/* The match and side of a MATCH_MAN. */
static Match *match_of_man(uint32_t man, int *side)
{
    for (int i = 0; i < MATCHES; i++) {
        uint32_t e = matches[i].engine;
        if (!e) continue;
        if (man == e + ENGINE_MAN) return *side = 0, &matches[i];
        if (man == e + ENGINE_MAN + MAN_BYTES) return *side = 1, &matches[i];
    }
    return NULL;
}

static int clock_of(uint32_t engine) { return (int16_t)rd16(g_mem, engine + ENGINE_CLOCK); }

static int in_break(uint32_t engine)
{
    return subs_opp_break(rd8(g_mem, engine) != 0, rd8(g_mem, engine + ENGINE_STATE), clock_of(engine));
}

/* A club's name for a log line: club +4 when club is a record of the club table [0xae23b4] (0x245 bytes a record,
 * [0xae235c] records), else "-". */
static const char *club_name(uint32_t club)
{
    uint32_t table = rd32(g_mem, 0xae23b4), count = rd32(g_mem, 0xae235c);
    if (!readable(table) || club < table || (club - table) % 0x245u || (club - table) / 0x245u >= count) return "-";
    return win_str(club + 4);
}

static const char *side_name(const Match *m, int side)
{
    return readable(m->fixture) ? club_name(rd32(g_mem, m->fixture + (side ? 0x20u : 0x1cu))) : "-";
}

void rt_subs_opp_match_start(uint32_t engine)
{
    Match *m = match_of(engine);
    if (m) m->engine = 0;
    if (rt_unwinding || !options_bool(OPT_MODERN_SUBSTITUTIONS) || !readable(engine)) return;
    uint32_t fixture = rd32(g_mem, engine + ENGINE_FIXTURE);
    if (!readable(fixture)) return;
    if (!m) {
        static int next;
        for (int i = 0; i < MATCHES && !m; i++)
            if (!matches[i].engine) m = &matches[i];
        if (!m) m = &matches[next++ % MATCHES];   /* an engine never destroyed: reuse the oldest slot */
    }
    /* The fixture's competition record is +0x14 (0x5c6166..0x5c616b; 0x55d29f); its substitutes used are bits 4
     * to 7 of +0x4d, after init_match's cap (0x6b8006..0x6b802a). A friendly has no limit, and so has a 'B' or Under
     * 21 International: ReserveComp::add_b_or_under21_fixture 0x7e6720 makes it beside a senior international and
     * copies the senior's word (0x7e6773..0x7e6785), so before a friendly it has the friendly pair. The record ids
     * are [0x9cf794] and [0x9cf798] (compared with [rec] at 0x5aaac5..0x5aaad7, 0x76b63a). */
    uint32_t rec = rd32(g_mem, fixture + 0x14);
    uint32_t id = readable(rec) ? rd32(g_mem, rec) : 0;
    int reserve = readable(rec) && (id == rd32(g_mem, 0x9cf794) || id == rd32(g_mem, 0x9cf798));
    int friendly = rt_subs_friendly_record(rec) || reserve;
    int used = (rd16(g_mem, fixture + 0x4d) >> 4) & 0xf;
    *m = (Match){engine, fixture, 0, {subs_opp_start(friendly, used), subs_opp_start(friendly, used)}};
    if (logging())
        fprintf(stderr, "recomp: subs opportunity: start %s v %s%s%s, used %d, limit %d, left %u and %u\n",
                side_name(m, 0), side_name(m, 1), reserve ? " (B or Under 21)" : friendly ? " (friendly)" : "",
                rd8(g_mem, engine) ? " (quick)" : "", used, m->side[0].limit,
                rd8(g_mem, engine + ENGINE_MAN + MAN_LEFT), rd8(g_mem, engine + ENGINE_MAN + MAN_BYTES + MAN_LEFT));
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
    uint32_t engine = m->engine, now = rd8(g_mem, engine + ENGINE_MAN + (uint32_t)side * MAN_BYTES + MAN_LEFT);
    if (now >= before) return;
    int clock = clock_of(engine), brk = in_break(engine);
    SubsOpp *o = &m->side[side];
    int new_one = subs_opp_note(o, brk, clock);
    if (logging())
        fprintf(stderr, "recomp: subs opportunity: %s v %s, side %d (%s), %s, minute %d (clock %d), %u on, %s, "
                        "opportunity %d of %d%s\n",
                side_name(m, 0), side_name(m, 1), side, side_name(m, side), who, clock / 11, clock, before - now,
                brk ? "break" : new_one ? "play" : "play, same stoppage", o->used, o->limit,
                o->limit && o->used > o->limit ? " (over the limit)" : "");
}

/* The injury call of make_substitutions: `call 0x6e1090` at 0x6d0e3f (in 0x6d0b60, after `push 0` and `lea ecx,
 * [esi+0x9032]`), so the return address is 0x6d0e44. A computer side's player is injured there. */
#define INJURY_FROM_MAKE 0x006d0e44u

/* The injury line of the measurement (Phase 7, (c)): the state of the side before the call, and what it made. */
static int unused_bench(uint32_t man);

static void injury_line(Match *m, int side, uint32_t before, uint32_t after, int brk, int allowed, int unused)
{
    const SubsOpp *o = &m->side[side];
    const char *state = !before ? "no substitutes left" : brk ? "break" : !o->limit ? "no limit" :
                        allowed ? "opportunity left" : "no opportunity left";
    fprintf(stderr, "recomp: subs opportunity: injury, %s v %s, side %d (%s), minute %d (clock %d), %s, used %d of %d, "
                    "left %u, unused bench %d, made %u\n",
            side_name(m, 0), side_name(m, 1), side, side_name(m, side), clock_of(m->engine) / 11,
            clock_of(m->engine), state, o->used, o->limit, before, unused, before > after ? before - after : 0);
}

/* MATCH_MAN::make_substitutions 0x6e1090, thiscall (flag), ret 4: the computer's substitutions (2.1 of the note). */
void o_006e1090(void);
RT_WRAP(006e1090, make_substitutions_count)
{
    uint32_t man = cpu.ecx, from = rd32(g_mem, cpu.esp);   /* at entry, [esp] is the return address */
    int side;
    Match *m = match_of_man(man, &side);
    uint32_t before = m ? rd8(g_mem, man + MAN_LEFT) : 0;
    int injury = m && from == INJURY_FROM_MAKE && logging();
    int brk = 0, allowed = 1, unused = 0;
    if (injury) {
        brk = in_break(m->engine);
        allowed = subs_opp_allowed(&m->side[side], brk, clock_of(m->engine));
        unused = unused_bench(man);
    }
    o_006e1090();
    if (m && !rt_unwinding) {
        note(m, side, before, "computer");
        if (injury) injury_line(m, side, before, rd8(g_mem, man + MAN_LEFT), brk, allowed, unused);
    }
}

/* Tactics_Screen::apply_changes 0x8a80d0, thiscall (), ret 0: the human's queued substitutions on return to the
 * match (0x8a8264..0x8a82e9, one apply_substitution 0x8ac3d0 a pair). */
void o_008a80d0(void);
RT_WRAP(008a80d0, apply_changes_count)
{
    uint32_t screen = cpu.ecx, engine = readable(screen) ? rd32(g_mem, screen + 4) : 0;
    Match *m = match_of(engine);
    int side = m ? (int8_t)rd8(g_mem, screen + 0xde9) : -1;
    uint32_t man = engine + ENGINE_MAN + (uint32_t)side * MAN_BYTES;
    uint32_t before = side == 0 || side == 1 ? rd8(g_mem, man + MAN_LEFT) : 0;
    o_008a80d0();
    if (m && (side == 0 || side == 1) && !rt_unwinding) note(m, side, before, "human");
}

/* The players of a side's bench who have not played: rows 11 to 11 + the bench of the fixture whose +0x19 is 0xff,
 * as make_substitutions counts them (0x6e11f4..0x6e123d). */
static int unused_bench(uint32_t man)
{
    uint32_t rows = rd32(g_mem, man + MAN_ROWS), fixture = rd32(g_mem, man + MAN_FIXTURE);
    if (!readable(rows) || !readable(fixture)) return 0;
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
        uint32_t man = engine + ENGINE_MAN + (uint32_t)side * MAN_BYTES;
        int left = rd8(g_mem, man + MAN_LEFT), unused = unused_bench(man);
        int more = subs_opp_extra_sub(left, unused);
        if (more != left) wr8(g_mem, man + MAN_LEFT, (uint32_t)more);
        subs_opp_extra_time(&m->side[side]);
        if (logging())
            fprintf(stderr, "recomp: subs opportunity: %s v %s, side %d (%s), extra time: substitutions left %d -> "
                            "%d (unused bench %d), opportunities used %d of %d\n",
                    side_name(m, 0), side_name(m, 1), side, side_name(m, side), left, more, unused,
                    m->side[side].used, m->side[side].limit);
    }
}

/* build_return_to_match_text 0x8a8630, at 0x8a8939 after the lines of the queued substitutions: screen is the
 * Tactics_Screen (ebp), text its box text [esp+0x1374] (paragraphs joined by "\n\n", 0x9ed918; the box at 0x8a8e9e
 * shows it when it is not empty). With substitutions queued (+0x4a1f) and a limit, a line with the opportunities left
 * after this return. The text buffer runs to the end of the frame: 0x3a74 - 0x1374 = 0x2700 bytes (0x8a8630). */
void rt_subs_opp_return_text(uint32_t screen, uint32_t text)
{
    if (!readable(screen) || (int8_t)rd8(g_mem, screen + 0x4a1f) <= 0) return;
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
    if (n) strcpy(s + n, "\n\n"), n += 2;
    strcpy(s + n, line);
}

/* CM3_MATCH_ENGINE::~CM3_MATCH_ENGINE 0x6b97a0, thiscall (), ret 0. */
void o_006b97a0(void);
RT_WRAP(006b97a0, engine_free_subs)
{
    Match *m = rt_unwinding ? NULL : match_of(cpu.ecx);
    if (m) {
        if (logging())
            for (int side = 0; side < 2; side++)
                fprintf(stderr, "recomp: subs opportunity: total %s v %s, side %d (%s): %d opportunities of %d%s, "
                                "%d at breaks, substitutions left %u\n",
                        side_name(m, 0), side_name(m, 1), side, side_name(m, side), m->side[side].used,
                        m->side[side].limit, m->extra_time ? " (extra time)" : "", m->side[side].at_break,
                        rd8(g_mem, m->engine + ENGINE_MAN + (uint32_t)side * MAN_BYTES + MAN_LEFT));
        m->engine = 0;
    }
    o_006b97a0();
}

/* --- The line on the tactics screen (b2): "Opportunities left: N", left of the formation heading. --- */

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
    if (!readable(screen)) return;
    Match *m = match_of(rd32(g_mem, screen + 4));
    int side = (int8_t)rd8(g_mem, screen + TACTICS_SIDE);
    if (!m || (side != 0 && side != 1) || !m->side[side].limit) return;
    uint32_t display = current_display();
    if (!readable(display)) return;
    if (!line_text) line_text = rt_alloc_str("Opportunities left: 00                ");
    int left = subs_opp_left(&m->side[side]);
    char text[LINE_ROOM];
    snprintf(text, sizeof text, "Opportunities left: %d", left);
    win_put_str(line_text, text, LINE_ROOM);
    uint32_t w[18] = {2, LINE_X1, LINE_Y1, LINE_X2, LINE_Y2, 0, 0, 0, 0, 0, LINE_FLAGS, LINE_FONT, LINE_TEXT,
                      line_text, 0, 0, 0, 0xffffffffu};
    call_this(WIDGET_CREATE, display, 18, w);
    if (logging())
        fprintf(stderr, "recomp: subs opportunity: tactics line, side %d, %d left\n", side, left);
}
