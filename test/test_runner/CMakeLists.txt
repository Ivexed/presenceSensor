# CMakeLists.txt raíz del proyecto de test de hardware.
#
# Proyecto ESP-IDF independiente que reutiliza los componentes reales de
# presenceSensor (drivers/hal_i2c, drivers/hal_gpio) para ejercitar la
# comunicación con el sensor y las líneas GPIO sobre la placa real, y
# también la capa BSP (board/sths34pf80, board/led) para probar de punta a
# punta las mismas funciones que usa main/main.c (escritura de registros I2C
# del sensor, configuración de GPIO/INT, LED indicador).
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_i2c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_gpio"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_gptimer"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_led"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../board"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(hw_test)
