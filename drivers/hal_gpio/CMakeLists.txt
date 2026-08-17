idf_component_register(
    SRCS "src/hal_gpio.c"
    INCLUDE_DIRS "inc"
    PRIV_REQUIRES driver esp_driver_gpio
)
