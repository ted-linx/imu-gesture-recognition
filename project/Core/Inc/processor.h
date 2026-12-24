#ifndef __PROCESSOR_H
#define __PROCESSOR_H

#include "config.h"
#include "meta.h"
#include <stdint.h>

#define FFT_SAMPLE_RATE 120 // Hz
#define FFT_WINDOW_SAMPLES 480 // 4 s
#define WINDOW_SIZE 512
#define MIN_AMPLITUDE 0.05

#if ALGORITHM == ALGO_STD
#define NUM_FEATURES 3
#else
#define NUM_FEATURES 6
#endif

typedef struct {
#if ALGORITHM == ALGO_STD
    float sum[3];
    float sum_sq[3];
#else
    float x[FFT_WINDOW_SAMPLES];
    float y[FFT_WINDOW_SAMPLES];
    float z[FFT_WINDOW_SAMPLES];
#endif
    uint16_t count;
    int last_move;
    float last_err;
} SignalProcessor;

void processor_init(SignalProcessor *processor);

uint8_t processor_update(SignalProcessor *processor, AccSample *sample);

#endif
