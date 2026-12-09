#ifndef __META_H
#define __META_H

typedef struct {
    float acc_x;
    float acc_y;
    float acc_z;
} AccSample;

typedef enum {
    SWIPE_UP,
    SWIPE_DOWN,
    SWIPE_RIGHT,
    SWIPE_LEFT,
    SHAKE,
    ROTATION,
    NONE
} Gesture;

#endif