#include "RoverSystem.h"
#include "Config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_bt.h>

RoverSystem::RoverSystem() {}

void RoverSystem::begin() {
    // Полное отключение радио
    WiFi.mode(WIFI_OFF);
    btStop();

    if (!rcIn.init()) {
        Serial.println("[RoverSystem] RcInput init FAILED");
    }
    for (auto& m : motors) m.init();

    xTaskCreatePinnedToCore(taskInput,  "InputTask",  4096, this, 2, nullptr, 0);
    xTaskCreatePinnedToCore(taskOutput, "OutputTask", 4096, this, 1, nullptr, 1);
}

void RoverSystem::taskInput(void* arg) {
    RoverSystem* sys = static_cast<RoverSystem*>(arg);
    RcEvent ev;
    uint32_t lastFailsafeCheck = 0;
    while (true) {
        if (sys->rcIn.getEvent(ev, pdMS_TO_TICKS(10))) {
            sys->processChannel(ev.channel, ev.pulse_us);
            sys->lastValidPulseMs[ev.channel] = millis();
        }
        uint32_t now = millis();
        if (now - lastFailsafeCheck >= 20) {
            sys->checkFailsafe();
            lastFailsafeCheck = now;
        }
    }
}

void RoverSystem::processChannel(uint8_t ch, uint16_t pulse_us) {
    if (pulse_us < Config::RC_MIN_US || pulse_us > Config::RC_MAX_US) return;

    int16_t speedPercent = 0;

    if (pulse_us > (Config::RC_NEUTRAL_US + Config::RC_DEADZONE_US)) {
        speedPercent = map(pulse_us,
                           Config::RC_NEUTRAL_US + Config::RC_DEADZONE_US,
                           Config::RC_MAX_US, 0, 100);
    } else if (pulse_us < (Config::RC_NEUTRAL_US - Config::RC_DEADZONE_US)) {
        speedPercent = map(pulse_us,
                           Config::RC_NEUTRAL_US - Config::RC_DEADZONE_US,
                           Config::RC_MIN_US, 0, -100);
    }

    speedPercent = constrain(speedPercent, -100, 100);
    motors[ch].updateTarget(speedPercent);
}

void RoverSystem::checkFailsafe() {
    uint32_t now = millis();
    for (int i = 0; i < 4; ++i) {
        if (now - lastValidPulseMs[i] > Config::FAILSAFE_TIMEOUT_MS) {
            motors[i].updateTarget(0);
        }
    }
}

void RoverSystem::taskOutput(void* arg) {
    RoverSystem* sys = static_cast<RoverSystem*>(arg);
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10));
        for (auto& m : sys->motors) {
            m.applyOutputs();
        }
    }
}