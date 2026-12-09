#ifndef __APP_H
#define __APP_H

#include "classifier.h"
#include "meta.h"
#include "processor.h"

typedef enum {
    INIT,
    IDLE,
    WRITING
} AppState;

typedef struct {
    AppState state;
    SignalProcessor processor;
    Classifier classifier;
} AppContext;

void app_init(AppContext *app);

void app_run(AppContext *app);

void app_change_mode(AppContext *app);

void app_process_acceleration(AppContext *app);

#endif
