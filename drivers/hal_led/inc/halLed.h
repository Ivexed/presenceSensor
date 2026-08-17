#ifndef HALLED_H
#define HALLED_H

/** \brief Abstracción del LED RGB direccionable (WS2812) conectado a la placa.
 *
 * Envuelve el componente led_strip (RMT) para exponer una interfaz simple
 * de inicialización y control de color/apagado del LED indicador.
 *
 * @author AyPSE 2026
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 07/07/2026 | Document creation                                      |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>

/*==================[macros]=================================================*/
#define LED_PIN (8) /**< Pin GPIO conectado al LED RGB direccionable */

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el driver del LED RGB direccionable.
 */
void ledInit(void);

/**
 * @brief Enciende el LED con el color indicado.
 *
 * @param red  Componente roja (0-255).
 * @param grn  Componente verde (0-255).
 * @param blue Componente azul (0-255).
 */
void ledOn(uint8_t red, uint8_t grn, uint8_t blue);

/**
 * @brief Apaga el LED.
 */
void ledOff(void);

#endif /* #ifndef HALLED_H */

/*==================[end of file]============================================*/
