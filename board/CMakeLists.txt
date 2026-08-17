idf_component_register(
    SRCS "src/sths34pf80.c" "src/led.c"
    INCLUDE_DIRS "inc"
    PRIV_REQUIRES hal_i2c hal_gpio hal_gptimer hal_led
)
