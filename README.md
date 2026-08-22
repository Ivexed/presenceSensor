# Arquitectura y Programación de Sistemas Embebidos 2026

## presenceSensor

Sensor de presencia STHS34PF80 utilizando el ESP32-C6. Un LED RGB direccionable (WS2812)
indica el estado de ocupación confirmado por el antirrebote lógico: verde cuando el área
está vacante, y una vez confirmada la ocupación, amarillo (presencia sin movimiento) o
rojo (movimiento) según el estado en tiempo real del sensor.

## Estructura del proyecto

```
presenceSensor/
├── CMakeLists.txt        <- raíz del proyecto
├── sdkconfig.defaults
├── apps/                 componente 'apps' (capa de Aplicación)
│   ├── CMakeLists.txt
│   └── main.c
├── board/                componente 'board' (driver del sensor + LED indicador)
│   ├── CMakeLists.txt
│   ├── inc/sths34pf80.h, led.h
│   └── src/sths34pf80.c, sths34pf80_regs.h, led.c
├── drivers/              capa HAL
│   ├── hal_i2c/     (CMakeLists, inc/, src/) — bus I2C
│   ├── hal_gpio/    (CMakeLists, inc/, src/) — entrada con interrupción (INT del sensor)
│   ├── hal_gptimer/ (CMakeLists, inc/, src/) — marcas de tiempo en ms (GPTimer, 1 µs de resolución)
│   └── hal_led/     (CMakeLists, inc/, src/) — LED RGB (WS2812)
└── middleware/           componente 'middleware'
    ├── CMakeLists.txt
    ├── inc/occupancy_manager.h
    └── src/occupancy_manager.c
```

## Módulos

### apps (Aplicación)

- `app_main()`: inicializa sensor, umbrales, gestor de ocupación, LED e
  interrupción; crea `sensor_task`.
- `sensor_task()`: espera la INT (o cae a polling), lee el estado crudo del
  sensor y lo pasa por `OccupancyUpdate()`. El LED sigue el estado confirmado
  por el antirrebote (verde = `AREA_VACANT`); una vez confirmada la ocupación,
  el color distingue en tiempo real entre movimiento (rojo) y presencia sin
  movimiento (amarillo), sin antirrebote adicional para esa distinción.

### board (BSP)

- `sths34pf80.*` — Tiene las funciones: `Sths34pf80Init/AttachInterrupt/SetThresholds/GetStatus/
  DataReady`, más las de diagnóstico `GetRawSignals` (lee TPRESENCE/TMOTION crudos) y
  `DebugReadEmbedded` (relee PRESENCE_THS/MOTION_THS/ALGO_CONFIG desde la página de funciones
  embebidas). Aqui se manejan los registros del sensor IR (umbrales, ODR, flags de
  presencia/movimiento) delegando el bus, el pin INT y los retardos de inicialización en la HAL
  (`hal_i2c`, `hal_gpio`, `hal_gptimer`).
- `led.*` — `LedInit/LedOn/LedOff/LedPresence/LedMotion`: enciende el LED indicador en verde,
  amarillo o rojo, o lo apaga. Delega el control del LED RGB direccionable en `hal_led`.

### middleware

- `occupancy_manager.*` — `OccupancyInit/OccupancyUpdate/OccupancyGetState`:
  antirrebote lógico que confirma presencia o no recién después de que
  la condición cruda persiste un tiempo mínimo, filtrando falsos disparos.
  `sensor_task` usa su resultado directamente para decidir si el LED muestra
  verde (vacante) o pasa a amarillo/rojo (ocupado) — ver nota en `apps` arriba.

### drivers (HAL)

- `hal_i2c.*` — `HalI2cInit/Write/Read`: abstrae el bus I2C.
- `hal_gpio.*` — `HalGpioCfgInterrupt/Read/CfgOutput/Write`: abstrae pines
  GPIO. En el uso actual solo maneja la entrada con interrupción del pin
  INT del sensor; la salida ya no la usa el LED (migró a `hal_led`).
- `hal_gptimer.*` — `HalGpTimerInit/GetMs/DelayMs`: marcas de tiempo en
  milisegundos (GPTimer de hardware a 1 µs de resolución) para el antirrebote
  del middleware y los retardos de inicialización del sensor.
- `hal_led.*` — `ledInit/ledOn/ledOff`: abstrae el LED RGB direccionable
  (WS2812) de la placa vía el componente `led_strip` (RMT).

### Manejo de capas
Flujo siemprse hacia abajo: app -> middleware/board -> HAL -> ESP-IDF.

#### Nota
Ajustá los pines en apps/main.c según tu placa (`SENSOR_INT_PIN`, pines I2C).
`LED_PIN` en `main.c` ya no se usa: el LED RGB de la placa está en un pin fijo
definido en `drivers/hal_led/inc/halLed.h` (`LED_PIN = 8`).

---

**Autor:** Sosa Capelli, Gabriel
