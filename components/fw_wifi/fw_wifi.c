#include <esp_log.h>
#include <esp_wifi.h>

#include "esp_event.h"
#include "esp_event_base.h"
#include "esp_netif_types.h"
#include "esp_wifi_types_generic.h"
#include "freertos/event_groups.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "portmacro.h"

#define LOG_TAG "WIFI"

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT BIT1

static EventGroupHandle_t wifi_event_group;

static int s_retry_num = 0;

static void fw_wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);

void FW_wifi_start()
{
    wifi_event_group = xEventGroupCreate();

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    esp_wifi_init(&cfg);

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &fw_wifi_event_handler, NULL, &instance_any_id);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &fw_wifi_event_handler, NULL, &instance_got_ip);

    wifi_config_t wifi_config = {.sta = {
                                     .ssid = "i01011001",
                                     .password = "01011001",
                                 }};
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();

    EventBits_t bits =
        xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    if (bits)
    {
        if (WIFI_CONNECTED_BIT)
        {
            ESP_LOGI(LOG_TAG, "wifi started");
        }
        else if (WIFI_FAIL_BIT)
        {
            ESP_LOGE(LOG_TAG, "wifi conntection failed");
        }
        else
        {
            ESP_LOGE(LOG_TAG, "unexpected event");
        }
    }
}

static void fw_wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base, int32_t event_id,
                                  void* event_data)
{
    if (event_base == WIFI_EVENT)
    {
        switch (event_id)
        {
        case WIFI_EVENT_STA_START:
            ESP_LOGI(LOG_TAG, "WIFI_EVENT_STA_START");
            esp_wifi_connect();
            break;
        case WIFI_EVENT_STA_CONNECTED:
            ESP_LOGI(LOG_TAG, "WIFI_EVENT_CONNECTED_START");
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            if (s_retry_num < 5)
            {
                ESP_LOGI(LOG_TAG, "WIFI_EVENT_STA_DISCONNECTED");
                esp_wifi_connect();
                s_retry_num++;
            }
            else
            {
                xEventGroupSetBits(wifi_event_group, WIFI_FAIL_BIT);
            }
            break;
        default:
            ESP_LOGI(LOG_TAG, "WIFI EVENT HAS OCCURED");
        }
    }
    else if (event_base == IP_EVENT)
    {
        switch (event_id)
        {
        case IP_EVENT_STA_GOT_IP:
            ESP_LOGI(LOG_TAG, "IP_EVENT_STA_GOT_IP");
            ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
            ESP_LOGI(LOG_TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
            s_retry_num = 0;
            xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
            break;
        default:
            ESP_LOGI(LOG_TAG, "WIFI EVENT HAS OCCURED");
            break;
        }
    }
}
