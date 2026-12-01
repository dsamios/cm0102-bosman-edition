/* The counts of a new fixture: which of the competition's own counts, the 2026/27 rules table, the player's counts
 * and the friendly pair it takes (docs/research/2026-11-30-modern-subs-plan.md, Phase 2; the rule is the table "Rule
 * for the code" of docs/research/2026-11-30-modern-subs.md). No game memory: season_kind_subs.c reads the options
 * and the fixture and writes the word, so a test can check every case (tests/recomp/test_subs_choice.c).
 *
 * A fixture holds its counts in the low byte of the word +0x4d: the bench (named substitutes) in bits 0 to 3, the
 * substitutes used in bits 4 to 7 (Comp::set_fixture_substitutes 0x48f2fa..0x48f32d). */
#ifndef RECOMP_SUBS_CHOICE_H
#define RECOMP_SUBS_CHOICE_H

#include <stdint.h>

typedef enum {
    SUBS_FROM_OWN,          /* the count the fixture has: the competition's own, or the friendly's 9 */
    SUBS_FROM_TABLE,        /* the 2026/27 row of the competition (option modern_substitutions) */
    SUBS_FROM_COUNTS,       /* the options substitutions and bench_size */
    SUBS_FROM_FRIENDLY,     /* the options friendly_substitutions and friendly_bench */
    SUBS_FROM_TEST,         /* the test switch RECOMP_BENCH_FIXTURE_BENCH (bench only) */
} SubsFrom;

/* A count is -1 when there is none ("competition" for an option, no count in the table). */
typedef struct {
    int modern;                     /* option modern_substitutions */
    int friendly;                   /* the fixture is a friendly */
    int table_used, table_bench;    /* the 2026/27 row of the competition's class file */
    int used, bench;                /* options substitutions, bench_size */
    int friendly_used, friendly_bench;  /* options friendly_substitutions, friendly_bench */
    int test_bench;                 /* RECOMP_BENCH_FIXTURE_BENCH, already checked against the bench cap */
} SubsInput;

typedef struct {
    uint32_t word;                  /* the new word +0x4d */
    SubsFrom used_from, bench_from;
} SubsChoice;

/* The counts of a fixture whose word is word.
 * - modern off: substitutions and bench_size, also for a friendly (as before Phase 2).
 * - modern on, a friendly: the friendly pair. The player's counts do not apply.
 * - modern on, any other fixture: the table's count, else the player's count.
 * - else, for each count: the fixture's own.
 * The test bench replaces the bench last. Substitutes used are never above the bench. When neither count changes
 * source, the word stays as it is (no cap), so the default options write the original's word. */
SubsChoice subs_choose(const SubsInput *in, uint32_t word);

/* "own", "table", "counts", "friendly pair", "test": for log lines. */
const char *subs_from_name(SubsFrom from);

#endif
