#pragma once
#include <driver/rmt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// Структура события для очереди
struct RcEvent {
    uint8_t channel;
    uint16_t pulse_us;
};

class RcInput {
public:
    RcInput();
    bool init();
    // Вызывается из задачи ядра 0 для чтения очереди
    bool getEvent(RcEvent& ev, TickType_t wait);
    
private:
    static constexpr int NUM_CH = 4;
    rmt_channel_t channels[NUM_CH];
    QueueHandle_t eventQueue;
    
    // Статический обработчик для ISR (минимальный)
    static void IRAM_ATTR rmt_isr_handler(void* arg);
};