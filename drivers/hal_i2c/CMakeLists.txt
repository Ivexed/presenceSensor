idf_component_register(
    SRCS "src/hal_i2c.c"
    INCLUDE_DIRS "inc"
    PRIV_REQUIRES driver esp_driver_i2c
)
