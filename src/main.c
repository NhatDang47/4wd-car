#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

// Custom Libraries
#include "motor_drive.h"
#include "web_controller.h"
#include "wifi_manager.h"

static const char *TAG = "MAIN_LOGIC";

// --- RAMPING CONFIG ---
#define PWM_PEAK 1023 // Maximum torque for rotation/startup
#define PWM_SAVE 700  // Maintenance PWM for power saving
#define RAMP_STEP 120 // PWM increase rate per cycle
#define T_PEAK_MS 450 // Peak hold time (ms)

typedef enum {
  STATE_IDLE,
  STATE_RAMP_UP,
  STATE_PEAK,
  STATE_SAVE
} drive_state_t;

void robot_control_task(void *pvParameters) {
  drive_state_t state = STATE_IDLE;
  int current_pwm = 0;
  uint32_t state_start_time = 0;
  char last_cmd = '0';

  while (1) {
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);

    // --- 1. FAILSAFE NETWORK ---
    if (now - last_command_time > 600 && current_command != '0') {
      current_command = '0';
      ESP_LOGW(TAG, "Watchdog: Command Timeout - Braking");
    }

    // --- 2. STATE MACHINE LOGIC ---
    if (current_command != last_cmd) {
      state = (current_command == '0') ? STATE_IDLE : STATE_RAMP_UP;
      if (state == STATE_RAMP_UP)
        current_pwm = 200; // Start offset
      state_start_time = now;
      last_cmd = current_command;
    }

    switch (state) {
    case STATE_RAMP_UP:
      current_pwm += RAMP_STEP;
      if (current_pwm >= PWM_PEAK) {
        current_pwm = PWM_PEAK;
        state = STATE_PEAK;
        state_start_time = now;
      }
      break;
    case STATE_PEAK:
      if (now - state_start_time > T_PEAK_MS)
        state = STATE_SAVE;
      break;
    case STATE_SAVE:
      if (current_pwm > PWM_SAVE)
        current_pwm -= 50;
      else
        current_pwm = PWM_SAVE;
      break;
    case STATE_IDLE:
    default:
      current_pwm = 0;
      break;
    }

    // --- 3. KINEMATICS EXECUTION ---
    switch (current_command) {
    case 'W':
      chassis_drive_raw(current_pwm, current_pwm);
      break;
    case 'S':
      chassis_drive_raw(-current_pwm, -current_pwm);
      break;
    case 'A':
      chassis_drive_raw(-current_pwm, current_pwm);
      break; // Tank Turn Left
    case 'D':
      chassis_drive_raw(current_pwm, -current_pwm);
      break; // Tank Turn Right
    default:
      chassis_stop();
      break;
    }

    vTaskDelay(pdMS_TO_TICKS(35)); // Loop 35ms (~30Hz)
  }
}

// Mandatory app_main name for ESP-IDF Linker recognition
void app_main(void) {
  ESP_LOGI(TAG, "Starting 4WD Rover System...");

  // Init Hardware
  motor_init();

  // Init Network (SSID/PASS from request)
  wifi_connect_init("Your_SSID",
                    "Your_Password"); // enter your SSID and Password

  // Init WebSocket Server
  web_controller_init();

  // Create Control Task
  xTaskCreatePinnedToCore(robot_control_task, "control_task", 4096, NULL, 10,
                          NULL, 1);
}