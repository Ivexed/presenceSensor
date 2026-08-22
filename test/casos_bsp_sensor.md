# Casos de prueba — `board/sths34pf80` (BSP del sensor)

Verifican la API declarada en `board/inc/sths34pf80.h`:
`Sths34pf80Init/AttachInterrupt/SetThresholds/GetStatus/DataReady`, más las
funciones de diagnóstico `GetRawSignals`/`DebugReadEmbedded`, sobre el
sensor STHS34PF80 real (dirección I2C `0x5A`, `WHO_AM_I` esperado `0xD3`).

---

## TC-BSENS-01 — Inicialización del sensor

> La verificación por software de que `Sths34pf80Init`/`Sths34pf80AttachInterrupt`
> retornan éxito y dejan `AVG_TRIM`/`CTRL3` con los valores de producción está
> automatizada en [test_runner/](test_runner/) (ver `test_bsp_sensor_init` en
> `test_runner/main/test_main.c`). Esta ficha sigue siendo la referencia para
> el veredicto sobre repetibilidad en reinicios reales.

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `Sths34pf80Init` inicializa correctamente el sensor: valida `WHO_AM_I`, reinicia por OTP (`CTRL2.BOOT`), configura el promediado (`AVG_TRIM`) y el ODR solicitado. |
| Precondiciones | Sensor conectado por I2C y alimentado. Firmware `presenceSensor` normal, con logs de arranque visibles por consola serie. |
| Procedimiento | 1. Encender/reiniciar la placa con el sensor conectado.<br>2. Observar el log de arranque.<br>3. Repetir el reinicio 3 veces para verificar consistencia. |
| Resultado esperado | `Sths34pf80Init` retorna éxito en las 3 repeticiones, sin advertencias de `WHO_AM_I` inválido ni timeout de `BOOT_TIME_MS`. El sistema continúa el arranque normalmente (llega a crear `sensor_task`). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-02 — Configuración de umbrales (`SetThresholds`)

> [test_runner/](test_runner/) (`test_bsp_sensor_thresholds`) automatiza que
> `Sths34pf80SetThresholds(200, 100)` (valores por defecto de `apps/main.c`)
> devuelva éxito y que el sensor siga respondiendo `GetStatus` tras el
> `reset_algo()`. **No** automatiza todavía la relectura byte a byte de los
> umbrales: la secuencia de `PAGE_RW_FUNC_CFG_READ`/`FUNC_CFG_DATA` de AN5867
> ya está implementada en el BSP (`Sths34pf80DebugReadEmbedded`, vía la
> función interna `emb_read` en `board/src/sths34pf80.c`), pero `test_runner/`
> todavía no la invoca (ver TC-BSENS-07) — esa relectura, el segundo par de
> valores y la comparación del comportamiento de detección (TC-BSENS-06)
> siguen siendo manuales hasta que se agregue esa llamada al firmware de
> prueba.

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `Sths34pf80SetThresholds(presence_ths, motion_ths)` escribe correctamente los umbrales en la página de funciones embebidas y ejecuta el reset del algoritmo requerido tras el cambio. |
| Precondiciones | Sensor inicializado (TC-BSENS-01). Firmware instrumentado que llame `Sths34pf80DebugReadEmbedded()` tras la configuración para releer los umbrales (ver también TC-HI2C-03). |
| Procedimiento | 1. Ejecutar `Sths34pf80SetThresholds(200, 100)` (valores por defecto de `apps/main.c`).<br>2. Llamar `Sths34pf80DebugReadEmbedded()` y loguear `presence_ths`/`motion_ths`/`algo_config`.<br>3. Repetir con un segundo par de valores, por ejemplo `(50, 20)`, y comparar el comportamiento de detección resultante (ver TC-BSENS-06). |
| Resultado esperado | Los umbrales releídos coinciden con los escritos en ambos casos. El sensor sigue respondiendo con `GetStatus`/`DataReady` después de la reconfiguración (el `reset_algo()` no deja el sensor en un estado inválido). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-03 — Disparo real de la interrupción (`AttachInterrupt`)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, tras `Sths34pf80AttachInterrupt`, el pin INT del sensor (GPIO6) genera un flanco ascendente real cuando el sensor detecta presencia/movimiento, y que la ISR (`sensor_isr` en `apps/main.c`) libera el semáforo esperado por `sensor_task`. |
| Precondiciones | Sistema en funcionamiento normal. Osciloscopio o analizador lógico opcional en el pin INT (GPIO6) para confirmar el flanco físico. |
| Procedimiento | 1. Con el área vacía y estable, verificar que no hay actividad espuria en INT durante 30 s.<br>2. Colocar una persona/objeto en el campo de visión del sensor y observar el pin INT (osciloscopio) y el log (`sensor_task` debería dejar de esperar por timeout y procesar inmediatamente el evento). |
| Resultado esperado | El pin INT permanece bajo en reposo y genera un flanco ascendente al detectarse presencia/movimiento. El log muestra que `sensor_task` reacciona sin esperar el timeout de 200 ms (polling fallback) cuando hay interrupción real. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-04 — Flags de estado reales (`GetStatus`)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `Sths34pf80GetStatus` refleja correctamente los bits `PRES_FLAG`/`MOT_FLAG` según la presencia y el movimiento reales frente al sensor. |
| Precondiciones | Sistema en funcionamiento normal. `sensor_task` (`apps/main.c`) no loguea `pres`/`mot` crudos directamente: el LED refleja el estado *confirmado* por `occupancy_manager` (con hasta 1000/5000 ms de antirrebote, ver TC-SYS-02 a 05), no los flags crudos en tiempo real. Para verificar `pres`/`mot` sin ese retardo, usar un firmware instrumentado que loguee el retorno de `Sths34pf80GetStatus` directamente (o `Sths34pf80GetRawSignals`, ver TC-BSENS-07). |
| Procedimiento | 1. Con el área vacía y sin movimiento, observar el log instrumentado durante 30 s.<br>2. Colocar una persona quieta frente al sensor (presencia sin movimiento notorio) y observar el log.<br>3. Agitar la mano frente al sensor (movimiento) y observar el log.<br>4. Retirar toda presencia y volver a observar. |
| Resultado esperado | `pres=0, mot=0` con el área vacía. `pres=1` cuando hay una persona frente al sensor (con o sin `mot`). `mot=1` durante el movimiento activo. Ambos flags vuelven a `0` al retirar la presencia — todo esto en tiempo real, ciclo a ciclo, independientemente del antirrebote que aplica luego `occupancy_manager` sobre el LED (ver TC-SYS-02 a 05). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-05 — Frecuencia de datos (`DataReady` según el ODR configurado)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que el flag `DRDY` (`Sths34pf80DataReady`) se activa con una periodicidad consistente con el ODR configurado en `apps/main.c` (`STHS_ODR_15Hz`, ≈ 66 ms). |
| Precondiciones | Firmware instrumentado para loguear con timestamp cada vez que `Sths34pf80DataReady` reporta `data_ready = true` (puede requerir una rama de prueba que llame a esta función en loop rápido, dado que el flujo normal de `sensor_task` no la usa). |
| Procedimiento | 1. Ejecutar el firmware de prueba durante al menos 5 s.<br>2. Medir el intervalo de tiempo entre eventos `DRDY` consecutivos. |
| Resultado esperado | El intervalo promedio entre eventos `DRDY` es de aproximadamente 66 ms (1/15 Hz), con una tolerancia razonable de jitter del sistema. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-06 — Sensibilidad ante los umbrales configurados

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar empíricamente el rango de detección del sensor con los umbrales por defecto (`PRESENCE_THS=200`, `MOTION_THS=100`) y documentar cómo varía al cambiar los umbrales (TC-BSENS-02). |
| Precondiciones | Sistema en funcionamiento normal, umbrales por defecto. Cinta métrica o distancias marcadas en el piso. |
| Procedimiento | 1. Con una persona quieta, probar la detección de presencia a 0.5 m, 1 m, 2 m y 3 m del sensor, registrando si `pres=1` en cada distancia.<br>2. Repetir con los umbrales reducidos (por ejemplo `(50, 20)`, ver TC-BSENS-02) y comparar el rango de detección. |
| Resultado esperado | El sensor detecta presencia de forma consistente dentro del rango típico del STHS34PF80 para el FOV y umbral configurados; documentar la distancia máxima real observada. Con umbrales menores, la sensibilidad aumenta (detecta a mayor distancia o con estímulos más débiles) de forma consistente con la teoría de funcionamiento del sensor. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BSENS-07 — Diagnóstico: señales crudas y relectura de la página embebida

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar las funciones de diagnóstico `Sths34pf80GetRawSignals` (TPRESENCE/TMOTION crudos, antes de compararlos contra los umbrales) y `Sths34pf80DebugReadEmbedded` (relectura de `PRESENCE_THS`/`MOTION_THS`/`ALGO_CONFIG` desde la página de funciones embebidas), usadas para depurar el algoritmo sin depender únicamente de `PRES_FLAG`/`MOT_FLAG`. |
| Precondiciones | Sensor inicializado (TC-BSENS-01), umbrales configurados (TC-BSENS-02). Firmware instrumentado que llame ambas funciones en loop y loguee los valores. |
| Procedimiento | 1. Con el área vacía, llamar `Sths34pf80GetRawSignals` varias veces y observar que `tpresence`/`tmotion` fluctúan alrededor de valores bajos, con `func_status_raw`/`ctrl0_raw` consistentes con `GetStatus`.<br>2. Colocar una persona frente al sensor y repetir, verificando que `tpresence`/`tmotion` suben de forma coherente con la detección.<br>3. Llamar `Sths34pf80DebugReadEmbedded` y verificar que `presence_ths`/`motion_ths` coinciden con los valores escritos por `Sths34pf80SetThresholds` (ver TC-BSENS-02) y que `algo_config` refleja `ALGO_CONFIG_SEL_ABS \| ALGO_CONFIG_COMP_TYPE` fijados por `Sths34pf80Init`. |
| Resultado esperado | Ambas funciones retornan `STHS_OK` y los valores leídos son coherentes con la configuración escrita y con el estímulo real aplicado al sensor. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
| 22/08/2026 | Se corrige la nota de TC-BSENS-02: la relectura byte a byte de AN5867 ya está implementada (`Sths34pf80DebugReadEmbedded`), solo falta automatizarla en `test_runner/`; se corrige TC-BSENS-04 (el log `raw pres=%u mot=%u` ya no existe; además el LED ahora refleja el estado confirmado por `occupancy_manager`, con antirrebote, no los flags crudos en tiempo real, por lo que la verificación de `pres`/`mot` requiere loguear `GetStatus` directamente); se agrega TC-BSENS-07 para las funciones de diagnóstico `GetRawSignals`/`DebugReadEmbedded` |
| 22/08/2026 | Se renombra `main/` a `apps/`; se actualizan las referencias a `apps/main.c` |
