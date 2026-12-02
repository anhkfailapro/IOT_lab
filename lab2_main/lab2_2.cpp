/*
 * LAB 2 - Exercise 2: Coordinated LED and NeoPixel
 * task_led_blinky: LED 2 s ON, 2 s OFF, ghi trang thai vao bien dung chung.
 * task_neo_blinky: doc bien dung chung: LED ON -> NeoPixel DO, LED OFF -> TAT.
 */
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN   48
#define NEO_PIN   45
#define LED_COUNT 1

// Shared variable 
volatile bool led_is_on = false;

void task_led_blinky(void *pvParameters) {
  pinMode(LED_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED_PIN, HIGH);
    led_is_on = true;
    vTaskDelay(pdMS_TO_TICKS(2000));    // ON 2 s

    digitalWrite(LED_PIN, LOW);
    led_is_on = false;
    vTaskDelay(pdMS_TO_TICKS(2000));    // OFF 2 s
  }
}

void task_neo_blinky(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.clear();
  strip.show();

  bool last = false;                    // trang thai NeoPixel hien tai
  while (1) {
    bool now = led_is_on;         // doc bien dung chung
    if (now != last) {                  // chi cap nhat khi co thay doi
      strip.setPixelColor(0, now ? strip.Color(255, 0, 0)   // RED
                                                  : strip.Color(0, 0, 0));    // BLACK (off)
      strip.show();
      last = now;
    }
    vTaskDelay(pdMS_TO_TICKS(10));      // nhuong CPU, kiem tra lai sau 10 ms
  }
}

void setup() {
  xTaskCreate(task_led_blinky, "LED Blinky", 2048, NULL, 1, NULL);
  xTaskCreate(task_neo_blinky, "NEO Blinky", 2048, NULL, 1, NULL);
}

void loop() {
}
