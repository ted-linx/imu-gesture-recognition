#include "processor.h"
#include "template_matcher.h"
#include "arm_math.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

/* Compare the features with the templates and restart the window. */
static void classify(SignalProcessor *processor, const float32_t v[NUM_FEATURES]) {
    float32_t err;
    processor->last_move = get_move(v, &err);
    processor->last_err = err;
    processor->count = 0;
}

#if ALGORITHM == ALGO_STD

/* ---------- Standard deviation of each axis (time domain) ---------- */

void processor_init(SignalProcessor *processor) {
    if(processor == NULL) return;

    memset(processor, 0, sizeof(*processor));
}

uint8_t processor_update(SignalProcessor *processor, AccSample *sample) {
    /* The sums are updated at every sample, so the window is never stored. */
    const float s[3] = { sample->acc_x, sample->acc_y, sample->acc_z };
    for (int a = 0; a < 3; ++a) {
        processor->sum[a] += s[a];
        processor->sum_sq[a] += s[a] * s[a];
    }

    if(++processor->count < FFT_WINDOW_SAMPLES) return 0U;

    /* std = sqrt(E[x^2] - E[x]^2): subtracting the mean removes gravity. */
    const float n = (float)FFT_WINDOW_SAMPLES;
    float v[NUM_FEATURES];
    for (int a = 0; a < 3; ++a) {
        float mean = processor->sum[a] / n;
        float var = processor->sum_sq[a] / n - mean * mean;
        v[a] = (var > 0.0f) ? sqrtf(var) : 0.0f;   /* rounding can make var < 0 */
        processor->sum[a] = 0.0f;
        processor->sum_sq[a] = 0.0f;
    }

    classify(processor, v);
    return 1U;
}

#else

/* ---------- Linear detrend + Hann window + FFT ---------- */

#define PI_F 3.14159265358979f

/* Hann window and its sum, computed once at the first processor_init. */
static float hann_window[FFT_WINDOW_SAMPLES];
static float hann_sum = 0.0f;

void processor_init(SignalProcessor *processor) {
    if(processor == NULL) return;

    memset(processor, 0, sizeof(*processor));

    if (hann_sum > 0.0f) return;
    for (uint16_t n = 0U; n < FFT_WINDOW_SAMPLES; ++n) {
        /* Periodic Hann window: w[n] = 0.5 * (1 - cos(2*pi*n/N)). */
        float arg = 2.0f * PI_F * (float)n / (float)FFT_WINDOW_SAMPLES;
        hann_window[n] = 0.5f * (1.0f - arm_cos_f32(arg));
        hann_sum += hann_window[n];
    }
}

static void prepare_vector_for_fft(const float *input, float *output) {
    /* Least-squares linear fit over the 4 s window: removes the DC level
       (gravity projection) and any linear drift. */
    const float n_f = (float)FFT_WINDOW_SAMPLES;
    const float t_mean = (n_f - 1.0f) / 2.0f;

    float y_mean = 0.0f;

    for (uint16_t i = 0U; i < FFT_WINDOW_SAMPLES; ++i) {
        y_mean += input[i];
    }
    y_mean /= n_f;

    float cov = 0.0f;
    for (uint16_t i = 0U; i < FFT_WINDOW_SAMPLES; ++i) {
        cov += ((float)i - t_mean) * (input[i] - y_mean);
    }

    /* Sum of (t - t_mean)^2 for t = 0..N-1 is N(N^2 - 1)/12. */
    const float stt = n_f * (n_f * n_f - 1.0f) / 12.0f;
    const float slope = cov / stt;

    /* Subtract the fitted line and apply the Hann window on the 480 real samples. */
    for (uint16_t i = 0U; i < FFT_WINDOW_SAMPLES; ++i) {
        float trend = y_mean + slope * ((float)i - t_mean);
        output[i] = (input[i] - trend) * hann_window[i];
    }
  
    /* Zero-pad the 480 samples to the 512-point FFT length. */
    for (uint16_t i = FFT_WINDOW_SAMPLES; i < WINDOW_SIZE; ++i) {
        output[i] = 0.0f;
    }
}

static float compute_fft(arm_rfft_fast_instance_f32 *S, float *input, float *output, float *amp) {
    arm_rfft_fast_f32(S, input, output, 0);
    arm_cmplx_mag_f32(output, output, WINDOW_SIZE / 2);

    output[0] = 0.0f;
    uint32_t maxindex_cmsis;
    float maxval_cmsis;
    arm_max_f32(output, WINDOW_SIZE / 2, &maxval_cmsis, &maxindex_cmsis);

    /* With a Hann window the peak of a sinusoid of amplitude A is A * sum(w) / 2,
       so the amplitude is recovered dividing by sum(w) instead of N. */
    *amp = 2.0f * maxval_cmsis / hann_sum;
    if (*amp < MIN_AMPLITUDE) return 0.0f;
    float res = ((1.0 * FFT_SAMPLE_RATE) / WINDOW_SIZE);
    float f_max_cmsis = maxindex_cmsis * res;

    return f_max_cmsis;
}

uint8_t processor_update(SignalProcessor *processor, AccSample *sample) {
    processor->x[processor->count] = sample->acc_x;
    processor->y[processor->count] = sample->acc_y;
    processor->z[processor->count++] = sample->acc_z;

    if(processor->count < FFT_WINDOW_SAMPLES) return 0U;

    static float fft_x_in[WINDOW_SIZE] = {0};
    static float fft_y_in[WINDOW_SIZE] = {0};
    static float fft_z_in[WINDOW_SIZE] = {0};

    static float fft_x_out[WINDOW_SIZE] = {0};
    static float fft_y_out[WINDOW_SIZE] = {0};
    static float fft_z_out[WINDOW_SIZE] = {0};

    arm_rfft_fast_instance_f32 S;
    arm_status status = arm_rfft_fast_init_f32(&S, WINDOW_SIZE);

    if (status != ARM_MATH_SUCCESS) {
        printf("RFFT init failed: %d\r\n", (int)status);
        processor->count = 0;   /* otherwise the next sample would overflow the buffers */
        return 0U;
    }

    prepare_vector_for_fft(processor->x, fft_x_in);
    prepare_vector_for_fft(processor->y, fft_y_in);
    prepare_vector_for_fft(processor->z, fft_z_in);

    float amp_x, amp_y, amp_z;
    float max_f_x = compute_fft(&S, fft_x_in, fft_x_out, &amp_x);
    float max_f_y = compute_fft(&S, fft_y_in, fft_y_out, &amp_y);
    float max_f_z = compute_fft(&S, fft_z_in, fft_z_out, &amp_z);

    float v[NUM_FEATURES] = { max_f_x, max_f_y, max_f_z, amp_x, amp_y, amp_z };

    /* No printf here: app.c prints the result outside the timing measurement. */
    classify(processor, v);
    return 1U;
}

#endif
