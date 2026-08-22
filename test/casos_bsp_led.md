# Casos de prueba — `board/led` (BSP del LED indicador)

Verifican la API declarada en `board/inc/led.h`: `LedInit/LedOn/LedOff`,
sobre el LED direccionable (WS2812) real de la placa, manejado internamente
a través de `hal_led`.

> Los códigos de retorno de `LedInit/LedOn/LedOff` (TC-BLED-01/02/03) y el
> `LED_ERROR` al usarlas antes de `LedInit` (TC-BLED-04) están automatizados
> en [test_runner/](test_runner/) (`test_bsp_led_before_init` y
> `test_bsp_led_lifecycle` en `test_runner/main/test_main.c`). La
> verificación visual del color y del apagado completo sigue siendo manual.

---

## TC-BLED-01 — Inicialización del LED

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedInit` deja el LED listo para operar (`led_ready = true`), sin parpadeos ni colores espurios durante la inicialización. |
| Precondiciones | Placa encendida, firmware `presenceSensor` normal. |
| Procedimiento | 1. Reiniciar la placa y observar visualmente el LED durante el arranque.<br>2. Repetir el reinicio 3 veces. |
| Resultado esperado | El LED permanece apagado (o en un estado neutro definido) inmediatamente después de `LedInit`, sin encendidos erráticos, en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BLED-02 — `LedOn` enciende en verde

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedOn()` enciende el LED en color verde puro (R=0, G=255, B=0), tal como indica el driver. |
| Precondiciones | LED inicializado (TC-BLED-01). |
| Procedimiento | 1. Invocar la condición que dispara `LedOn()` (área ocupada, ver TC-SYS-02) o llamarla directamente desde un firmware de prueba.<br>2. Observar el color del LED a simple vista.<br>3. (Opcional) Verificar el color con una cámara/sensor de color si se dispone de uno. |
| Resultado esperado | El LED se enciende en color verde, sin tinte rojo ni azul perceptible. `LedOn()` retorna éxito (no `LED_ERROR`). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BLED-03 — `LedOff` apaga completamente el LED

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedOff()` apaga completamente el LED, sin brillo residual. |
| Precondiciones | LED encendido (TC-BLED-02). |
| Procedimiento | 1. Invocar la condición que dispara `LedOff()` (área desocupada confirmada, ver TC-SYS-03) o llamarla directamente.<br>2. Observar el LED en un ambiente con poca luz para detectar brillo residual. |
| Resultado esperado | El LED queda completamente apagado. `LedOff()` retorna éxito. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BLED-04 — Manejo de error si se usa antes de `LedInit`

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedOn`/`LedOff` retornan `LED_ERROR` si se invocan antes de `LedInit`, sin provocar un comportamiento indefinido ni un reinicio de la placa. |
| Precondiciones | Firmware de prueba que llame `LedOn()` o `LedOff()` sin haber llamado antes a `LedInit()`. |
| Procedimiento | 1. Compilar una variante del firmware que omita la llamada a `LedInit()` en `app_main` y llame directamente `LedOn()`.<br>2. Observar el valor de retorno logueado y el comportamiento del sistema. |
| Resultado esperado | La función retorna `LED_ERROR` y el sistema no se cuelga ni reinicia. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
