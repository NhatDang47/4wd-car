#include "motor_drive.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include <math.h>

// --- HARDWARE MAPPING ---
#define M_FR_IN1 23
#define M_FR_IN2 21
#define M_FR_ENA 22
#define M_RR_IN3 18
#define M_RR_IN4 19
#define M_RR_ENB 17
#define M_FL_IN1 33
#define M_FL_IN2 14
#define M_FL_ENA 13
#define M_RL_IN3 25
#define M_RL_IN4 26
#define M_RL_ENB 27

// --- PWM CONFIG ---
#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_HIGH_SPEED_MODE
#define LEDC_DUTY_RES LEDC_TIMER_10_BIT // 0-1023
#define LEDC_FREQUENCY 5000

typedef struct {
  int in1_pin;
  int in2_pin;
  int en_pin;
  ledc_channel_t pwm_channel;
} motor_config_t;

static const motor_config_t motors[4] = {
    {M_FR_IN1, M_FR_IN2, M_FR_ENA, LEDC_CHANNEL_0}, // Right Front
    {M_RR_IN3, M_RR_IN4, M_RR_ENB, LEDC_CHANNEL_1}, // Right Rear
    {M_FL_IN1, M_FL_IN2, M_FL_ENA, LEDC_CHANNEL_2}, // Left Front
    {M_RL_IN3, M_RL_IN4, M_RL_ENB, LEDC_CHANNEL_3}  // Left Rear
};

// --- INTERNAL HELPER ---
static void set_motor_raw(int in1, int in2, int en, ledc_channel_t ch,
                          int pwm_val) {
  uint32_t duty = (uint32_t)abs(pwm_val);
  if (duty > 1023)
    duty = 1023;

  if (pwm_val > 0) {
    gpio_set_level(in1, 1);
    gpio_set_level(in2, 0);
  } else if (pwm_val < 0) {
    gpio_set_level(in1, 0);
    gpio_set_level(in2, 1);
  } else {
    gpio_set_level(in1, 1);
    gpio_set_level(in2, 1); // Short Brake
  }
  ledc_set_duty(LEDC_MODE, ch, duty);
  ledc_update_duty(LEDC_MODE, ch);
}

// --- IMPLEMENTATION ---
void motor_init(void) {
  ledc_timer_config_t ledc_timer = {.speed_mode = LEDC_MODE,
                                    .timer_num = LEDC_TIMER,
                                    .duty_resolution = LEDC_DUTY_RES,
                                    .freq_hz = LEDC_FREQUENCY,
                                    .clk_cfg = LEDC_AUTO_CLK};
  ledc_timer_config(&ledc_timer);

  for (int i = 0; i < 4; i++) {
    uint64_t mask = (1ULL << motors[i].in1_pin) | (1ULL << motors[i].in2_pin);
    gpio_config_t io_conf = {.intr_type = GPIO_INTR_DISABLE,
                             .mode = GPIO_MODE_OUTPUT,
                             .pin_bit_mask = mask,
                             .pull_down_en = 0,
                             .pull_up_en = 0};
    gpio_config(&io_conf);

    ledc_channel_config_t ledc_channel = {.speed_mode = LEDC_MODE,
                                          .channel = motors[i].pwm_channel,
                                          .timer_sel = LEDC_TIMER,
                                          .intr_type = LEDC_INTR_DISABLE,
                                          .gpio_num = motors[i].en_pin,
                                          .duty = 0,
                                          .hpoint = 0};
    ledc_channel_config(&ledc_channel);
  }
}

void chassis_drive_raw(int left_pwm, int right_pwm) {
  set_motor_raw(M_FL_IN1, M_FL_IN2, M_FL_ENA, LEDC_CHANNEL_2, left_pwm);
  set_motor_raw(M_RL_IN3, M_RL_IN4, M_RL_ENB, LEDC_CHANNEL_3, left_pwm);
  set_motor_raw(M_FR_IN1, M_FR_IN2, M_FR_ENA, LEDC_CHANNEL_0, right_pwm);
  set_motor_raw(M_RR_IN3, M_RR_IN4, M_RR_ENB, LEDC_CHANNEL_1, right_pwm);
}

void chassis_drive(int left_speed_pct, int right_speed_pct) {
  chassis_drive_raw((left_speed_pct * 1023) / 100,
                    (right_speed_pct * 1023) / 100);
}

void chassis_stop(void) { chassis_drive_raw(0, 0); }