![Especialización en Sistemas Embebidos — Facultad de Ingeniería UNER](docs/fotos/banner.png)

# Arquitectura y Programación de Sistemas Embebidos 2026

## **Autor:** Ing. Sosa Capelli, Gabriel Ivan

### Sistema embebido para monitoreo y gestión de ocupación de espacios

Sistema de detección de presencia basado en el sensor térmico STHS34PF80 y el microcontrolador ESP32-C6. Se utilizó un LED RGB WS2812 como interfaz visual para representar el estado de ocupación determinado por el mecanismo de persistencia temporal. El indicador permanece en verde cuando el área se encuentra vacante y, una vez confirmada la ocupación, cambia a amarillo cuando se detecta presencia sin movimiento o a rojo cuando se detecta actividad en tiempo real.


[Video del sistema completo funcionando](https://drive.google.com/file/d/1Mx8pJFdcfHYLQ2Iuq4u1zc0PXYwtTldX/view?usp=sharing)

## Diagrama general del sistema

![Diagrama general del sistema: flujo desde el estímulo térmico, pasando por el sensor STHS34PF80, las capas de software del ESP32-C6 (Aplicación, Middleware, BSP, HAL Drivers), hasta el actuador LED RGB WS2812](docs/fotos/sistemageneral.png)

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

## Documentación adicional

- [Documento de idea del proyecto](docs/Idea_proyecto_SosaCapelli.pdf) — propuesta inicial que dio origen a este trabajo.
- [Plan de pruebas](test/README.md) — casos de prueba por módulo, software de test usado (`test_runner/`, firmware ESP-IDF que automatiza los casos verificables por software) y los parámetros/tiempos con los que se probó cada uno (umbrales del sensor, tiempos de antirrebote, ODR, etc.), más la matriz de trazabilidad contra esta especificación.
- [INFORME FINAL](docs/informe_Sistema%20embebido%20para%20monitoreo%20y%20gestión%20de%20ocupación%20de%20espacios.pdf) - informe final de todo lo desarrollado.
- [Resultado de pruebas](test/test_results.md) — log real de una ejecución del firmware de `test_runner/` sobre la placa (9 OK / 0 FAIL).

## Imagenes

| | |
| :---: | :---: |
| ![Sensor STHS34PF80](docs/fotos/foto_sensor_ST.jpeg) | ![Sistema en reposo, LED verde](docs/fotos/sistema_verde.jpeg) |
| *Sensor de presencia STHS34PF80 (breakout SparkFun/Qwiic) conectado al ESP32-C6* | *Sistema en reposo: área vacante, LED en verde* |
| ![Sistema detectando movimiento, LED en rojo/amarillo](docs/fotos/Sistema_amarillo.jpeg) | ![Log de consola con las transiciones del LED](docs/fotos/log_info.jpeg) |
| *Sistema con detección activa: LED alternando entre amarillo (presencia) y rojo (movimiento)* | *Log real por consola serie mostrando "Area ocupada (LED amarillo)" / "Movimiento detectado (LED rojo)" / "Area vacante (LED verde)"* |

---


