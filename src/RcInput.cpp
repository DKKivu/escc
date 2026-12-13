#include "RcInput.hpp"
#include "Config.hpp"
#include <esp_log.h>

static const char* TAG = "RcInput";

// Очередь должна быть создана до инициализации RMT
RcInput::RcInput() {
    eventQueue = xQueueCreate(16, sizeof(RcEvent));
}

bool RcInput::init() {
    // Настройка 4 каналов RMT на приём
    for (int i = 0; i < NUM_CH; ++i) {
        channels[i] = (rmt_channel_t)(i); // RMT0-3
        
        rmt_config_t config = RMT_DEFAULT_CONFIG_RX(Config::PIN_RMT_RX[i], channels[i]);
        config.clk_div = 80; // 80 МГц / 80 = 1 МГц (1 тик = 1 мкс)
        config.mem_block_num = 1; // Достаточно для одного импульса
        
        if (rmt_config(&config) != ESP_OK) {
            ESP_LOGE(TAG, "RMT Config failed for ch %d", i);
            return false;
        }
        
        // Регистрация ISR (IRAM)
        rmt_isr_register(rmt_isr_handler, (void*)this, ESP_INTR_FLAG_IRAM, nullptr);
        
        // Включаем приём, ожидаем idle уровень > 2мс (для RC PWM)
        rmt_set_idle_thres(channels[i], 20000); // 20ms в тиках (1us tick)
        rmt_rx_start(channels[i], true);
    }
    return true;
}

// ISR: Только чтение данных и отправка в очередь. Без логов и тяжелых вызовов!
void IRAM_ATTR RcInput::rmt_isr_handler(void* arg) {
    RcInput* self = static_cast<RcInput*>(arg);
    for (int i = 0; i < NUM_CH; ++i) {
        uint32_t status = 0;
        rmt_get_status(self->channels[i], &status);
        
        if (status & RMT_RX_END_INT_ST) {
            // Получаем данные
            RingbufHandle_t rb = nullptr;
            rmt_get_ringbuf_handle(self->channels[i], &rb);
            size_t rx_size = 0;
            
            // Читаем из ringbuffer (DMA/APB режим)
            rmt_item32_t* items = (rmt_item32_t*)xRingbufferReceive(rb, &rx_size, 0);
            if (items && rx_size > 0) {
                // Первый элемент содержит длительность высокого уровня (наш импульс)
                // В RC PWM обычно high pulse -> low period
                uint32_t duration = items[0].duration0; 
                
                RcEvent ev = { (uint8_t)i, (uint16_t)duration };
                BaseType_t xHigherPriorityTaskWoken = pdFALSE;
                xQueueSendFromISR(self->eventQueue, &ev, &xHigherPriorityTaskWoken);
                
                vRingbufferReturnItem(rb, (void*)items);
                if (xHigherPriorityTaskWoken) portYIELD_FROM_ISR();
            }
            // Перезапуск приёма
            rmt_rx_start(self->channels[i], true);
            rmt_clear_intr(self->channels[i], RMT_RX_END_INT_ST);
        }
    }
}

bool RcInput::getEvent(RcEvent& ev, TickType_t wait) {
    return xQueueReceive(eventQueue, &ev, wait) == pdTRUE;
}