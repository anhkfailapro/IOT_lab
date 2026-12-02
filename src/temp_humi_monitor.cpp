#include "temp_humi_monitor.h"
DHT20 dht20;
LiquidCrystal_I2C lcd(33,16,2);


void temp_humi_monitor(void *pvParameters){

    Wire.begin(11, 12);
    Serial.begin(115200);
    dht20.begin();

    while (1){
        int status = dht20.read();

        if (status != DHT20_OK) {
            Serial.print("Failed to read from DHT sensor! status=");
            Serial.println(status);
        }
        else {
            float temperature = dht20.getTemperature();
            float humidity = dht20.getHumidity();

            if (isnan(temperature) || isnan(humidity)) {
                Serial.println("Failed to read from DHT sensor!");
            }
            else {
                sensorSampleReceived(temperature, humidity);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
    
}