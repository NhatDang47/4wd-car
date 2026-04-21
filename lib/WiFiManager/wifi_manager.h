#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>

void wifi_manager_init(void);
bool wifi_is_ap_mode(void);
void wifi_save_and_restart(const char *ssid, const char *pass);
void wifi_clear_and_restart(void);

#endif