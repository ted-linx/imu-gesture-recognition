#ifndef __CONFIG_H
#define __CONFIG_H

#define ALGO_STD 0
#define ALGO_HANN 1
#define ALGORITHM ALGO_HANN // ALGO_STD or ALGO_HANN

#define RECORDING 0 // print raw samples
#define REPLAY 0 // recorded gesture + profiling

#if RECORDING && REPLAY
#error "RECORDING and REPLAY cannot be active together"
#endif

#endif
