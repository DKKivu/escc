#pragma once
#include <cstdint>

enum class MotorState {
    STOPPED,
    FORWARD,
    REVERSE,
    BRAKING
};

class MotorChannel {
public:
    MotorChannel(uint8_t index, int spdPin, int dirPin, int brkPin,
                 bool invertDir, bool invertBrk);

    void init();
    void updateTarget(int16_t speedPercent);
    void applyOutputs();

    MotorState getState() const { return state; }
    int16_t    getCurrentSpeed() const { return currentSpeed; }

private:
    uint8_t idx;
    int pinSpd, pinDir, pinBrk;
    bool invertDir, invertBrk;

    MotorState state;
    int16_t targetSpeed;
    int16_t currentSpeed;
    uint32_t lastDirectionChangeMs;
    bool lastDirection;

    void setBrake(bool active);
    void setDirection(bool forward);
    void setSpeedPwm(uint16_t duty);   // 10-бит ШИМ (0..1023)
};