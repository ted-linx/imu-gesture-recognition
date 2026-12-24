#ifndef __CONFIG_H
#define __CONFIG_H

/* Processing algorithm: to switch, change only the ALGORITHM line below.
   The two numbers are just identifiers, not on/off flags.
   ALGO_STD : standard deviation of each axis (time domain, no FFT)
   ALGO_HANN: linear detrend + Hann window + FFT peak of each axis */
#define ALGO_STD  0
#define ALGO_HANN 1
#define ALGORITHM ALGO_HANN

/* 1: print raw samples as "D,x,y,z" (mg) for gesture recording, see tools/record_gesture.py. */
#define RECORDING 0

/* 1: read samples from replay_data.h instead of the sensor, and enable profiling
      (time and energy, mean of 10 windows, see profiler.c). 0: only "Move: <name>" is printed. */
#define REPLAY 1

#if RECORDING && REPLAY
#error "RECORDING and REPLAY cannot be active together"
#endif

#endif
