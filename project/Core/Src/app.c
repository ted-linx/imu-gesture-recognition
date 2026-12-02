#include "app.h"
#include "imu.h"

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
