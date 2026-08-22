#ifndef HALLED_H
#define HALLED_H

/** \brief Capa de abstracción del LED RGB direccionable (WS2812) conectado a la placa.
 *
 * Envuelve el componente led_strip (RMT) para exponer una interfaz simple
 * de inicialización y control de color/apagado del LED indicador.
 *
 * @author Sosa Capelli Gabriel ivan
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 07/07/2026 | Document creation                                      |
 * | 08/07/2026 | Se agregan funciones de encendido/apagado y cambio de color. |
 * | 09/07/2026 | Se agregan funciones LedPresence y LedMotion.          |
 * | 10/07/2026 | Se agrega variable led_ready para controlar el estado del LED. |
 * | 20/08/2026 | Se actualiza la documentación y se corrigen errores menores. |

 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>

/*==================[macros]=================================================*/
#define LED_PIN (8) /**< Pin GPIO conectado al LED RGB  */

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el driver del LED RGB.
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
