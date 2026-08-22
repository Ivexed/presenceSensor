# Casos de prueba — Sistema completo (end-to-end)

Verifican el comportamiento integral descripto en `../README.md`: el sistema
`presenceSensor` corriendo sin instrumentación especial, sobre la placa
ESP32-C6-DevKitC-1 con el sensor STHS34PF80 y el LED indicador reales.

---

## TC-SYS-01 — Arranque limpio del sistema

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `app_main` inicializa sensor, umbrales, gestor de ocupación, LED e interrupción sin errores, y que el sistema queda en verde (`LED_INDICATOR_VACANT`) si no hay presencia. |
| Precondiciones | Área frente al sensor vacía. Firmware `presenceSensor` flasheado. |
| Procedimiento | 1. Encender/reiniciar la placa con el área vacía y el monitor serie abierto.<br>2. Revisar el log completo de arranque.<br>3. Repetir 3 veces. |
| Resultado esperado | No aparecen errores de I2C, `WHO_AM_I` inválido, ni fallas de configuración de umbrales/interrupción en el log. El LED enciende en verde (estado inicial fijado por `app_main` antes de crear `sensor_task`, ver `LedOn()` en `apps/main.c`) y permanece en verde mientras el área siga vacía. El sistema entra al loop de `sensor_task` normalmente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-02 — El LED confirma ocupación (amarillo) tras persistencia ≥ 1000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar el punto central de la especificación: el LED pasa de verde a amarillo/rojo recién cuando `occupancy_manager` confirma `AREA_OCCUPIED`, es decir, tras al menos `OCCUPANCY_DEFAULT_ENTER_MS` (1000 ms) de detección cruda sostenida (ver `sensor_task` en `apps/main.c`, que llama `OccupancyUpdate()` y solo cambia el LED según su resultado). |
| Precondiciones | Sistema arrancado, área vacía, LED en verde (TC-SYS-01). |
| Procedimiento | 1. Ingresar al campo de visión del sensor y permanecer quieto, de forma continua, más de 1 s (presencia sin movimiento notorio).<br>2. Cronometrar desde el ingreso hasta que el LED cambia de verde a amarillo. |
| Resultado esperado | El LED cambia a amarillo aproximadamente 1000 ms (± latencia de procesamiento/ODR) después del ingreso sostenido, consistente con TC-MOCC-02. El log reporta "Area ocupada (LED amarillo)". |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-03 — Distinción en tiempo real de rojo (movimiento) y apagado tras ausencia ≥ 5000 ms

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, una vez confirmada la ocupación, el LED distingue movimiento (rojo) de presencia sin movimiento (amarillo) en tiempo real, sin antirrebote adicional para esa distinción; y que el LED vuelve a verde recién cuando `occupancy_manager` confirma `AREA_VACANT`, tras `OCCUPANCY_DEFAULT_EXIT_MS` (5000 ms) de ausencia sostenida. |
| Precondiciones | Sistema con el LED en amarillo (ocupado, TC-SYS-02). |
| Procedimiento | 1. Con la ocupación ya confirmada (LED amarillo), agitar la mano frente al sensor y cronometrar hasta que el LED cambia a rojo; dejar de moverse y verificar que vuelve a amarillo sin demora perceptible.<br>2. Retirarse completamente del campo de visión y permanecer fuera de forma continua más de 5 s; cronometrar desde el egreso hasta que el LED apaga a verde. |
| Resultado esperado | El cambio amarillo↔rojo ocurre dentro de un ciclo de lectura del sensor (≈66 ms al ODR de 15 Hz, o hasta 200 ms si cae a polling), sin esperar ningún antirrebote adicional (logs "Movimiento detectado (LED rojo)" / "Area ocupada (LED amarillo)"). El LED vuelve a verde aproximadamente 5000 ms después del egreso sostenido, consistente con TC-MOCC-04 (log "Area vacante (LED verde)"). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-04 — Estabilidad ante tránsito breve (sin detenerse)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que una persona que simplemente pasa caminando frente al sensor, sin detenerse (presencia sostenida menor a 1 s), no hace cambiar de color al LED — el antirrebote de `occupancy_manager` filtra el transitorio antes de que llegue al LED. |
| Precondiciones | Sistema en verde (área vacía). |
| Procedimiento | 1. Caminar cruzando el campo de visión del sensor sin detenerse, a paso normal, 5 veces.<br>2. Observar el LED y el log en cada pasada. |
| Resultado esperado | El LED permanece en verde en las 5 pasadas; no se registra ningún log de cambio de color. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-05 — Estabilidad ante pérdida momentánea de señal estando ocupado

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, con la ocupación ya confirmada (LED amarillo o rojo), una interrupción breve de la detección (menor a 5 s) no hace volver el LED a verde antes de tiempo (evita parpadeo/flicker), gracias al antirrebote de salida de `occupancy_manager`. |
| Precondiciones | LED en amarillo o rojo (ocupación confirmada, TC-SYS-02/03). |
| Procedimiento | 1. Agacharse o moverse fuera del rango del sensor por ~2-3 s y volver a la posición original antes de los 5 s.<br>2. Repetir 3 veces. |
| Resultado esperado | El LED permanece en amarillo o rojo durante todo el proceso en las 3 repeticiones (no debe volver a verde y recolorear). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-06 — Funcionamiento con fallback por polling (sin interrupción HW)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que si la interrupción hardware del sensor no llega, `sensor_task` continúa funcionando correctamente gracias al timeout de polling (`POLL_FALLBACK_MS = 200`). |
| Precondiciones | Sistema en funcionamiento normal. Posibilidad de desconectar físicamente el cable del pin INT (GPIO6) sin afectar la alimentación ni el bus I2C del sensor. |
| Procedimiento | 1. Con el sistema corriendo, desconectar el cable del pin INT del sensor.<br>2. Repetir los escenarios de TC-SYS-02 y TC-SYS-03 (presencia y ausencia sostenidas) observando el comportamiento y la latencia.<br>3. Reconectar el pin INT al finalizar. |
| Resultado esperado | El sistema sigue detectando correctamente los cambios de ocupación (a través del timeout de 200 ms de `xSemaphoreTake`), aunque con una latencia levemente mayor y variable respecto al modo con interrupción. No se observan cuelgues ni pérdida de funcionalidad. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-07 — Ciclos repetidos y estabilidad prolongada

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar la consistencia del sistema ante uso prolongado y ciclos repetidos de ocupación/desocupación, sin degradación ni errores acumulados. |
| Precondiciones | Sistema en funcionamiento normal. |
| Procedimiento | 1. Repetir el ciclo completo "entrar y permanecer >1s / retirarse y permanecer >5s" al menos 5 veces consecutivas, registrando los tiempos de cada transición.<br>2. Dejar el sistema corriendo sin intervención durante al menos 10 minutos, alternando presencia real de forma periódica, monitoreando el log en busca de errores de comunicación I2C o reinicios inesperados (watchdog). |
| Resultado esperado | Los 5 ciclos muestran tiempos de transición consistentes entre sí (dentro de la tolerancia esperada por el ODR y el procesamiento). Durante los 10 minutos no se observan reinicios, errores de I2C recurrentes, ni bloqueos del sistema. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-08 — Trazabilidad por logs de consola

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que el sistema deja un registro consistente y útil por consola serie de cada cambio de color del LED, como evidencia de ejecución de las pruebas. |
| Precondiciones | Sistema en funcionamiento normal con monitor serie abierto y logging habilitado. |
| Procedimiento | 1. Ejecutar una secuencia con al menos 2 transiciones de color (por ejemplo verde→amarillo→verde).<br>2. Guardar/capturar el log completo de la secuencia (por ejemplo, redirigiendo la salida de `idf.py monitor` a un archivo). |
| Resultado esperado | El log contiene, de forma consistente con los eventos físicos reales y exactamente en los momentos de cada transición, las líneas "Area vacante (LED verde)", "Area ocupada (LED amarillo)" o "Movimiento detectado (LED rojo)" según corresponda (`ESP_LOGI` en `sensor_task`, `apps/main.c`). En caso de falla de lectura del sensor aparece "lectura de estado fallida" (`ESP_LOGW`). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
| 22/08/2026 | Se corrigen las líneas de log citadas en TC-SYS-08 (ya no existe "raw pres=%u mot=%u"; `sensor_task` loguea los cambios de color). Se detecta y corrige un defecto en `sensor_task` (`apps/main.c`): el LED coloreaba directamente según el sensor crudo sin pasar por `occupancy_manager`, dejando el antirrebote sin efecto visible; se corrige para que el LED siga el estado confirmado (verde=`AREA_VACANT`, amarillo/rojo=`AREA_OCCUPIED` con distinción de movimiento en tiempo real) y se reescriben TC-SYS-02 a 05 en consecuencia |
| 22/08/2026 | Se renombra `main/` a `apps/`; se actualizan las referencias a `apps/main.c` |
