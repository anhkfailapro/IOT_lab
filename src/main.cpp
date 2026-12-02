#include "global.h"
#include "mainserver.h"
#include "temp_humi_monitor.h"
#include "sensor_avg.h"

void internet_task(void *pvParameters)
{
  while (1)
  {
    // Chờ tín hiệu "Internet sẵn sàng"
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("[NET] Internet ready");
    }
  }
}

#if USE_SIM_SENSOR
void sensor_task(void *pvParameters)
{
  while (1)
  {
    float t_base = SIM_T_BASE;
    float h_base = SIM_H_BASE;
#if SIM_SCENARIO
    static const float T_STEPS[] = {25.0f, 32.0f, 37.0f, 42.0f};
    static const float H_STEPS[] = {45.0f, 25.0f, 65.0f, 75.0f};
    int step = (millis() / SIM_STEP_MS) % 4;
    t_base = T_STEPS[step];
    h_base = H_STEPS[step];
#endif
    float t = t_base + random(0, 100) * SIM_T_SPAN / 100.0f;
    float h = h_base + random(0, 100) * SIM_H_SPAN / 100.0f;

    sensorSampleReceived(t, h);
    vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
  }
}
#endif

void setup()
{
  Serial.begin(115200);

  xSensorMutex = xSemaphoreCreateMutex();
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();

  xTaskCreate(main_server_task, "server",   8192, NULL, 2, NULL);
  xTaskCreate(internet_task,    "internet", 4096, NULL, 1, NULL);
#if USE_SIM_SENSOR
  xTaskCreate(sensor_task,      "sensor",   4096, NULL, 1, NULL);
#else
  xTaskCreate(temp_humi_monitor, "TEMP and HUMI", 4096, NULL, 1, NULL);
#endif
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }   
