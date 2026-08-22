#ifndef HAL_I2C_H
#define HAL_I2C_H

/** \brief Capa de abstracción del periférico I2C.
 *
 * Provee funciones genéricas para inicializar el bus I2C y realizar
 * lecturas/escrituras de registros. Aisla a las capas
 * superiores (BSP) del driver específico del ESP-IDF.
 *
 * @note Esta capa NO conoce el sensor: solo mueve bytes por el bus.
 *
 * @author Sosa Capelli Gabriel ivan
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 25/06/2026 | Document creation                                      |
 * | 27/06/2026 | Se agregan funciones de lectura/escritura de registros.|
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>

/*==================[macros]=================================================*/
#define HAL_I2C_OK         (0)    /**< Operacion exitosa */
#define HAL_I2C_ERROR      (-1)   /**< Error generico */

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el periférico I2C interno en los pines asignados.
 *
 * Configura el bus en modo maestro. Debe llamarse una sola vez antes
 * de cualquier transacción.
 *
 * @param i2c_num   Número de puerto I2C del microcontrolador.
 * @param sda_pin   Pin asignado a la línea SDA.
 * @param scl_pin   Pin asignado a la línea SCL.
 * @param clk_speed Frecuencia de reloj del bus en Hz.
 * @return HAL_I2C_OK si se inicializó correctamente, HAL_I2C_ERROR si no.
 */
int8_t HalI2cInit(uint8_t i2c_num, int sda_pin, int scl_pin, uint32_t clk_speed);

/**
 * @brief Escribe uno o más bytes en registros consecutivos de un esclavo.
 *
 * @param dev_addr  Dirección de 7 bits del esclavo.
 * @param reg_addr  Subdirección (registro) inicial.
 * @param data      Puntero a los datos a escribir.
 * @param len       Cantidad de bytes a escribir.
 * @return HAL_I2C_OK en éxito, HAL_I2C_ERROR en fallo.
 */
int8_t HalI2cWrite(uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len);

/**
 * @brief Lee uno o más bytes desde registros consecutivos de un esclavo.
 *
 * @param dev_addr  Dirección de 7 bits del esclavo.
 * @param reg_addr  Subdirección (registro) inicial.
 * @param data      Puntero al buffer de destino.
 * @param len       Cantidad de bytes a leer.
 * @return HAL_I2C_OK en éxito, HAL_I2C_ERROR en fallo.
 */
int8_t HalI2cRead(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

#endif /* #ifndef HAL_I2C_H */

/*==================[end of file]============================================*/
