#ifndef __SENSOR_AVG_H__
#define __SENSOR_AVG_H__

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sensor_level.h"

#define AVG_N 10

extern SemaphoreHandle_t xSensorMutex;

void addSample(float t, float h);

bool getAverage(float *t_avg, float *h_avg, int *n_out = nullptr);

void sensorSampleReceived(float t_raw, float h_raw);

#endif
