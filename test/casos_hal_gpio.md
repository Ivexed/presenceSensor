# Casos de prueba — `drivers/hal_gpio`

Verifican la API declarada en `drivers/hal_gpio/inc/hal_gpio.h`:
`HalGpioCfgInterrupt`, `HalGpioRead`, `HalGpioCfgOutput`, `HalGpioWrite`.

En el uso real dentro de `presenceSensor` este módulo solo maneja la entrada
con interrupción del pin INT del sensor (GPIO6); la salida digital
(`HalGpioCfgOutput`/`HalGpioWrite`) ya no la usa el LED (migró a `hal_led`),
por lo que se prueba de forma aislada con un pin de prueba libre de la placa.

Requiere un pequeño firmware de prueba (o una rama temporal de `apps/main.c`) que
llame directamente a las funciones de `hal_gpio` sobre un pin de prueba
(`TEST_PIN`, cualquier GPIO libre de la ESP32-C6-DevKitC-1) y loguee por UART
los valores de retorno y los eventos de interrupción.

---

## TC-HGPIO-01 — Interrupción por flanco ascendente

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpioCfgInterrupt(pin, HAL_GPIO_EDGE_RISING, ...)` configura el pin como entrada y dispara la ISR registrada ante un flanco ascendente real. |
| Precondiciones | Firmware de prueba: `HalGpioCfgInterrupt(TEST_PIN, HAL_GPIO_EDGE_RISING, true, test_isr, NULL)`, donde `test_isr` incrementa un contador global y lo reporta por log fuera de contexto de ISR. |
| Procedimiento | 1. Conectar un pulsador entre `TEST_PIN` y 3.3V (pull-up interno habilitado, `pullup=true`, sin resistencia externa a GND salvo la del propio botón).<br>2. Flashear y abrir el monitor serie.<br>3. Presionar el pulsador 10 veces, dejando ≥300 ms entre pulsaciones.<br>4. Observar el contador de interrupciones logueado. |
| Resultado esperado | `HalGpioCfgInterrupt` retorna `HAL_GPIO_OK`. El contador se incrementa en 1 por cada flanco ascendente generado (± rebote mecánico del pulsador, a validar con osciloscopio si el conteo no coincide con las 10 pulsaciones). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-02 — Interrupción por flanco descendente y por ambos flancos

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar el mapeo de `HAL_GPIO_EDGE_FALLING` y `HAL_GPIO_EDGE_BOTH` (función interna `map_edge`). |
| Precondiciones | Igual que TC-HGPIO-01, repitiendo la configuración con `HAL_GPIO_EDGE_FALLING` y luego con `HAL_GPIO_EDGE_BOTH`. |
| Procedimiento | 1. Configurar `TEST_PIN` con `HAL_GPIO_EDGE_FALLING`. Presionar y soltar el pulsador 5 veces; verificar que el contador solo avanza al soltar (flanco descendente).<br>2. Reconfigurar con `HAL_GPIO_EDGE_BOTH`. Presionar y soltar 5 veces; verificar que el contador avanza 2 veces por cada pulsación completa (subida y bajada). |
| Resultado esperado | En `FALLING` el contador solo avanza al soltar el botón. En `BOTH` avanza tanto al presionar como al soltar. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-03 — `HalGpioRead` refleja el nivel lógico real del pin

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpioRead` devuelve el nivel eléctrico real presente en el pin. |
| Precondiciones | `TEST_PIN` configurado como entrada (puede reutilizarse la config de TC-HGPIO-01, sin necesidad de interrupción). Firmware que llama `HalGpioRead(TEST_PIN)` en un loop cada 500 ms y loguea el valor. |
| Procedimiento | 1. Con el pulsador suelto (pull-up → nivel alto), verificar 5 lecturas consecutivas.<br>2. Mantener el pulsador presionado (nivel bajo) y verificar 5 lecturas consecutivas.<br>3. Contrastar con el multímetro el nivel de tensión real en el pin en ambos casos. |
| Resultado esperado | `HalGpioRead` devuelve `1` con el botón suelto y `0` con el botón presionado, consistente con la lectura del multímetro. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-04 — `HalGpioCfgOutput` fija el nivel inicial solicitado

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que al configurar un pin como salida, el nivel queda establecido en `initial_level` inmediatamente después de la llamada, antes de cualquier `HalGpioWrite` posterior. |
| Precondiciones | Conectar un LED con resistencia serie (o la punta del multímetro) entre `TEST_PIN` y GND. |
| Procedimiento | 1. Llamar `HalGpioCfgOutput(TEST_PIN, 0)`. Medir el nivel del pin inmediatamente.<br>2. Reiniciar y llamar `HalGpioCfgOutput(TEST_PIN, 1)`. Medir el nivel del pin inmediatamente. |
| Resultado esperado | Con `initial_level=0` el pin queda en ~0 V (LED apagado). Con `initial_level=1` el pin queda en ~3.3 V (LED encendido). Ambas llamadas retornan `HAL_GPIO_OK`. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-05 — `HalGpioWrite` cambia el nivel de salida

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpioWrite` conmuta el nivel de un pin ya configurado como salida, de forma repetible. |
| Precondiciones | `TEST_PIN` configurado como salida (TC-HGPIO-04). LED + resistencia conectados. |
| Procedimiento | 1. Alternar `HalGpioWrite(TEST_PIN, 1)` / `HalGpioWrite(TEST_PIN, 0)` cada 1 s, 10 ciclos.<br>2. Observar visualmente el LED y confirmar con multímetro al menos 2 de los ciclos. |
| Resultado esperado | El LED enciende y apaga en cada ciclo sin fallos, y las lecturas del multímetro coinciden con el nivel escrito. `HalGpioWrite` retorna `HAL_GPIO_OK` en todos los casos. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-06 — Manejo de error ante `pin_num` inválido

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que las cuatro funciones de la API retornan `HAL_GPIO_ERROR` ante un número de pin inválido, sin bloquear ni reiniciar el sistema. |
| Precondiciones | Firmware de prueba que invoque cada función con `pin_num = -1`. |
| Procedimiento | 1. Llamar `HalGpioCfgInterrupt(-1, ...)`, `HalGpioRead(-1)`, `HalGpioCfgOutput(-1, 0)` y `HalGpioWrite(-1, 1)`.<br>2. Verificar por log el valor de retorno de cada llamada.<br>3. Verificar que el sistema sigue respondiendo por consola serie después de las cuatro llamadas (no hay panic/reset). |
| Resultado esperado | Las cuatro llamadas retornan `HAL_GPIO_ERROR` (-1) y el sistema continúa operando con normalidad. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPIO-07 — Instalación única del servicio de interrupciones

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que al configurar interrupciones en más de un pin, el servicio ISR de ESP-IDF (`gpio_install_isr_service`) se instala una sola vez y ambos pines funcionan correctamente de forma independiente. |
| Precondiciones | Firmware de prueba con dos pines libres, `TEST_PIN_A` y `TEST_PIN_B`, cada uno con su propio pulsador y su propia ISR (contador independiente). |
| Procedimiento | 1. Llamar `HalGpioCfgInterrupt(TEST_PIN_A, HAL_GPIO_EDGE_RISING, true, isr_a, NULL)`.<br>2. Llamar `HalGpioCfgInterrupt(TEST_PIN_B, HAL_GPIO_EDGE_RISING, true, isr_b, NULL)`.<br>3. Verificar que ambas llamadas retornan `HAL_GPIO_OK` (la segunda no debe fallar por reintentar instalar el servicio ya instalado).<br>4. Generar flancos en `TEST_PIN_A` y verificar que solo se incrementa el contador A; generar flancos en `TEST_PIN_B` y verificar que solo se incrementa el contador B. |
| Resultado esperado | Ambas configuraciones retornan `HAL_GPIO_OK`. Cada pin dispara únicamente su propia ISR, sin interferencia cruzada. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
