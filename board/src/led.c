/*==================[inclusions]=============================================*/
#include <stdbool.h>

#include "led.h"
#include "halLed.h"

/*==================[macros and definitions]=================================*/
#define LED_PRESENCE_RED    (0u)
#define LED_PRESENCE_GREEN  (255u)
#define LED_PRESENCE_BLUE   (0u)

#define LED_YELLOW_RED       (255u)
#define LED_YELLOW_GREEN     (255u)
#define LED_YELLOW_BLUE      (0u)

#define LED_MOTION_RED       (255u)
#define LED_MOTION_GREEN     (0u)
#define LED_MOTION_BLUE      (0u)

/*==================[internal data declaration]==============================*/
static bool led_ready = false;

/*==================[internal functions declaration]=========================*/

/*==================[internal data definition]===============================*/

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

/*==================[external functions definition]==========================*/

int8_t LedInit(int pin_num)
{
    (void)pin_num; /* El LED RGB direccionable de la placa usa un pin fijo (LED_PIN, ver halLed.h). */

    /* Delega la configuración del LED RGB direccionable en la HAL. */
    ledInit();
    led_ready = true;
    return LED_OK;
}

int8_t LedOn(void)
{
    if (!led_ready) {
        return LED_ERROR;
    }
    ledOn(LED_PRESENCE_RED, LED_PRESENCE_GREEN, LED_PRESENCE_BLUE);
    return LED_OK;
}

int8_t LedOff(void)
{
    if (!led_ready) {
        return LED_ERROR;
    }
    ledOff();
    return LED_OK;
}

int8_t LedPresence(void)
{
    if (!led_ready) {
        return LED_ERROR;
    }
    ledOn(LED_YELLOW_RED, LED_YELLOW_GREEN, LED_YELLOW_BLUE);
    return LED_OK;
}

int8_t LedMotion(void)
{
    if (!led_ready) {
        return LED_ERROR;
    }
    ledOn(LED_MOTION_RED, LED_MOTION_GREEN, LED_MOTION_BLUE);
    return LED_OK;
}

/*==================[end of file]============================================*/
