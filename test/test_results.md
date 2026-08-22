# test_results

Log de consola de una ejecución real de [test_runner/](test_runner/) sobre la
placa ESP32-C6-DevKitC-1 (ver [README.md](README.md) para el detalle de qué
verifica cada caso automatizado).

- **Firmware:** `hw_test` (`test_runner/`), versión `5aeb7e8-dirty`
- **Compilado:** 20/08/2026 21:35:39
- **ESP-IDF:** v6.0.1
- **Resultado:** 9 OK / 0 FAIL

## Log completo

```
I (23) boot: ESP-IDF v6.0.1 2nd stage bootloader
I (24) boot: compile time Aug 20 2026 21:35:49
I (24) boot: chip revision: v0.2
I (24) boot: efuse block revision: v0.3
I (27) boot.esp32c6: SPI Speed      : 80MHz
I (31) boot.esp32c6: SPI Mode       : DIO
I (35) boot.esp32c6: SPI Flash Size : 2MB
I (39) boot: Enabling RNG early entropy source...
I (43) boot: Partition Table:
I (46) boot: ## Label            Usage          Type ST Offset   Length
I (52) boot:  0 nvs              WiFi data        01 02 00009000 00006000
I (58) boot:  1 phy_init         RF data          01 01 0000f000 00001000
I (65) boot:  2 factory          factory app      00 00 00010000 00100000
I (72) boot: End of partition table
I (75) esp_image: segment 0: paddr=00010020 vaddr=42020020 size=0c0d4h ( 49364) map
I (92) esp_image: segment 1: paddr=0001c0fc vaddr=40800000 size=03f1ch ( 16156) load
I (96) esp_image: segment 2: paddr=00020020 vaddr=42000020 size=1c8f8h (116984) map
I (119) esp_image: segment 3: paddr=0003c920 vaddr=40803f1c size=082d0h ( 33488) load
I (129) boot: Loaded app from partition at offset 0x10000
I (130) boot: Disabling RNG early entropy source...
I (139) cpu_start: Unicore app
I (148) cpu_start: GPIO 17 and 16 are used as console UART I/O pins
I (148) cpu_start: Pro cpu start user code
I (149) cpu_start: cpu freq: 160000000 Hz
I (150) app_init: Application information:
I (154) app_init: Project name:     hw_test
I (158) app_init: App version:      5aeb7e8-dirty
I (163) app_init: Compile time:     Aug 20 2026 21:35:39
I (168) app_init: ELF file SHA256:  d4454d080...
I (172) app_init: ESP-IDF:          v6.0.1
I (176) efuse_init: Min chip rev:     v0.0
I (180) efuse_init: Max chip rev:     v0.99 
I (184) efuse_init: Chip rev:         v0.2
I (187) heap_init: Initializing. RAM available for dynamic allocation:
I (194) heap_init: At 4080D280 len 0006F390 (444 KiB): RAM
I (199) heap_init: At 4087C610 len 00002F54 (11 KiB): RAM
I (204) heap_init: At 50000000 len 00003FE8 (15 KiB): RTCRAM
I (210) spi_flash: detected chip: generic
I (213) spi_flash: flash io: dio
W (216) spi_flash: Detected size(8192k) larger than the size in the binary image header(2048k). Using the size in the binary image header.
I (229) sleep_gpio: Configure to isolate all GPIO pins in sleep state
I (235) sleep_gpio: Enable automatic switching of GPIO sleep configuration
I (241) coexist: coex firmware version: b00e8cb
I (245) coexist: coexist rom version 5b8dcfa
I (250) main_task: Started on CPU0
I (250) main_task: Calling app_main()
I (260) hw_test: === Test de hardware presenceSensor: hal_i2c / hal_gpio / BSP ===
I (260) hw_test: --- TC-BLED-04: LedOn/LedOff antes de LedInit ---
I (260) hw_test: [PASS] TC-BLED-04 uso antes de LedInit
I (270) hal_i2c: bus I2C 0 listo (SDA=5 SCL=4 400000 Hz)
I (270) hw_test: --- TC-HI2C-02: lectura de WHO_AM_I ---
I (280) hw_test: WHO_AM_I leido = 0xD3 (esperado 0xD3)
I (280) hw_test: [PASS] TC-HI2C-02 WHO_AM_I
I (290) hw_test: --- TC-HI2C-03: escritura y relectura de AVG_TRIM ---
I (290) hw_test: AVG_TRIM original = 0x02
I (300) hw_test: AVG_TRIM escrito = 0x05, releido = 0x05
I (300) hw_test: [PASS] TC-HI2C-03 write/read roundtrip
I (310) hw_test: AVG_TRIM restaurado = 0x02 (releido 0x02)
I (310) hw_test: --- TC-HGPIO-06: manejo de pin_num invalido ---
I (320) hw_test: [PASS] TC-HGPIO-06 pin invalido
I (320) hw_test: --- TC-HGPIO-04/05: salida y lectura por loopback ---
W (330) hw_test: Requiere un jumper entre GPIO2 (salida) y GPIO3 (entrada)
I (340) hal_gpio: INT configurada en pin 3
I (350) hw_test: escrito=0 leido=0
I (360) hw_test: escrito=1 leido=1
I (370) hw_test: escrito=0 leido=0
I (380) hw_test: escrito=1 leido=1
I (390) hw_test: escrito=1 leido=1
I (400) hw_test: escrito=0 leido=0
I (400) hw_test: [PASS] TC-HGPIO-04/05 loopback
I (400) hw_test: --- TC-BSENS-01: inicializacion del sensor via BSP ---
I (400) hal_gptimer: GPTimer listo (1000000 Hz)
I (410) sths34pf80: sensor OK (WHO_AM_I=0xD3)
I (410) hw_test: AVG_TRIM=0x02 (esperado 0x02) CTRL3=0x1E (esperado 0x1E)
I (410) hw_test: [PASS] TC-BSENS-01 init sensor (BSP)
I (420) hw_test: --- TC-BSENS-01: enganche de interrupcion (AttachInterrupt) ---
I (420) hal_gpio: INT configurada en pin 6
I (430) hw_test: [PASS] TC-BSENS-01 AttachInterrupt
I (430) hw_test: --- TC-BSENS-02: configuracion de umbrales (SetThresholds) ---
I (450) hw_test: sensor responde tras reset_algo: si (pres=0 mot=0)
I (450) hw_test: [PASS] TC-BSENS-02 SetThresholds (sin releido)
I (450) hw_test: --- TC-BLED-01/02/03: LedInit/LedOn/LedOff ---
I (2060) hw_test: [PASS] TC-BLED-01/02/03 ciclo LED
I (2060) hw_test: === Resumen: 9 OK / 0 FAIL ===
```

## Changelog

| Fecha | Descripción |
| :---: | :--- |
| 22/08/2026 | Creación del documento, primera ejecución real de `test_runner/` registrada |
