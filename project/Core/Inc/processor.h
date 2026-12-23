#ifndef __PROCESSOR_H
#define __PROCESSOR_H

#include "meta.h"
#include <stdint.h>

#define FFT_SAMPLE_RATE 133 //Hz experimental value
#define FFT_WINDOW_SAMPLES 480 //for a window of 4s
#define WINDOW_SIZE 512
#define MIN_AMPLITUDE 0.05

typedef struct {
    float x[FFT_WINDOW_SAMPLES];
    float y[FFT_WINDOW_SAMPLES];
    float z[FFT_WINDOW_SAMPLES];
    uint16_t count;
    int last_move;     /* last result of get_move (MOVE_UNKNOWN if unrecognized) */
    float last_err;    /* error of the closest template for the last window */
} SignalProcessor;

void processor_init(SignalProcessor *processor);

uint8_t processor_update(SignalProcessor *processor, AccSample *sample);

#endif