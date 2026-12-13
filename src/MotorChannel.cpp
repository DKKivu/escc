#include "MotorChannel.h"
#include "Config.h"
#include <Arduino.h>

MotorChannel::MotorChannel(uint8_t index, int spdPin, int dirPin, int brkPin,
                           bool invertDir, bool invertBrk)
    : idx(index), pinSpd(spdPin), pinDir(dirPin), pinBrk(brkPin),
      invertDir(invertDir), invertBrk(invertBrk),
      state(MotorState::STOPPED),
      targetSpeed(0), currentSpeed(0),
      lastDirectionChangeMs(0), lastDirection(true) {}

void MotorChannel::init() {
    ledcAttach(pinSpd, Config::PWM_FREQ_HZ, Config::PWM_RES_BITS);
    ledcWrite(pinSpd, 0);

    pinMode(pinDir, OUTPUT);
    pinMode(pinBrk, OUTPUT);

    // Безопасное состояние: тормоз включён, направление по умолчанию
    digitalWrite(pinBrk, invertBrk ? LOW : HIGH);
    digitalWrite(pinDir, invertDir ? HIGH : LOW);
}

void MotorChannel::updateTarget(int16_t speedPercent) {
    uint32_t now = millis();
    int16_t absSpeed = abs(speedPercent);

    // Мёртвая зона
    if (absSpeed < Config::MOTOR_DEADZONE_PERCENT) {
        targetSpeed = 0;
        state = MotorState::STOPPED;
        return;
    }

    bool desiredDir = (speedPercent >= 0);

    // Защита от мгновенного реверса
    if (desiredDir != lastDirection && abs(currentSpeed) > 5) {
        if (now - lastDirectionChangeMs < Config::DIRECTION_CHANGE_DELAY_MS) {
            state = MotorState::BRAKING;
            targetSpeed = 0;
            return;
        }
        lastDirectionChangeMs = now;
        lastDirection = desiredDir;
    }
    if (desiredDir != lastDirection) {
        lastDirectionChangeMs = now;
        lastDirection = desiredDir;
    }

    targetSpeed = desiredDir ? absSpeed : -absSpeed;
    state = desiredDir ? MotorState::FORWARD : MotorState::REVERSE;
}

void MotorChannel::applyOutputs() {
    if (state == MotorState::BRAKING ||
        state == MotorState::STOPPED ||
        abs(targetSpeed) < Config::MOTOR_DEADZONE_PERCENT) {
        setSpeedPwm(0);
        setBrake(true);
        currentSpeed = 0;
        return;
    }

    setBrake(false);
    setDirection(targetSpeed > 0);

    uint16_t duty = (abs(targetSpeed) * 1023) / 100;
    if (duty > 1023) duty = 1023;
    setSpeedPwm(duty);
    currentSpeed = targetSpeed;
}

void MotorChannel::setBrake(bool active) {
    bool level = active;
    if (invertBrk) level = !level;
    digitalWrite(pinBrk, level ? HIGH : LOW);
}

void MotorChannel::setDirection(bool forward) {
    bool level = forward;
    if (invertDir) level = !level;
    digitalWrite(pinDir, level ? HIGH : LOW);
}

void MotorChannel::setSpeedPwm(uint16_t duty) {
    ledcWrite(pinSpd, duty);
}