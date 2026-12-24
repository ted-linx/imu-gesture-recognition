#ifndef __TEMPLATE_MATCHER_H
#define __TEMPLATE_MATCHER_H

#include "arm_math.h"
#include "meta.h"
#include "processor.h"

#define MOVE_UNKNOWN NUM_MOVES

/* Slightly above the errors of the correctly classified recordings (outliers excluded). */
#if ALGORITHM == ALGO_STD
#define MATCH_ERR_THRESHOLD 2.0f
#else
#define MATCH_ERR_THRESHOLD 8.0f
#endif

extern const char *names[NUM_MOVES + 1];

int get_move(const float32_t v[NUM_FEATURES], float32_t *err_out);

#endif
