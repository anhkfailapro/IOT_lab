#include "global.h"

float glob_temperature = 0;
float glob_humidity = 0;

String ssid     = "ESP32-2313698";   
String password = "12345678";      

String wifi_ssid     = "";          
String wifi_password = "";

volatile bool isWifiConnected = false;
SemaphoreHandle_t xBinarySemaphoreInternet = NULL;  

const char *glob_temp_level = "normal";
const char *glob_hum_level  = "ok";

