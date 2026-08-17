# Casos de prueba — Sistema completo (end-to-end)

Verifican el comportamiento integral descripto en `../README.md`: el sistema
`presenceSensor` corriendo sin instrumentación especial, sobre la placa
ESP32-C6-DevKitC-1 con el sensor STHS34PF80 y el LED indicador reales.

---

## TC-SYS-01 — Arranque limpio del sistema

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `app_main` inicializa sensor, umbrales, gestor de ocupación, LED e interrupción sin errores, y que el sistema queda en `AREA_VACANT` con el LED apagado si no hay presencia. |
| Precondiciones | Área frente al sensor vacía. Firmware `presenceSensor` flasheado. |
| Procedimiento | 1. Encender/reiniciar la placa con el área vacía y el monitor serie abierto.<br>2. Revisar el log completo de arranque.<br>3. Repetir 3 veces. |
| Resultado esperado | No aparecen errores de I2C, `WHO_AM_I` inválido, ni fallas de configuración de umbrales/interrupción en el log. El LED permanece apagado. El sistema entra al loop de `sensor_task` normalmente en las 3 repeticiones. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-02 — Encendido del LED ante presencia sostenida

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar el punto central de la especificación: "el LED se enciende mientras el área está ocupada". |
| Precondiciones | Sistema arrancado, `AREA_VACANT`, LED apagado. |
| Procedimiento | 1. Ingresar al campo de visión del sensor y permanecer de forma continua más de 1 s.<br>2. Cronometrar desde el ingreso hasta que el LED enciende. |
| Resultado esperado | El LED enciende en verde dentro de un tiempo razonable posterior a 1000 ms desde el ingreso sostenido (consistente con TC-MOCC-02), y el log reporta "Area OCUPADA". |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-03 — Apagado del LED al confirmarse la desocupación

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar el segundo punto central de la especificación: "se apaga al confirmarse que el área está desocupada". |
| Precondiciones | Sistema en `AREA_OCCUPIED`, LED encendido (TC-SYS-02). |
| Procedimiento | 1. Retirarse completamente del campo de visión y permanecer fuera de forma continua más de 5 s.<br>2. Cronometrar desde el egreso hasta que el LED apaga. |
| Resultado esperado | El LED apaga dentro de un tiempo razonable posterior a 5000 ms desde el egreso sostenido (consistente con TC-MOCC-04), y el log reporta "Area VACANTE". |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-04 — Estabilidad ante tránsito breve (sin detenerse)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que una persona que simplemente pasa caminando frente al sensor, sin detenerse (presencia sostenida menor a 1 s), no enciende el LED. |
| Precondiciones | Sistema en `AREA_VACANT`. |
| Procedimiento | 1. Caminar cruzando el campo de visión del sensor sin detenerse, a paso normal, 5 veces.<br>2. Observar el LED y el log en cada pasada. |
| Resultado esperado | El LED no se enciende en ninguna de las 5 pasadas; el sistema permanece en `AREA_VACANT`. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-SYS-05 — Estabilidad ante pérdida momentánea de señal estando ocupado

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que, con el área ocupada, una interrupción breve de la detección (menor a 5 s) no apaga el LED antes de tiempo (evita parpadeo/flicker). |
| Precondiciones | Sistema en `AREA_OCCUPIED`, LED encendido. |
| Procedimiento | 1. Agacharse o moverse fuera del rango del sensor por ~2-3 s y volver a la posición original antes de los 5 s.<br>2. Repetir 3 veces. |
| Resultado esperado | El LED permanece encendido durante todo el proceso en las 3 repeticiones (no debe apagarse y volver a encender). |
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
| Objetivo | Verificar que el sistema deja un registro consistente y útil por consola serie de cada evento relevante (lecturas crudas y cambios de estado confirmados), como evidencia de ejecución de las pruebas. |
| Precondiciones | Sistema en funcionamiento normal con monitor serie abierto y logging habilitado. |
| Procedimiento | 1. Ejecutar una secuencia con al menos 2 transiciones de ocupación (entrada y salida).<br>2. Guardar/capturar el log completo de la secuencia (por ejemplo, redirigiendo la salida de `idf.py monitor` a un archivo). |
| Resultado esperado | El log contiene, de forma consistente con los eventos físicos reales, las líneas "raw pres=%u mot=%u" en cada ciclo y "Area OCUPADA"/"Area VACANTE" exactamente en los momentos de transición confirmada. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
