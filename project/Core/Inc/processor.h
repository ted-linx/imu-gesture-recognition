#ifndef __PROCESSOR_H
#define __PROCESSOR_H

#include "config.h"
#include "meta.h"
#include <stdint.h>

#define FFT_SAMPLE_RATE 120 //Hz experimental value
#define FFT_WINDOW_SAMPLES 480 //for a window of 4s
#define WINDOW_SIZE 512
#define MIN_AMPLITUDE 0.05

#if ALGORITHM == ALGO_STD
#define NUM_FEATURES 3   /* sx, sy, sz */
#else
#define NUM_FEATURES 6   /* fx, fy, fz, ax, ay, az */
#endif

typedef struct {
#if ALGORITHM == ALGO_STD
    float sum[3];      /* running sum of x, y, z */
    float sum_sq[3];   /* running sum of x^2, y^2, z^2 */
#else
    float x[FFT_WINDOW_SAMPLES];
    float y[FFT_WINDOW_SAMPLES];
    float z[FFT_WINDOW_SAMPLES];
#endif
    uint16_t count;
    int last_move;     /* last result of get_move (MOVE_UNKNOWN if unrecognized) */
    float last_err;    /* error of the closest template for the last window */
} SignalProcessor;

void processor_init(SignalProcessor *processor);

uint8_t processor_update(SignalProcessor *processor, AccSample *sample);

#endif
