#include <Arduino.h>
#include "RoverSystem.hpp"
#include <WiFi.h>

RoverSystem rover;

void setup() {
    // 1. Отключение радио модулей (обязательно)
    WiFi.mode(WIFI_OFF);
    // btStop(); // Если используется библиотека Bluetooth
    
    Serial.begin(115200);
    Serial.println("Rover ESP32-S3 Booting...");
    
    // 2. Инициализация системы
    rover.begin();
}

void loop() {
    // Пустой цикл, вся работа в задачах FreeRTOS
    vTaskDelete(NULL);
}