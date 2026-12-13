#include "RoverSystem.hpp"
#include "Config.hpp"
#include <Arduino.h>
#include <esp_log.h>

RoverSystem::RoverSystem() 
    : motors{
        MotorChannel(0, Config::PIN_SPD[0], Config::PIN_DIR[0], Config::PIN_BRK[0]),
        MotorChannel(1, Config::PIN_SPD[1], Config::PIN_DIR[1], Config::PIN_BRK[1]),
        MotorChannel(2, Config::PIN_SPD[2], Config::PIN_DIR[2], Config::PIN_BRK[2]),
        MotorChannel(3, Config::PIN_SPD[3], Config::PIN_DIR[3], Config::PIN_BRK[3])
    } {
    for(int i=0; i<4; i++) lastValidPulseMs[i] = 0;
}

void RoverSystem::begin() {
    // Отключение WiFi/BT
    // В Arduino ESP32: WiFi.mode(WIFI_OFF); btStop(); (требует #include)
    
    rcIn.init();
    for(auto& m : motors) m.init();
    
    // Запуск задач
    xTaskCreatePinnedToCore(taskInput, "InputTask", 4096, this, 2, nullptr, 0);
    xTaskCreatePinnedToCore(taskOutput, "OutputTask", 4096, this, 1, nullptr, 1);
}

// ЯДРО 0: Обработка прерываний RMT и логика
void RoverSystem::taskInput(void* arg) {
    RoverSystem* sys = static_cast<RoverSystem*>(arg);
    RcEvent ev;
    
    while (true) {
        // Ждем событие от RMT с таймаутом 10мс
        if (sys->rcIn.getEvent(ev, pdMS_TO_TICKS(10))) {
            sys->processChannel(ev.channel, ev.pulse_us);
            sys->lastValidPulseMs[ev.channel] = millis();
        }
        sys->checkFailsafe();
    }
}

void RoverSystem::processChannel(uint8_t ch, uint16_t pulse_us) {
    // Валидация сигнала (failsafe и помехи)
    if (pulse_us < Config::RC_MIN_US || pulse_us > Config::RC_MAX_US) return;
    
    // Преобразование в проценты (-100..100)
    int16_t speedPercent = 0;
    if (pulse_us > (Config::RC_NEUTRAL_US + Config::RC_DEADZONE_US)) {
        // Вперед
        speedPercent = map(pulse_us, Config::RC_NEUTRAL_US + Config::RC_DEADZONE_US, Config::RC_MAX_US, 0, 100);
    } else if (pulse_us < (Config::RC_NEUTRAL_US - Config::RC_DEADZONE_US)) {
        // Назад
        speedPercent = map(pulse_us, Config::RC_NEUTRAL_US - Config::RC_DEADZONE_US, Config::RC_MIN_US, 0, -100);
    }
    
    // Ограничение
    speedPercent = constrain(speedPercent, -100, 100);
    
    // Обновляем целевое состояние мотора
    motors[ch].updateTarget(speedPercent);
}

void RoverSystem::checkFailsafe() {
    uint32_t now = millis();
    for (int i=0; i<4; i++) {
        if (now - lastValidPulseMs[i] > Config::FAILSAFE_TIMEOUT_MS) {
            // Потеря сигнала -> Принудительный тормоз
            motors[i].updateTarget(0); // Это переведет в состояние STOPPED/BRAKING
            motors[i].applyOutputs();  // Немедленно применяем тормоз
        }
    }
}

// ЯДРО 1: Детерминированная запись выходов
void RoverSystem::taskOutput(void* arg) {
    RoverSystem* sys = static_cast<RoverSystem*>(arg);
    
    while (true) {
        // Жесткий период обновления 10мс (100 Гц)
        vTaskDelay(pdMS_TO_TICKS(10));
        
        for (auto& m : sys->motors) {
            m.applyOutputs();
        }
    }
}