idf_component_register(
    SRCS "src/hal_gptimer.c"
    INCLUDE_DIRS "inc"
    PRIV_REQUIRES driver esp_driver_gptimer
)
