/*
 * LAB 2 - Exercise 1: Simple Alternating Blink
 * task_led_blinky: LED (GPIO 48) ON 1 s, OFF 2 s. Chi chay 1 task.
 */
#include <Arduino.h>

#define LED_PIN 48

void task_led_blinky(void *pvParameters) {
  pinMode(LED_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED_PIN, HIGH);        // LED ON
    vTaskDelay(pdMS_TO_TICKS(1000));    // 1 s
    digitalWrite(LED_PIN, LOW);         // LED OFF
    vTaskDelay(pdMS_TO_TICKS(2000));    // 2 s
  }
}

void setup() {
  xTaskCreate(task_led_blinky, "LED Blinky", 2048, NULL, 1, NULL);
}

void loop() {
}
