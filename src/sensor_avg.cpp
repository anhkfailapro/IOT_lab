#include "sensor_avg.h"
#include "sensor_level.h"
#include "global.h"

static float temp_buf[AVG_N], hum_buf[AVG_N];
static int   buf_idx   = 0;   
static int   buf_count = 0;   

SemaphoreHandle_t xSensorMutex = NULL; 

void addSample(float t, float h)
{
  if (xSensorMutex == NULL) return;
  if (xSemaphoreTake(xSensorMutex, pdMS_TO_TICKS(100)) != pdTRUE) return;  

  temp_buf[buf_idx] = t;                                
  hum_buf[buf_idx]  = h;
  buf_idx = (buf_idx + 1) % AVG_N;                     
  if (buf_count < AVG_N) buf_count++;                   

  xSemaphoreGive(xSensorMutex);                     
}

bool getAverage(float *t_avg, float *h_avg, int *n_out)
{
  if (xSensorMutex == NULL) return false;
  if (xSemaphoreTake(xSensorMutex, pdMS_TO_TICKS(100)) != pdTRUE) return false;

  bool ok = false;
  int n = buf_count;
  if (n > 0)                                           
  {
    float st = 0, sh = 0;
    for (int i = 0; i < n; i++)                        
    {
      st += temp_buf[i];
      sh += hum_buf[i];
    }
    *t_avg = st / n;
    *h_avg = sh / n;
    if (n_out) *n_out = n;
    ok = true;
  }

  xSemaphoreGive(xSensorMutex);
  return ok;
}

void sensorSampleReceived(float t_raw, float h_raw)
{
  glob_temperature = t_raw;
  glob_humidity    = h_raw;
  addSample(t_raw, h_raw);

  float t_avg, h_avg;
  int n = 0;

  if (getAverage(&t_avg, &h_avg, &n))
  {
      glob_temp_level = tempLevel(t_avg);
      glob_hum_level  = humLevel(h_avg);

      Serial.printf(
        "[SENSOR] raw: T=%.2f C, H=%.2f %% | "
        "avg(%d/%d): T=%.2f C, H=%.2f %%\n",
        t_raw, h_raw, n, AVG_N, t_avg, h_avg);
  }
}
