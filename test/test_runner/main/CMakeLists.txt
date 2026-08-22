idf_component_register(
    SRCS "test_main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES hal_i2c hal_gpio hal_led board freertos
)
