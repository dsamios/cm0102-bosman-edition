/* The 2026/27 counts that the rule option modern_substitutions (rule_counts, season_kind_subs.c) gives each competition
 * class: the game's own lookup season_subs_rule (season_subs_rule.h) on a rules table, with the bench of 15.
 *
 * Usage: subs2026_list <rules.tsv>
 * One line per class file: file, class, kind (league, cup, comp), which counts the table gives (both, one, none),
 * the substitutes used and the season of its row, the bench and the season of its row (-1 and 0: no count).
 * tests/smoke/modern_subs_run.py reads it (docs/specs/2026-12-14-2026-27-substitutions-spec.md). */
#include "season_rules.h"
#include "season_subs_rule.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: subs2026_list <rules.tsv>\n"); return 2; }
    if (season_rules_load(argv[1]) <= 0) { fprintf(stderr, "no rules table: %s\n", argv[1]); return 1; }
    season_subs_bench_max = 15;
    for (int i = 0; i < season_comp_class_count; i++) {
        const SeasonCompClass *c = &season_comp_classes[i];
        int dup = 0;
        for (int k = 0; k < i && !dup; k++) dup = !strcmp(season_comp_classes[k].file, c->file);
        if (dup) continue;
        int used = -1, bench = -1, used_from = 0, bench_from = 0;
        int mask = season_subs_rule_from(2026, c->file, &used, &bench, &used_from, &bench_from);
        const char *kind = c->kind == SEASON_KIND_LEAGUE ? "league" : c->kind == SEASON_KIND_CUP ? "cup" : "comp";
        printf("%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\n", c->file, c->cls, kind,
               (mask & SEASON_SUBS_USED) && (mask & SEASON_SUBS_BENCH) ? "both" : mask ? "one" : "none",
               mask & SEASON_SUBS_USED ? used : -1, mask & SEASON_SUBS_USED ? used_from : 0,
               mask & SEASON_SUBS_BENCH ? bench : -1, mask & SEASON_SUBS_BENCH ? bench_from : 0);
    }
    return 0;
}
