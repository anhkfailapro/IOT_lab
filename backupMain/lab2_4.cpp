/*
 * LAB 2 - Exercise 4: Advanced NeoPixel Sequence
 * task_led_blinky : LED 2 s ON, 2 s OFF.
 * task_neo_rainbow: NeoPixel di qua 5 mau, moi mau 3 s:
 *                   RED, YELLOW, GREEN, CYAN, BLUE.
 * Hai task chay dong thoi, khong dong bo voi nhau.
 */
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN   48
#define NEO_PIN   45
#define LED_COUNT 1

struct Rgb { uint8_t r, g, b; };

// 5 mau (truyen bang bang du lieu de code ngan gon)
static const Rgb RAINBOW[5] = {
  {255,   0,   0},   // RED
  {255, 255,   0},   // YELLOW
  {  0, 255,   0},   // GREEN
  {  0, 255, 255},   // CYAN
  {  0,   0, 255},   // BLUE
};

void task_led_blinky(void *pvParameters) {
  pinMode(LED_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(2000));
    digitalWrite(LED_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void task_neo_rainbow(void *pvParameters) {
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.clear();
  strip.show();

  while (1) {
    for (int i = 0; i < 5; i++) {
      strip.setPixelColor(0, strip.Color(RAINBOW[i].r, RAINBOW[i].g, RAINBOW[i].b));
      strip.show();
      vTaskDelay(pdMS_TO_TICKS(3000));  // moi mau 3 s
    }
  }
}

void setup() {
  xTaskCreate(task_led_blinky,  "LED Blinky",  2048, NULL, 1, NULL);
  xTaskCreate(task_neo_rainbow, "NEO Rainbow", 2048, NULL, 1, NULL);
}

void loop() {
}
