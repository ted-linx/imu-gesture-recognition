#include "processor.h"
#include "arm_math.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

static const char *names[NUM_MOVES] = { "jack", "squat", "punch",  "still" };

static const float32_t weights[6] = { 1.0f, 1.0f, 1.0f, 5.0f, 5.0f, 5.0f };

static const float refs[NUM_MOVES][6] = {
    /*  fx     fy     fz     ax     ay     az  */
    { 2.91f, 2.08f, 1.04f, 0.30f, 0.26f, 0.78f },   /* jumping jack */
    { 0.29f, 0.29f, 0.68f, 0.06f, 0.06f, 0.26f }, /* squat */
    {2.60f, 1.39f, 2.41f, 0.07f, 0.29f, 0.10f },  /* punch */
    { 0.10f, 0.05f, 0.03f, 0.05f, 0.05f, 0.03f }   /* still */
};


void processor_init(SignalProcessor *processor) {
    if(processor == NULL) return;

    memset(processor, 0, sizeof(*processor));
}

static void prepare_vector_for_fft(const float *input, float *output) {
    /* Remove the window mean (DC), which includes the approximately
       constant gravity projection on this axis during the 1 s window. */
    float mean = 0.0f;
    for (uint16_t i = 0U; i < FFT_WINDOW_SAMPLES; ++i) {
        mean += input[i];
    }
    mean /= (float)FFT_WINDOW_SAMPLES;

    for (uint16_t i = 0U; i < FFT_WINDOW_SAMPLES; ++i) {
        output[i] = input[i] - mean;
    }

    /* Zero-pad the 120 real samples to the 128-point FFT length. */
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

    *amp = 2.0f * maxval_cmsis / FFT_WINDOW_SAMPLES;
    if (*amp < MIN_AMPLITUDE) return 0.0f; 
    float res = ((1.0 * FFT_SAMPLE_RATE) / WINDOW_SIZE);
    float f_max_cmsis = maxindex_cmsis * res;

    return f_max_cmsis;
}

static int get_move(const float32_t v[6]) {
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
    return best;
}

uint8_t processor_update(SignalProcessor *processor, AccSample *sample) {
    processor->x[processor->count] = sample->acc_x;
    processor->y[processor->count] = sample->acc_y;
    processor->z[processor->count++] = sample->acc_z;

    if(processor->count < FFT_WINDOW_SAMPLES) return 0U;

    //TODO -> Static float declaration
    float fft_x_in[WINDOW_SIZE] = {0};
    float fft_y_in[WINDOW_SIZE] = {0};
    float fft_z_in[WINDOW_SIZE] = {0};

    float fft_x_out[WINDOW_SIZE] = {0};
    float fft_y_out[WINDOW_SIZE] = {0};
    float fft_z_out[WINDOW_SIZE] = {0};

    arm_rfft_fast_instance_f32 S;
    arm_status status = arm_rfft_fast_init_f32(&S, WINDOW_SIZE);

    if (status != ARM_MATH_SUCCESS) {
        printf("RFFT init failed: %d\r\n", (int)status);
        return 0U;
    }

    prepare_vector_for_fft(processor->x, fft_x_in);
    prepare_vector_for_fft(processor->y, fft_y_in);
    prepare_vector_for_fft(processor->z, fft_z_in);


    float amp_x, amp_y, amp_z;
    float max_f_x = compute_fft(&S, fft_x_in, fft_x_out, &amp_x);
    float max_f_y = compute_fft(&S, fft_y_in, fft_y_out, &amp_y);
    float max_f_z = compute_fft(&S, fft_z_in, fft_z_out, &amp_z);

    // printf("X Frequency [CMSIS]: %5i     mHz   Amplitude: %5i\r\n", (int) (max_f_x * 1000.0), (int) (amp_x * 1000.0));
    // printf("Y Frequency [CMSIS]: %5i     mHz   Amplitude: %5i\r\n", (int) (max_f_y * 1000.0), (int) (amp_y * 1000.0));
    // printf("Z Frequency [CMSIS]: %5i     mHz   Amplitude: %5i\r\n", (int) (max_f_z * 1000.0), (int) (amp_z * 1000.0));

    float v[6] = { max_f_x, max_f_y, max_f_z, amp_x, amp_y, amp_z };
    int move = get_move(v);
    printf("Move: %s\r\n", names[move]);

    processor->count = 0;
    return 1;
}