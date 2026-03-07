#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "fw_databus.h"
#include "sdkconfig.h"
#include <stdio.h>
#include "fw_log.h"

#define ECHO_TEST_TXD_0 4
#define ECHO_TEST_RXD_0 5

#define ECHO_TEST_RTS (UART_PIN_NO_CHANGE)
#define ECHO_TEST_CTS (UART_PIN_NO_CHANGE)

#define ECHO_UART_PORT_NUM_0 1
#define ECHO_UART_PORT_NUM_1 2
#define ECHO_UART_BAUD_RATE (9600)
#define ECHO_TASK_STACK_SIZE (2048)

static const char* TAG = "UART TEST";

#define BUF_SIZE (1024)

static void echo_task_0(void* arg)
{
    /* Configure parameters of an UART driver,
     * communication pins and install the driver */
    uart_config_t uart_config = {
        .baud_rate = ECHO_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    int intr_alloc_flags = 0;

#if CONFIG_UART_ISR_IN_IRAM
    intr_alloc_flags = ESP_INTR_FLAG_IRAM;
#endif

    ESP_ERROR_CHECK(uart_driver_install(ECHO_UART_PORT_NUM_0, BUF_SIZE * 2, 0, 0, NULL, intr_alloc_flags));
    ESP_ERROR_CHECK(uart_param_config(ECHO_UART_PORT_NUM_0, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(ECHO_UART_PORT_NUM_0, ECHO_TEST_TXD_0, ECHO_TEST_RXD_0, ECHO_TEST_RTS, ECHO_TEST_CTS));

    // Configure a temporary buffer for the incoming data
    uint8_t* data = (uint8_t*) malloc(BUF_SIZE);

    while (1)
    {
        // Read data from the UART
        int len = uart_read_bytes(ECHO_UART_PORT_NUM_0, data, (BUF_SIZE - 1), 20 / portTICK_PERIOD_MS);
        // Write data back to the UART
        // uart_write_bytes(ECHO_UART_PORT_NUM_0, (const char*) data, len);
        if (len)
        {
            data[len] = '\0';
            esp_rom_printf("%s", (char*) data);
        }
    }
}

void uart_callback(FW_databus_packet_t packet)
{
    uart_write_bytes(ECHO_UART_PORT_NUM_0, (const char*) packet.data, packet.length);
}

void uart_init(void)
{
    FW_databus_register(FW_DATABUS_ENDPOINT_UART, uart_callback);
    xTaskCreate(echo_task_0, "uart_echo_task 0", ECHO_TASK_STACK_SIZE, NULL, 10, NULL);
}
