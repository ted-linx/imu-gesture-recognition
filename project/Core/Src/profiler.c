#include "profiler.h"
#include "config.h"

#if REPLAY

#include <stdio.h>
#include "stm32l4xx_hal.h"

#define CPU_MHZ          80ULL
#define P_RUN_UW         33660ULL     /* MCU Run 80 MHz, 3.3 V (datasheet, CPU only) */
#define P_STANDBY_UW     4ULL         /* MCU Stop 2 between samples, 3.3 V, 25 C, RTC off (DS10198 table 45) */
#define P_IMU_UW         630ULL       /* LSM6DSV16BX accel high-performance, 190 uA at 3.3 V, always on */
#define WINDOW_PERIOD_US 4000000ULL   /* 480 samples at 120 Hz; the cycle lasts 4 s + FFT time */

/* Cycle counters accumulated over the current window. */
static uint32_t win_read_cycles = 0U;
static uint32_t win_proc_cycles = 0U;
static uint32_t win_fft_cycles  = 0U;

void profiler_init(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    win_read_cycles = 0U;
    win_proc_cycles = 0U;
    win_fft_cycles  = 0U;
}

uint32_t profiler_now(void) {
    return DWT->CYCCNT;
}

void profiler_add_read(uint32_t cycles) {
    win_read_cycles += cycles;
}

void profiler_add_proc(uint32_t cycles) {
    win_proc_cycles += cycles;
}

void profiler_add_fft(uint32_t cycles) {
    win_fft_cycles += cycles;
}

void profiler_window_done(void) {
    uint64_t read_us  = win_read_cycles / CPU_MHZ;
    uint64_t proc_us  = win_proc_cycles / CPU_MHZ;
    uint64_t fft_us   = win_fft_cycles / CPU_MHZ;
    uint64_t att_us   = read_us + proc_us + fft_us;
    uint64_t cycle_us = WINDOW_PERIOD_US + fft_us;

    /* Energy in microjoule: P[uW] * t[us] / 1e6.
       MCU active during att_us, MCU standby for the rest of the cycle,
       IMU always on for the whole cycle. */
    uint64_t e_uj = (P_RUN_UW * att_us
                   + P_STANDBY_UW * (cycle_us - att_us)
                   + P_IMU_UW * cycle_us) / 1000000ULL;

    printf("W read %lu proc %lu fft %lu us | cycle %lu us | E %lu uJ\r\n",
           (unsigned long)read_us,
           (unsigned long)proc_us,
           (unsigned long)fft_us,
           (unsigned long)cycle_us,
           (unsigned long)e_uj);

    win_read_cycles = 0U;
    win_proc_cycles = 0U;
    win_fft_cycles  = 0U;
}

#endif
