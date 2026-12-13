#pragma once
#include <cstdint>

// Конечный автомат канала
enum class MotorState {
    STOPPED,
    FORWARD,
    REVERSE,
    BRAKING
};

class MotorChannel {
public:
    MotorChannel(uint8_t index, int spdPin, int dirPin, int brkPin);
    
    void init();
    // Обновление целевой скорости (-100..100) из RC
    void updateTarget(int16_t speedPercent);
    // Вызывается из задачи ядра 1 для физической записи в железо
    void applyOutputs();
    
    // Геттеры для отладки
    MotorState getState() const { return state; }
    int16_t getCurrentSpeed() const { return currentSpeed; }

private:
    uint8_t idx;
    int pinSpd, pinDir, pinBrk;
    
    MotorState state;
    int16_t targetSpeed;  // -100..100
    int16_t currentSpeed; // Плавно или сразу?
    
    uint32_t lastDirectionChangeMs;
    bool lastDirection; // true = вперед, false = назад
    
    void setBrake(bool active);
    void setDirection(bool forward);
    void setSpeedPwm(uint8_t duty); // 0-255 (10-bit -> 0-1023)
};