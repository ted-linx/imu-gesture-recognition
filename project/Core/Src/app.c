#include "app.h"
#include "imu.h"
#include "processor.h"
#include <stdio.h>

void app_init(AppContext *app) {
    if (app == 0) {
        return;
    }

    app->state = INIT;
    if (IMU_Init() == IMU_OK) {
        app->state = WRITING;
        processor_init(&app->processor);
    }
}

void app_process_acceleration(AppContext *app) {
    if (app == NULL || app->state != WRITING) return;

    AccSample sample;

    if (IMU_read_acceleration(&sample) != IMU_OK) return;

    if(RECORDING) printf("D,%ld,%ld,%ld\r\n",
       (long)(sample.acc_x * 1000.0f),
       (long)(sample.acc_y * 1000.0f),
       (long)(sample.acc_z * 1000.0f));

    if(!RECORDING && processor_update(&app->processor, &sample) != 0U) {
       printf("FFT completed\n");
    }

}

void app_run(AppContext *app) {
    if (app == NULL) return;

}

void app_change_mode(AppContext *app) {
    if (app == NULL) return;

    IMU_Mode imu_mode;
    if (IMU_get_state(&imu_mode) != IMU_OK) {
        printf("Failed to read IMU mode\r\n");
        return;
    }

    AppState new_state = (imu_mode == IMU_MODE_LOW_POWER) ? IDLE : WRITING;
    if (new_state == app->state) return;

    app->state = new_state;
    printf("IMU mode: %s\r\n",
           (app->state == IDLE) ? "low power" : "active");

    /* On wake, consume the sample already pending on INT2 immediately. */
    if (app->state == WRITING) {
        app_process_acceleration(app);
    }
}
