#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#define SAMPLE_PERIOD_MS 2000
#define USE_SIM_SENSOR 0

// giả lập cảm biến nhiệt độ và độ ẩm
#define SIM_SCENARIO 1
#define SIM_STEP_MS  40000

#define SIM_T_BASE   28.0f
#define SIM_T_SPAN   3.0f

#define SIM_H_BASE   60.0f
#define SIM_H_SPAN   5.0f


extern float glob_temperature;
extern float glob_humidity;

extern String ssid;
extern String password;

extern String wifi_ssid;
extern String wifi_password;

extern volatile bool isWifiConnected;
extern SemaphoreHandle_t xBinarySemaphoreInternet;

extern const char *glob_temp_level;
extern const char *glob_hum_level;

#endif