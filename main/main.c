#include <stdio.h>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <esp_event.h>
#include <esp_netif.h>
#include <nvs_flash.h>

#include "fw_motor_driver.h"
#include "fw_wifi.h"
#include "fw_websocket.h"

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    FW_motor_driver_init();
    FW_wifi_start();
    FW_server_init();
    printf("hello world\n");
}
