#ifndef LED_H
#define LED_H

/** \brief Driver de placa (BSP) para el LED indicador de presencia.
 *
 * Maneja el LED RGB direccionable (WS2812) integrado en la placa
 * (ESP32-C6-DevKitC-1, GPIO8), delegando la inicialización y el control
 * de color en la capa HAL (hal_led), de modo que la capa de Aplicación
 * nunca llama directamente a la HAL.
 *
 * @author AyPSE 2026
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
 * @brief Inicializa el LED RGB direccionable de la placa y lo deja apagado.
 *
 * @param pin_num Sin uso: el LED RGB direccionable de la placa está en un
 *                pin fijo (ver LED_PIN en halLed.h). Se conserva el
 *                parámetro para no afectar a la capa de Aplicación.
 * @return LED_OK en éxito, LED_ERROR en fallo.
 */
int8_t LedInit(int pin_num);

/**
 * @brief Enciende el LED.
 *
 * @return LED_OK en éxito, LED_ERROR en fallo.
 */
int8_t LedOn(void);

/**
 * @brief Apaga el LED.
 *
 * @return LED_OK en éxito, LED_ERROR en fallo.
 */
int8_t LedOff(void);

#endif /* #ifndef LED_H */

/*==================[end of file]============================================*/
