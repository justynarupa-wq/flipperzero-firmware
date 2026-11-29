/* Initial wired expansion transport probe. No BLE or RPC access is enabled. */
#include "bridge_board.h"
#include "expansion_protocol.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "h743_bridge";
static int64_t deadline;
static size_t read_bytes(uint8_t *dst, size_t count, void *ctx) {
    (void)ctx;
    int64_t remaining = deadline - esp_timer_get_time();
    if (remaining <= 0) return 0;
    TickType_t ticks = pdMS_TO_TICKS((remaining + 999) / 1000);
    int n = uart_read_bytes(BRIDGE_UART_PORT, dst, count, ticks ? ticks : 1);
    return n > 0 ? (size_t)n : 0;
}
static size_t write_bytes(const uint8_t *src, size_t count, void *ctx) {
    (void)ctx;
    int n = uart_write_bytes(BRIDGE_UART_PORT, src, count);
    return n > 0 ? (size_t)n : 0;
}
static bool receive_frame(ExpansionFrame *frame) {
    deadline = esp_timer_get_time() + EXPANSION_PROTOCOL_TIMEOUT_MS * 1000LL;
    return expansion_protocol_decode(frame, read_bytes, NULL) == ExpansionProtocolStatusOk;
}
static bool send_frame(const ExpansionFrame *frame) {
    return expansion_protocol_encode(frame, write_bytes, NULL) == ExpansionProtocolStatusOk &&
        uart_wait_tx_done(BRIDGE_UART_PORT, pdMS_TO_TICKS(100)) == ESP_OK;
}
void app_main(void) {
    const uart_config_t cfg = {
        .baud_rate = BRIDGE_UART_INITIAL_BAUD, .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(BRIDGE_UART_PORT, 1024, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(BRIDGE_UART_PORT, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(BRIDGE_UART_PORT, BRIDGE_UART_TX_GPIO,
        BRIDGE_UART_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    for (;;) {
        ExpansionFrame frame = {0};
        ESP_ERROR_CHECK(uart_set_baudrate(BRIDGE_UART_PORT, BRIDGE_UART_INITIAL_BAUD));
        ESP_ERROR_CHECK(uart_flush_input(BRIDGE_UART_PORT));
        ESP_LOGI(TAG, "Waiting for host heartbeat at 9600");
        while (true) {
            if (receive_frame(&frame) && frame.header.type == ExpansionFrameTypeHeartbeat) break;
            vTaskDelay(1);
        }
        const ExpansionFrame baud = {.header.type = ExpansionFrameTypeBaudRate,
            .content.baud_rate.baud = BRIDGE_UART_BAUD};
        if (!send_frame(&baud) || !receive_frame(&frame) ||
            frame.header.type != ExpansionFrameTypeStatus ||
            frame.content.status.error != ExpansionFrameErrorNone) continue;
        ESP_ERROR_CHECK(uart_set_baudrate(BRIDGE_UART_PORT, BRIDGE_UART_BAUD));
        vTaskDelay(pdMS_TO_TICKS(EXPANSION_PROTOCOL_BAUD_CHANGE_DT_MS) + 1);
        const ExpansionFrame heartbeat = {.header.type = ExpansionFrameTypeHeartbeat};
        ESP_LOGI(TAG, "Negotiated baud; heartbeat-only probe");
        while (send_frame(&heartbeat) && receive_frame(&frame) &&
               frame.header.type == ExpansionFrameTypeHeartbeat) {
            vTaskDelay(pdMS_TO_TICKS(80) + 1);
        }
        ESP_LOGW(TAG, "Link lost; restart host expansion worker if necessary");
    }
}
