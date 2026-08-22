# Casos de prueba — `drivers/hal_gptimer`

Verifican la API declarada en `drivers/hal_gptimer/inc/hal_gptimer.h`:
`HalGpTimerInit/GetMs/DelayMs`, usada por `apps/main.c` (marca de tiempo para el
antirrebote de `occupancy_manager`) y por `board/sths34pf80.c` (retardos de
inicialización: reboot OTP y escritura de la página de funciones embebidas).

---

## TC-HGPT-01 — Inicialización idempotente

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpTimerInit` deja el GPTimer corriendo a 1 µs de resolución y que llamadas repetidas no reconfiguran el hardware (retornan `HAL_GPTIMER_OK` sin efecto). |
| Precondiciones | Firmware de prueba (o `presenceSensor`/`test_runner` normales, que ya llaman a `HalGpTimerInit` indirectamente vía `Sths34pf80Init`). |
| Procedimiento | 1. Llamar `HalGpTimerInit()` y verificar que retorna `HAL_GPTIMER_OK`.<br>2. Llamar `HalGpTimerInit()` una segunda y tercera vez seguidas.<br>3. Verificar con `HalGpTimerGetMs()` que el contador sigue avanzando con normalidad después de las llamadas repetidas (no se reinició a 0). |
| Resultado esperado | Las tres llamadas retornan `HAL_GPTIMER_OK`. El contador de milisegundos no se reinicia entre llamadas repetidas a `HalGpTimerInit`. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPT-02 — `HalGpTimerGetMs` avanza de forma consistente con el tiempo real

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpTimerGetMs()` refleja el tiempo real transcurrido desde la inicialización, dentro de una tolerancia razonable. |
| Precondiciones | `HalGpTimerInit()` ya ejecutado. Cronómetro externo o timestamps del log serie. |
| Procedimiento | 1. Loguear `HalGpTimerGetMs()` apenas arranca el sistema.<br>2. Loguear `HalGpTimerGetMs()` nuevamente tras esperar ~10 s con un `vTaskDelay`.<br>3. Comparar la diferencia entre ambas lecturas contra los ~10000 ms esperados, y contra un cronómetro externo. |
| Resultado esperado | La diferencia entre las dos lecturas de `HalGpTimerGetMs()` coincide con el tiempo real transcurrido (± jitter del scheduler de FreeRTOS, del orden de milisegundos). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HGPT-03 — `HalGpTimerDelayMs` bloquea por el tiempo solicitado

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalGpTimerDelayMs` es un busy-wait que bloquea aproximadamente el tiempo pedido, tal como lo requieren los retardos de inicialización del sensor (`BOOT_TIME_MS`, `EMB_WRITE_DELAY_MS` en `board/src/sths34pf80.c`), y que `ms = 0` retorna de inmediato. |
| Precondiciones | `HalGpTimerInit()` ya ejecutado. |
| Procedimiento | 1. Medir con `HalGpTimerGetMs()` antes y después de `HalGpTimerDelayMs(0)`; verificar que la diferencia es ~0.<br>2. Medir antes y después de `HalGpTimerDelayMs(100)`; verificar que la diferencia es ~100 ms.<br>3. Repetir el paso 2 tres veces para chequear consistencia. |
| Resultado esperado | `HalGpTimerDelayMs(0)` retorna inmediatamente (diferencia ~0 ms). `HalGpTimerDelayMs(100)` bloquea ~100 ms (± unos pocos µs/ms, al ser busy-wait sobre hardware) en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 22/08/2026 | Creación del documento (driver agregado tras la migración del antirrebote y los retardos de inicialización del sensor a `hal_gptimer`) |
