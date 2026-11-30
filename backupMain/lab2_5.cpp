/*
 * LAB 2 - Exercise 5: Traffic Light System Simulation
 * task_led_blinky   : LED ON 1 s, OFF 1 s.
 * task_traffic_light: NeoPixel RED 7 s -> AMBER 2 s -> GREEN 5 s, lap lai.
 */
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN   48
#define NEO_PIN   45
#define LED_COUNT 1

void task_led_blinky(void *pvParameters) {
  pinMode(LED_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(1000));
    digitalWrite(LED_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void task_traffic_light(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.clear();
  strip.show();

  while (1) {
    strip.setPixelColor(0, strip.Color(255, 0, 0));     // RED
    strip.show();
    vTaskDelay(pdMS_TO_TICKS(7000));                    // 7 s

    strip.setPixelColor(0, strip.Color(255, 150, 0));   // AMBER (vang cam)
    strip.show();
    vTaskDelay(pdMS_TO_TICKS(2000));                    // 2 s

    strip.setPixelColor(0, strip.Color(0, 255, 0));     // GREEN
    strip.show();
    vTaskDelay(pdMS_TO_TICKS(5000));                    // 5 s
  }
}

void setup() {
  xTaskCreate(task_led_blinky,    "LED Blinky",    2048, NULL, 1, NULL);
  xTaskCreate(task_traffic_light, "Traffic Light", 2048, NULL, 1, NULL);
}

void loop() {
}
