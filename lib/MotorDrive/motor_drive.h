#ifndef MOTOR_DRIVE_H
#define MOTOR_DRIVE_H

#include "driver/ledc.h"

// --- PUBLIC API ---
void motor_init(void);
void chassis_drive_raw(int left_pwm, int right_pwm);
void chassis_drive(int left_speed_pct, int right_speed_pct);
void chassis_stop(void);

#endif