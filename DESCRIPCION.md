# Sensor de presencia — Idea de aplicación


## Alumno: Sosa Capelli Gabriel Ivan


## 1. Periférico y driver seleccionados

Como se menciono en el trabajo inicial, se seleccionó el **sensor de presencia y
movimiento infrarrojo STHS34PF80**, conectado al **ESP32-C6** por bus
**I2C**, con su pin de **INT** cableada a un GPIO para señalizar dato
disponible sin necesidad de realizar un "polling" constante. El driver del sensor
se implementa sobre la HAL de I2C y GPIO, y expone las operaciones de inicialización, 
configuración de umbrales, lectura de estado (flags de presencia/movimiento) y
enganche de la interrupción.

## 2. Aplicación 
 

Como aplicacion se propone, implementar un **prototipo de sensor de
movimiento con indicación lumínica de presencia y movimiento**.

- **Problema que resuelve:** en diferentes entornos (oficinas, pasillos,
  baños, aulas, depósitos) suele ser difícil saber a simple vista si el lugar está ocupado. 
  Esto provoca interrupciones constantes o un uso ineficiente de, por ejemplo, las luces u otros artefactos.
- **Función que cumple:** el sistema detecta la presencia
  y el movimiento de personas en el campo de visión del sensor y lo
  comunica en tiempo real mediante un LED indicador, sin intervención
  manual.
- **Opciones de uso específico:** cartel indicador de "ocupado / libre" para un
  ambiente individual, donde el LED, visible, informa el estado de ocupación en todo momento. 
  Además funciona como base para otros automatismos posteriores (encendido de luz, registro de
  uso del espacio, alertas o alarmas).

## 3. Elementos adicionales al periférico elegido

- **LED indicador (actuador)**, conectado a un GPIO de salida: se utiliza para comunicar
  visualmente el estado de ocupación. Se utilizo el LED RGB direccionable (WS2812) incorporado en la 
  placa de desarrollo. 
- **Otros sensores:** no se requieren para el alcance actual. El
  STHS34PF80 entrega tanto presencia como movimiento en un único
  dispositivo.
- **Módulos de comunicación:** no son necesarios para el alcance mínimo del
  prototipo (funciona de forma autónoma y local). Quedan como una posible
  extensión futura (por ejemplo, publicar el estado por Wi-Fi/BLE), pero no
  forman parte del sistema actualmente.

## 4. Capa de middleware

**Para esta apliacón que se presenta, se considera necesario la capa de middleware.** 
El sensor entrega flags crudos de presencia/movimiento que pueden generar 
falsos disparos ante ruido o tránsito breve frente al sensor. Por eso se incorpora una capa de
**middleware** que implementa un **antirrebote lógico con persistencia temporal**: solo confirma "área
ocupada" si la detección se sostiene un tiempo mínimo (~1 s (variable)), y solo
confirma "área vacía" si la ausencia de detección se sostiene otro tiempo
mínimo (~5 s (variable)). Esta lógica depende del BSP pero no del hardware del MCU,
por lo que corresponde a la capa de middleware y no a la aplicación ni al
BSP.

## 5. Diagrama en bloques

```mermaid
graph TD
    subgraph HW["Hardware del Prototipo"]
        SENSOR["STHS34PF80<br/><i>(Sensor IR)</i>"]
        MCU["ESP32-C6<br/><i>(Microcontrolador)</i>"]
        LED["LED Indicador<br/><i>(Actuador)</i>"]
    end
        SENSOR -->|"I2C (SDA / SCL)"| MCU
        SENSOR -->|"INT (GPIO, dato disponible)"| MCU
        MCU -->|"GPIO (ON/OFF)"| LED
  ```
    
- **Interfaz sensor ↔ MCU:** bus I2C para lectura/escritura de registros
  (configuración, umbrales, estado) más una línea GPIO de interrupción que
  avisa al MCU cuando hay un dato nuevo listo para leer (con *fallback* a
  polling si la interrupción no está disponible).
- **Interfaz MCU ↔ LED:** un GPIO de salida digital que enciende o apaga el
  LED RGB según el estado de ocupación confirmado.

## 6. Alcance mínimo

Se considera que el sistema alcanzo los minimos requerimientos cuando se logra:

1. Inicializar el sensor, configurar sus umbrales de presencia/movimiento y
   ademas engancha la interrupción (o cae a polling si esta no está disponible),
   y no presenta errores de comunicación I2C.
2. Con el área vacía, el LED permanezca apagado.
3. Ante presencia sostenida (>~1 s), el LED se encienda y el sistema
   reporte el cambio de estado.
4. Ante ausencia sostenida (>~5 s) tras haber estado ocupado, el LED se
   apague y el sistema reporte el cambio de estado.
5. Un tránsito breve frente al sensor (sin detenerse) o una pérdida
   momentánea de señal estando ocupado no provocan encendidos/apagados
   espurios del LED (sin parpadeo).
6. Cada lectura y cada cambio de estado quedan trazados por consola serie,
   como evidencia de funcionamiento.
