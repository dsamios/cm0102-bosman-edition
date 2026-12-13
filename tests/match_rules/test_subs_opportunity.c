/* Substitution opportunities (src/recomp_rt/win/subs_opportunity.h): the rule of the rule option
 * substitution_opportunities (docs/specs/2026-12-14-2026-27-substitutions-spec.md), without a game. Each case is checked against the rule written out once
 * more here, and whole matches are played as sequences of substitutions. */
#include "subs_opportunity.h"

#include <stdio.h>

static int failures, checks;

#define CHECK(cond, ...) do { checks++; if (!(cond)) { failures++; fprintf(stderr, "FAIL %d: ", __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void limits(void)
{
    for (int friendly = 0; friendly < 2; friendly++)
        for (int used = 0; used <= 15; used++) {
            int want = !friendly && used > 3 ? 3 : 0;
            CHECK(subs_opp_limit(friendly, used) == want, "limit friendly %d used %d", friendly, used);
            SubsOpp o = subs_opp_start(friendly, used);
            CHECK(o.limit == want && o.used == 0 && o.last_clock == -1 && o.at_break == 0, "start %d %d", friendly,
                  used);
            CHECK(subs_opp_left(&o) == (want ? 3 : -1), "left at start %d %d", friendly, used);
        }
}

static void breaks(void)
{
    for (int quick = 0; quick < 2; quick++)
        for (int state = 0; state < 16; state++)
            for (int clock = -2; clock < 0x600; clock++) {
                int want = !quick && state == 8 &&
                           ((clock >= 0 && clock <= 1) || clock == 0x1ef || clock == 0x3de || clock == 0x483);
                CHECK(subs_opp_break(quick, state, clock) == want, "break quick %d state %d clock %d", quick, state,
                      clock);
            }
    /* The end of extra time (0x528) and of the match are no break: no kick-off follows. */
    CHECK(!subs_opp_break(0, 8, 0x528), "0x528");
}

/* Every state of a side with a limit of 0 to 5, used 0 to 6, a last clock, a break or not, a clock. */
static void steps(void)
{
    for (int limit = 0; limit <= 5; limit++)
        for (int used = 0; used <= 6; used++)
            for (int last = -1; last <= 3; last++)
                for (int in_break = 0; in_break < 2; in_break++)
                    for (int clock = 0; clock <= 3; clock++) {
                        SubsOpp o = {limit, used, used ? last : -1, 0};
                        int same = used > 0 && o.last_clock == clock;
                        int allowed = in_break || !limit || used < limit || same;
                        CHECK(subs_opp_allowed(&o, in_break, clock) == allowed, "allowed %d %d %d %d %d", limit,
                              used, last, in_break, clock);
                        int left = !limit ? -1 : used < limit ? limit - used : 0;
                        CHECK(subs_opp_left(&o) == left, "left %d %d", limit, used);
                        int new_one = !in_break && !same;
                        int after = !limit ? -1 : used + new_one < limit ? limit - used - new_one : 0;
                        CHECK(subs_opp_left_after(&o, in_break, clock) == after, "left after %d %d %d %d %d", limit,
                              used, last, in_break, clock);
                        SubsOpp n = o;
                        CHECK(subs_opp_note(&n, in_break, clock) == new_one, "note %d %d %d %d %d", limit, used,
                              last, in_break, clock);
                        CHECK(n.used == used + new_one && n.at_break == in_break && n.limit == limit &&
                                  n.last_clock == (new_one ? clock : o.last_clock),
                              "note state %d %d %d %d %d", limit, used, last, in_break, clock);
                    }
}

static void extra_time(void)
{
    for (int limit = 0; limit <= 4; limit++) {
        SubsOpp o = {limit, 2, 100, 0};
        subs_opp_extra_time(&o);
        CHECK(o.limit == (limit ? limit + 1 : 0) && o.used == 2 && o.last_clock == 100, "extra time %d", limit);
    }
    for (int left = 0; left <= 15; left++)
        for (int unused = 0; unused <= 15; unused++) {
            int want = left + 1 <= unused ? left + 1 : left;
            CHECK(subs_opp_extra_sub(left, unused) == want, "extra sub %d %d", left, unused);
        }
}

/* A match of a side with 5 substitutes used: 2 at half-time, 1 at 60', 1 at 70' with a second player in the same
 * stoppage, 1 at 80'; then none at 85'. With extra time the 4th opportunity comes back. */
static void match(void)
{
    SubsOpp o = subs_opp_start(0, 5);
    int ht = SUBS_OPP_CLOCK_HALF;
    CHECK(subs_opp_allowed(&o, subs_opp_break(0, 8, ht), ht), "half-time");
    CHECK(subs_opp_note(&o, subs_opp_break(0, 8, ht), ht) == 0 && o.at_break == 1, "half-time free");
    CHECK(subs_opp_note(&o, 0, 60 * 11) == 1 && subs_opp_left(&o) == 2, "60'");
    CHECK(subs_opp_note(&o, 0, 70 * 11) == 1 && subs_opp_left(&o) == 1, "70'");
    CHECK(subs_opp_note(&o, 0, 70 * 11) == 0 && subs_opp_left(&o) == 1, "70' same stoppage");
    CHECK(subs_opp_note(&o, 0, 80 * 11) == 1 && subs_opp_left(&o) == 0, "80'");
    CHECK(subs_opp_allowed(&o, 0, 80 * 11), "80' same stoppage still open");
    CHECK(!subs_opp_allowed(&o, 0, 85 * 11), "85' none left");
    CHECK(!subs_opp_allowed(&o, subs_opp_break(0, 0, SUBS_OPP_CLOCK_FULL), SUBS_OPP_CLOCK_FULL), "90' in play");
    CHECK(subs_opp_allowed(&o, subs_opp_break(0, 8, SUBS_OPP_CLOCK_FULL), SUBS_OPP_CLOCK_FULL), "break before ET");
    subs_opp_extra_time(&o);
    CHECK(subs_opp_left(&o) == 1 && subs_opp_allowed(&o, 0, 100 * 11), "extra time opportunity");
    CHECK(subs_opp_note(&o, 0, 100 * 11) == 1 && !subs_opp_allowed(&o, 0, 110 * 11), "after the ET opportunity");
    CHECK(subs_opp_allowed(&o, subs_opp_break(0, 8, SUBS_OPP_CLOCK_ET_HALF), SUBS_OPP_CLOCK_ET_HALF), "ET half-time");

    /* Unused ones carry into extra time: a side that used 1 has 3 in extra time. */
    SubsOpp c = subs_opp_start(0, 5);
    subs_opp_note(&c, 0, 50 * 11);
    subs_opp_extra_time(&c);
    CHECK(subs_opp_left(&c) == 3, "carry");

    /* No limit: a friendly, or 3 used. */
    SubsOpp f = subs_opp_start(1, 15), t = subs_opp_start(0, 3);
    for (int m = 1; m <= 9; m++) {
        subs_opp_note(&f, 0, m * 110);
        subs_opp_note(&t, 0, m * 110);
    }
    CHECK(subs_opp_allowed(&f, 0, 1000) && subs_opp_allowed(&t, 0, 1000) && f.used == 9 && t.used == 9 &&
              subs_opp_left(&f) == -1,
          "no limit");
}

int main(void)
{
    limits();
    breaks();
    steps();
    extra_time();
    match();
    if (failures) {
        fprintf(stderr, "subs_opportunity: %d of %d checks failed\n", failures, checks);
        return 1;
    }
    printf("subs_opportunity: %d checks passed\n", checks);
    return 0;
}
