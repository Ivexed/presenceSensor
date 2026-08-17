/*==================[inclusions]=============================================*/
#include "occupancy_manager.h"

/*==================[macros and definitions]=================================*/

/*==================[internal data declaration]==============================*/

/*==================[internal functions declaration]=========================*/

/*==================[internal data definition]===============================*/
static area_state_t  current_state   = AREA_VACANT;
static uint32_t      enter_persist_ms = OCCUPANCY_DEFAULT_ENTER_MS;
static uint32_t      exit_persist_ms  = OCCUPANCY_DEFAULT_EXIT_MS;

/* Marca temporal en la que cambió la condición cruda por última vez. */
static uint32_t      last_change_ms  = 0;
static uint8_t       last_raw_detect = 0;
static uint8_t       initialized     = 0;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

/*==================[external functions definition]==========================*/

void OccupancyInit(uint32_t enter_ms, uint32_t exit_ms)
{
    enter_persist_ms = enter_ms;
    exit_persist_ms  = exit_ms;
    current_state    = AREA_VACANT;
    last_change_ms   = 0;
    last_raw_detect  = 0;
    initialized      = 1;
}

area_state_t OccupancyUpdate(uint8_t presence_flag, uint8_t motion_flag, uint32_t current_time_ms)
{
    if (!initialized) {
        OccupancyInit(OCCUPANCY_DEFAULT_ENTER_MS, OCCUPANCY_DEFAULT_EXIT_MS);
    }

    /* Detección cruda: presencia O movimiento. */
    uint8_t raw_detect;

    if (presence_flag || motion_flag) {
        raw_detect = 1u;
    } else {
        raw_detect = 0u;
    }

    /* Si cambió la condición cruda, reinicia el cronómetro de persistencia. */
    if (raw_detect != last_raw_detect) {
        last_raw_detect = raw_detect;
        last_change_ms  = current_time_ms;
    }

    uint32_t elapsed = current_time_ms - last_change_ms;

    if (current_state == AREA_VACANT) {
        /* Para ocupar, la detección debe persistir enter_persist_ms. */
        if (raw_detect && elapsed >= enter_persist_ms) {
            current_state = AREA_OCCUPIED;
        }
    } else { /* AREA_OCCUPIED */
        /* Para vaciar, la ausencia debe persistir exit_persist_ms. */
        if (!raw_detect && elapsed >= exit_persist_ms) {
            current_state = AREA_VACANT;
        }
    }

    return current_state;
}

area_state_t OccupancyGetState(void)
{
    return current_state;
}

/*==================[end of file]============================================*/
