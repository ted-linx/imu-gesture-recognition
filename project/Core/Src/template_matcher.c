#include "template_matcher.h"
#include "arm_math.h"

#include <stddef.h>
#include <stdint.h>

const char *names[NUM_MOVES + 1] = { "jack", "squat", "punch", "still", "unknown" };

static const float32_t weights[6] = { 1.0f, 1.0f, 1.0f, 5.0f, 5.0f, 5.0f };

static const float refs[NUM_MOVES][6] = {
    /*  fx     fy     fz     ax     ay     az  */
    { 2.91f, 2.08f, 1.04f, 0.30f, 0.26f, 0.78f },   /* jumping jack */
    { 0.29f, 0.29f, 0.68f, 0.06f, 0.06f, 0.26f }, /* squat */
    {2.60f, 1.39f, 2.41f, 0.07f, 0.29f, 0.10f },  /* punch */
    { 0.10f, 0.05f, 0.03f, 0.05f, 0.05f, 0.03f }   /* still */
};

int get_move(const float32_t v[6], float32_t *err_out) {
    float32_t diff[6], err, best_err = 0.0f;
    int best = 0;

    for (int i = 0; i < NUM_MOVES; i++) {
        arm_sub_f32(v, refs[i], diff, 6);        /* v - r      */
        arm_mult_f32(diff, weights, diff, 6);    /* weight       */
        arm_power_f32(diff, 6, &err);            /* squares sum */

        if (i == 0 || err < best_err) {
            best = i;
            best_err = err;
        }
    }
    if (err_out != NULL) {
        *err_out = best_err;
    }
    if (best_err > MATCH_ERR_THRESHOLD) {
        return MOVE_UNKNOWN;
    }
    return best;
}
