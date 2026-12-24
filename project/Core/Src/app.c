#include "app.h"
#include "imu.h"
#include "processor.h"
#include "profiler.h"
#include "template_matcher.h"
#include <stdio.h>
#include <stdint.h>

#if REPLAY
#include "replay_data.h"
static uint16_t replay_idx = 0U;
#endif

void app_init(AppContext *app) {
    if (app == NULL) {
        return;
    }

    PROF_INIT();
    app->state = INIT;
    if (IMU_Init() == IMU_OK) {
        app->state = WRITING;
        processor_init(&app->processor);
    }
}

void app_process_acceleration(AppContext *app) {
    if (app == NULL || app->state != WRITING) return;

    AccSample sample;
    uint32_t t0 = PROF_NOW();

    /* reading also clears DRDY */
    if (IMU_read_acceleration(&sample) != IMU_OK) return;

#if REPLAY
    sample.acc_x = replay_mg[replay_idx][0] * 0.001f;
    sample.acc_y = replay_mg[replay_idx][1] * 0.001f;
    sample.acc_z = replay_mg[replay_idx][2] * 0.001f;
    replay_idx = (uint16_t)((replay_idx + 1U) % REPLAY_LEN);
#endif

    uint32_t t1 = PROF_NOW();

    if (RECORDING) {
        printf("D,%ld,%ld,%ld\r\n",
               (long)(sample.acc_x * 1000.0f),
               (long)(sample.acc_y * 1000.0f),
               (long)(sample.acc_z * 1000.0f));
        return;
    }

    uint8_t done = processor_update(&app->processor, &sample);
    uint32_t t2 = PROF_NOW();
    PROF_ADD_READ(t1 - t0);
    PROF_ADD_ALGO(t2 - t1);

    if (done) {
        printf("Move: %s\r\n", names[app->processor.last_move]);
        PROF_ADD_UART(PROF_NOW() - t2);
        PROF_WINDOW_DONE();
    }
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

    if (app->state == WRITING) {
        processor_init(&app->processor);
        /* clear the pending DRDY */
        app_process_acceleration(app);
    }
}
