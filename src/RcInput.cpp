#include "RcInput.h"
#include "Config.h"
#include <esp_heap_caps.h>
#include <esp_log.h>

static const char* TAG = "RcInput";

RcInput::RcInput() {
    eventQueue = xQueueCreate(16, sizeof(RcEvent));

    recv_cfg.signal_range_min_ns = Config::RMT_RX_MIN_NS;
    recv_cfg.signal_range_max_ns = Config::RMT_RX_MAX_NS;
}

RcInput::~RcInput() {
    for (int i = 0; i < NUM_CH; ++i) {
        if (channels[i]) {
            rmt_disable(channels[i]);
            rmt_del_channel(channels[i]);
            channels[i] = nullptr;
        }
        if (rxBuffers[i]) {
            heap_caps_free(rxBuffers[i]);
            rxBuffers[i] = nullptr;
        }
    }
    if (eventQueue) {
        vQueueDelete(eventQueue);
        eventQueue = nullptr;
    }
}

bool RcInput::init() {
    for (int i = 0; i < NUM_CH; ++i) {
        rmt_rx_channel_config_t rx_cfg = {};
        rx_cfg.gpio_num           = static_cast<gpio_num_t>(Config::PIN_RMT_RX[i]);
        rx_cfg.clk_src            = RMT_CLK_SRC_DEFAULT;
        rx_cfg.resolution_hz      = 1000000;                   // 1 тик = 1 мкс
        rx_cfg.mem_block_symbols  = Config::RMT_RX_MEM_BLOCK_SYMBOLS;
        rx_cfg.flags.with_dma     = true;

        if (rmt_new_rx_channel(&rx_cfg, &channels[i]) != ESP_OK) {
            ESP_LOGE(TAG, "rmt_new_rx_channel failed for ch %d", i);
            return false;
        }

        rmt_rx_event_callbacks_t cbs = {};
        cbs.on_recv_done = &RcInput::onRecvDone;
        if (rmt_rx_register_event_callbacks(channels[i], &cbs, this) != ESP_OK) {
            ESP_LOGE(TAG, "register callbacks failed for ch %d", i);
            return false;
        }

        rxBuffers[i] = static_cast<rmt_symbol_word_t*>(
            heap_caps_malloc(RX_BUFFER_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
        if (!rxBuffers[i]) {
            ESP_LOGE(TAG, "buffer alloc failed for ch %d", i);
            return false;
        }

        if (rmt_enable(channels[i]) != ESP_OK) {
            ESP_LOGE(TAG, "rmt_enable failed for ch %d", i);
            return false;
        }

        if (rmt_receive(channels[i], rxBuffers[i], RX_BUFFER_BYTES, &recv_cfg) != ESP_OK) {
            ESP_LOGE(TAG, "rmt_receive failed for ch %d", i);
            return false;
        }
    }
    ESP_LOGI(TAG, "RcInput initialized (DMA, %d channels)", NUM_CH);
    return true;
}

bool IRAM_ATTR RcInput::onRecvDone(rmt_channel_handle_t channel,
                                   const rmt_rx_done_event_data_t* edata,
                                   void* user_data) {
    RcInput* self = static_cast<RcInput*>(user_data);
    if (!edata || edata->num_symbols == 0) return false;

    for (int i = 0; i < NUM_CH; ++i) {
        if (self->channels[i] == channel) {
            uint32_t duration = edata->received_symbols[0].duration0;
            // Простая валидация диапазона RC-импульса
            if (duration >= 500 && duration <= 2500) {
                RcEvent ev = { static_cast<uint8_t>(i), static_cast<uint16_t>(duration) };
                BaseType_t woken = pdFALSE;
                xQueueSendFromISR(self->eventQueue, &ev, &woken);
                if (woken == pdTRUE) {
                    portYIELD_FROM_ISR();
                }
            }
            break;
        }
    }
    return false;
}

void RcInput::rearm(int ch) {
    if (channels[ch]) {
        rmt_receive(channels[ch], rxBuffers[ch], RX_BUFFER_BYTES, &recv_cfg);
    }
}

bool RcInput::getEvent(RcEvent& ev, TickType_t wait) {
    if (xQueueReceive(eventQueue, &ev, wait) == pdTRUE) {
        rearm(ev.channel);
        return true;
    }
    return false;
}