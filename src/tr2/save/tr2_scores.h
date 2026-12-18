#ifndef TR2_SCORES_H
#define TR2_SCORES_H
#include "../ui/tr2_stopwatch.h"

void tr2_home_score_path(const char *path);
const Tr2AssaultScores *tr2_scores_saved(void);
void tr2_scores_save(const Tr2AssaultScores *scores);
#ifdef TOMB_BUILD_TESTS
int tr2_scores_test(const Tr2AssaultScores *scores);
#endif
#endif
