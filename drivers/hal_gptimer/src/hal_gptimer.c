/*==================[inclusions]=============================================*/
#include "hal_gptimer.h"

#include "driver/gptimer.h"
#include "esp_err.h"
#include "esp_log.h"

/*==================[macros and definitions]=================================*/
#define GPTIMER_RESOLUTION_HZ  (1000000U)  /* 1 MHz -> 1 µs por tick */

/*==================[internal data declaration]==============================*/
static const char *TAG = "hal_gptimer";

/*==================[internal functions declaration]=========================*/

/*==================[internal data definition]===============================*/
static gptimer_handle_t timer_handle    = NULL;
static bool             is_initialized  = false;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

/*==================[external functions definition]==========================*/

int8_t HalGpTimerInit(void)
{
    if (is_initialized) {
        return HAL_GPTIMER_OK;
    }

    gptimer_config_t timer_cfg = {
        .clk_src       = GPTIMER_CLK_SRC_DEFAULT,
        .direction     = GPTIMER_COUNT_UP,
        .resolution_hz = GPTIMER_RESOLUTION_HZ,
    };

    if (gptimer_new_timer(&timer_cfg, &timer_handle) != ESP_OK) {
        ESP_LOGE(TAG, "fallo al crear el GPTimer");
        return HAL_GPTIMER_ERROR;
    }

    if (gptimer_enable(timer_handle) != ESP_OK) {
        ESP_LOGE(TAG, "fallo al habilitar el GPTimer");
        gptimer_del_timer(timer_handle);
        timer_handle = NULL;
        return HAL_GPTIMER_ERROR;
    }

    if (gptimer_start(timer_handle) != ESP_OK) {
        ESP_LOGE(TAG, "fallo al iniciar el GPTimer");
        gptimer_disable(timer_handle);
        gptimer_del_timer(timer_handle);
        timer_handle = NULL;
        return HAL_GPTIMER_ERROR;
    }

    is_initialized = true;
    ESP_LOGI(TAG, "GPTimer listo (%u Hz)", GPTIMER_RESOLUTION_HZ);
    return HAL_GPTIMER_OK;
}

uint32_t HalGpTimerGetMs(void)
{
    if (!is_initialized) {
        return 0u;
    }
    uint64_t count = 0u;
    gptimer_get_raw_count(timer_handle, &count);
    return (uint32_t)(count / 1000U);
}

void HalGpTimerDelayMs(uint32_t ms)
{
    if (!is_initialized || ms == 0u) {
        return;
    }
    uint64_t start = 0u;
    gptimer_get_raw_count(timer_handle, &start);
    uint64_t target = start + (uint64_t)ms * 1000U;
    uint64_t now    = start;
    do {
        gptimer_get_raw_count(timer_handle, &now);
    } while (now < target);
}

/*==================[end of file]============================================*/
