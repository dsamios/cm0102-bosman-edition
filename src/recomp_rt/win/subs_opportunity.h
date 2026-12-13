/* Substitution opportunities (Law 3 of 2026/27): a side that may use more than 3 substitutes in a match that is not a
 * friendly has 3 opportunities during play to bring them on; several substitutes in one stoppage are one opportunity,
 * and the breaks (before kick-off, half-time, before extra time, half-time of extra time) use none. A match that goes
 * to extra time gives one more opportunity. The rule option substitution_opportunities (rules_list.h;
 * docs/specs/2026-12-14-2026-27-substitutions-spec.md, docs/research/2026-11-30-modern-subs.md).
 *
 * No game memory: match_subs.c reads the engine and calls these, so tests/match_rules/test_subs_opportunity.c checks every
 * case without a game. The clock is CM3_MATCH_ENGINE +0x8ed0 (11 a minute, 0x6c55b5..0x6c55cc), the state +0x8eb2
 * (8: kick-off to come). */
#ifndef RECOMP_SUBS_OPPORTUNITY_H
#define RECOMP_SUBS_OPPORTUNITY_H

#define SUBS_OPP_LIMIT 3            /* opportunities during play (Law 3.2) */
#define SUBS_OPP_FREE_USED 3        /* a side with this many substitutes used or fewer has no limit */

/* The clock at the end of each period that ends in a break (CM3_MATCH_ENGINE::period_completed 0x6bd930): half-time
 * 0x1ef (0x6bd9d6), full time before extra time 0x3de (0x6bdc78, 0x6bdd6e), half-time of extra time 0x483
 * (0x6be0ca). */
#define SUBS_OPP_CLOCK_HALF 0x1ef
#define SUBS_OPP_CLOCK_FULL 0x3de
#define SUBS_OPP_CLOCK_ET_HALF 0x483
#define SUBS_OPP_STATE_KICK_OFF 8

/* One side in one match. */
typedef struct {
    int limit;          /* opportunities during play; 0: no limit */
    int used;           /* opportunities used during play (also counted without a limit, for the log) */
    int last_clock;     /* the clock of the last one, -1 before the first */
    int at_break;       /* substitutions made in breaks, for the log */
} SubsOpp;

/* The limit of a side: 0 for a friendly or for substitutes used of SUBS_OPP_FREE_USED or fewer, else SUBS_OPP_LIMIT. */
int subs_opp_limit(int friendly, int subs_used);

/* A side at the start of a match. */
SubsOpp subs_opp_start(int friendly, int subs_used);

/* Whether the engine is in a break: the state is kick-off to come (8) and the clock is the end of a period that ends
 * in a break, or 0..1 before the first kick-off (0x6b9b81). A quick match (engine byte +0 set, quick_simulate_match
 * 0x6beeb0) counts the clock in minutes and has no break. */
int subs_opp_break(int quick, int state, int clock);

/* Whether the side may bring on a player now: in a break; without a limit; with an opportunity left; or in the
 * stoppage of its last opportunity (the same clock), which the Law counts as one. */
int subs_opp_allowed(const SubsOpp *o, int in_break, int clock);

/* The side brought on one or more players at clock. Returns 1 when that used a new opportunity, 0 when it was free
 * (a break) or part of the last one (the same clock). */
int subs_opp_note(SubsOpp *o, int in_break, int clock);

/* Opportunities left: limit minus used (never below 0), or -1 without a limit. */
int subs_opp_left(const SubsOpp *o);

/* Opportunities left after the side brings on players at clock (for the box on return to the match). */
int subs_opp_left_after(const SubsOpp *o, int in_break, int clock);

/* The move to extra time: one more opportunity where there is a limit. */
void subs_opp_extra_time(SubsOpp *o);

/* The substitutions left after the move to extra time: one more, never past the unused bench (and never below what
 * the side has). */
int subs_opp_extra_sub(int subs_left, int unused_bench);

#endif
