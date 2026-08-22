# Plan de pruebas — presenceSensor

Plan de pruebas funcionales, a ejecutar sobre **hardware real**, que verifica cada
punto de la especificación descripta en [../README.md](../README.md).

No existe en este repositorio un framework de test automatizado (Unity/Ceedling)
en uso. La mayoría de estas pruebas son de **ejecución manual** sobre la placa:
cada archivo `casos_*.md` contiene fichas de caso de prueba con procedimiento
paso a paso, resultado esperado y campos en blanco para completar durante la
ejecución real. Los casos de `hal_i2c` y parte de `hal_gpio` que se pueden
verificar por software además cuentan con un firmware de prueba automatizado
(`test_runner/`, ver más abajo) que corre esas verificaciones solo sobre la
placa real y reporta PASS/FAIL por consola.

## Alcance

Se cubre el comportamiento completo descripto en la especificación del proyecto:

- Capa HAL: `hal_gpio` (entrada con interrupción / salida digital), `hal_i2c`
  (bus I2C hacia el sensor), `hal_gptimer` (marcas de tiempo en ms) y `hal_led`
  (LED RGB direccionable, cubierto indirectamente a través de `board/led`).
- Capa BSP (`board/`): driver del sensor `sths34pf80` y del LED indicador `led`.
- Middleware: `occupancy_manager` (antirrebote lógico de presencia).
- Aplicación (`apps/main.c`): integración end-to-end (arranque, tarea del
  sensor, encendido/apagado del LED según ocupación).

## Entorno y equipamiento necesario

- Placa ESP32-C6-DevKitC-1 con el firmware `presenceSensor` flasheado
  (`idf.py -p <PUERTO> flash monitor`).
- Sensor STHS34PF80 conectado por I2C (SDA = GPIO5, SCL = GPIO4, dirección
  `0x5A`) y su pin de interrupción al GPIO6.
- Cable USB para alimentación, programación y monitor serie.
- Terminal serie a 115200 baudios (`idf.py monitor`, PuTTY, minicom, etc.).
- Multímetro digital.
- Osciloscopio o analizador lógico (opcional, recomendado para verificar
  flancos en `hal_gpio` y la frecuencia del bus I2C).
- Cronómetro, para verificar los tiempos de antirrebote (1000 ms de entrada,
  5000 ms de salida).
- Pulsador y/o generador de señales con resistencias, para los casos de
  `hal_gpio` que se prueban de forma aislada del sensor.
- Una persona (o un objeto en movimiento controlado) para generar los eventos
  de presencia/ausencia reales frente al sensor.

## Convenciones

Cada caso de prueba se identifica como `TC-<MÓDULO>-<NN>` y se documenta con
esta estructura:

| Campo | Contenido |
| :--- | :--- |
| Objetivo | Qué punto de la especificación verifica. |
| Precondiciones | Estado de hardware/firmware necesario antes de empezar. |
| Procedimiento | Pasos numerados a ejecutar sobre la placa real. |
| Resultado esperado | Comportamiento definido por la especificación. |
| Resultado obtenido | *(completar durante la ejecución)* |
| Veredicto | *(completar: OK / NOK)* |
| Observaciones | *(completar: desvíos, condiciones ambientales, etc.)* |
| Ejecutado por / Fecha | *(completar)* |

## Script de prueba automatizado (`test_runner/`)

`test_runner/` es un proyecto ESP-IDF independiente (no forma parte de la
aplicación `presenceSensor`) que reutiliza los componentes reales
`drivers/hal_i2c`, `drivers/hal_gpio` y la capa BSP (`board/sths34pf80`,
`board/led`) para automatizar sobre hardware real los casos que no
requieren juicio humano (a diferencia de, por ejemplo, "¿el LED se ve
verde?" o "¿el sensor detectó a la persona?").

Al flashear y abrir el monitor serie, `test_main.c` corre en `app_main`:

1. **TC-HI2C-02** — lee el registro `WHO_AM_I` (0x0F) del sensor real por
   I2C, lo muestra por log y compara contra el valor esperado (`0xD3`).
2. **TC-HI2C-03** — escribe un patrón de prueba en el registro `AVG_TRIM`
   (0x10), lo relee para confirmar que la escritura/lectura I2C funciona de
   punta a punta, y **restaura el valor de producción** (32 muestras) al
   terminar para no dejar el sensor mal configurado.
3. **TC-HGPIO-06** — llama las cuatro funciones de `hal_gpio` con
   `pin_num = -1` y verifica que todas retornan `HAL_GPIO_ERROR`.
4. **TC-HGPIO-04/05** — con un jumper puente entre `GPIO2` (salida) y
   `GPIO3` (entrada, pines libres de la ESP32-C6-DevKitC-1; ajustar las
   macros `GPIO_LOOPBACK_OUT`/`GPIO_LOOPBACK_IN` si en la placa de prueba
   estuvieran ocupados), escribe una secuencia de niveles con
   `HalGpioWrite` y los relee con `HalGpioRead`, verificando que la salida y
   la entrada digital de la HAL funcionan correctamente.
5. **TC-BSENS-01** — llama a `Sths34pf80Init`/`Sths34pf80AttachInterrupt`
   (las mismas funciones que usa `apps/main.c`, con la misma configuración) y
   relee por I2C los registros `AVG_TRIM`/`CTRL3` para confirmar que quedaron
   con los valores de producción que la BSP debería haber escrito.
6. **TC-BSENS-02 (parcial)** — llama a `Sths34pf80SetThresholds(200, 100)` y
   verifica que devuelve éxito y que el sensor sigue respondiendo `GetStatus`
   tras el `reset_algo()` que exige el datasheet. **No** relee los umbrales
   byte a byte desde la página de funciones embebidas: ese procedimiento
   (`PAGE_RW_FUNC_CFG_READ` sobre `FUNC_CFG_DATA`) requiere la secuencia
   exacta de AN5867, que no está disponible en este repositorio, y queda
   como verificación manual (ver `casos_bsp_sensor.md`).
7. **TC-BLED-01/02/03/04** — llama a `LedOn`/`LedOff` *antes* de `LedInit`
   (deben fallar con `LED_ERROR`) y luego el ciclo `LedInit → LedOn → LedOff`
   (deben devolver `LED_OK`). Solo verifica los códigos de retorno: el color
   real del LED se sigue verificando a simple vista (`casos_bsp_led.md`).

Al final imprime un resumen `=== Resumen: N OK / M FAIL ===`.

### Cómo compilarlo y ejecutarlo

```sh
cd test_runner
idf.py set-target esp32c6
idf.py -p <PUERTO> build flash monitor
```

> [!NOTE]
> Este firmware **reemplaza temporalmente** al de `presenceSensor` en la
> placa (usa el mismo bus I2C y, para el loopback de GPIO, dos pines
> distintos). Volver a flashear `presenceSensor` normalmente para retomar el
> funcionamiento del sensor de presencia una vez finalizado el test.

Los casos que dependen de percepción humana o de eventos físicos reales
(presencia de una persona, color visto del LED, tiempos de antirrebote,
etc.) **no** se automatizan aquí y quedan documentados como fichas manuales
en los archivos `casos_*.md`.

## Índice de casos de prueba

| Archivo | Módulo | Casos |
| :--- | :--- | :--- |
| [test_runner/](test_runner/) | `drivers/hal_i2c`, `drivers/hal_gpio`, `board/sths34pf80`, `board/led` | Firmware automatizado: TC-HI2C-02, TC-HI2C-03, TC-HGPIO-04, TC-HGPIO-05, TC-HGPIO-06, TC-BSENS-01, TC-BSENS-02, TC-BLED-01, TC-BLED-02, TC-BLED-03, TC-BLED-04 |
| [casos_hal_gpio.md](casos_hal_gpio.md) | `drivers/hal_gpio` | TC-HGPIO-01 a 07 |
| [casos_hal_i2c.md](casos_hal_i2c.md) | `drivers/hal_i2c` | TC-HI2C-01 a 04 |
| [casos_hal_gptimer.md](casos_hal_gptimer.md) | `drivers/hal_gptimer` | TC-HGPT-01 a 03 |
| [casos_bsp_sensor.md](casos_bsp_sensor.md) | `board/sths34pf80` | TC-BSENS-01 a 07 |
| [casos_bsp_led.md](casos_bsp_led.md) | `board/led` | TC-BLED-01 a 06 |
| [casos_middleware_occupancy.md](casos_middleware_occupancy.md) | `middleware/occupancy_manager` | TC-MOCC-01 a 06 |
| [casos_sistema.md](casos_sistema.md) | `apps` (end-to-end) | TC-SYS-01 a 08 |

## Matriz de trazabilidad

| Punto de la especificación (`../README.md`) | Casos de prueba |
| :--- | :--- |
| El LED se enciende (verde) mientras el área está vacante y pasa a amarillo/rojo al confirmarse la ocupación (antirrebote de `occupancy_manager`); el color amarillo/rojo distingue presencia vs. movimiento en tiempo real una vez ocupado | TC-SYS-02, TC-SYS-03, TC-BLED-02, TC-BLED-03, TC-BLED-05, TC-BLED-06 |
| `app_main`: inicializa sensor, umbrales, gestor de ocupación, LED e interrupción sin errores | TC-SYS-01, TC-BSENS-01, TC-BSENS-02, TC-BLED-01 |
| `sensor_task`: espera la INT o cae a polling | TC-SYS-06 |
| `sths34pf80`: `Init/AttachInterrupt/SetThresholds/GetStatus/DataReady` (+ diagnóstico: `GetRawSignals`/`DebugReadEmbedded`) | TC-BSENS-01 a 07 |
| `led`: `Init/On/Off/Presence/Motion` | TC-BLED-01 a 06 |
| `occupancy_manager`: antirrebote — confirma recién tras persistencia mínima, filtrando falsos disparos; su resultado gobierna directamente la transición verde ↔ amarillo/rojo del LED | TC-MOCC-01 a 06, TC-SYS-04, TC-SYS-05 |
| `hal_i2c`: abstrae el bus I2C | TC-HI2C-01 a 04 |
| `hal_gpio`: entrada con interrupción (INT del sensor) y salida digital | TC-HGPIO-01 a 07 |
| `hal_gptimer`: marcas de tiempo en milisegundos para el antirrebote y los retardos de inicialización | TC-HGPT-01 a 03 |
| Comportamiento estable en uso prolongado / trazabilidad por logs | TC-SYS-07, TC-SYS-08 |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del plan de pruebas |
| 30/07/2026 | Se agrega `test_runner/`: firmware que automatiza los casos de `hal_i2c` y parte de `hal_gpio` verificables por software |
| 20/08/2026 | `test_runner/` extiende la automatización a la capa BSP (`board/sths34pf80`, `board/led`): TC-BSENS-01, TC-BSENS-02, TC-BLED-01 a 04 |
| 22/08/2026 | Se sincroniza el plan con el estado actual del firmware: se agregan `casos_hal_gptimer.md` y los casos TC-BLED-05/06 (`LedPresence`/`LedMotion`) y TC-BSENS-07 (diagnóstico `GetRawSignals`/`DebugReadEmbedded`); se corrige `sensor_task` (`apps/main.c`) para que el LED vuelva a seguir el estado antirrebote de `occupancy_manager` (verde=vacante confirmado, amarillo/rojo=ocupado, distinguiendo movimiento en tiempo real) en vez del estado crudo del sensor sin filtrar, y se ajustan TC-SYS-01 a 05, TC-MOCC-01 a 06 y TC-BSENS-04 en consecuencia |
| 22/08/2026 | Se renombra el componente de aplicación `main/` a `apps/` (`git mv`, ajuste de `EXTRA_COMPONENT_DIRS` en el `CMakeLists.txt` raíz) para alinear la estructura con la capa "Apps" del diagrama de arquitectura; se actualizan las referencias a `main/main.c` → `apps/main.c` en toda la documentación de pruebas |
