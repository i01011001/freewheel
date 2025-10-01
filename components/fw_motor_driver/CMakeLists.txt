idf_component_register(
    SRCS "fw_motor_driver.c"
    INCLUDE_DIRS .
    REQUIRES esp_driver_ledc fw_databus json
)

