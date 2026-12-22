#ifndef __APP_H
#define __APP_H

#include "meta.h"
#include "processor.h"

#define RECORDING 0

typedef enum {
    INIT,
    IDLE,
    WRITING
} AppState;

typedef struct {
    AppState state;
    SignalProcessor processor;
} AppContext;

void app_init(AppContext *app);

void app_run(AppContext *app);

void app_change_mode(AppContext *app);

void app_process_acceleration(AppContext *app);

#endif
