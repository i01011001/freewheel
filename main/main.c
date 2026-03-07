#include <stdio.h>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <esp_event.h>
#include <esp_netif.h>
#include <nvs_flash.h>

#include "fw_databus.h"
#include "fw_motor_driver.h"
#include "fw_wifi.h"
#include "fw_server.h"
#include "fw_udp.h"
#include "uart.h"

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    FW_databus_init();
    FW_motor_driver_init();
    FW_wifi_start();
    FW_udp_start();
    // uart_init();
    // FW_server_init();

}
