#pragma once
#include <driver/rmt_rx.h>
#include <driver/rmt_types.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

struct RcEvent {
    uint8_t  channel;
    uint16_t pulse_us;
};

class RcInput {
public:
    RcInput();
    ~RcInput();

    bool init();
    bool getEvent(RcEvent& ev, TickType_t wait);

private:
    static constexpr int    NUM_CH              = 4;
    static constexpr size_t RX_BUFFER_SYMBOLS   = 32;
    static constexpr size_t RX_BUFFER_BYTES     = RX_BUFFER_SYMBOLS * sizeof(rmt_symbol_word_t);

    rmt_channel_handle_t  channels[NUM_CH]  = {};
    rmt_symbol_word_t*    rxBuffers[NUM_CH] = {};
    QueueHandle_t         eventQueue        = nullptr;
    rmt_receive_config_t  recv_cfg          = {};

    static bool IRAM_ATTR onRecvDone(rmt_channel_handle_t channel,
                                     const rmt_rx_done_event_data_t* edata,
                                     void* user_data);

    void rearm(int ch);
};