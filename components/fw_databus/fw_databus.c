#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "portmacro.h"
#include <esp_log.h>

#include "fw_databus.h"
#include "fw_log.h"
#include "unistd.h"

#define FW_LOG_TAG "FW_DATABUS"

static void fw_databus_task(void* pvParameters);

static QueueHandle_t databus_queue_handle;

struct
{
    databus_callback_t callback;
} databus_handler[FW_DATABUS_ENDPOINT_MAX];

void FW_databus_init()
{
    databus_queue_handle = xQueueCreate(20, sizeof(FW_databus_packet_t));

    if (!databus_queue_handle)
    {
        ESP_LOGE(FW_LOG_TAG, "Databus queue handle is NULL");
        return;
    }

    xTaskCreate(fw_databus_task, "DataBus Task", 4096, NULL, 6, NULL);
}

void FW_databus_register(FW_databus_endpoint_t endpoint, databus_callback_t callback)
{
    if (endpoint >= FW_DATABUS_ENDPOINT_MAX || endpoint < 0)
    {
        ESP_LOGE(FW_LOG_TAG, "Endpoint is not registered");
        return;
    }

    databus_handler[endpoint].callback = callback;

    ESP_LOGI(FW_LOG_TAG, "Registered callback to endpoint: %s", FW_databus_endpoint_to_name(endpoint));
}

void FW_databus_send(FW_databus_packet_t* packet)
{
    if (!packet || !packet->data)
    {
        FW_LOGI(FW_LOG_TAG, "packet || data is empty");
        return;
    }

    FW_databus_packet_t* dup_packet = malloc(sizeof(*dup_packet));
    if (!dup_packet)
    {
        FW_LOGE(FW_LOG_TAG, "malloc failed");
        return;
    }

    memcpy(dup_packet, packet, sizeof(*packet));

    xQueueSend(databus_queue_handle, &dup_packet, portMAX_DELAY);
}

char* FW_databus_endpoint_to_name(FW_databus_endpoint_t endpoint)
{
    switch (endpoint)
    {
    case FW_DATABUS_ENDPOINT_WIFI:
        return "FW_DATABUS_ENDPOINT_WIFI";
    case FW_DATABUS_ENDPOINT_SERVER:
        return "FW_DATABUS_ENDPOINT_SERVER";
    case FW_DATABUS_ENDPOINT_MOTOR_DRIVER:
        return "FW_DATABUS_ENDPOINT_MOTOR_DRIVER";
    default:
        return "UNDEFINED";
    }
}

static void fw_databus_task(void* pvParameters)
{
    FW_databus_packet_t* packet = {};
    while (1)
    {
        if (xQueueReceive(databus_queue_handle, &packet, portMAX_DELAY) == pdTRUE)
        {
            FW_LOGI(FW_LOG_TAG, "Databus send from %s to %s", FW_databus_endpoint_to_name(packet->source),
                    FW_databus_endpoint_to_name(packet->destination));
            if (databus_handler[packet->destination].callback != NULL)
            {
                databus_handler[packet->destination].callback(packet);
            }
            else
            {
                free(packet->data);
                free(packet);
                FW_LOGE(FW_LOG_TAG, "callback is not registered");
            }
        }
    }
}
