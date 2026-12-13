#pragma once
#include "MotorChannel.h"
#include "RcInput.h"
#include "Config.h"

class RoverSystem {
public:
    RoverSystem();
    void begin();

    static void taskInput(void* arg);
    static void taskOutput(void* arg);

private:
    RcInput rcIn;
    MotorChannel motors[4] = {
        MotorChannel(0, Config::PIN_SPD[0], Config::PIN_DIR[0], Config::PIN_BRK[0],
                     Config::INVERT_DIR[0], Config::INVERT_BRK[0]),
        MotorChannel(1, Config::PIN_SPD[1], Config::PIN_DIR[1], Config::PIN_BRK[1],
                     Config::INVERT_DIR[1], Config::INVERT_BRK[1]),
        MotorChannel(2, Config::PIN_SPD[2], Config::PIN_DIR[2], Config::PIN_BRK[2],
                     Config::INVERT_DIR[2], Config::INVERT_BRK[2]),
        MotorChannel(3, Config::PIN_SPD[3], Config::PIN_DIR[3], Config::PIN_BRK[3],
                     Config::INVERT_DIR[3], Config::INVERT_BRK[3])
    };

    uint32_t lastValidPulseMs[4] = {0};

    void processChannel(uint8_t ch, uint16_t pulse_us);
    void checkFailsafe();
};