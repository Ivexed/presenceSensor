#ifndef OCCUPANCY_MANAGER_H
#define OCCUPANCY_MANAGER_H

/** \brief Capa Middleware - Gestor de ocupación con antirrebote logico.
 *
 * Procesa los flags crudos de presencia/movimiento del BSP mediante una
 * maquina de estados con persistencia temporal, evitando falsos disparos
 * por ruidos transitorios antes de confirmar una ocupación real.
 *
 * @note Capa de middleware: depende del BSP, no del hardware del MCU.
 *
 * @author Sosa Capelli Gabriel Ivan 2026
 *
 * @section changelog
 *
 * |   Date     | Description                                            |
 * |:----------:|:-------------------------------------------------------|
 * | 25/06/2026 | Document creation                                      |
 * | 26/07/2026 | Implementación del gestor de ocupación                 |
 *
 **/

/*==================[inclusions]=============================================*/
#include <stdint.h>

/*==================[macros]=================================================*/
#define OCCUPANCY_DEFAULT_ENTER_MS  (1000u) /**< Persistencia para ocupar */
#define OCCUPANCY_DEFAULT_EXIT_MS   (5000u) /**< Persistencia para vaciar */

/*==================[typedef]================================================*/

/** \brief Estado de ocupación del área. */
typedef enum {
    AREA_VACANT = 0, /**< Área desocupada */
    AREA_OCCUPIED    /**< Área ocupada */
} area_state_t;

/*==================[external data declaration]==============================*/

/*==================[external functions declaration]=========================*/

/**
 * @brief Inicializa el gestor de ocupación con tiempos de persistencia.
 *
 * @param enter_ms Tiempo (ms) que debe persistir detección para ocupar.
 * @param exit_ms  Tiempo (ms) sin detección para declarar vacante.
 */
void OccupancyInit(uint32_t enter_ms, uint32_t exit_ms);

/**
 * @brief Procesa los flags crudos del BSP considerando la ventana temporal.
 *
 * @param presence_flag  Flag de presencia del sensor (0/1).
 * @param motion_flag    Flag de movimiento del sensor (0/1).
 * @param current_time_ms Marca temporal actual en milisegundos.
 * @return Estado de ocupación confirmado tras el antirrebote.
 */
area_state_t OccupancyUpdate(uint8_t presence_flag, uint8_t motion_flag,
                             uint32_t current_time_ms);

/**
 * @brief Devuelve el último estado confirmado sin reprocesar.
 *
 * @return Estado de ocupación actual.
 */
area_state_t OccupancyGetState(void);

#endif /* #ifndef OCCUPANCY_MANAGER_H */

/*==================[end of file]============================================*/
