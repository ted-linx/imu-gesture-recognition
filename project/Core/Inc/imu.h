#ifndef __IMU_H
#define __IMU_H

#include <stdint.h>
#include "meta.h"

typedef enum {
    IMU_MODE_LOW_POWER,
    IMU_MODE_ACTIVE
} IMU_Mode;

typedef enum {
    IMU_OK,
    IMU_ERROR
} IMU_Status;

IMU_Status IMU_Init(void);

IMU_Status IMU_get_state(IMU_Mode *mode);

IMU_Status IMU_read_acceleration(AccSample *raw);

#endif
