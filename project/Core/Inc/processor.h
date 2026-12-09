#ifndef __PROCESSOR_H
#define __PROCESSOR_H

#include "meta.h"

typedef struct {

} SignalProcessor;

void processor_update(SignalProcessor *processor, AccSample *raw, AccSample *processed);

#endif