
#include <stdio.h>
#include <cJSON.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_err.h"

#include "fw_databus.h"

#define TOTAL_MOTORS 4
#define TOTAL_MOTORS_PIN TOTAL_MOTORS * 2

#define GPIO_FW_LEFT_P 5
#define GPIO_FW_LEFT_N 6

#define GPIO_FW_RIGHT_P 7
#define GPIO_FW_RIGHT_N 8

#define GPIO_RW_LEFT_P 9
#define GPIO_RW_LEFT_N 10

#define GPIO_RW_RIGHT_P 11
#define GPIO_RW_RIGHT_N 12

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
    } motor_cfg[TOTAL_MOTORS_PIN] = {
        {GPIO_FW_LEFT_P, LEDC_CHANNEL_0},  {GPIO_FW_LEFT_N, LEDC_CHANNEL_0},
        {GPIO_RW_LEFT_P, LEDC_CHANNEL_0},  {GPIO_RW_LEFT_N, LEDC_CHANNEL_0},

        {GPIO_FW_RIGHT_P, LEDC_CHANNEL_1}, {GPIO_FW_RIGHT_N, LEDC_CHANNEL_1},
        {GPIO_RW_RIGHT_P, LEDC_CHANNEL_1}, {GPIO_RW_RIGHT_N, LEDC_CHANNEL_1},
    };

    for (int i = 0; i < TOTAL_MOTORS_PIN; i++)
    {

        ledc_channel_config_t channel_cfg = {.gpio_num = motor_cfg[i].gpio_pin,
                                             .speed_mode = LEDC_LOW_SPEED_MODE,
                                             .channel = motor_cfg[i].channal,
                                             .timer_sel = LEDC_TIMER_0,
                                             .duty = 0,
                                             .hpoint = 0};

        ledc_channel_config(&channel_cfg);
    }

    // for(int i = 0; i< 1024 ; i++)
    // {
    //     ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, i, 0);
    //     vTaskDelay(pdMS_TO_TICKS(10));
    // }
    //
    // while(true)
    // {
    //     ledc_set_fade_time_and_start(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, , 5000, LEDC_FADE_WAIT_DONE);
    //     ledc_set_fade_time_and_start(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 1024, 5000, LEDC_FADE_WAIT_DONE);
    // }
}

void FW_motor_driver_callback(FW_databus_packet_t* packet)
{
}
