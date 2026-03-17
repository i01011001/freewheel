
#include <cJSON.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"

#include "fw_databus.h"
#include "fw_log.h"
#include "fw_motor_driver.h"

#define FW_LOG_TAG "FW_MOTOR"

#define CHANNEL_LEFT_FORWARD LEDC_CHANNEL_0
#define CHANNEL_LEFT_BACKWARD LEDC_CHANNEL_1
#define CHANNEL_RIGHT_FORWARD LEDC_CHANNEL_2
#define CHANNEL_RIGHT_BACKWARD LEDC_CHANNEL_3

#define GPIO_LEFT_FORWARD 15
#define GPIO_LEFT_BACKWARD 16
#define GPIO_RIGHT_FORWARD 17
#define GPIO_RIGHT_BACKWARD 18

#define MOTOR_MAX_SPIKE_DELAY  100

#define MOTOR_MAX 1023
#define MOTOR_ON 800
#define MOTOR_OFF 0

typedef struct
{
    int left_forward;
    int left_backward;
    int right_forward;
    int right_backward;
} fw_motor_state_t;

static void fw_motor_set(fw_motor_state_t state);
static void fw_motor_stop();
static void fw_motor_move_forward();
static void fw_motor_move_backward();
static void fw_motor_turn_left();
static void fw_motor_turn_right();
static void fw_motor_driver_callback(FW_databus_packet_t packet);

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

    fw_motor_stop();

    FW_databus_register(FW_DATABUS_ENDPOINT_MOTOR_DRIVER, fw_motor_driver_callback);
}

static void fw_motor_set(fw_motor_state_t state)
{
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_FORWARD, state.left_forward, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_LEFT_BACKWARD, state.left_backward, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_FORWARD, state.right_forward, 0);
    ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE, CHANNEL_RIGHT_BACKWARD, state.right_backward, 0);
}

static void fw_motor_stop()
{
    fw_motor_set((fw_motor_state_t) {MOTOR_OFF, MOTOR_OFF, MOTOR_OFF, MOTOR_OFF});
}

static void fw_motor_move_forward()
{
    fw_motor_set((fw_motor_state_t) {MOTOR_MAX, MOTOR_OFF, MOTOR_MAX, MOTOR_OFF});
    vTaskDelay(pdMS_TO_TICKS(MOTOR_MAX_SPIKE_DELAY));
    fw_motor_set((fw_motor_state_t) {MOTOR_ON, MOTOR_OFF, MOTOR_ON, MOTOR_OFF});
}

static void fw_motor_move_backward()
{
    fw_motor_set((fw_motor_state_t) {MOTOR_OFF, MOTOR_MAX, MOTOR_OFF, MOTOR_MAX});
    vTaskDelay(pdMS_TO_TICKS(MOTOR_MAX_SPIKE_DELAY));
    fw_motor_set((fw_motor_state_t) {MOTOR_OFF, MOTOR_ON, MOTOR_OFF, MOTOR_ON});
}

static void fw_motor_turn_left()
{
    fw_motor_set((fw_motor_state_t) {MOTOR_OFF, MOTOR_MAX, MOTOR_MAX, MOTOR_OFF});
    vTaskDelay(pdMS_TO_TICKS(MOTOR_MAX_SPIKE_DELAY));
    fw_motor_set((fw_motor_state_t) {MOTOR_OFF, MOTOR_ON, MOTOR_ON, MOTOR_OFF});
}

static void fw_motor_turn_right()
{
    fw_motor_set((fw_motor_state_t) {MOTOR_MAX, MOTOR_OFF, MOTOR_OFF, MOTOR_MAX});
    vTaskDelay(pdMS_TO_TICKS(MOTOR_MAX_SPIKE_DELAY));
    fw_motor_set((fw_motor_state_t) {MOTOR_ON, MOTOR_OFF, MOTOR_OFF, MOTOR_ON});
}

static void fw_motor_test(int x)
{
    fw_motor_set((fw_motor_state_t) {x == 2 ? MOTOR_ON : MOTOR_OFF, x == 1 ? MOTOR_ON : MOTOR_OFF,
                                     x == 4 ? MOTOR_ON : MOTOR_OFF, x == 3 ? MOTOR_ON : MOTOR_OFF});
}

static void fw_motor_driver_callback(FW_databus_packet_t packet)
{
    if (!packet.data)
    {
        FW_LOGE(FW_LOG_TAG, "Data is empty");
    }

    int x = atoi(packet.data);
    if (1 <= x || x >= 4)
    {
        fw_motor_test(x);
        FW_LOGI(FW_LOG_TAG, "activating %d", x);
    }
    else if (strncmp(packet.data, "left", 4) == 0)
    {
        fw_motor_turn_left();
        FW_LOGI(FW_LOG_TAG, "left");
    }
    else if (strncmp(packet.data, "right", 5) == 0)
    {
        fw_motor_turn_right();
        FW_LOGI(FW_LOG_TAG, "right");
    }
    else if (strncmp(packet.data, "front", 5) == 0)
    {
        fw_motor_move_forward();
        FW_LOGI(FW_LOG_TAG, "front");
    }
    else if (strncmp(packet.data, "back", 4) == 0)
    {
        fw_motor_move_backward();
        FW_LOGI(FW_LOG_TAG, "back");
    }
    else
    {
        FW_LOGI(FW_LOG_TAG, "stop");
        fw_motor_stop();
    }
}
