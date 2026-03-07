#include "esp_err.h"
#include "freertos/projdefs.h"
#include "lwip/sockets.h"
#include <lwip/inet.h>
#include <lwip/netdb.h>
#include <lwip/sockets.h>
#include <lwip/sys.h>

#include <fw_databus.h>
#include <fw_log.h>

#define FW_LOG_TAG "FW_UDP"
#define PORT 9999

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
        FW_LOGI(FW_LOG_TAG, "Starting UDP");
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
            FW_LOGE(FW_LOG_TAG, "Family Address not supported");
        }

        int sock = socket(addr_family, SOCK_DGRAM, ip_protocol);
        if (sock < 0)
        {
            FW_LOGE(FW_LOG_TAG, "Unable to create socket: %s", errno);
            break;
        }
        FW_LOGI(FW_LOG_TAG, "Socket Created");

        struct timeval timeout;
        timeout.tv_sec = 100;
        timeout.tv_usec = 00;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

        int err = bind(sock, (struct sockaddr*) &dest_addr, sizeof(dest_addr));
        if (err < 0)
        {
            FW_LOGE(FW_LOG_TAG, "Socket unable to bind: %s", esp_err_to_name(err));
        }

        FW_LOGI(FW_LOG_TAG, "Socket bound, port %d", PORT);
        struct sockaddr_storage source_addr;
        socklen_t socklen = sizeof(source_addr);

        while (1)
        {
            FW_LOGI(FW_LOG_TAG, "Waiting for data");
            int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer), 0, (struct sockaddr*) &source_addr, &socklen);
            if (len < 0)
            {
                FW_LOGE(FW_LOG_TAG, "recvfrom failed: errno %d", esp_err_to_name(errno));
                continue;
            }

            inet_ntoa_r(((struct sockaddr_in*) &source_addr)->sin_addr, addr_str, sizeof(addr_str) - 1);
            FW_LOGI(FW_LOG_TAG, "%s-> %.*s", addr_str, len, rx_buffer);

            err = sendto(sock, "ACK\n", 4, 0, (struct sockaddr*) &source_addr, sizeof(source_addr));
            if (err < 0)
            {
                FW_LOGE(FW_LOG_TAG, "Error occurred");
                continue;
            }

            char* control = strdup(rx_buffer);
            FW_databus_send((FW_databus_packet_t) {FW_DATABUS_ENDPOINT_UDP, FW_DATABUS_ENDPOINT_MOTOR_DRIVER,
                                                   FW_DATABUS_DATATYPE_STRING, control, strlen(control)});

            // FW_databus_send((FW_databus_packet_t) {FW_DATABUS_ENDPOINT_UDP, FW_DATABUS_ENDPOINT_UART,
            //                                        FW_DATABUS_DATATYPE_STRING, control, strlen(control)});
            // Error occurred during receiving
            // if (len < 0)
            // {
            //     FW_LOGE(FW_LOG_TAG, "recvfrom failed: errno %d", errno);
            //     break;
            // }
            // // Data received
            // else
            // {
            //     // Get the sender's ip address as string
            //     if (source_addr.ss_family == PF_INET)
            //     {
            //         inet_ntoa_r(((struct sockaddr_in*) &source_addr)->sin_addr, addr_str, sizeof(addr_str) - 1);
            //     }
            //     else if (source_addr.ss_family == PF_INET6)
            //     {
            //         inet6_ntoa_r(((struct sockaddr_in6*) &source_addr)->sin6_addr, addr_str, sizeof(addr_str) - 1);
            //     }
            //
            //     rx_buffer[len] = 0; // Null-terminate whatever we received and treat like a string...
            //     FW_LOGI(FW_LOG_TAG, "Received %d bytes from %s:", len, addr_str);
            //     FW_LOGI(FW_LOG_TAG, "%s", rx_buffer);
            //
            //     int err = sendto(sock, rx_buffer, len, 0, (struct sockaddr*) &source_addr, sizeof(source_addr));
            //     if (err < 0)
            //     {
            //         FW_LOGE(FW_LOG_TAG, "Error occurred during sending: errno %d", errno);
            //         break;
            //     }
            // }
        }
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
