#include <esp_log.h>
#include <lwip/inet.h>
#include <lwip/netdb.h>
#include <lwip/sockets.h>
#include <lwip/sys.h>

#include <fw_log.h>

#define FW_LOG_TAG "FW_UDP"
#define PORT 8888

static void fw_udp_server_task(void* pvParameters);

void FW_udp_start()
{
    xTaskCreate(fw_udp_server_task, "udp server task", 4096, NULL, 5, NULL);
}

static void fw_udp_server_task(void* pvParameters)
{
    char rx_buffer[128] = {0};
    char addr_str[128] = {0};
    int addr_family = AF_INET;
    int ip_protocol = 0;
    struct sockaddr_in6 dest_addr;

    while (1)
    {
        ESP_LOGI(FW_LOG_TAG, "Starting UDP");
        if (addr_family == AF_INET)
        {
            struct sockaddr_in* dest_addr_ip4 = (struct sockaddr_in*) &dest_addr;
            dest_addr_ip4->sin_addr.s_addr = htonl(INADDR_ANY);
            dest_addr_ip4->sin_family = AF_INET;
            dest_addr_ip4->sin_port = htons(PORT);
            ip_protocol = IPPROTO_IP;
        }
        else
        {
            ESP_LOGE(FW_LOG_TAG, "Family Address not supported");
        }

        int sock = socket(addr_family, SOCK_DGRAM, ip_protocol);
        if (sock < 0)
        {
            ESP_LOGE(FW_LOG_TAG, "Unable to create socket: %s", errno);
            break;
        }
        FW_LOGV(FW_LOG_TAG, "Socket Created");
        vTaskDelay(100000);
    }
}
