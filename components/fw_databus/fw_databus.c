#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "portmacro.h"
#include <esp_log.h>

#include "fw_databus.h"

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

    xTaskCreate(fw_databus_task, "DataBus Task", 4096, NULL, 5, NULL);
}

void FW_databus_register(FW_databus_endpoint_t endpoint, databus_callback_t callback)
{
    if (endpoint < FW_DATABUS_ENDPOINT_MAX && endpoint > 0)
    {
        ESP_LOGE(FW_LOG_TAG, "Endpoint is not registered");
        return;
    }

    databus_handler[endpoint].callback = callback;

    ESP_LOGI(FW_LOG_TAG, "Registered callback to endpoint: %s", FW_databus_endpoint_to_name(endpoint));
}

void FW_databus_send(FW_databus_packet_t* packet)
{
    if(!packet)
    {
        ESP_LOGE(FW_LOG_TAG, "databus packet is NULL");
        return;
    }
    
    xQueueSend(databus_queue_handle, packet, portMAX_DELAY);
}

char* FW_databus_endpoint_to_name(FW_databus_endpoint_t endpoint)
{
    if (endpoint < FW_DATABUS_ENDPOINT_MAX && endpoint > 0)
    {
        ESP_LOGE(FW_LOG_TAG, "Endpoint is not registered");
        return NULL;
    }

    switch (endpoint)
    {
    case FW_DATABUS_ENDPOINT_WIFI:
        return "FW_DATABUS_ENDPOINT_WIFI";
    case FW_DATABUS_ENDPOINT_SERVER:
        return "FW_DATABUS_ENDPOINT_SERVER";
    case FW_DATABUS_ENDPOINT_MOTOR_DRIVER:
        return "FW_DATABUS_ENDPOINT_MOTOR_DRIVER";
    case FW_DATABUS_ENDPOINT_MAX:
        return "FW_DATABUS_ENDPOINT_MAX";
    }

    return NULL;
}

static void fw_databus_task(void* pvParameters)
{
    FW_databus_packet_t packet = {};
    while (1)
    {
        if (xQueueReceive(databus_queue_handle, &packet, portMAX_DELAY))
        {
            ESP_LOGI(FW_LOG_TAG, "Databus send from %s to %s", packet.source, packet.destination);
            databus_handler[packet.destination].callback(&packet);
        }
    }
}
