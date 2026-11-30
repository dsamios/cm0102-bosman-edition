/* Run the original fixture setters through the runtime, with player overrides and fixed cup rounds.
 * Uses an isolated user folder from CTest; never touches a player's settings or saved games. */
#include "win.h"
#include "options.h"
#include "season_rules.h"
#include "season.h"
#include <stdio.h>
#include <string.h>

static uint32_t run(uint32_t fn, uint32_t comp, uint32_t fixture, int round)
{
    memset(g_mem + fixture, 0, 128);
    wr16(g_mem, fixture + 0x30, round);
    wr16(g_mem, fixture + 0x4d, 0xa500);
    Cpu saved = cpu;
    cpu.ecx = comp;
    rt_callback(fn, 1, &fixture);
    cpu = saved;
    return rd16(g_mem, fixture + 0x4d);
}

int substitutions_self_test(void)
{
    options_set(OPT_MODERN_SUBSTITUTIONS, "off");
    uint32_t comp = rt_alloc(128), fixture = rt_alloc(128);
    memset(g_mem + comp, 0, 128);
    wr8(g_mem, comp + 0x44, 0xff);  /* no competition delegation in Comp::set_fixture_substitutes */
    wr8(g_mem, comp + 0x49, 5);
    wr8(g_mem, comp + 0x4a, 3);
    const uint32_t setters[] = {0x48f2d0, 0x4124e0, 0x5bb100, 0x5ea3d0};
    const int rounds[] = {0, 10, 150};
    const char *values[] = {"competition", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
                            "10", "11", "12", "13", "14", "15"};   /* a bench and substitutions up to 15 */
    int checks = 0;
    for (unsigned f = 0; f < sizeof setters / sizeof *setters; f++) {
        for (unsigned r = 0; r < sizeof rounds / sizeof *rounds; r++) {
            options_set(OPT_SUBSTITUTIONS, "competition");
            options_set(OPT_BENCH_SIZE, "competition");
            uint32_t baseline = run(setters[f], comp, fixture, rounds[r]);
            for (int used = 0; used < 17; used++) {
                for (int bench = 0; bench < 17; bench++) {
                    if (options_set(OPT_SUBSTITUTIONS, values[used]) != 1 ||
                        options_set(OPT_BENCH_SIZE, values[bench]) != 1) return 1;
                    uint32_t want = baseline;
                    if (used || bench) {
                        uint32_t b = bench ? (uint32_t)bench - 1 : baseline & 15;
                        uint32_t u = used ? (uint32_t)used - 1 : (baseline >> 4) & 15;
                        if (u > b) u = b;
                        want = (baseline & 0xff00) | (u << 4) | b;
                    }
                    uint32_t got = run(setters[f], comp, fixture, rounds[r]);
                    checks++;
                    if (got != want || rd8(g_mem, comp + 0x49) != 5 || rd8(g_mem, comp + 0x4a) != 3) {
                        fprintf(stderr, "FAIL setter %x round %d used %s bench %s: %x != %x\n",
                                setters[f], rounds[r], values[used], values[bench], got, want);
                        return 1;
                    }
                }
            }
        }
    }
    /* Invalid values must leave a valid existing choice intact. */
    if (options_set(OPT_BENCH_SIZE, "16") != 0 || options_enum(OPT_BENCH_SIZE) != 16 ||
        options_set(OPT_SUBSTITUTIONS, "16") != 0 ||
        options_set(OPT_SUBSTITUTIONS, "-1") != 0) return 1;
    options_set(OPT_SUBSTITUTIONS, "competition");
    options_set(OPT_BENCH_SIZE, "competition");
    /* The preset uses the actual 2026/27 table for each class even in a 2001 game
     * with changing rules and season code off. Check fixed cup rounds as well as leagues,
     * an unknown bench, unknown counts carried from recent seasons, and an unknown class.
     * A count that the table lacks comes from the manual counts (1 used, bench 2). */
    if (season_start_year() != 2001 || season_changing_rules() || !season_rules_count()) return 1;
    struct { const char *file; int used, bench; } modern[] = {
        {"european_cup", 5, 9}, {"gre_prm", 5, 9}, {"gre_second", 5, 9},
        {"gre_cup", 5, 9}, {"wel_cup", 5, -1}, {"aus_nsl", 5, 7}, {"eng_auto_cup", 5, 7},
        {"no_such_class", -1, -1}
    };
    options_set(OPT_SUBSTITUTIONS, "1");    /* the table's counts win over the manual counts */
    options_set(OPT_BENCH_SIZE, "2");
    for (unsigned c = 0; c < sizeof modern / sizeof *modern; c++) {
        uint32_t vtable = 0;
        for (int n = 0; n < season_comp_class_count; n++)
            if (!strcmp(season_comp_classes[n].file, modern[c].file)) vtable = season_comp_classes[n].vtable;
        if (!vtable && c + 1 != sizeof modern / sizeof *modern) return 1;
        wr32(g_mem, comp, vtable);
        for (unsigned f = 0; f < sizeof setters / sizeof *setters; f++) {
            for (unsigned r = 0; r < sizeof rounds / sizeof *rounds; r++) {
                options_set(OPT_MODERN_SUBSTITUTIONS, "off");
                options_set(OPT_SUBSTITUTIONS, "competition");
                options_set(OPT_BENCH_SIZE, "competition");
                uint32_t baseline = run(setters[f], comp, fixture, rounds[r]);
                options_set(OPT_SUBSTITUTIONS, "1");
                options_set(OPT_BENCH_SIZE, "2");
                options_set(OPT_MODERN_SUBSTITUTIONS, "on");
                uint32_t b = modern[c].bench < 0 ? 2 : (uint32_t)modern[c].bench;
                uint32_t u = modern[c].used < 0 ? 1 : (uint32_t)modern[c].used;
                if (u > b) u = b;
                uint32_t want = (baseline & 0xff00) | (u << 4) | b;
                uint32_t got = run(setters[f], comp, fixture, rounds[r]);
                if (want != got || rd8(g_mem, comp + 0x49) != 5 || rd8(g_mem, comp + 0x4a) != 3) {
                    fprintf(stderr, "FAIL modern %s setter %x round %d: %x != %x\n",
                            modern[c].file, setters[f], rounds[r], got, want);
                    return 1;
                }
                checks++;
            }
        }
    }
    /* A friendly: Friendly::process_friendly_reply 0x5c5f40 writes 0x99 (9 named, 9 used) at 0x5c6272, then the
     * hook of tools/recomp/bench_friendly.py runs. With the preset off the manual counts apply and the defaults
     * write nothing; with it on the friendly pair applies (default 15 and 15), and its "competition" keeps 0x99. */
    {
        void rt_friendly_fixture_subs(uint32_t friendly, uint32_t fixture);
        wr32(g_mem, comp, 0x96ae7c);                  /* the vtable that Friendly::Friendly 0x5c1f80 stores (0x5c1fee) */
        options_set(OPT_MODERN_SUBSTITUTIONS, "off");
        for (int used = 0; used < 17; used++)
            for (int bench = 0; bench < 17; bench++) {
                if (options_set(OPT_SUBSTITUTIONS, values[used]) != 1 ||
                    options_set(OPT_BENCH_SIZE, values[bench]) != 1) return 1;
                wr16(g_mem, fixture + 0x4d, 0xa099);
                rt_friendly_fixture_subs(comp, fixture);
                uint32_t b = bench ? (uint32_t)bench - 1 : 9, u = used ? (uint32_t)used - 1 : 9;
                if (u > b) u = b;
                uint32_t want = used || bench ? 0xa000 | (u << 4) | b : 0xa099, got = rd16(g_mem, fixture + 0x4d);
                checks++;
                if (got != want) {
                    fprintf(stderr, "FAIL friendly used %s bench %s: %x != %x\n", values[used], values[bench], got, want);
                    return 1;
                }
            }
        options_set(OPT_SUBSTITUTIONS, "1");
        options_set(OPT_BENCH_SIZE, "15");
        options_set(OPT_MODERN_SUBSTITUTIONS, "on");
        struct { const char *used, *bench; uint32_t want; } pair[] = {
            {"15", "15", 0xa0ff}, {"competition", "competition", 0xa099}, {"5", "competition", 0xa059},
            {"15", "7", 0xa077}, {"3", "12", 0xa03c},
        };
        for (unsigned p = 0; p < sizeof pair / sizeof *pair; p++) {
            if (options_set(OPT_FRIENDLY_SUBSTITUTIONS, pair[p].used) != 1 ||
                options_set(OPT_FRIENDLY_BENCH, pair[p].bench) != 1) return 1;
            wr16(g_mem, fixture + 0x4d, 0xa099);
            rt_friendly_fixture_subs(comp, fixture);
            checks++;
            if (rd16(g_mem, fixture + 0x4d) != pair[p].want) {
                fprintf(stderr, "FAIL friendly with the preset, pair %s/%s: %x != %x\n", pair[p].used, pair[p].bench,
                        rd16(g_mem, fixture + 0x4d), pair[p].want);
                return 1;
            }
        }
        options_set(OPT_FRIENDLY_SUBSTITUTIONS, "15");
        options_set(OPT_FRIENDLY_BENCH, "15");
    }
    options_set(OPT_MODERN_SUBSTITUTIONS, "off");
    options_set(OPT_SUBSTITUTIONS, "competition");
    options_set(OPT_BENCH_SIZE, "competition");
    printf("ok: %d fixture setter checks (including cup finals, friendlies and both competition defaults)\n", checks);
    return 0;
}
