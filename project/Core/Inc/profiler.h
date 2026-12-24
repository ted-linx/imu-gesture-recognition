#ifndef __PROFILER_H
#define __PROFILER_H

#include <stdint.h>
#include "config.h"

/* Profiling is active only in REPLAY mode. Otherwise every macro is a no-op,
   so the normal build has no timing overhead. */
#if REPLAY

#include "stm32l4xx.h"

/* Inline: a function call at every sample would be comparable to the work of ALGO_STD. */
static inline uint32_t profiler_now(void) {
    return DWT->CYCCNT;
}

void profiler_init(void);
void profiler_add_read(uint32_t cycles);
void profiler_add_sample(uint32_t cycles);
void profiler_add_final(uint32_t cycles);
void profiler_add_uart(uint32_t cycles);
void profiler_window_done(void);

#define PROF_INIT()            profiler_init()
#define PROF_NOW()             profiler_now()
#define PROF_ADD_READ(c)       profiler_add_read(c)     /* IMU read over SPI */
#define PROF_ADD_SAMPLE(c)     profiler_add_sample(c)   /* algorithm, samples 1..479 */
#define PROF_ADD_FINAL(c)      profiler_add_final(c)    /* algorithm, last sample of the window */
#define PROF_ADD_UART(c)       profiler_add_uart(c)     /* print of the result */
#define PROF_WINDOW_DONE()     profiler_window_done()

#else

#define PROF_INIT()            ((void)0)
#define PROF_NOW()             (0U)
#define PROF_ADD_READ(c)       ((void)(c))
#define PROF_ADD_SAMPLE(c)     ((void)(c))
#define PROF_ADD_FINAL(c)      ((void)(c))
#define PROF_ADD_UART(c)       ((void)(c))
#define PROF_WINDOW_DONE()     ((void)0)

#endif

#endif
