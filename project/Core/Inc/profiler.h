#ifndef __PROFILER_H
#define __PROFILER_H

#include <stdint.h>
#include "config.h"

/* Profiling is active only in REPLAY mode. Otherwise every macro is a no-op,
   so the normal build has no timing overhead. */
#if REPLAY

void profiler_init(void);
uint32_t profiler_now(void);
void profiler_add_read(uint32_t cycles);
void profiler_add_proc(uint32_t cycles);
void profiler_add_fft(uint32_t cycles);
void profiler_window_done(void);

#define PROF_INIT()            profiler_init()
#define PROF_NOW()             profiler_now()
#define PROF_ADD_READ(c)       profiler_add_read(c)
#define PROF_ADD_PROC(c)       profiler_add_proc(c)
#define PROF_ADD_FFT(c)        profiler_add_fft(c)
#define PROF_WINDOW_DONE()     profiler_window_done()

#else

#define PROF_INIT()            ((void)0)
#define PROF_NOW()             (0U)
#define PROF_ADD_READ(c)       ((void)(c))
#define PROF_ADD_PROC(c)       ((void)(c))
#define PROF_ADD_FFT(c)        ((void)(c))
#define PROF_WINDOW_DONE()     ((void)0)

#endif

#endif
