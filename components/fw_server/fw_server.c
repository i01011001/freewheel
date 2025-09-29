#include "esp_err.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "stdio.h"

#define FW_LOG_TAG "FW_SERVER"

static httpd_handle_t server_handle = NULL;

static esp_err_t fw_root_url(httpd_req_t* req);
static esp_err_t fw_ws_url(httpd_req_t* req);

void FW_server_init()
{
    httpd_config_t server_config = HTTPD_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(httpd_start(&server_handle, &server_config));

    httpd_uri_t root_url = {.uri = "/", .method = HTTP_GET, .handler = fw_root_url};
    httpd_uri_t ws_url = {.uri = "/ws", .method = HTTP_GET, .handler = fw_ws_url, .is_websocket = true};

    httpd_register_uri_handler(server_handle, &root_url);
    httpd_register_uri_handler(server_handle, &ws_url);
}

static esp_err_t fw_root_url(httpd_req_t* req)
{
    ESP_LOGI(FW_LOG_TAG, "URL: %d", req->uri);
    httpd_resp_sendstr(req, "hello world");
    return ESP_OK;
}

static esp_err_t fw_ws_url(httpd_req_t* req)
{
    httpd_ws_frame_t ws_pkt;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    ws_pkt.payload = malloc(512);
    httpd_ws_recv_frame(req, &ws_pkt, 512);
    printf("ws_payload: %.*s\n", (int) ws_pkt.len, ws_pkt.payload);
    free(ws_pkt.payload);

    // char* response = "messege received\n";
    //
    // httpd_ws_frame_t ws_response = {
    //     .final = true,
    //     .fragmented = false,
    //     .type = HTTPD_WS_TYPE_TEXT,
    //     .payload = (uint8_t*) response,
    //     .len = strlen(response)
    // };
    // return httpd_ws_send_frame(req, &ws_response);
    return ESP_OK;
}
