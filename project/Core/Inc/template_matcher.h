#ifndef __TEMPLATE_MATCHER_H
#define __TEMPLATE_MATCHER_H

#include "arm_math.h"
#include "meta.h"

#define MOVE_UNKNOWN NUM_MOVES

#define MATCH_ERR_THRESHOLD 1.0f

extern const char *names[NUM_MOVES + 1];

int get_move(const float32_t v[6], float32_t *err_out);

#endif
