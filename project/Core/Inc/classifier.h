#ifndef __CLASSIFIER_H
#define __CLASSIFIER_H

#include "meta.h"

typedef struct {

} Classifier;

Gesture classifier_update(Classifier *classifier, AccSample *processed);

#endif