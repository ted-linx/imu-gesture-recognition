#include "app.h"
#include "imu.h"
#include <stdio.h>

void app_init(AppContext *app) {
    if (app == 0) {
        return;
    }

    app->state = INIT;
    if (IMU_Init() == IMU_OK) {
        app->state = IDLE;
    }
}

void app_idle(AppContext *app) {
    (void)app;
}

void app_change_mode(AppContext *app) {
    IMU_Mode mode;
    IMU_get_state(&mode);
    if(mode == IMU_MODE_LOW_POWER) app->state = IDLE;
    if(mode == IMU_MODE_ACTIVE) app->state = WRITING;
}

void app_handle_imu_interrupt(AppContext *app) {
    if (app != 0) {
        app_change_mode(app);
    }
}
