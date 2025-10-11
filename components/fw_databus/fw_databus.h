#ifndef FW_DATABUS_H
#define FW_DATABUS_H

typedef enum
{
    FW_DATABUS_ENDPOINT_WIFI,
    FW_DATABUS_ENDPOINT_SERVER,
    FW_DATABUS_ENDPOINT_MOTOR_DRIVER,
    FW_DATABUS_ENDPOINT_MAX
} FW_databus_endpoint_t;

typedef struct
{
    FW_databus_endpoint_t source;
    FW_databus_endpoint_t destination;
    void* data;
    int size;
} FW_databus_packet_t;

typedef void (*databus_callback_t)(FW_databus_packet_t* packet);

void FW_databus_init();
void FW_databus_register(FW_databus_endpoint_t endpoint, databus_callback_t callback);
void FW_databus_send(FW_databus_endpoint_t source, FW_databus_endpoint_t destination, void *data, int size);
char* FW_databus_endpoint_to_name(FW_databus_endpoint_t endpoint);

#endif
