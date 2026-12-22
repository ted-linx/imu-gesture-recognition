#include "classifier.h"

#include <stddef.h>
#include <string.h>

/* Initial thresholds in g; tune from idle and gesture recordings. */
#define START_THRESHOLD_G       0.15f
#define END_THRESHOLD_G         0.06f
#define SWIPE_THRESHOLD_G       0.20f
#define MIN_GESTURE_SAMPLES     6U
#define QUIET_SAMPLES_TO_END    20U  /* ~167 ms at 120 Hz */

static float abs_float(float value)
{
    return value < 0.0f ? -value : value;
}

void classifier_init(Classifier *classifier)
{
    if (classifier == NULL) {
        return;
    }
    memset(classifier, 0, sizeof(*classifier));
    classifier->state = CLASSIFIER_IDLE;
}

static Gesture classify_window(const Classifier *classifier)
{
    float peak_x = 0.0f;
    float peak_y = 0.0f;
    float signed_peak_x = 0.0f;
    float signed_peak_y = 0.0f;
    const AccSample *first = &classifier->samples[0];

    if (classifier->count < MIN_GESTURE_SAMPLES) {
        return NONE;
    }

    for (uint16_t i = 0U; i < classifier->count; ++i) {
        const AccSample *sample = &classifier->samples[i];
        const float ax = sample->acc_x;
        const float ay = sample->acc_y;
        const float dx = ax - first->acc_x;
        const float dy = ay - first->acc_y;
        if (abs_float(dx) > peak_x) peak_x = abs_float(dx);
        if (abs_float(dy) > peak_y) peak_y = abs_float(dy);
        if (abs_float(dx) > abs_float(signed_peak_x)) signed_peak_x = dx;
        if (abs_float(dy) > abs_float(signed_peak_y)) signed_peak_y = dy;
    }

    /* Compare X and Y dynamic peaks only. Z is excluded because small board
     * tilts can project a vertical swipe onto Z and hide a valid Y gesture. */
    if (peak_x >= START_THRESHOLD_G && peak_x > peak_y) {
        if (signed_peak_x >= SWIPE_THRESHOLD_G) return SWIPE_RIGHT;
        if (signed_peak_x <= -SWIPE_THRESHOLD_G) return SWIPE_LEFT;
    } else if (peak_y >= START_THRESHOLD_G && peak_y > peak_x) {
        if (signed_peak_y >= SWIPE_THRESHOLD_G) return SWIPE_UP;
        if (signed_peak_y <= -SWIPE_THRESHOLD_G) return SWIPE_DOWN;
    }

    return NONE;
}

Gesture classifier_update(Classifier *classifier, AccSample *processed)
{
    if (classifier == NULL || processed == NULL) {
        return NONE;
    }

    const uint8_t had_previous_sample = classifier->has_previous_sample;
    const AccSample previous_sample = classifier->previous_sample;
    const float motion = had_previous_sample
        ? abs_float(processed->acc_x - classifier->previous_sample.acc_x) +
          abs_float(processed->acc_y - classifier->previous_sample.acc_y) +
          abs_float(processed->acc_z - classifier->previous_sample.acc_z)
        : 0.0f;
    classifier->previous_sample = *processed;
    classifier->has_previous_sample = 1U;

    switch (classifier->state) {
    case CLASSIFIER_IDLE:
        if (motion >= START_THRESHOLD_G) {
            classifier->count = 0U;
            classifier->quiet_samples = 0U;
            /* Include the last idle reading so the window baseline still
             * represents the board before it started moving. */
            if (had_previous_sample) {
                classifier->samples[classifier->count++] =
                    previous_sample;
            }
            classifier->samples[classifier->count++] = *processed;
            classifier->state = CLASSIFIER_RECORDING;
        }
        return NONE;

    case CLASSIFIER_RECORDING:
        if (classifier->count < CLASSIFIER_WINDOW_CAPACITY) {
            classifier->samples[classifier->count++] = *processed;
        }

        if (motion <= END_THRESHOLD_G) {
            if (classifier->quiet_samples < QUIET_SAMPLES_TO_END) {
                classifier->quiet_samples++;
            }
        } else {
            classifier->quiet_samples = 0U;
        }

        if (classifier->quiet_samples >= QUIET_SAMPLES_TO_END ||
            classifier->count >= CLASSIFIER_WINDOW_CAPACITY) {
            const Gesture result = classify_window(classifier);
            /* The window is consumed now; do not let old samples carry over. */
            classifier->state = CLASSIFIER_IDLE;
            classifier->count = 0U;
            classifier->quiet_samples = 0U;
            return result;
        }
        return NONE;

    default:
        classifier_init(classifier);
        return NONE;
    }
}
