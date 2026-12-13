/* Rule kind "subs" of the season change (season_change.h; 0.6.0 slice 17): the substitutes used and the named
 * substitutes (the bench) of a competition, from the rules table (columns subs_used and bench, season_rules.h).
 *
 * How the original holds them (docs/research/2026-10-17-season-rules-17.md, section 1):
 * - A competition object keeps the named substitutes at +0x49 (Comp::Comp 0x48c5c9 sets 5) and the substitutes
 *   used at +0x4a (0x48c5cd sets 3). A fixture holds both in the word at +0x4d: the named substitutes in bits 0
 *   to 3, the substitutes used in bits 4 to 7. Comp::set_fixture_substitutes 0x48f2d0 (vtable +0x7c) packs them
 *   when a fixture is made (0x48f2fa..0x48f32d).
 * - Three classes override the slot and still pack the two fields: AusNsl 0x4124e0, FraCup and FraLgeCup 0x5bb100
 *   (a final round sets the named substitutes to 5, 0x5bb10c). GreCup 0x5ea3d0 does not read them: it writes
 *   0x77 (round 10) or 0x37 into the word. The kind changes the nibbles after it with the table's counts.
 * - The match engine and the team screens read the nibbles: the squad is 11 plus the low nibble (for example
 *   0x459aa8, 0x474e49, 0x6d0f8c, 0x6db9ad, 0x8cf8cf), and CM3_MATCH_ENGINE::init_match 0x6b7fe6..0x6b8015 sets a
 *   nibble above 9 to 9. So a count up to 9 works wherever the original reads them (the Greek cup already names 7).
 *   With the bench of 15 both nibbles are capped at the bench cap instead (bench_engine.py), so the player's
 *   counts go up to 15 (override_fixture; substitutions allowed never above the named).
 *
 * The kind writes +0x49 and +0x4a of the competition at the start of the four functions, so the original's own
 * packing, including its fixed rounds, does the rest. It acts only in a season game (start year not 2001, or
 * changing rules on, as slice 15 defines it); the base game and RECOMP_SEASON_CODE=off keep the original's
 * values (Q342). The season is the start year with changing rules off (Q232), else the season of the pass that
 * starts the competition (the before hook), else the season year of the competition (+0x40). A competition with
 * no row, or a row with no count, keeps what it has. A count given as "unknown" keeps the latest earlier count of the
 * file (item 274, season_subs_rule), with a log line for each file and season.
 *
 * The kind has no new_game, loaded or season hook: the fixtures of the first season are made inside the game's
 * creation, after the start year is set, and the fixtures of each later season in start_new_season (before hook
 * of this file), so the wraps see every fixture. RECOMP_SEASON_SUBS_LOG=1 prints each change.
 *
 * The player's options (override_fixture) act in the wraps, in the friendly hook and at the makers that pack the
 * word themselves (rt_fixture_subs). RECOMP_MODERN_SUBS_LOG=1 prints the counts of each new fixture and where they
 * come from (subs_choice.h). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_rules.h"
#include "season_subs_rule.h"
#include "options.h"
#include "subs_choice.h"
#include "season_tie_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_YEAR 0x40u              /* s16: the season year of the competition */
#define COMP_NAMED 0x49u             /* byte: named substitutes */
#define COMP_USED 0x4au              /* byte: substitutes used */

static int pass_season;              /* the season of the last before hook, valid on the day it was set */
static int pass_day, pass_year;


static int active(void)
{
    return season_code_on() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_SEASON_SUBS_LOG") && *getenv("RECOMP_SEASON_SUBS_LOG");
    return on;
}

static int season_of(uint32_t comp)
{
    if (!season_changing_rules()) return season_start_year();
    /* start_new_season runs inside one day's pass, so the season of the before hook holds for that date only: a
     * competition that is skipped, or an unwind between hooks, cannot leave it set. */
    if (pass_season && (int16_t)rd16(g_mem, 0xae2c90) == pass_day && (int16_t)rd16(g_mem, 0xae2c92) == pass_year)
        return pass_season;
    return season_rule_year((int16_t)rd16(g_mem, comp + COMP_YEAR));
}

/* A fixture is made for every match, so the lookup is cached by the class file and the season. The file
 * strings are the constants of the class table, so the pointer is the key. */
typedef struct {
    const char *file;
    int season, mask, used, bench;
} Cached;
static Cached cache[512];
static int cached;

static int lookup(const char *file, int season, int *used, int *bench)
{
    for (int i = 0; i < cached; i++)
        if (cache[i].file == file && cache[i].season == season) {
            *used = cache[i].used;
            *bench = cache[i].bench;
            return cache[i].mask;
        }
    /* The Irish calendar move: the season of the row of the edition (season_rules_row_of). */
    const SeasonRule *row = season_rules_moved(file) ? season_rules_row_of(file, season) : NULL;
    int rule_season = row ? row->season : season, used_from = 0, bench_from = 0;
    int mask = season_subs_rule_from(rule_season, file, used, bench, &used_from, &bench_from);
    /* Item 274: a count carried from an earlier season, once for each file and season (its own list, so a full
     * cache does not print it again; a full list prints no more). */
    int carried = ((mask & SEASON_SUBS_USED) && used_from != rule_season) ||
                  ((mask & SEASON_SUBS_BENCH) && bench_from != rule_season);
    if (carried) {
        static struct { const char *file; int season; } logged[1024];
        static int nlogged;
        int seen = 0;
        for (int i = 0; i < nlogged && !seen; i++) seen = logged[i].file == file && logged[i].season == rule_season;
        if (seen || nlogged >= (int)(sizeof logged / sizeof logged[0])) used_from = bench_from = rule_season;
        else logged[nlogged].file = file, logged[nlogged++].season = rule_season;
    }
    if ((mask & SEASON_SUBS_USED) && used_from != rule_season)
        fprintf(stderr, "recomp: season subs: %s %d/%02d used %d from %d/%02d (unknown in its row)\n", file,
                rule_season, (rule_season + 1) % 100, *used, used_from, (used_from + 1) % 100);
    if ((mask & SEASON_SUBS_BENCH) && bench_from != rule_season)
        fprintf(stderr, "recomp: season subs: %s %d/%02d bench %d from %d/%02d (unknown in its row)\n", file,
                rule_season, (rule_season + 1) % 100, *bench, bench_from, (bench_from + 1) % 100);
    if (!(mask & SEASON_SUBS_USED)) *used = 0;
    if (!(mask & SEASON_SUBS_BENCH)) *bench = 0;
    if (cached < (int)(sizeof cache / sizeof cache[0]))
        cache[cached++] = (Cached){file, season, mask, *used, *bench};
    return mask;
}

/* The competition's own fields, before the original packs them into a fixture. */
static void apply(uint32_t comp)
{
    if (!active() || !rt_readable(comp)) return;
    /* 0.7.4 slice 7: a knockout stage (Cup_Stage, class file "cup_stage") plays the counts of its competition, the
     * object of its record (season_ties_competition). The stage copies the competition's +0x49 and +0x4a only when
     * it is made (Cup_Stage::Cup_Stage 0x522ea5..0x522ebf), so without this a new season's counts missed it. */
    const char *file = season_change_file(comp);
    uint32_t owner = season_tie_rules_off() ? (strcmp(file, "?") ? comp : 0) : season_ties_competition(comp, &file);
    if (!owner) return;
    int season = season_of(owner), used, bench;
    int mask = lookup(file, season, &used, &bench);
    if ((mask & SEASON_SUBS_USED) && rd8(g_mem, comp + COMP_USED) != (uint32_t)used) {
        if (logging())
            fprintf(stderr, "recomp: season subs: %s %d/%02d used %u -> %d\n", file, season, (season + 1) % 100,
                    rd8(g_mem, comp + COMP_USED), used);
        wr8(g_mem, comp + COMP_USED, (uint32_t)used);
    }
    if ((mask & SEASON_SUBS_BENCH) && rd8(g_mem, comp + COMP_NAMED) != (uint32_t)bench) {
        if (logging())
            fprintf(stderr, "recomp: season subs: %s %d/%02d bench %u -> %d\n", file, season, (season + 1) % 100,
                    rd8(g_mem, comp + COMP_NAMED), bench);
        wr8(g_mem, comp + COMP_NAMED, (uint32_t)bench);
    }
}

/* RECOMP_MODERN_SUBS_LOG, read once: this file and match_subs.c print their lines under it. */
int rt_subs_logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_MODERN_SUBS_LOG") && *getenv("RECOMP_MODERN_SUBS_LOG");
    return on;
}

/* Friendly::is_friendly_competition 0x5c6710 on the global Friendly object [0xae2c74], as the original calls it
 * (0x48f17a..0x48f18c, with the null test): the competition's record +4 is the Friendly object's own (0x5c6714..
 * 0x5c6719), or its id is at least the record count [0xae2378] minus 0x7f, the records of friendly tournaments
 * (0x5c6723..0x5c6733). True for MiniCup and MiniLeague (docs/research/2026-11-30-modern-subs.md, Phase 1, 2). */
int rt_subs_friendly_record(uint32_t rec)
{
    uint32_t friendly = rd32(g_mem, 0xae2c74);
    if (!rt_readable(friendly) || !rt_readable(rec)) return 0;
    if (rec == rd32(g_mem, friendly + 4)) return 1;
    return (int32_t)rd32(g_mem, rec) >= (int32_t)rd32(g_mem, 0xae2378) - 0x7f;
}

static int friendly_competition(uint32_t comp)
{
    return rt_readable(comp) && rt_subs_friendly_record(rd32(g_mem, comp + 4));
}

/* The name of a club for a log line: club +4 when club is a record of the club table [0xae23b4] (0x245 bytes a
 * record, [0xae235c] records, as season_mls.c reads them), else "-". */
/* Also used by match_subs.c for its log lines. */
const char *rt_subs_club_name(uint32_t club)
{
    uint32_t table = rd32(g_mem, 0xae23b4), count = rd32(g_mem, 0xae235c);
    if (!rt_readable(table) || club < table || (club - table) % 0x245u || (club - table) / 0x245u >= count) return "-";
    return win_str(club + 4);
}

/* The parent of a stage. League_Stage::League_Stage 0x68b100 and Cup_Stage::Cup_Stage 0x522e00 take the parent as
 * their first argument ([esp+0x228] and [esp+0x22c] after the prologue), keep only its record at +4 (0x68b173,
 * 0x522e40) and copy its +0x49/+0x4a (0x68b248..0x68b261, 0x522ea5..0x522ebf). A stage whose parent is not yet in
 * the competition table [0xadadfc] when League::create_fixtures 0x6835c0 packs the prototype (0x6837ae) does not
 * defer in 0x48f2d0, so the wrap sees the stage, whose class file (league_stage, cup_stage) has no 2026/27 row, and
 * every fixture of the stage copies that word (0x683a55, 0x683dee). The wraps of the two constructors note the
 * parent, so override_fixture takes the parent's file (modern subs plan, Phase 3). Host memory only. */
#define STAGE_SLOTS 4096u
static struct { uint32_t stage, parent; } stage_parents[STAGE_SLOTS];

static void note_stage(uint32_t stage, uint32_t parent)
{
    uint32_t home = (stage >> 4) % STAGE_SLOTS;
    for (uint32_t i = 0; i < 16; i++) {
        uint32_t k = (home + i) % STAGE_SLOTS;
        if (stage_parents[k].stage == stage || !stage_parents[k].stage) {
            stage_parents[k].stage = stage;
            stage_parents[k].parent = parent;
            return;
        }
    }
    stage_parents[home].stage = stage;
    stage_parents[home].parent = parent;
}

/* For tests/recomp/test_substitutions.c: what the constructor wraps note. */
void rt_subs_note_stage(uint32_t stage, uint32_t parent);
void rt_subs_note_stage(uint32_t stage, uint32_t parent) { note_stage(stage, parent); }

/* The parent noted for stage, when it is still the stage's: readable and holding the same record at +4. */
static uint32_t stage_parent(uint32_t stage)
{
    uint32_t home = (stage >> 4) % STAGE_SLOTS;
    for (uint32_t i = 0; i < 16; i++) {
        uint32_t k = (home + i) % STAGE_SLOTS;
        if (stage_parents[k].stage != stage) continue;
        uint32_t parent = stage_parents[k].parent;
        if (parent != stage && rt_readable(parent) && rt_readable(stage) && rd32(g_mem, parent + 4) == rd32(g_mem, stage + 4))
            return parent;
        return 0;
    }
    return 0;
}

/* The competition whose rule a fixture of comp takes: comp, or for a stage its parent (and a parent's parent). */
static uint32_t rule_comp(uint32_t comp)
{
    for (int depth = 0; depth < 4 && rt_readable(comp); depth++) {
        const char *file = season_change_file(comp);
        if (strcmp(file, "league_stage") && strcmp(file, "cup_stage")) break;
        uint32_t parent = stage_parent(comp);
        if (!parent) break;
        comp = parent;
    }
    return comp;
}

/* League_Stage::League_Stage 0x68b100, thiscall (parent, ...), ret 0x58. */
void o_0068b100(void);
RT_WRAP(0068b100, league_stage_new)
{
    if (!rt_unwinding) note_stage(cpu.ecx, rt_arg(0));
    o_0068b100();
}

/* Cup_Stage::Cup_Stage 0x522e00, thiscall (parent, ...), ret 0x3c. */
void o_00522e00(void);
RT_WRAP(00522e00, cup_stage_new)
{
    if (!rt_unwinding) note_stage(cpu.ecx, rt_arg(0));
    o_00522e00();
}

/* The player's options and the 2026/27 counts, after the original and the season rules (including fixed cup
 * rounds). Fixture +0x4d is also read by team selection, so this happens when the fixture is made, not at
 * init_match. It applies to both sides; network fixtures are made by the host. Fixtures of saved games keep their
 * counts. The choice is subs_choose (subs_choice.h); with the default options it writes nothing.
 * friendly: 1 when the caller knows the fixture is a friendly (the friendly hook), else the test of 0x5c6710. */
static void override_fixture(uint32_t comp, uint32_t fixture, int friendly)
{
    if (rt_unwinding || !rt_readable(fixture)) return;
    SubsInput in = {
        .modern = options_bool(OPT_MODERN_SUBSTITUTIONS),
        .table_used = -1, .table_bench = -1,
        .used = options_enum(OPT_SUBSTITUTIONS) - 1, .bench = options_enum(OPT_BENCH_SIZE) - 1,
        .friendly_used = options_enum(OPT_FRIENDLY_SUBSTITUTIONS) - 1,
        .friendly_bench = options_enum(OPT_FRIENDLY_BENCH) - 1,
        .test_bench = -1,
    };
    /* A stage takes its parent's rule (stage_parent); the log names the parent's file with "(stage)". */
    uint32_t rule = in.modern || rt_subs_logging() ? rule_comp(comp) : comp;
    const char *file = rt_readable(rule) ? season_change_file(rule) : "?";
    if (in.modern) {
        in.friendly = friendly || friendly_competition(rule);
        /* The 2026/27 counts, whatever the start year, changing_rules and season_code_on. */
        int used = 0, bench = 0, mask = in.friendly ? 0 : season_subs_rule(2026, file, &used, &bench);
        if (mask & SEASON_SUBS_USED) in.table_used = used;
        if (mask & SEASON_SUBS_BENCH) in.table_bench = bench;
    }
    /* Test switch for the bench-of-15 gate: RECOMP_BENCH_FIXTURE_BENCH=n (10 to the cap of RECOMP_BENCH_LAYOUT)
     * names n substitutes in every new fixture. Not a player setting. */
    const char *test_bench = getenv("RECOMP_BENCH_FIXTURE_BENCH");
    if (test_bench && atoi(test_bench) > 9 && atoi(test_bench) <= rt_bench_bench_cap) in.test_bench = atoi(test_bench);
    uint32_t word = rd16(g_mem, fixture + 0x4d);
    SubsChoice c = subs_choose(&in, word);
    if (c.word != word) wr16(g_mem, fixture + 0x4d, c.word);
    if (rt_subs_logging()) {
        /* The clubs at +0x1c and +0x20, the name at club +4; the day and year at +0x2a and +0x28 (0x5c6218..
         * 0x5c6237). A prototype that a setter fills before its clubs (Cup and League) holds what the stack held:
         * a club is printed only when it is a record of the club table, else "-". */
        fprintf(stderr, "recomp: modern subs: %s%s%s %s v %s, day %d of %d: bench %u (%s), used %u (%s), word %04x\n",
                file, rule != comp ? " (stage)" : "", in.modern && in.friendly ? " (friendly)" : "",
                rt_subs_club_name(rd32(g_mem, fixture + 0x1c)),
                rt_subs_club_name(rd32(g_mem, fixture + 0x20)), (int16_t)rd16(g_mem, fixture + 0x2a),
                (int16_t)rd16(g_mem, fixture + 0x28), c.word & 0xfu, subs_from_name(c.bench_from),
                (c.word >> 4) & 0xfu, subs_from_name(c.used_from), c.word);
    }
}

/* The MLS regular season, whose maker writes the counts itself and calls no setter (Phase 1, C of 1): the hooks of
 * tools/recomp/bench_friendly.py before the add_fixture 0x5aa680 of UsaMls::create_season_fixtures (0x908c27,
 * 0x908d7a), and season_mls.c (make_season). comp is the competition (esi there), fixture the one about to be
 * added. */
void rt_fixture_subs(uint32_t comp, uint32_t fixture)
{
    override_fixture(comp, fixture, 0);
}

/* 0x48f2d0..0x48f2e9: a stage (+0x44 not 0xff) whose record id holds an object in the competition table
 * [0xadadfc] calls that object's setter (+0x7c) and returns, so the wrap of that call has made the override. */
static int defers_to_parent(uint32_t comp)
{
    if (!rt_readable(comp) || rd8(g_mem, comp + 0x44) == 0xffu) return 0;
    uint32_t table = rd32(g_mem, 0xadadfc), rec = rd32(g_mem, comp + 4);
    if (!table || !rt_readable(rec)) return 0;
    return rd32(g_mem, table + rd32(g_mem, rec) * 4u) != 0;
}

/* RECOMP_SEASON_SUBS_LOG=fixtures: also the packed word of each fixture (bench in bits 0 to 3, used in bits 4 to 7),
 * with the file of the competition that owns the fixture's object (issue 228: tests/seasons/tie_rules_run.py). */
static void log_fixture(uint32_t comp, uint32_t fixture)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_SEASON_SUBS_LOG") && !strcmp(getenv("RECOMP_SEASON_SUBS_LOG"), "fixtures");
    if (!on || rt_unwinding || !rt_readable(comp) || !rt_readable(fixture)) return;
    const char *file = season_change_file(comp);
    uint32_t owner = season_tie_rules_off() ? comp : season_ties_competition(comp, &file);
    if (!owner) owner = comp;
    int season = season_of(owner);
    uint32_t w = rd8(g_mem, fixture + 0x4d);
    fprintf(stderr, "recomp: season subs fixture: %s %d/%02d bench %u used %u\n", file, season, (season + 1) % 100,
            w & 0xfu, w >> 4);
}

/* Comp::set_fixture_substitutes 0x48f2d0, thiscall (fixture), ret 4. */
void o_0048f2d0(void);
RT_WRAP(0048f2d0, comp_set_fixture_subs)
{
    uint32_t comp = cpu.ecx, fixture = rt_arg(0);
    int deferred = defers_to_parent(comp);
    apply(comp);
    o_0048f2d0();
    if (!deferred) override_fixture(comp, fixture, 0);
    log_fixture(comp, fixture);
}

/* AusNsl::set_fixture_substitutes 0x4124e0 (same arguments). */
void o_004124e0(void);
RT_WRAP(004124e0, aus_nsl_set_fixture_subs)
{
    uint32_t comp = cpu.ecx, fixture = rt_arg(0);
    apply(comp);
    o_004124e0();
    override_fixture(comp, fixture, 0);
    log_fixture(comp, fixture);
}

/* FraCup and FraLgeCup set_fixture_substitutes 0x5bb100. */
void o_005bb100(void);
RT_WRAP(005bb100, fra_cup_set_fixture_subs)
{
    uint32_t comp = cpu.ecx, fixture = rt_arg(0);
    apply(comp);
    o_005bb100();
    override_fixture(comp, fixture, 0);
    log_fixture(comp, fixture);
}

/* GreCup::set_fixture_substitutes 0x5ea3d0, thiscall (fixture), ret 4: the original writes the word (0x77 for
 * round 10, else 0x37) and ignores +0x49 and +0x4a, so the table's counts go into the nibbles afterwards. */
void o_005ea3d0(void);
RT_WRAP(005ea3d0, gre_cup_set_fixture_subs)
{
    uint32_t comp = cpu.ecx, fixture = rd32(g_mem, cpu.esp + 4);
    o_005ea3d0();
    if (rt_unwinding) return;
    /* 0.7.4 slice 23: in a season of the cup engine the stage of the fixture is not the class's 10 for its knockout
     * (season_cup_engine.c): the word of the stage's kind, as the original writes it for round 10 and the others. */
    int ko = season_cup_engine_ko_fixture(comp, fixture);
    if (ko >= 0) {
        uint32_t w = rd16(g_mem, fixture + 0x4d);
        wr16(g_mem, fixture + 0x4d, (uint16_t)(ko ? (w & 0xff77u) | 0x77u : (w & 0xff37u) | 0x37u));
    }
    if (!active() || !rt_readable(comp) || !rt_readable(fixture)) {
        override_fixture(comp, fixture, 0);
        log_fixture(comp, fixture);
        return;
    }
    const char *file = season_change_file(comp);
    int used = 0, bench = 0;
    int mask = strcmp(file, "?") ? lookup(file, season_of(comp), &used, &bench) : 0;
    uint32_t word = rd16(g_mem, fixture + 0x4d);
    /* Round 10 (0x5ea3d4: the word at fixture +0x30): the original names 7. The table has one count for the season,
     * not one for a round, so round 10 keeps the original's bench. */
    if ((mask & SEASON_SUBS_BENCH) && (ko >= 0 ? !ko : (int16_t)rd16(g_mem, fixture + 0x30) != 10))
        word = (word & ~0xfu) | (uint32_t)bench;
    if (mask & SEASON_SUBS_USED) word = (word & ~0xf0u) | ((uint32_t)used << 4);
    wr16(g_mem, fixture + 0x4d, word);
    override_fixture(comp, fixture, 0);
    log_fixture(comp, fixture);
}

/* A friendly does not call set_fixture_substitutes: Friendly::process_friendly_reply 0x5c5f40 makes every friendly
 * fixture (the game's pre-season friendlies and tours, international friendlies, a friendly the human arranges or
 * accepts) and writes 0x99 into the low byte of the word itself (0x5c625e..0x5c6272: 9 named, 9 used), then adds
 * the fixture at 0x5c628b. tools/recomp/bench_friendly.py calls this after that write, with the Friendly object
 * (ebp) and the fixture (edx). With modern_substitutions off the manual counts apply as in a competition; with it
 * on, the friendly pair (friendly_substitutions, friendly_bench). A B or Under 21 match the day before an
 * international friendly copies this word (0x7e6773..0x7e6785), so it gets the same counts. */
void rt_friendly_fixture_subs(uint32_t friendly, uint32_t fixture)
{
    override_fixture(friendly, fixture, 1);
    if (logging() && !rt_unwinding && rt_readable(fixture)) {
        /* The clubs at +0x1c and +0x20 (0x5c6218..0x5c6226), the name at club +4; the day and year at +0x2a and
         * +0x28 (0x5c6232, 0x5c6237). */
        uint32_t home = rd32(g_mem, fixture + 0x1c), away = rd32(g_mem, fixture + 0x20);
        fprintf(stderr, "recomp: season subs: friendly %s v %s, day %d of %d, word %04x\n",
                rt_readable(home) ? win_str(home + 4) : "-", rt_readable(away) ? win_str(away + 4) : "-",
                (int16_t)rd16(g_mem, fixture + 0x2a), (int16_t)rd16(g_mem, fixture + 0x28),
                rd16(g_mem, fixture + 0x4d));
    }
}

static void subs_before(const SeasonChange *c)
{
    pass_season = c->season;
    pass_day = (int16_t)rd16(g_mem, 0xae2c90);
    pass_year = (int16_t)rd16(g_mem, 0xae2c92);
}

/* A new game, a load and the end of a game: no start_new_season runs. */
static void subs_new_game(int start_year)
{
    if (logging()) fprintf(stderr, "recomp: season subs: new game %d, rules %s\n", start_year, active() ? "on" : "off");
    pass_season = 0;
}

const SeasonRuleKind season_kind_subs = {"subs", subs_new_game, subs_new_game, NULL, NULL, subs_before, NULL};
