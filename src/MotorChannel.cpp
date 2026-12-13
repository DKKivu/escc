#include "MotorChannel.hpp"
#include "Config.hpp"
#include <Arduino.h>
#include <driver/ledc.h>

MotorChannel::MotorChannel(uint8_t index, int spdPin, int dirPin, int brkPin)
    : idx(index), pinSpd(spdPin), pinDir(dirPin), pinBrk(brkPin),
      state(MotorState::STOPPED), targetSpeed(0), currentSpeed(0),
      lastDirectionChangeMs(0), lastDirection(true) {}

void MotorChannel::init() {
    // Настройка LEDC (SPD)
    ledcAttach(pinSpd, Config::PWM_FREQ_HZ, Config::PWM_RES_BITS);
    ledcWrite(pinSpd, 0);
    
    // Настройка DIR и BRK
    pinMode(pinDir, OUTPUT);
    pinMode(pinBrk, OUTPUT);
    
    // Инициализация в безопасное состояние: Тормоз включен, ход запрещен
    digitalWrite(pinBrk, HIGH); // Предполагаем активный HIGH для тормоза
    digitalWrite(pinDir, LOW);
}

void MotorChannel::updateTarget(int16_t speedPercent) {
    // Логика взаимоисключения и защиты от реверса на лету
    uint32_t now = millis();
    
    // Определяем желаемое направление (игнорируем мертвую зону)
    bool desiredDir = (speedPercent >= 0);
    int16_t absSpeed = abs(speedPercent);
    
    if (absSpeed < 2) { // В пределах мертвой зоны -> стоп
        targetSpeed = 0;
        state = MotorState::STOPPED;
        return;
    }
    
    // Если направление меняется и мы еще движемся -> принудительный тормоз
    if (desiredDir != lastDirection && abs(currentSpeed) > 5) {
        if (now - lastDirectionChangeMs < Config::DIRECTION_CHANGE_DELAY_MS) {
            // Еще не прошла пауза, держим тормоз
            state = MotorState::BRAKING;
            targetSpeed = 0;
            return;
        }
        // Начинаем реверс
        lastDirectionChangeMs = now;
        lastDirection = desiredDir;
    }
    
    // Если только что переключили направление, сбрасываем таймер
    if (desiredDir != lastDirection) {
        lastDirectionChangeMs = now;
        lastDirection = desiredDir;
    }
    
    targetSpeed = desiredDir ? absSpeed : -absSpeed;
    state = desiredDir ? MotorState::FORWARD : MotorState::REVERSE;
}

void MotorChannel::applyOutputs() {
    // Эта функция вызывается на ядре 1 (детерминированно)
    // Взаимоисключение: либо тормоз, либо ход
    
    if (state == MotorState::BRAKING || state == MotorState::STOPPED || abs(targetSpeed) < 2) {
        // ТОРМОЗ: SPD = 0, BRK = HIGH
        setSpeedPwm(0);
        setBrake(true);
        currentSpeed = 0;
        return;
    }
    
    // ДВИЖЕНИЕ: BRK = LOW, DIR = соответствует, SPD = скорость
    setBrake(false);
    setDirection(targetSpeed > 0);
    
    // Преобразование -100..100 -> 0..1023 (10 бит)
    uint16_t duty = (abs(targetSpeed) * 1023) / 100;
    setSpeedPwm(duty > 1023 ? 1023 : duty);
    currentSpeed = targetSpeed;
}

void MotorChannel::setBrake(bool active) {
    // JYQD-YL01: EL (Brake) - аналоговый или дискретный. 
    // Для простоты используем цифровой HIGH = тормоз.
    digitalWrite(pinBrk, active ? HIGH : LOW);
}

void MotorChannel::setDirection(bool forward) {
    // JYQD: Z/F. 5V или подвешен = одно направление, GND = другое.
    // Настраиваем инверсию при необходимости через конфиг.
    digitalWrite(pinDir, forward ? HIGH : LOW);
}

void MotorChannel::setSpeedPwm(uint16_t duty) {
    ledcWrite(pinSpd, duty);
}