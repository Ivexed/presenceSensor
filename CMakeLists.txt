# CMakeLists.txt raíz del proyecto
#
# Las capas (drivers, board, middleware, apps) están dentro de esta misma
# carpeta del proyecto. Se registran como componentes externos con rutas
# relativas a esta carpeta raíz.
#
# Nombre de cada componente = nombre de su carpeta:
#   drivers/hal_i2c   -> 'hal_i2c'
#   drivers/hal_gpio  -> 'hal_gpio'
#   drivers/hal_led   -> 'hal_led'
#   board             -> 'board'
#   middleware        -> 'middleware'
#   apps              -> 'apps' (capa de Aplicación; contiene app_main())
#
# 'apps' reemplaza al componente 'main' por defecto de ESP-IDF: como no hay
# ninguna carpeta llamada 'main' en la raíz, el build system no la descubre
# sola y por eso se agrega explícitamente a EXTRA_COMPONENT_DIRS, igual que
# el resto de las capas.
cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    "drivers/hal_i2c"
    "drivers/hal_gpio"
    "drivers/hal_gptimer"
    "drivers/hal_led"
    "board"
    "middleware"
    "apps"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(presenceSensor)
