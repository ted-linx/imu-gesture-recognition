#include "app.h"
#include "classifier.h"
#include "imu.h"
#include <stdio.h>

void app_init(AppContext *app) {
    if (app == 0) {
        return;
    }

    app->state = INIT;
    if (IMU_Init() == IMU_OK) {
        app->state = WRITING;
    }
}

static void app_handle_gesture(Gesture gesture) {
    (void)gesture;
}

void app_process_acceleration(AppContext *app) {
    if (app == NULL || app->state != WRITING) return;

    AccSample raw, processed;

    if (IMU_read_acceleration(&raw) != IMU_OK) return;

    printf("Accel [mg]: X=%ld, Y=%ld, Z=%ld\r\n",
       (long)(raw.acc_x * 1000.0f),
       (long)(raw.acc_y * 1000.0f),
       (long)(raw.acc_z * 1000.0f));

    /* Enable these calls when processor.c and classifier.c are implemented. */
    /* processor_update(&app->processor, &raw, &processed); */
    /* Gesture gesture = classifier_update(&app->classifier, &processed); */
    /* app_handle_gesture(gesture); */
}

void app_run(AppContext *app) {
    if (app == NULL) return;

}

void app_change_mode(AppContext *app) {
    if (app == NULL) return;
    app->state = (app->state == IDLE) ? WRITING : IDLE;
}
