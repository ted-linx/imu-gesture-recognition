#ifndef __PROFILER_H
#define __PROFILER_H

#include <stdint.h>
#include "config.h"

#if REPLAY

#include "stm32l4xx.h"

static inline uint32_t profiler_now(void) {
    return DWT->CYCCNT;
}

void profiler_init(void);
void profiler_add_read(uint32_t cycles);
void profiler_add_algo(uint32_t cycles);
void profiler_add_uart(uint32_t cycles);
void profiler_window_done(void);

#define PROF_INIT() profiler_init()
#define PROF_NOW() profiler_now()
#define PROF_ADD_READ(c) profiler_add_read(c)
#define PROF_ADD_ALGO(c) profiler_add_algo(c)
#define PROF_ADD_UART(c) profiler_add_uart(c)
#define PROF_WINDOW_DONE() profiler_window_done()

#else

#define PROF_INIT() ((void)0)
#define PROF_NOW() (0U)
#define PROF_ADD_READ(c) ((void)(c))
#define PROF_ADD_ALGO(c) ((void)(c))
#define PROF_ADD_UART(c) ((void)(c))
#define PROF_WINDOW_DONE() ((void)0)

#endif

#endif
