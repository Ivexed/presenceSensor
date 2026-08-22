#ifndef HAL_GPTIMER_H
#define HAL_GPTIMER_H

/** \brief Capa de abstracción del timer de propósito general (GPTimer).
 *
 * Provee marcas temporales en milisegundos.
 *
 * El timer se inicializa con resolución de 1 µs (1 MHz).
 *
 * @author Sosa Capelli Gabriel ivan
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 30/06/2026 | Document creation                                      |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>

/*==================[macros]=================================================*/
#define HAL_GPTIMER_OK      (0)   /**< Operación exitosa */
#define HAL_GPTIMER_ERROR   (-1)  /**< Error genérico */

/*==================[typedef]================================================*/

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el GPTimer con resolución de 1 µs.
 *
 * Idempotente: si ya fue inicializado retorna HAL_GPTIMER_OK sin reconfigurar.
 *
 * @return HAL_GPTIMER_OK en éxito, HAL_GPTIMER_ERROR en fallo.
 */
int8_t HalGpTimerInit(void);

/**
 * @brief Retorna el tiempo transcurrido desde la inicialización en milisegundos.
 *
 * @return Milisegundos transcurridos (uint32_t).
 */
uint32_t HalGpTimerGetMs(void);

/**
 * @brief Espera bloqueante por la cantidad de milisegundos indicada.
 *
 * Implementado como busy-wait sobre el contador de hardware. No cede el CPU
 * al scheduler. Adecuado solo para retardos cortos durante inicialización.
 *
 * @param ms Milisegundos a esperar (0 retorna inmediatamente).
 */
void HalGpTimerDelayMs(uint32_t ms);

#endif /* #ifndef HAL_GPTIMER_H */

/*==================[end of file]============================================*/
