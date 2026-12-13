#pragma once
#include "MotorChannel.hpp"
#include "RcInput.hpp"

class RoverSystem {
public:
    RoverSystem();
    void begin();
    // Задача для Ядра 0 (Обработка входов)
    static void taskInput(void* arg);
    // Задача для Ядра 1 (Запись выходов)
    static void taskOutput(void* arg);

private:
    RcInput rcIn;
    MotorChannel motors[4];
    
    // Маппинг: [0]=RightFront, [1]=RightRear, [2]=LeftRear, [3]=LeftFront
    // Входы: S1->RightFront, S2->RightRear, S3->LeftRear, S4->LeftFront
    
    // Последние временные метки для failsafe
    uint32_t lastValidPulseMs[4];
    
    void processChannel(uint8_t ch, uint16_t pulse_us);
    void checkFailsafe();
};