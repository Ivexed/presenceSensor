# Arquitectura y Programación de Sistemas Embebidos

## presenceSensor

Sensor de presencia STHS34PF80 utilizando el ESP32-C6. Se utiliza tambien un LED indicador
se enciende mientras el área está ocupada y se apaga al confirmarse que el area esta desocupada.

## Estructura del proyecto

```
presenceSensor/
├── CMakeLists.txt        <- raíz del proyecto
├── sdkconfig.defaults
├── main/                 componente 'main'
│   ├── CMakeLists.txt
│   └── main.c
├── board/                componente 'board' (driver del sensor + LED indicador)
│   ├── CMakeLists.txt
│   ├── inc/sths34pf80.h, led.h
│   └── src/sths34pf80.c, sths34pf80_regs.h, led.c
├── drivers/              capa HAL
│   ├── hal_i2c/  (CMakeLists, inc/, src/)
│   └── hal_gpio/ (CMakeLists, inc/, src/; incluye los I/O)
└── middleware/           componente 'middleware'
    ├── CMakeLists.txt
    ├── inc/occupancy_manager.h
    └── src/occupancy_manager.c
```

## Módulos

### main (Aplicación)

- `app_main()`: inicializa sensor, umbrales, gestor de ocupación, LED e
  interrupción; crea `sensor_task`.
- `sensor_task()`: espera la INT (o cae a polling), lee el estado crudo del
  sensor, lo pasa por `OccupancyUpdate()` y prende/apaga el LED según el
  resultado.

### board (BSP)

- `sths34pf80.*` — Tiene las funciones: `Sths34pf80Init/AttachInterrupt/SetThresholds/GetStatus/
  DataReady`. Aqui se manejan los registros del sensor IR (umbrales, ODR, flags de
  presencia/movimiento) delegando el bus y el pin INT en la HAL.
- `led.*` — `LedInit/LedOn/LedOff`: enciende/apaga el LED indicador. La configuración y escritura del pin se maneja
en la HAL.

### middleware

- `occupancy_manager.*` — `OccupancyInit/OccupancyUpdate/OccupancyGetState`:
  antirrebote lógico que confirma presencia o no recién después de que
  la condición cruda persiste un tiempo mínimo, filtrando falsos disparos.

### drivers (HAL)

- `hal_i2c.*` — `HalI2cInit/Write/Read`: abstrae el bus I2C.
- `hal_gpio.*` — `HalGpioCfgInterrupt/Read/CfgOutput/Write`: abstrae pines
  GPIO de entrada (INT del sensor) y de salida (LED indicador).

### Manejo de capas
Flujo siemprse hacia abajo: app -> middleware/board -> HAL -> ESP-IDF.

#### Nota
Ajustá los pines en main/main.c según tu placa (incluye `LED_PIN`, el LED
que indica "área ocupada" mientras el estado de ocupación esté activo).

---

**Autor:** Sosa Capelli, Gabriel
