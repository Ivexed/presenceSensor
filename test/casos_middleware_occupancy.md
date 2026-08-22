# Casos de prueba — `middleware/occupancy_manager`

Verifican la lógica de antirrebote declarada en
`middleware/inc/occupancy_manager.h`: `OccupancyInit/OccupancyUpdate/OccupancyGetState`,
con los tiempos por defecto usados en `apps/main.c`
(`OCCUPANCY_DEFAULT_ENTER_MS = 1000`, `OCCUPANCY_DEFAULT_EXIT_MS = 5000`).

`sensor_task` (`apps/main.c`) llama a `OccupancyUpdate()` en cada ciclo y usa
directamente su resultado para decidir el color del LED: verde mientras el
resultado es `AREA_VACANT`, y amarillo/rojo una vez que pasa a
`AREA_OCCUPIED` (el amarillo/rojo en sí se elige en tiempo real según
`mot`, sin antirrebote adicional para esa distinción — ver `casos_sistema.md`
TC-SYS-02/03). Por lo tanto, estas pruebas se ejecutan sobre el sistema real
completo (sensor + middleware + LED), generando los eventos crudos de
presencia/movimiento con una persona real frente al sensor y midiendo los
tiempos de reacción del LED con cronómetro y con las marcas de tiempo del
log serie — sin necesidad de instrumentación adicional.

---

## TC-MOCC-01 — Estado inicial `AREA_VACANT`

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, tras `OccupancyInit`, el estado inicial reportado es `AREA_VACANT` y el LED queda en verde. |
| Precondiciones | Área frente al sensor completamente vacía antes y durante el arranque. |
| Procedimiento | 1. Reiniciar la placa con el área vacía.<br>2. Observar el estado inicial del LED (ver también TC-SYS-01). |
| Resultado esperado | El sistema arranca en verde, sin necesidad de esperar ningún tiempo de antirrebote. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-02 — Confirmación de ocupación tras persistencia ≥ 1000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que la transición `AREA_VACANT → AREA_OCCUPIED` ocurre solo cuando la detección cruda (`pres` o `mot`) se mantiene continuamente por al menos 1000 ms. |
| Precondiciones | Sistema en `AREA_VACANT` (LED verde). Cronómetro y log serie con timestamps disponibles. |
| Procedimiento | 1. Colocarse frente al sensor y permanecer quieto e ininterrumpido durante al menos 3 s.<br>2. Medir con el log el instante en que se ingresa al campo de visión y el instante en que el LED cambia a amarillo/rojo y el log reporta "Area ocupada"/"Movimiento detectado" (ver TC-SYS-02/03).<br>3. Repetir 3 veces. |
| Resultado esperado | El LED cambia de color aproximadamente 1000 ms (± latencia de procesamiento/ODR) después de que la detección cruda se vuelve sostenida, de forma consistente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-03 — Filtrado de falso disparo por presencia breve (< 1000 ms)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que una detección cruda de corta duración (menor a 1000 ms) NO produce la transición a `AREA_OCCUPIED` (filtrado de falsos disparos). |
| Precondiciones | Sistema en `AREA_VACANT` (LED verde). |
| Procedimiento | 1. Pasar rápidamente la mano o cruzar el campo de visión del sensor de forma que la detección cruda dure claramente menos de 1 s.<br>2. Retirarse completamente y esperar unos segundos.<br>3. Repetir 5 veces con distintos tiempos de exposición breve. |
| Resultado esperado | En ninguno de los 5 intentos el LED cambia de color (permanece en verde) ni el log reporta "Area ocupada"/"Movimiento detectado"; el estado permanece en `AREA_VACANT` (ver también TC-SYS-04). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-04 — Confirmación de desocupación tras ausencia ≥ 5000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que la transición `AREA_OCCUPIED → AREA_VACANT` ocurre solo cuando la ausencia de detección cruda se mantiene continuamente por al menos 5000 ms. |
| Precondiciones | Sistema en `AREA_OCCUPIED` (LED amarillo/rojo, ver TC-MOCC-02). Cronómetro y log serie disponibles. |
| Procedimiento | 1. Retirarse completamente del campo de visión del sensor y permanecer fuera durante al menos 8 s.<br>2. Medir el instante del egreso y el instante en que el LED vuelve a verde y el log reporta "Area vacante" (ver TC-SYS-03).<br>3. Repetir 3 veces. |
| Resultado esperado | El LED vuelve a verde aproximadamente 5000 ms (± latencia de procesamiento/ODR) después de que la ausencia se vuelve sostenida, de forma consistente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-05 — Filtrado de falso vacío por ausencia breve (< 5000 ms)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, estando el área ocupada, una pérdida momentánea de la detección cruda (menor a 5000 ms — por ejemplo la persona se agacha o se mueve fuera de rango un instante) NO apaga (vuelve a verde) el LED. |
| Precondiciones | Sistema en `AREA_OCCUPIED` (LED amarillo/rojo). |
| Procedimiento | 1. Salir brevemente del campo de visión por ~2 s y volver a entrar antes de cumplir los 5 s.<br>2. Repetir 3 veces con distintos tiempos de ausencia breve (2 s, 3 s, 4.5 s). |
| Resultado esperado | El LED permanece en amarillo/rojo y el estado se mantiene `AREA_OCCUPIED` en los 3 casos, ya que la ausencia no alcanzó los 5000 ms continuos (ver también TC-SYS-05). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-06 — Auto-inicialización con valores por defecto

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que si `OccupancyUpdate` se invoca antes de `OccupancyInit`, el módulo se autoinicializa con los tiempos de persistencia por defecto en lugar de fallar o usar valores indeterminados. |
| Precondiciones | Requiere un firmware de prueba aislado (fuera del flujo normal de `apps/main.c`, que siempre inicializa antes de usar) que llame `OccupancyUpdate` directamente al arrancar, sin llamar antes a `OccupancyInit`. |
| Procedimiento | 1. Flashear el firmware de prueba.<br>2. Generar una detección sostenida de presencia y medir el tiempo hasta la confirmación de `AREA_OCCUPIED` (por ejemplo, logueando el resultado de `OccupancyUpdate()`/`OccupancyGetState()` en cada ciclo). |
| Resultado esperado | El tiempo de confirmación coincide con los valores por defecto documentados (`OCCUPANCY_DEFAULT_ENTER_MS = 1000`), demostrando que la autoinicialización tomó esos valores. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
| 22/08/2026 | Se corrige un defecto en `sensor_task` (`apps/main.c`) que dejaba el LED coloreando según el sensor crudo sin pasar por este antirrebote; restaurada la metodología original (verificación vía LED/log del sistema real, sin instrumentación adicional) |
| 22/08/2026 | Se renombra `main/` a `apps/`; se actualizan las referencias a `apps/main.c` |
