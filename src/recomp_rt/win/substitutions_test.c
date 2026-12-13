/* Self test of the counts that a new fixture gets from the rule options bench_size and substitutes_used
 * (season_kind_subs.c), with the CTest substitutions: RECOMP_SUBSTITUTIONS_TEST=1 and RECOMP_SEASON_CODE=off, no game.
 * It runs the original's four setters (Comp 0x48f2d0, AusNsl 0x4124e0, FraCup 0x5bb100, GreCup 0x5ea3d0, the cup final
 * round 10 of GreCup included) and the friendly hook on a competition and a fixture of its own, for every pair of
 * values, and checks the word +0x4d against the original's word and season_subs_word. With modern_substitutions on, a
 * fixture takes its competition's 2026/27 row of the rules table (RECOMP_RULES_TABLE) in this 2001 game, and a stage the
 * row of its parent. The rule options are set as a loaded game's (rules_take); the settings file is not read or
 * written. */
#include "win.h"
#include "rules.h"
#include "season.h"
#include "season_rules.h"
#include "season_subs_rule.h"

#include <stdio.h>
#include <string.h>

static uint32_t run(uint32_t fn, uint32_t comp, uint32_t fixture, int round)
{
    memset(g_mem + fixture, 0, 128);
    wr16(g_mem, fixture + 0x30, (uint32_t)round);
    wr16(g_mem, fixture + 0x4d, 0xa500);
    Cpu saved = cpu;
    cpu.ecx = comp;
    rt_callback(fn, 1, &fixture);
    cpu = saved;
    return rd16(g_mem, fixture + 0x4d);
}

/* The values of the two rule options: off (0), then 2 to 15 (rules_list.h). */
static const int values[] = {0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
enum { VALUES = sizeof values / sizeof *values };

/* The rule options of the game: bench_size and substitutes_used, 0 for off, and modern_substitutions. */
static void set_rules_modern(int bench, int used, int modern)
{
    RuleSet set;
    memset(&set, 0, sizeof set);
    set.value[RULE_BENCH_SIZE] = (uint8_t)bench;
    set.value[RULE_SUBSTITUTES_USED] = (uint8_t)used;
    set.value[RULE_MODERN_SUBSTITUTIONS] = (uint8_t)modern;
    rules_take(&set);
}

static void set_rules(int bench, int used) { set_rules_modern(bench, used, 0); }

static uint32_t class_vtable(const char *file)
{
    for (int n = 0; n < season_comp_class_count; n++)
        if (!strcmp(season_comp_classes[n].file, file)) return season_comp_classes[n].vtable;
    return 0;
}

/* modern_substitutions: the 2026/27 row of each class in this 2001 game (changing rules and season code off), fixed cup
 * rounds included; a bench of 2025/26 carried into a 2026/27 row that gives it as unknown (wel_cup); a class with no
 * row, whose counts come from bench_size 2 and substitutes_used 2. Then a stage whose parent is not yet in the
 * competition table [0xadadfc] (League::create_fixtures 0x6835c0 packs the prototype of a stage while its parent is
 * still being made): it takes its parent's row when the League_Stage or Cup_Stage constructor wrap noted the parent,
 * else the rule options. */
static int modern_checks(uint32_t comp, uint32_t fixture, const uint32_t *setters, unsigned nsetters,
                         const int *rounds, unsigned nrounds, int *checks)
{
    if (season_start_year() != 2001 || season_changing_rules() || !season_rules_count()) {
        fprintf(stderr, "FAIL modern: no rules table or not a 2001 game\n");
        return 1;
    }
    struct { const char *file; int used, bench; } rows[] = {
        {"european_cup", 5, 9}, {"gre_prm", 5, 9}, {"gre_second", 5, 9},
        {"gre_cup", 5, 9}, {"wel_cup", 5, 7},
        {"aus_nsl", 5, 7}, {"eng_auto_cup", 5, 7},
        {"no_such_class", -1, -1}
    };
    for (unsigned c = 0; c < sizeof rows / sizeof *rows; c++) {
        uint32_t vtable = class_vtable(rows[c].file);
        if (!vtable && rows[c].used >= 0) {
            fprintf(stderr, "FAIL modern: no class %s\n", rows[c].file);
            return 1;
        }
        wr32(g_mem, comp, vtable);
        for (unsigned f = 0; f < nsetters; f++)
            for (unsigned r = 0; r < nrounds; r++) {
                set_rules(0, 0);
                uint32_t original = run(setters[f], comp, fixture, rounds[r]);
                set_rules_modern(2, 2, 1);
                uint32_t bench = rows[c].bench < 0 ? 2 : (uint32_t)rows[c].bench;
                uint32_t used = rows[c].used < 0 ? 2 : (uint32_t)rows[c].used;
                if (used > bench) used = bench;
                uint32_t want = (original & 0xff00u) | (used << 4) | bench;
                uint32_t got = run(setters[f], comp, fixture, rounds[r]);
                (*checks)++;
                if (got != want || rd8(g_mem, comp + 0x49) != 5 || rd8(g_mem, comp + 0x4a) != 3) {
                    fprintf(stderr, "FAIL modern %s setter %x round %d: %x != %x\n", rows[c].file, setters[f],
                            rounds[r], got, want);
                    return 1;
                }
            }
    }
    uint32_t parent = rt_alloc(128), record = rt_alloc(16), other = rt_alloc(16), table = rd32(g_mem, 0xadadfc);
    memset(g_mem + parent, 0, 128);
    memset(g_mem + record, 0, 16);
    memset(g_mem + other, 0, 16);
    wr32(g_mem, 0xadadfc, 0);
    const char *stage_files[] = {"league_stage", "cup_stage"};
    for (unsigned k = 0; k < 2; k++) {
        uint32_t stage_vtable = class_vtable(stage_files[k]), parent_vtable = class_vtable("european_cup");
        if (!stage_vtable || !parent_vtable) {
            fprintf(stderr, "FAIL modern: no class %s or european_cup\n", stage_files[k]);
            return 1;
        }
        wr32(g_mem, parent, parent_vtable);
        wr32(g_mem, parent + 4, record);
        wr8(g_mem, parent + 0x44, 0xff);
        wr32(g_mem, comp, stage_vtable);
        wr32(g_mem, comp + 4, record);
        wr8(g_mem, comp + 0x44, 0);              /* a stage: 0x48f2d0 tests the table, which is empty */
        set_rules_modern(2, 2, 1);
        struct { uint32_t parent; uint32_t want; } cases[] = {
            {0, 0x22},                          /* no note: the rule options */
            {parent, 0x59},                     /* the parent european_cup: its 2026/27 row */
            {comp, 0x22},                       /* a note of itself is no parent */
        };
        for (unsigned c = 0; c < sizeof cases / sizeof *cases; c++) {
            if (cases[c].parent) rt_subs_note_stage(comp, cases[c].parent);
            uint32_t got = run(0x48f2d0, comp, fixture, 0);
            (*checks)++;
            if ((got & 0xffu) != cases[c].want) {
                fprintf(stderr, "FAIL modern %s case %u: %x != %x\n", stage_files[k], c, got, cases[c].want);
                return 1;
            }
        }
        wr32(g_mem, parent + 4, other);          /* the note no longer matches the stage's record */
        uint32_t got = run(0x48f2d0, comp, fixture, 0);
        (*checks)++;
        if ((got & 0xffu) != 0x22) {
            fprintf(stderr, "FAIL modern %s with another record: %x != 22\n", stage_files[k], got);
            return 1;
        }
        rt_subs_note_stage(comp, 0);
    }
    wr32(g_mem, 0xadadfc, table);
    wr8(g_mem, comp + 0x44, 0xff);
    wr32(g_mem, comp + 4, 0);
    wr32(g_mem, comp, 0);
    set_rules(0, 0);
    return 0;
}

void rt_friendly_fixture_subs(uint32_t friendly, uint32_t fixture);

int substitutions_self_test(void)
{
    uint32_t comp = rt_alloc(128), fixture = rt_alloc(128);
    memset(g_mem + comp, 0, 128);
    wr8(g_mem, comp + 0x44, 0xff);  /* no stage: Comp::set_fixture_substitutes packs the competition's own counts */
    wr8(g_mem, comp + 0x49, 5);
    wr8(g_mem, comp + 0x4a, 3);
    const uint32_t setters[] = {0x48f2d0, 0x4124e0, 0x5bb100, 0x5ea3d0};
    const int rounds[] = {0, 10, 150};
    int checks = 0;
    for (unsigned f = 0; f < sizeof setters / sizeof *setters; f++)
        for (unsigned r = 0; r < sizeof rounds / sizeof *rounds; r++) {
            set_rules(0, 0);
            uint32_t original = run(setters[f], comp, fixture, rounds[r]);
            for (int u = 0; u < VALUES; u++)
                for (int b = 0; b < VALUES; b++) {
                    int used = values[u], bench = values[b];
                    set_rules(bench, used);
                    uint32_t want = season_subs_word(original, used, bench);
                    uint32_t got = run(setters[f], comp, fixture, rounds[r]);
                    checks++;
                    /* The competition keeps its own counts: only the fixture's word changes. */
                    if (got != want || rd8(g_mem, comp + 0x49) != 5 || rd8(g_mem, comp + 0x4a) != 3) {
                        fprintf(stderr, "FAIL setter %x round %d used %d bench %d: %x != %x\n", setters[f], rounds[r],
                                used, bench, got, want);
                        return 1;
                    }
                }
        }
    if (modern_checks(comp, fixture, setters, sizeof setters / sizeof *setters, rounds, sizeof rounds / sizeof *rounds,
                      &checks))
        return 1;
    /* A friendly: Friendly::process_friendly_reply 0x5c5f40 writes 0x99 (9 named, 9 used) at 0x5c6272, then the hook
     * of tools/recomp/bench_friendly.py runs. A friendly has no row: with modern_substitutions on too it takes the rule
     * options. */
    wr32(g_mem, comp, 0x96ae7c);   /* the vtable that Friendly::Friendly 0x5c1f80 stores (0x5c1fee) */
    for (int u = 0; u < VALUES * 2; u++)
        for (int b = 0; b < VALUES; b++) {
            int used = values[u % VALUES], bench = values[b];
            set_rules_modern(bench, used, u >= VALUES);
            wr16(g_mem, fixture + 0x4d, 0xa099);
            rt_friendly_fixture_subs(comp, fixture);
            uint32_t want = season_subs_word(0xa099, used, bench), got = rd16(g_mem, fixture + 0x4d);
            checks++;
            if (got != want) {
                fprintf(stderr, "FAIL friendly used %d bench %d: %x != %x\n", used, bench, got, want);
                return 1;
            }
        }
    /* season_subs_word itself: off keeps the word, used is never above the bench, the high byte stays. */
    if (season_subs_word(0xa537, 0, 0) != 0xa537 || season_subs_word(0xa537, 12, 0) != 0xa577 ||
        season_subs_word(0xa537, 0, 15) != 0xa53f || season_subs_word(0xa537, 15, 15) != 0xa5ff ||
        season_subs_word(0xa537, 9, 4) != 0xa544) {
        fprintf(stderr, "FAIL season_subs_word\n");
        return 1;
    }
    checks += 5;
    /* The game's values are the ones the test set: rules_take kept each. */
    set_rules(15, 7);
    if (rule_value(RULE_BENCH_SIZE) != 15 || rule_value(RULE_SUBSTITUTES_USED) != 7) {
        fprintf(stderr, "FAIL rule values %d %d\n", rule_value(RULE_BENCH_SIZE), rule_value(RULE_SUBSTITUTES_USED));
        return 1;
    }
    rules_reset();
    printf("substitutions test: ok, %d fixture checks (four setters, cup finals, friendlies, 2026/27 rows, stages)\n",
           checks);
    return 0;
}
