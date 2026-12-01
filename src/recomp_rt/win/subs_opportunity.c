/* Substitution opportunities (subs_opportunity.h). */
#include "subs_opportunity.h"

int subs_opp_limit(int friendly, int subs_used)
{
    return friendly || subs_used <= SUBS_OPP_FREE_USED ? 0 : SUBS_OPP_LIMIT;
}

SubsOpp subs_opp_start(int friendly, int subs_used)
{
    SubsOpp o = {subs_opp_limit(friendly, subs_used), 0, -1, 0};
    return o;
}

int subs_opp_break(int quick, int state, int clock)
{
    if (quick || state != SUBS_OPP_STATE_KICK_OFF) return 0;
    return (clock >= 0 && clock <= 1) || clock == SUBS_OPP_CLOCK_HALF || clock == SUBS_OPP_CLOCK_FULL ||
           clock == SUBS_OPP_CLOCK_ET_HALF;
}

static int same_stoppage(const SubsOpp *o, int clock)
{
    return o->used > 0 && o->last_clock == clock;
}

int subs_opp_allowed(const SubsOpp *o, int in_break, int clock)
{
    return in_break || !o->limit || o->used < o->limit || same_stoppage(o, clock);
}

int subs_opp_note(SubsOpp *o, int in_break, int clock)
{
    if (in_break) {
        o->at_break++;
        return 0;
    }
    if (same_stoppage(o, clock)) return 0;
    o->used++;
    o->last_clock = clock;
    return 1;
}

int subs_opp_left(const SubsOpp *o)
{
    if (!o->limit) return -1;
    return o->used < o->limit ? o->limit - o->used : 0;
}

int subs_opp_left_after(const SubsOpp *o, int in_break, int clock)
{
    SubsOpp after = *o;
    subs_opp_note(&after, in_break, clock);
    return subs_opp_left(&after);
}

void subs_opp_extra_time(SubsOpp *o)
{
    if (o->limit) o->limit++;
}

int subs_opp_extra_sub(int subs_left, int unused_bench)
{
    int more = subs_left + 1;
    if (more > unused_bench) more = unused_bench;
    return more > subs_left ? more : subs_left;
}
