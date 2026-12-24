#include "profiler.h"
#include "config.h"

#if REPLAY

#include <stdio.h>
#include <string.h>
#include "processor.h"

/* Measured with the DWT cycle counter: algorithm, IMU read and UART print.
   The energy of one window is E = sum(P * t) with the powers below.
   Not included: wake-up from Stop 2 and clock restart at every sample. */

#define PROFILE_WINDOWS  2U          /* windows averaged in each report */
#define CPU_MHZ          80ULL

/* MCU powers: values assumed in the assignment. IMU power: datasheet DS13771, at 3.3 V. */
#define P_RUN_UW         40000ULL     /* MCU Run, 0.5 mW/MHz at 80 MHz */
#define P_STOP2_UW       15ULL        /* MCU Stop 2 */
#define P_IMU_UW         630ULL       /* accelerometer high performance, 190 uA */

/* The sampling never stops, so a window always lasts 480 / 120 Hz = 4 s. */
#define WINDOW_US        (1000000ULL * FFT_WINDOW_SAMPLES / FFT_SAMPLE_RATE)

typedef struct {
    uint64_t read, algo, uart;       /* cycles, sum of all the windows */
    uint32_t algo_window;            /* algorithm cycles, current window */
    uint32_t algo_min, algo_max;
    uint32_t windows;
} Totals;

static Totals tot;

static void reset(void) {
    memset(&tot, 0, sizeof(tot));
    tot.algo_min = UINT32_MAX;
}

void profiler_init(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    reset();
}

void profiler_add_read(uint32_t cycles) {
    tot.read += cycles;
}

void profiler_add_sample(uint32_t cycles) {
    tot.algo += cycles;
    tot.algo_window += cycles;
}

void profiler_add_final(uint32_t cycles) {
    tot.algo += cycles;
    tot.algo_window += cycles;
}

void profiler_add_uart(uint32_t cycles) {
    tot.uart += cycles;
}

/* Energy in uJ of a time in us at a power in uW. */
static uint32_t uj(uint64_t power_uw, uint64_t time_us) {
    return (uint32_t)((power_uw * time_us + 500000ULL) / 1000000ULL);
}

static void report(void) {
    const uint64_t n = tot.windows;
    const uint64_t algo_us = tot.algo / n / CPU_MHZ;
    const uint64_t read_us = tot.read / n / CPU_MHZ;
    const uint64_t uart_us = tot.uart / n / CPU_MHZ;
    const uint64_t run_us  = (tot.read + tot.algo + tot.uart) / n / CPU_MHZ;

    const uint32_t e_run  = uj(P_RUN_UW, run_us);
    const uint32_t e_stop = uj(P_STOP2_UW, WINDOW_US - run_us);
    const uint32_t e_imu  = uj(P_IMU_UW, WINDOW_US);

    printf("--- %s, mean of %lu windows ---\r\n",
           (ALGORITHM == ALGO_STD) ? "STD" : "HANN", (unsigned long)n);
    printf("algo %lu us = %lu cycles (min %lu max %lu), %lu uJ\r\n",
           (unsigned long)algo_us, (unsigned long)(tot.algo / n),
           (unsigned long)tot.algo_min, (unsigned long)tot.algo_max,
           (unsigned long)uj(P_RUN_UW, algo_us));
    printf("read %lu us, uart %lu us, MCU run %lu us\r\n",
           (unsigned long)read_us, (unsigned long)uart_us, (unsigned long)run_us);
    printf("E window: run %lu stop2 %lu mcu %lu | imu %lu | tot %lu uJ\r\n",
           (unsigned long)e_run, (unsigned long)e_stop, (unsigned long)(e_run + e_stop),
           (unsigned long)e_imu,
           (unsigned long)(e_run + e_stop + e_imu));
}

void profiler_window_done(void) {
    if (tot.algo_window < tot.algo_min) tot.algo_min = tot.algo_window;
    if (tot.algo_window > tot.algo_max) tot.algo_max = tot.algo_window;
    tot.algo_window = 0U;

    if (++tot.windows == PROFILE_WINDOWS) {
        report();
        reset();
    }
}

#endif
