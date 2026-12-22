#ifndef __CLASSIFIER_H
#define __CLASSIFIER_H

#include "meta.h"
#include <stdint.h>

#define CLASSIFIER_WINDOW_CAPACITY 64U

typedef enum {
    CLASSIFIER_IDLE = 0,
    CLASSIFIER_RECORDING
} ClassifierState;

typedef struct {
    ClassifierState state;
    AccSample samples[CLASSIFIER_WINDOW_CAPACITY];
    uint16_t count;
    uint16_t quiet_samples;
    AccSample previous_sample;
    uint8_t has_previous_sample;
} Classifier;

void classifier_init(Classifier *classifier);

/* Call once per new processed acceleration sample (120 Hz, in g).
 * Returns NONE until a motion segment ends, then one gesture result. */
Gesture classifier_update(Classifier *classifier, AccSample *processed);

#endif
