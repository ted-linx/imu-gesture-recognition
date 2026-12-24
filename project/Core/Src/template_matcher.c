#include "template_matcher.h"
#include "arm_math.h"

#include <stddef.h>
#include <stdint.h>

const char *names[NUM_MOVES + 1] = { "jack", "squat", "punch", "still", "unknown" };

/* Weights (1 / standard deviation of the feature) and refs (class means) are
   printed by tools/analyze.py: update them when new recordings are added. */
#if ALGORITHM == ALGO_STD
static const float32_t weights[NUM_FEATURES] = { 8.585f, 6.343f, 4.487f };

static const float32_t refs[NUM_MOVES][NUM_FEATURES] = {
    /*  sx      sy      sz  */
    { 0.346f, 0.298f, 0.669f },   /* jumping jack */
    { 0.092f, 0.073f, 0.280f },   /* squat */
    { 0.168f, 0.382f, 0.203f },   /* punch */
    { 0.047f, 0.043f, 0.039f }    /* still */
};
#else
static const float32_t weights[NUM_FEATURES] = { 0.512f, 1.157f, 1.233f, 8.524f, 7.410f, 3.479f };

static const float32_t refs[NUM_MOVES][NUM_FEATURES] = {
    /*  fx      fy      fz      ax      ay      az  */
    { 2.656f, 2.188f, 0.938f, 0.304f, 0.256f, 0.787f },   /* jumping jack */
    { 0.332f, 0.234f, 0.566f, 0.070f, 0.059f, 0.274f },   /* squat */
    { 2.565f, 1.146f, 1.875f, 0.086f, 0.312f, 0.113f },   /* punch */
    { 0.078f, 0.039f, 0.059f, 0.038f, 0.041f, 0.022f }    /* still */
};
#endif

int get_move(const float32_t v[NUM_FEATURES], float32_t *err_out) {
    float32_t diff[NUM_FEATURES], err, best_err = 0.0f;
    int best = 0;

    for (int i = 0; i < NUM_MOVES; i++) {
        arm_sub_f32(v, refs[i], diff, NUM_FEATURES);        /* v - r      */
        arm_mult_f32(diff, weights, diff, NUM_FEATURES);    /* weight       */
        arm_power_f32(diff, NUM_FEATURES, &err);            /* squares sum */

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
