#include <Arduino.h>
#include <WiFi.h>
#include "RoverSystem.h"

RoverSystem rover;

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("Rover ESP32-S3 Booting...");

    WiFi.mode(WIFI_OFF);
    rover.begin();
}

void loop() {
    vTaskDelete(NULL); // вся логика в задачах FreeRTOS
}