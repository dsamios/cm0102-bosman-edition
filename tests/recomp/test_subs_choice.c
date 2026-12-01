/* The counts of a new fixture (src/recomp_rt/win/subs_choice.h): every case of the rule of the modern subs plan,
 * Phase 2 (docs/research/2026-11-30-modern-subs-plan.md), without a game. Each case runs for every word low byte and
 * every count, and is checked against the rule written out once more below. */
#include "subs_choice.h"

#include <stdio.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %d: ", __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

/* The rule, one count at a time: the value and where it comes from. */
static int expected(const SubsInput *in, int table, int counts, int pair, SubsFrom *from)
{
    if (!in->modern) {
        if (counts >= 0) { *from = SUBS_FROM_COUNTS; return counts; }
    } else if (in->friendly) {
        if (pair >= 0) { *from = SUBS_FROM_FRIENDLY; return pair; }
    } else {
        if (table >= 0) { *from = SUBS_FROM_TABLE; return table; }
        if (counts >= 0) { *from = SUBS_FROM_COUNTS; return counts; }
    }
    *from = SUBS_FROM_OWN;
    return -1;
}

static void check(const SubsInput *in, uint32_t word)
{
    SubsFrom uf, bf;
    int used = expected(in, in->table_used, in->used, in->friendly_used, &uf);
    int bench = expected(in, in->table_bench, in->bench, in->friendly_bench, &bf);
    if (in->test_bench >= 0) bench = in->test_bench, bf = SUBS_FROM_TEST;
    uint32_t want = word;
    if (used >= 0 || bench >= 0) {
        uint32_t b = bench >= 0 ? (uint32_t)bench : word & 15, u = used >= 0 ? (uint32_t)used : (word >> 4) & 15;
        want = (word & 0xff00) | ((u > b ? b : u) << 4) | b;
    }
    SubsChoice c = subs_choose(in, word);
    CHECK(c.word == want && c.used_from == uf && c.bench_from == bf,
          "modern %d friendly %d table %d/%d counts %d/%d pair %d/%d test %d word %04x: %04x %s/%s, want %04x %s/%s",
          in->modern, in->friendly, in->table_used, in->table_bench, in->used, in->bench, in->friendly_used,
          in->friendly_bench, in->test_bench, word, c.word, subs_from_name(c.used_from),
          subs_from_name(c.bench_from), want, subs_from_name(uf), subs_from_name(bf));
}

int main(void)
{
    /* Counts: none, 0, 3, 5, 9, 12 and 15 for every option, and the table's none, 3, 5, 9 and 12. */
    static const int counts[] = {-1, 0, 3, 5, 9, 12, 15}, table[] = {-1, 3, 5, 9, 12};
    const int nc = (int)(sizeof counts / sizeof *counts), nt = (int)(sizeof table / sizeof *table);
    long cases = 0;
    for (int modern = 0; modern < 2; modern++)
        for (int friendly = 0; friendly < 2; friendly++)
            for (int tu = 0; tu < nt; tu++)
                for (int tb = 0; tb < nt; tb++)
                    for (int u = 0; u < nc; u++)
                        for (int b = 0; b < nc; b++)
                            for (int fu = 0; fu < nc; fu++)
                                for (int fb = 0; fb < nc; fb++)
                                    for (int t = 0; t < 2; t++) {
                                        SubsInput in = {modern, friendly, table[tu], table[tb], counts[u], counts[b],
                                                        counts[fu], counts[fb], t ? 12 : -1};
                                        /* The original's words: 3 from 5, 3 from 7, the friendly's 9 and 9, GreCup's
                                         * 0x77, and high bits that must stay. */
                                        static const uint32_t words[] = {0x0035, 0x0837, 0x0099, 0xa077, 0x0000};
                                        for (unsigned w = 0; w < sizeof words / sizeof *words; w++, cases++)
                                            check(&in, words[w]);
                                    }

    /* The cases of the plan by name (docs/research/2026-11-30-modern-subs.md, "Rule for the code"), with the
     * Phase 3 options: substitutions 5, bench_size 9, the friendly pair 15 and 15. */
    struct { const char *what; SubsInput in; uint32_t word, want; } named[] = {
        {"default options: nothing changes", {0, 0, -1, -1, -1, -1, 14, 14, -1}, 0xa035, 0xa035},
        {"default options, a friendly", {0, 1, -1, -1, -1, -1, 14, 14, -1}, 0xa099, 0xa099},
        {"modern off, manual counts in a friendly", {0, 1, -1, -1, 5, 9, 15, 15, -1}, 0xa099, 0xa059},
        {"World Cup: no 2026/27 count", {1, 0, -1, -1, 5, 9, 15, 15, -1}, 0x0037, 0x0059},
        {"La Liga: both from the table", {1, 0, 5, 12, 5, 9, 15, 15, -1}, 0x0037, 0x005c},
        {"African Cup of Nations: bench from the table", {1, 0, -1, 12, 5, 9, 15, 15, -1}, 0x0037, 0x005c},
        {"Welsh Cup: used from the table", {1, 0, 5, -1, -1, 9, 15, 15, -1}, 0x0035, 0x0059},
        {"no count anywhere: own", {1, 0, -1, -1, -1, -1, 15, 15, -1}, 0x0835, 0x0835},
        {"friendly: the pair", {1, 1, -1, -1, 5, 9, 15, 15, -1}, 0x0099, 0x00ff},
        {"friendly pair 'competition': the game's 9", {1, 1, -1, -1, 5, 9, -1, -1, -1}, 0x0099, 0x0099},
        {"friendly: used above the bench is capped", {1, 1, -1, -1, -1, -1, 15, 7, -1}, 0x0099, 0x0077},
        {"table used above the player's bench", {1, 0, 9, -1, -1, 5, 15, 15, -1}, 0x0037, 0x0055},
    };
    for (unsigned i = 0; i < sizeof named / sizeof *named; i++, cases++) {
        SubsChoice c = subs_choose(&named[i].in, named[i].word);
        CHECK(c.word == named[i].want, "%s: %04x, want %04x", named[i].what, c.word, named[i].want);
    }
    if (failures) {
        fprintf(stderr, "%d of %ld cases failed\n", failures, cases);
        return 1;
    }
    printf("ok: %ld cases\n", cases);
    return 0;
}
