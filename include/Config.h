#pragma once
#include <cstdint>

namespace Config {
    // === ПИНЫ (ESP32-S3 DevKitC-1) ===
    // Входы RMT (от Matek S1-S4)
    constexpr gpio_num_t PIN_RMT_RX[4] = {GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_7};
    
    // Выходы на JYQD-YL01
    // [0] Правый Передний, [1] Правый Задний, [2] Левый Задний, [3] Левый Передний
    constexpr gpio_num_t PIN_SPD[4] = {GPIO_NUM_10, GPIO_NUM_11, GPIO_NUM_12, GPIO_NUM_13};
    constexpr gpio_num_t PIN_DIR[4] = {GPIO_NUM_14, GPIO_NUM_15, GPIO_NUM_16, GPIO_NUM_17};
    constexpr gpio_num_t PIN_BRK[4] = {GPIO_NUM_1,  GPIO_NUM_2,  GPIO_NUM_8,  GPIO_NUM_9};

    // === ПАРАМЕТРЫ СИГНАЛА ===
    constexpr uint32_t PWM_FREQ_HZ = 15000; // 15 кГц (в пределах 1-20кГц JYQD)
    constexpr uint8_t  PWM_RES_BITS = 10;   // 10 бит (0-1023)
    
    constexpr uint16_t RC_MIN_US = 1100;
    constexpr uint16_t RC_MAX_US = 1900;
    constexpr uint16_t RC_NEUTRAL_US = 1500;
    constexpr uint16_t RC_DEADZONE_US = 30; // Мёртвая зона вокруг центра
    
    // === БЕЗОПАСНОСТЬ ===
    constexpr uint32_t FAILSAFE_TIMEOUT_MS = 100; // Потеря сигнала -> стоп
    constexpr uint32_t DIRECTION_CHANGE_DELAY_MS = 50; // Пауза при реверсе
}