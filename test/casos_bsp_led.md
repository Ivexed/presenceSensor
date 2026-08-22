# Casos de prueba — `board/led` (BSP del LED indicador)

Verifican la API declarada en `board/inc/led.h`:
`LedInit/LedOn/LedOff/LedPresence/LedMotion`, sobre el LED direccionable
(WS2812) real de la placa, manejado internamente a través de `hal_led`.

> En el flujo normal de `apps/main.c` (`sensor_task`), el LED alterna entre
> `LedOn()` (verde, área vacante confirmada) y, una vez confirmada la
> ocupación por el antirrebote de `occupancy_manager`, `LedPresence()`
> (amarillo, presencia sin movimiento) o `LedMotion()` (rojo, movimiento,
> distinguido en tiempo real) — ver TC-SYS-02/03. `LedOff()` no se invoca
> durante la operación normal; se verifica de forma aislada (TC-BLED-03) y
> es la usada por `test_runner/` antes de `LedInit` (TC-BLED-04).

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
| Procedimiento | 1. Llamar `LedOff()` directamente desde un firmware de prueba (`apps/main.c` no la invoca en su flujo normal, ver nota arriba; `test_runner/` sí la ejercita en `test_bsp_led_before_init`, pero antes de `LedInit`).<br>2. Observar el LED en un ambiente con poca luz para detectar brillo residual. |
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

## TC-BLED-05 — `LedPresence` enciende en amarillo

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedPresence()` enciende el LED en amarillo (R=255, G=255, B=0), indicador de presencia sin movimiento. |
| Precondiciones | LED inicializado (TC-BLED-01). |
| Procedimiento | 1. Provocar la condición que dispara `LedPresence()` en `sensor_task` (presencia sostenida ≥1000 ms frente al sensor sin movimiento, hasta que `occupancy_manager` confirma la ocupación, ver TC-SYS-02) o llamarla directamente desde un firmware de prueba.<br>2. Observar el color del LED a simple vista. |
| Resultado esperado | El LED se enciende en amarillo, sin tinte azul perceptible. `LedPresence()` retorna éxito (no `LED_ERROR`). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-BLED-06 — `LedMotion` enciende en rojo

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `LedMotion()` enciende el LED en rojo puro (R=255, G=0, B=0), indicador de movimiento. |
| Precondiciones | LED inicializado (TC-BLED-01). |
| Procedimiento | 1. Con la ocupación ya confirmada (LED en amarillo, ver TC-BLED-05), provocar la condición que dispara `LedMotion()` en `sensor_task` (movimiento real frente al sensor, `mot=1`, ver TC-SYS-03) o llamarla directamente desde un firmware de prueba.<br>2. Observar el color del LED a simple vista. |
| Resultado esperado | El LED se enciende en rojo, sin tinte verde ni azul perceptible. `LedMotion()` retorna éxito (no `LED_ERROR`). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
| 22/08/2026 | Se corrige TC-BLED-03 (`LedOff` ya no se invoca en el flujo normal de `apps/main.c`); se agregan TC-BLED-05/06 (`LedPresence`/`LedMotion`, usadas por `sensor_task` para el indicador tricolor) |
