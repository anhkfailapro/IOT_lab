#include "internet_task.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include "global.h"
#include "sensor_avg.h"
#include "coreiot_config.h"


static WiFiClient   netClient;
static PubSubClient mqtt(netClient);

static const uint32_t TELEMETRY_PERIOD_MS = 10000;
static const uint32_t BACKOFF_MIN_MS      = 1000;
static const uint32_t BACKOFF_MAX_MS      = 30000;
static const uint32_t TICK_MS             = 100;

static bool linkUp()
{
  return isWifiConnected && WiFi.status() == WL_CONNECTED;
}

// Một lần thử kết nối broker; token là username, password = NULL
static bool connectBroker()
{
  String clientId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[MQTT] connecting to %s:%d ...\n", COREIOT_HOST, COREIOT_PORT);
  if (mqtt.connect(clientId.c_str(), COREIOT_TOKEN, NULL))
  {
    Serial.println("[MQTT] connected");
    return true;
  }
  Serial.printf("[MQTT] connect failed, rc=%d\n", mqtt.state());
  return false;
}

static bool sendTelemetry()
{
  float t, h;
  if (!getAverage(&t, &h)) return false;          

  char buf[192];
  snprintf(buf, sizeof(buf),
           "{\"temperature\":%.2f,\"humidity\":%.2f,\"temp_level\":\"%s\",\"hum_level\":\"%s\"}",
           t, h, glob_temp_level, glob_hum_level);
  bool ok = mqtt.publish(COREIOT_TOPIC_TELEMETRY, buf);
  Serial.printf("[MQTT] telemetry %s: %s\n", ok ? "sent" : "FAILED", buf);
  return ok;
}

static bool sendAlert(const char *name, float value)
{
  char buf[96];
  snprintf(buf, sizeof(buf), "{\"alert\":\"%s\",\"alert_value\":%.2f}", name, value);
  bool ok = mqtt.publish(COREIOT_TOPIC_TELEMETRY, buf);
  Serial.printf("[MQTT] ALERT %s: %s\n", ok ? "sent" : "FAILED", buf);
  return ok;
}

static void runSession()
{
  uint32_t backoffMs     = BACKOFF_MIN_MS;
  uint32_t nextAttemptAt = millis();     
  uint32_t lastTelemetry = 0;
  bool     sentOnce      = false;

  bool prevTempDanger = false, prevHumDanger = false;
  bool pendingTempAlert = false, pendingHumAlert = false;

  while (linkUp())
  {
    uint32_t now = millis();

    if (!mqtt.connected())
    {
      if ((int32_t)(now - nextAttemptAt) >= 0)
      {
        if (connectBroker())
        {
          backoffMs = BACKOFF_MIN_MS;
          lastTelemetry = now;
          sentOnce = false;              
        }
        else
        {
          Serial.printf("[MQTT] retry in %lu ms\n", (unsigned long)backoffMs);
          nextAttemptAt = millis() + backoffMs;
          backoffMs = min(backoffMs * 2, BACKOFF_MAX_MS);
        }
      }
    }
    else
    {
      mqtt.loop();
    }

    bool tDanger = (strcmp(glob_temp_level, "danger") == 0);
    bool hDanger = (strcmp(glob_hum_level,  "danger") == 0);
    if (tDanger && !prevTempDanger) pendingTempAlert = true;
    if (hDanger && !prevHumDanger)  pendingHumAlert  = true;
    prevTempDanger = tDanger;
    prevHumDanger  = hDanger;

    if (mqtt.connected())
    {
      float t, h;
      if ((pendingTempAlert || pendingHumAlert) && getAverage(&t, &h))
      {
        if (pendingTempAlert && sendAlert("TEMP_DANGER", t)) pendingTempAlert = false;
        if (pendingHumAlert  && sendAlert("HUM_DANGER",  h)) pendingHumAlert  = false;
      }

      if (!sentOnce || (uint32_t)(millis() - lastTelemetry) >= TELEMETRY_PERIOD_MS)
      {
        if (sendTelemetry())
        {
          lastTelemetry = millis();
          sentOnce = true;
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(TICK_MS));
  }

  if (mqtt.connected()) mqtt.disconnect();
  netClient.stop();
}

void internet_task(void *pvParameters)
{
  mqtt.setServer(COREIOT_HOST, COREIOT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setSocketTimeout(5);              
  mqtt.setKeepAlive(30);

  while (1)
  {
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) != pdTRUE) continue;

    if (!linkUp())      
    {
      Serial.println("[NET] stale semaphore, Wi-Fi is down -> keep waiting");
      continue;
    }

    Serial.println("[NET] Internet ready");
    runSession();
    Serial.println("[NET] Wi-Fi gone (BOOT / lost router): MQTT stopped, waiting for next connection");
  }
}
