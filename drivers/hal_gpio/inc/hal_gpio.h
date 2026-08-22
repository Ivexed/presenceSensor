#ifndef HAL_GPIO_H
#define HAL_GPIO_H

/** \brief Abstracción de GPIO del microcontrolador.
 *
 * Ofrece configuración de un pin como entrada con interrupción (usado para
 * recibir la señal INT proveniente del sensor) y como salida digital simple
 * (usado por el BSP para manejar el LED indicador).
 *
 * @author Sosa Capelli Gabriel ivan
 *
 * @section changelog
 *
 * |   Fecha     | Descripcion                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 25/06/2026 | Inicio del desarrollo                                  |
 * | 27/06/2026 | Se agrega configuracion y escritura de salida digital  |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>

/*==================[macros]=================================================*/
#define HAL_GPIO_OK      (0)
#define HAL_GPIO_ERROR   (-1)

/*==================[typedef]================================================*/

/** \brief Flanco de disparo de la interrupción. */
typedef enum {
    HAL_GPIO_EDGE_RISING = 0,  /**< Flanco ascendente */
    HAL_GPIO_EDGE_FALLING,     /**< Flanco descendente */
    HAL_GPIO_EDGE_BOTH         /**< Ambos flancos */
} hal_gpio_edge_t;

/** \brief Prototipo del handler de interrupción de usuario. */
typedef void (*hal_gpio_isr_t)(void *args);

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Configura un pin GPIO como entrada y mapea una interrupción.
 *
 * Instala el servicio de interrupciones la primera vez que se invoca.
 *
 * @param pin_num     Número de pin GPIO.
 * @param edge        Flanco de disparo de la interrupcionn.
 * @param pullup      true para habilitar pull-up interno.
 * @param isr_handler Funcion a ejecutar en la interrupc(contexto ISR).
 * @param args        Argumento opaco pasado al handler.
 * @return            HAL_GPIO_OK en éxito, HAL_GPIO_ERROR en fallo.
 */
int8_t HalGpioCfgInterrupt(int pin_num, hal_gpio_edge_t edge, bool pullup,
                           hal_gpio_isr_t isr_handler, void *args);

/**
 * @brief lee el nivel lógico actual de un pin de entrada.
 *
 * @param pin_num numero de pin GPIO.
 * @return 0 o 1 segun el nivel; HAL_GPIO_ERROR si el pin es invalido.
 */
int8_t HalGpioRead(int pin_num);

/**
 * @brief Configura un pin GPIO como salida digital.
 *
 * @param pin_num       Numero de pin GPIO.
 * @param initial_level Nivel logico inicial (0 o 1).
 * @return HAL_GPIO_OK en éxito, HAL_GPIO_ERROR en fallo.
 */
int8_t HalGpioCfgOutput(int pin_num, uint8_t initial_level);

/**
 * @brief Escribe el nivel logico de un pin configurado como salida.
 *
 * @param pin_num Numero de pin GPIO.
 * @param level   Nivel logico a escribir (0 o 1).
 * @return HAL_GPIO_OK en exito, HAL_GPIO_ERROR en fallo.
 */
int8_t HalGpioWrite(int pin_num, uint8_t level);

#endif /* #ifndef HAL_GPIO_H */

/*==================[end of file]============================================*/
