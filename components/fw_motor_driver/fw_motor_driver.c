
#include <cJSON.h>
#include <stdio.h>
#include <string.h>

#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "fw_databus.h"
#include "fw_log.h"
#include "fw_motor_driver.h"

#define FW_LOG_TAG "FW_MOTOR"

#define CHANNEL_LEFT_FORWARD LEDC_CHANNEL_0
#define CHANNEL_LEFT_BACKWARD LEDC_CHANNEL_1
#define CHANNEL_RIGHT_FORWARD LEDC_CHANNEL_2
#define CHANNEL_RIGHT_BACKWARD LEDC_CHANNEL_3

#define GPIO_LEFT_FORWARD 5
#define GPIO_LEFT_BACKWARD 6
#define GPIO_RIGHT_FORWARD 7
#define GPIO_RIGHT_BACKWARD 8

#define MOTOR_ON 700
#define MOTOR_OFF 0

static void FW_motor_driver_callback(FW_databus_packet_t* packet);

void FW_motor_driver_init(void)
{
    ledc_timer_config_t timer = {.speed_mode = LEDC_LOW_SPEED_MODE,
                                 .duty_resolution = LEDC_TIMER_10_BIT,
                                 .timer_num = LEDC_TIMER_0,
                                 .freq_hz = 5000,
                                 .clk_cfg = LEDC_AUTO_CLK};

    ledc_timer_config(&timer);

    struct
    {
        int gpio_pin;
        int channal;
    } motor_cfg[] = {
        {GPIO_LEFT_FORWARD, CHANNEL_LEFT_FORWARD},
        {GPIO_LEFT_BACKWARD, CHANNEL_LEFT_BACKWARD},
        {GPIO_RIGHT_FORWARD, CHANNEL_RIGHT_FORWARD},
        {GPIO_RIGHT_BACKWARD, CHANNEL_RIGHT_BACKWARD},
    };

    for (int i = 0; i < sizeof(motor_cfg) / sizeof(motor_cfg[0]); i++)
    {
        ledc_channel_config_t channel_cfg = {.gpio_num = motor_cfg[i].gpio_pin,
                                             .speed_mode = LEDC_LOW_SPEED_MODE,
                                             .channel = motor_cfg[i].channal,
                                             .timer_sel = LEDC_TIMER_0,
                                             .duty = 0,
                                             .hpoint = 0};

        ledc_channel_config(&channel_cfg);
    }

    ledc_fade_func_install(0);

    FW_motor_stop();

    FW_databus_register(FW_DATABUS_ENDPOINT_MOTOR_DRIVER, FW_motor_driver_callback);
}

void FW_motor_stop()
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, MOTOR_OFF, 0);
}

void FW_motor_move_forward()
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, MOTOR_OFF, 0);
}

void FW_motor_move_backward()
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, MOTOR_ON, 0);
}

void FW_motor_turn_left()
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, MOTOR_OFF, 0);
}

void FW_motor_turn_right()
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, MOTOR_ON, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, MOTOR_OFF, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, MOTOR_ON, 0);
}

static void FW_motor_driver_callback(FW_databus_packet_t* packet)
{
    if (!packet || !packet->data)
    {
        FW_LOGE(FW_LOG_TAG, "Invalid packet || data");
    }

    if (strcmp(packet->data, "left") == 0)
    {
        FW_motor_turn_left();
        FW_LOGI(FW_LOG_TAG, "left");
    }
    else if (strcmp(packet->data, "right") == 0)
    {
        FW_motor_turn_right();
        FW_LOGI(FW_LOG_TAG, "right");
    }
    else if (strcmp(packet->data, "front") == 0)
    {
        FW_motor_move_forward();
        FW_LOGI(FW_LOG_TAG, "front");
    }
    else if (strcmp(packet->data, "back") == 0)
    {
        FW_motor_move_backward();
        FW_LOGI(FW_LOG_TAG, "back");
    }
    else
    {
        FW_LOGI(FW_LOG_TAG, "stop");
        FW_motor_stop();
    }

    free(packet->data);
    free(packet);
}
