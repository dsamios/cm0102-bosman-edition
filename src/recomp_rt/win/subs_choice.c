/* The counts of a new fixture (subs_choice.h). */
#include "subs_choice.h"

/* The value of one count and where it came from; -1 with SUBS_FROM_OWN when the fixture keeps its own. */
static int pick(const SubsInput *in, int table, int counts, int pair, SubsFrom *from)
{
    if (in->modern && in->friendly) {
        if (pair >= 0) {
            *from = SUBS_FROM_FRIENDLY;
            return pair;
        }
    } else if (in->modern && table >= 0) {
        *from = SUBS_FROM_TABLE;
        return table;
    } else if (counts >= 0) {
        *from = SUBS_FROM_COUNTS;
        return counts;
    }
    *from = SUBS_FROM_OWN;
    return -1;
}

SubsChoice subs_choose(const SubsInput *in, uint32_t word)
{
    SubsChoice c = {word, SUBS_FROM_OWN, SUBS_FROM_OWN};
    int used = pick(in, in->table_used, in->used, in->friendly_used, &c.used_from);
    int bench = pick(in, in->table_bench, in->bench, in->friendly_bench, &c.bench_from);
    if (in->test_bench >= 0) {
        bench = in->test_bench;
        c.bench_from = SUBS_FROM_TEST;
    }
    if (used < 0 && bench < 0) return c;
    uint32_t named = bench >= 0 ? (uint32_t)bench & 0xfu : word & 0xfu;
    uint32_t allowed = used >= 0 ? (uint32_t)used & 0xfu : (word >> 4) & 0xfu;
    if (allowed > named) allowed = named;
    c.word = (word & 0xff00u) | (allowed << 4) | named;
    return c;
}

const char *subs_from_name(SubsFrom from)
{
    switch (from) {
    case SUBS_FROM_TABLE: return "table";
    case SUBS_FROM_COUNTS: return "counts";
    case SUBS_FROM_FRIENDLY: return "friendly pair";
    case SUBS_FROM_TEST: return "test";
    default: return "own";
    }
}
