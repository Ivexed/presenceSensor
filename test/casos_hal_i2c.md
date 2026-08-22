# Casos de prueba — `drivers/hal_i2c`

Verifican la API declarada en `drivers/hal_i2c/inc/hal_i2c.h`
(`HalI2cInit/Write/Read`) usando como DUT real el sensor STHS34PF80
conectado al bus (dirección `0x5A`, SDA = GPIO5, SCL = GPIO4, 400 kHz).

---

## TC-HI2C-01 — Inicialización del bus a la frecuencia configurada

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalI2cInit` deja el bus operativo a la frecuencia declarada por `apps/main.c` (`I2C_CLK_HZ = 400000`). |
| Precondiciones | Sensor conectado y alimentado. Osciloscopio o analizador lógico con puntas en SDA/SCL. |
| Procedimiento | 1. Flashear el firmware `presenceSensor` normal y reiniciar la placa.<br>2. Capturar con el analizador lógico un par de transacciones I2C sobre SDA/SCL durante el arranque (`Sths34pf80Init`).<br>3. Medir el período de los pulsos de reloj en SCL. |
| Resultado esperado | `HalI2cInit` retorna éxito. La frecuencia de SCL medida es ~400 kHz (± tolerancia del bus). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HI2C-02 — Lectura de un registro conocido del sensor (`WHO_AM_I`)

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalI2cRead` direcciona correctamente el dispositivo `0x5A` y devuelve el valor real del registro `WHO_AM_I`. |
| Precondiciones | Sensor conectado. Firmware normal o de prueba que llame `HalI2cRead(0x5A, WHO_AM_I_REG, &buf, 1)` y loguee el valor leído. |
| Procedimiento | 1. Encender la placa y observar el log de arranque de `Sths34pf80Init` (que ya realiza y valida esta lectura).<br>2. Confirmar el valor logueado. |
| Resultado esperado | El valor leído es `0xD3`, tal como espera `Sths34pf80Init` para continuar el arranque sin error. `HalI2cRead` retorna éxito. |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HI2C-03 — Escritura y verificación por relectura

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que `HalI2cWrite` escribe correctamente un registro del sensor, comprobando el valor por una relectura posterior. |
| Precondiciones | Sensor conectado. Se puede usar como escenario real la secuencia de `Sths34pf80SetThresholds`, que escribe y luego permite releer los registros de umbral en la página de funciones embebidas. |
| Procedimiento | 1. Ejecutar `Sths34pf80SetThresholds(200, 100)` (valor por defecto del firmware).<br>2. Inmediatamente después, releer los 4 bytes de umbral desde el registro de funciones embebidas (instrumentando el firmware para loguearlos).<br>3. Reconstruir los umbrales de 15 bits a partir de los bytes lo/hi leídos. |
| Resultado esperado | Los umbrales releídos coinciden exactamente con los escritos (presencia = 200, movimiento = 100). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## TC-HI2C-04 — Manejo de error ante dispositivo desconectado

| Campo | Detalle |
| :--- | :--- |
| Objetivo | Verificar que ante la ausencia del sensor (o una dirección I2C incorrecta) `HalI2cRead`/`HalI2cWrite` retornan error de forma controlada, sin bloquear el sistema. |
| Precondiciones | Placa encendida y firmware corriendo con el sensor conectado. |
| Procedimiento | 1. Con el sistema en funcionamiento normal, desconectar físicamente el sensor (línea SDA o alimentación del sensor).<br>2. Observar el comportamiento del `sensor_task` durante los siguientes ciclos (logs de `Sths34pf80GetStatus`).<br>3. Verificar que el sistema no se cuelga ni reinicia, y que retoma el funcionamiento normal al reconectar el sensor. |
| Resultado esperado | Las llamadas I2C fallan de forma controlada (timeout/NACK), el firmware loguea la advertencia correspondiente (`"Failed to read..."` según lo visto en `sensor_task`) y continúa el loop sin crashear. Al reconectar el sensor, la comunicación se restablece sin necesidad de reiniciar la placa (o, si requiere reinicio, documentarlo como observación). |
| Resultado obtenido | |
| Veredicto | ☐ OK ☐ NOK |
| Observaciones | |
| Ejecutado por / Fecha | |

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 28/07/2026 | Creación del documento |
