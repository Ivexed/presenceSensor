# Casos de prueba — `middleware/occupancy_manager`

Verifican la lógica de antirrebote declarada en
`middleware/inc/occupancy_manager.h`: `OccupancyInit/OccupancyUpdate/OccupancyGetState`,
con los tiempos por defecto usados en `main.c`
(`OCCUPANCY_DEFAULT_ENTER_MS = 1000`, `OCCUPANCY_DEFAULT_EXIT_MS = 5000`).

Estas pruebas se ejecutan sobre el sistema real completo (sensor + middleware
+ LED), generando los eventos crudos de presencia/movimiento con una persona
real frente al sensor y midiendo los tiempos de reacción del LED con
cronómetro y con las marcas de tiempo del log serie.

---

## TC-MOCC-01 — Estado inicial `AREA_VACANT`

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, tras `OccupancyInit`, el estado inicial reportado es `AREA_VACANT` y el LED está apagado. |
| Precondiciones | Área frente al sensor completamente vacía antes y durante el arranque. |
| Procedimiento | 1. Reiniciar la placa con el área vacía.<br>2. Observar el estado inicial en el log y el LED. |
| Resultado esperado | El sistema arranca en `AREA_VACANT`, LED apagado, sin necesidad de esperar ningún tiempo de antirrebote. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-02 — Confirmación de ocupación tras persistencia ≥ 1000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que la transición `AREA_VACANT → AREA_OCCUPIED` ocurre solo cuando la detección cruda (`pres` o `mot`) se mantiene continuamente por al menos 1000 ms. |
| Precondiciones | Sistema en `AREA_VACANT`. Cronómetro y log serie con timestamps disponibles. |
| Procedimiento | 1. Colocarse frente al sensor y permanecer quieto e ininterrumpido durante al menos 3 s.<br>2. Medir con el log el instante en que `pres`/`mot` pasan a 1 de forma sostenida y el instante en que el log reporta "Area OCUPADA" (LED enciende).<br>3. Repetir 3 veces. |
| Resultado esperado | El LED enciende aproximadamente 1000 ms (± latencia de procesamiento/ODR) después de que la detección cruda se vuelve sostenida, de forma consistente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-03 — Filtrado de falso disparo por presencia breve (< 1000 ms)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que una detección cruda de corta duración (menor a 1000 ms) NO produce la transición a `AREA_OCCUPIED` (filtrado de falsos disparos). |
| Precondiciones | Sistema en `AREA_VACANT`. |
| Procedimiento | 1. Pasar rápidamente la mano o cruzar el campo de visión del sensor de forma que la detección cruda dure claramente menos de 1 s (verificable en el log de `pres`/`mot`).<br>2. Retirarse completamente y esperar unos segundos.<br>3. Repetir 5 veces con distintos tiempos de exposición breve. |
| Resultado esperado | En ninguno de los 5 intentos el sistema reporta "Area OCUPADA" ni enciende el LED; el estado permanece en `AREA_VACANT`. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-04 — Confirmación de desocupación tras ausencia ≥ 5000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que la transición `AREA_OCCUPIED → AREA_VACANT` ocurre solo cuando la ausencia de detección cruda se mantiene continuamente por al menos 5000 ms. |
| Precondiciones | Sistema en `AREA_OCCUPIED` (LED encendido, ver TC-MOCC-02). Cronómetro y log serie disponibles. |
| Procedimiento | 1. Retirarse completamente del campo de visión del sensor y permanecer fuera durante al menos 8 s.<br>2. Medir el instante en que `pres`/`mot` pasan a 0 de forma sostenida y el instante en que el log reporta "Area VACANTE" (LED apaga).<br>3. Repetir 3 veces. |
| Resultado esperado | El LED apaga aproximadamente 5000 ms (± latencia de procesamiento/ODR) después de que la ausencia se vuelve sostenida, de forma consistente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-05 — Filtrado de falso vacío por ausencia breve (< 5000 ms)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, estando el área ocupada, una pérdida momentánea de la detección cruda (menor a 5000 ms — por ejemplo la persona se agacha o se mueve fuera de rango un instante) NO apaga el LED. |
| Precondiciones | Sistema en `AREA_OCCUPIED` (LED encendido). |
| Procedimiento | 1. Salir brevemente del campo de visión por ~2 s y volver a entrar antes de cumplir los 5 s.<br>2. Verificar en el log que `pres`/`mot` bajaron a 0 momentáneamente pero el estado no cambió.<br>3. Repetir 3 veces con distintos tiempos de ausencia breve (2 s, 3 s, 4.5 s). |
| Resultado esperado | El LED permanece encendido y el estado se mantiene `AREA_OCCUPIED` en los 3 casos, ya que la ausencia no alcanzó los 5000 ms continuos. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-MOCC-06 — Auto-inicialización con valores por defecto

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que si `OccupancyUpdate` se invoca antes de `OccupancyInit`, el módulo se autoinicializa con los tiempos de persistencia por defecto en lugar de fallar o usar valores indeterminados. |
| Precondiciones | Requiere un firmware de prueba aislado (fuera del flujo normal de `main.c`, que siempre inicializa antes de usar) que llame `OccupancyUpdate` directamente al arrancar, sin llamar antes a `OccupancyInit`. |
| Procedimiento | 1. Flashear el firmware de prueba.<br>2. Generar una detección sostenida de presencia y medir el tiempo hasta la confirmación de `AREA_OCCUPIED`. |
| Resultado esperado | El tiempo de confirmación coincide con los valores por defecto documentados (`OCCUPANCY_DEFAULT_ENTER_MS = 1000`), demostrando que la autoinicialización tomó esos valores. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
