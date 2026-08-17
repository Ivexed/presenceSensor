# CMakeLists.txt raíz del proyecto de test de hardware.
#
# Proyecto ESP-IDF independiente que reutiliza los componentes HAL reales
# de presenceSensor (drivers/hal_i2c, drivers/hal_gpio) para ejercitar la
# comunicación con el sensor y las líneas GPIO sobre la placa real, sin
# depender del resto de la aplicación (board/middleware).
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_i2c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../drivers/hal_gpio"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(hw_test)
