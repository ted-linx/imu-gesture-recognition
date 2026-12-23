#ifndef __CONFIG_H
#define __CONFIG_H

/* 1: print raw samples as "D,x,y,z" (mg) for gesture recording, see tools/record_gesture.py. */
#define RECORDING 0

/* 1: read samples from replay_data.h instead of the sensor, and enable profiling
      (cycle counts and energy estimate per window). 0: only "Move: <name>" is printed. */
#define REPLAY 1

#endif
