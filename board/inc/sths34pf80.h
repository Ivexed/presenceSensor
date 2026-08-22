#ifndef STHS34PF80_H
#define STHS34PF80_H

/** \brief Driver de placa (BSP) para el sensor IR de presencia STHS34PF80.
 *
 * Gestiona los registros internos del sensor. Tiene las secuencias del
 * datasheet: identificación, configuración de ODR y promediado,
 * escritura de umbrales/histeresis en la pagina de funciones embebidas,
 * reset de algoritmo y lectura de flags de presencia/movimiento.
 *
 * Inicializa internamente el bus I2C y el pin INT a través de la capa HAL, de
 * modo que la capa de Aplicación nunca llama directamente a la HAL.
 *
 * @note Dirección I2C del sensor: SAD = 1011010b = 0x5A (datasheet sección 5.1).
 *
 * @author Sosa Capelli Gabriel Ivan
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 25/06/2026 | Document creation                                      |
 * | 27/06/2026 | Init asume la configuración de bus I2C y pin INT       |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>

/*==================[macros]=================================================*/
#define STHS_I2C_ADDR       (0x5Au)  /**< SAD del sensor (1011010b) */
#define STHS_WHO_AM_I_VAL   (0xD3u)  /**< Valor esperado de WHO_AM_I (0Fh) */

#define STHS_OK             (0)
#define STHS_ERROR          (-1)

/*==================[typedef]================================================*/

/** \brief Tasas de salida (ODR) soportadas por la aplicación.
 *
 * Los valores corresponden al campo ODR[3:0] de CTRL1 (20h), Tabla 20.
 */
typedef enum {
    STHS_ODR_POWER_DOWN = 0, /**< Modo power-down */
    STHS_ODR_1Hz        = 3, /**< 1 Hz   (ODR[3:0]=0011) */
    STHS_ODR_15Hz       = 7  /**< 15 Hz  (ODR[3:0]=0111) */
} sths_odr_t;

/** \brief Configuración de hardware del sensor.
 *
 * Agrupa los paraametros de bajo nivel que el bsp delega en la hal, evitando
 * que la capa de app los maneje directamente.
 */
typedef struct {
    uint8_t  i2c_num;   /**< Número de puerto I2C del microcontrolador */
    int      sda_pin;   /**< Pin SDA */
    int      scl_pin;   /**< Pin SCL */
    uint32_t clk_speed; /**< Frecuencia del bus I2C en Hz */
    int      int_pin;   /**< Pin conectado a INT del sensor (-1 si no se usa) */
    uint8_t  i2c_addr;  /**< Dirección I2C del sensor (usar STHS_I2C_ADDR) */
    sths_odr_t odr;     /**< Tasa de salida deseada */
} sths_config_t;

/** \brief Prototipo del callback de interrupción del sensor. */
typedef void (*sths_int_callback_t)(void *args);

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el bus, el sensor y verifica su conexión.
 *
 * Inicializa el bus I2C vía HAL, verifica WHO_AM_I, reinicia el contenido OTP
 * (BOOT), fija el promediado de objeto (AVG_TMOS), rutea los flags al pin INT
 * y deja el sensor en modo continuo a la ODR indicada.
 *
 * @param config Puntero a la configuración de hardware del sensor.
 * @return STHS_OK si el sensor respondió y quedó configurado, STHS_ERROR si no.
 */
int8_t Sths34pf80Init(const sths_config_t *config);

/**
 * @brief Engancha un callback a la interrupción del pin INT del sensor.
 *
 * Configura el pin INT como entrada con interrupción por flanco ascendente
 * (la INT del sensor es activa-alta por defecto) a través de la HAL GPIO.
 *
 * @param callback Función a ejecutar en la interrupción (contexto ISR).
 * @param args     Argumento opaco pasado al callback.
 * @return STHS_OK en éxito, STHS_ERROR si no hay pin INT configurado o falla.
 */
int8_t Sths34pf80AttachInterrupt(sths_int_callback_t callback, void *args);

/**
 * @brief Configura los registros internos de umbral de sensibilidad.
 *
 * Escribe PRESENCE_THS y MOTION_THS en la página de funciones embebidas y
 * ejecuta el reset de algoritmo requerido tras modificar parámetros.
 *
 * @param presence_ths Umbral de presencia (15-bit sin signo).
 * @param motion_ths   Umbral de movimiento (15-bit sin signo).
 * @return STHS_OK en éxito, STHS_ERROR en fallo.
 */
int8_t Sths34pf80SetThresholds(uint16_t presence_ths, uint16_t motion_ths);

/**
 * @brief Consulta FUNC_STATUS para verificar detección estática o dinámica.
 *
 * @param presence_flag Salida: 1 si hay presencia, 0 si no.
 * @param motion_flag   Salida: 1 si hay movimiento, 0 si no.
 * @return STHS_OK en éxito, STHS_ERROR en fallo.
 */
int8_t Sths34pf80GetStatus(uint8_t *presence_flag, uint8_t *motion_flag);

/**
 * @brief Indica si hay un nuevo set de datos disponible (bit DRDY de STATUS).
 *
 * @param data_ready Salida: 1 si hay datos nuevos, 0 si no.
 * @return STHS_OK en éxito, STHS_ERROR en fallo.
 */
int8_t Sths34pf80DataReady(uint8_t *data_ready);

/**
 * @brief [Diagnostico] Lee TPRESENCE/TMOTION crudos (16-bit con signo, antes
 * de compararlos contra los umbrales). Sirve para verificar si el algoritmo
 * de movimiento efectivamente calcula una senial cuando hay estimulo, mas
 * alla de si MOT_FLAG llega a dispararse.
 *
 * @param tpresence       Salida: valor crudo de TPRESENCE (3Ah/3Bh).
 * @param tmotion         Salida: valor crudo de TMOTION (3Ch/3Dh).
 * @param func_status_raw Salida: byte crudo de FUNC_STATUS (25h), sin parsear.
 * @param ctrl0_raw       Salida: byte crudo de CTRL0 (17h), sin parsear.
 * @return STHS_OK en éxito, STHS_ERROR en fallo.
 */
int8_t Sths34pf80GetRawSignals(int16_t *tpresence, int16_t *tmotion, uint8_t *func_status_raw, uint8_t *ctrl0_raw);

/**
 * @brief [Diagnostico] Relee PRESENCE_THS/MOTION_THS/ALGO_CONFIG desde la
 * pagina de funciones embebidas para confirmar que lo que escribio
 * Sths34pf80SetThresholds/Init realmente quedo guardado en el sensor.
 *
 * @return STHS_OK en éxito, STHS_ERROR en fallo.
 */
int8_t Sths34pf80DebugReadEmbedded(uint16_t *presence_ths, uint16_t *motion_ths, uint8_t *algo_config);

#endif /* #ifndef STHS34PF80_H */

/*==================[end of file]============================================*/
