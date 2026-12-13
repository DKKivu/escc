#pragma once
#include <Arduino.h>

namespace Config {

// === ПИНЫ (ESP32-S3 DevKitC-1) ===
// Храним как int; на месте использования кастуем к gpio_num_t где нужно.
constexpr int PIN_RMT_RX[4] = { 4, 5, 6, 7 };

constexpr int PIN_SPD[4] = { 10, 11, 12, 13 };
constexpr int PIN_DIR[4] = { 14, 15, 16, 17 };
constexpr int PIN_BRK[4] = {  1,  2,  8,  9 };

// === ИНВЕРСИЯ СИГНАЛОВ ===
// true — инвертировать логический уровень DIR/BRK для данного канала
constexpr bool INVERT_DIR[4] = { false, false, false, false };
constexpr bool INVERT_BRK[4] = { false, false, false, false };

// === ПАРАМЕТРЫ СИГНАЛА ===
constexpr uint32_t PWM_FREQ_HZ   = 15000;
constexpr uint16_t PWM_RES_BITS  = 10;   // 0..1023
constexpr uint16_t RC_MIN_US     = 1100;
constexpr uint16_t RC_MAX_US     = 1900;
constexpr uint16_t RC_NEUTRAL_US = 1500;
constexpr uint16_t RC_DEADZONE_US = 30;

// === БЕЗОПАСНОСТЬ ===
constexpr uint32_t FAILSAFE_TIMEOUT_MS         = 250;
constexpr uint32_t DIRECTION_CHANGE_DELAY_MS   = 50;
constexpr int16_t  MOTOR_DEADZONE_PERCENT      = 2;

// === RMT / DMA ===
constexpr size_t   RMT_RX_MEM_BLOCK_SYMBOLS = 32;
constexpr uint32_t RMT_RX_MIN_NS            = 1000;      // 1 мкс
constexpr uint32_t RMT_RX_MAX_NS            = 3000000;   // 3 мс — конец импульса

} // namespace Config