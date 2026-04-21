#ifndef WEB_CONTROLLER_H
#define WEB_CONTROLLER_H

#include <stdint.h>

void web_controller_init(void);

// Global variables to get current command state (For main task to process)
extern volatile char current_command;
extern volatile uint32_t last_command_time;

#endif