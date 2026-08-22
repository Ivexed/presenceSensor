#ifndef LED_H
#define LED_H

/** \brief Driver de placa (BSP) para el LED indicador de presencia.
 *
 * Maneja el LED RGB WS2812 integrado en la placa
 * (ESP32-C6-DevKitC-1 en el GPIO8) como indicador de presencia y movimiento.
 *
 * @author Sosa Capelli Gabriel Ivan
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 27/06/2026 | Document creation                                      |
 * | 07/07/2026 | Migración de hal_gpio a hal_led (LED RGB direccionable) |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>

/*==================[macros]=================================================*/
#define LED_OK      (0)
#define LED_ERROR   (-1)

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el LED RGB de la placa y lo deja apagado.
 *
 * @param pin_num Sin uso: el LED RGB  de la placa está en un
 *                pin fijo. Se conserva el
 *                parámetro para no afectar a la capa de Aplicación.
 * @return LED_OK en éxito, LED_ERROR en fallo.
 */
int8_t LedInit(int pin_num);

/**
 * @brief Enciende el LED en verde puro.
 *
 * @return LED_OK en exito, LED_ERROR en fallo.
 */
int8_t LedOn(void);

/**
 * @brief Apaga el LED.
 *
 * @return LED_OK en exito, LED_ERROR en fallo.
 */
int8_t LedOff(void);

/**
 * @brief Enciende el LED en amarillo, indicador de presencia (sin movimiento).
 *
 * @return LED_OK en exito, LED_ERROR en fallo.
 */
int8_t LedPresence(void);

/**
 * @brief Enciende el LED en rojo, indicador de movimiento.
 *
 * @return LED_OK en exito, LED_ERROR en fallo.
 */
int8_t LedMotion(void);

#endif /* #ifndef LED_H */

/*==================[end of file]============================================*/
