/*==================[inclusions]=============================================*/
#include "hal_gpio.h"

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"

/*==================[macros and definitions]=================================*/

/*==================[internal data declaration]==============================*/
static const char *TAG = "hal_gpio";

/*==================[internal functions declaration]=========================*/
static gpio_int_type_t map_edge(hal_gpio_edge_t edge);

/*==================[internal data definition]===============================*/
static bool isr_service_installed = false;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/
static gpio_int_type_t map_edge(hal_gpio_edge_t edge)
{
    switch (edge) {
        case HAL_GPIO_EDGE_RISING:  return GPIO_INTR_POSEDGE;
        case HAL_GPIO_EDGE_FALLING: return GPIO_INTR_NEGEDGE;
        case HAL_GPIO_EDGE_BOTH:    return GPIO_INTR_ANYEDGE;
        default:                    return GPIO_INTR_POSEDGE;
    }
}

/*==================[external functions definition]==========================*/

int8_t HalGpioCfgInterrupt(int pin_num, hal_gpio_edge_t edge, bool pullup,
                           hal_gpio_isr_t isr_handler, void *args)
{
    if (pin_num < 0) {
        return HAL_GPIO_ERROR;
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin_num),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = pullup ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = map_edge(edge),
    };

    if (gpio_config(&io_conf) != ESP_OK) {
        ESP_LOGE(TAG, "fallo gpio_config en pin %d", pin_num);
        return HAL_GPIO_ERROR;
    }

    if (!isr_service_installed) {
        if (gpio_install_isr_service(0) != ESP_OK) {
            ESP_LOGE(TAG, "fallo install_isr_service");
            return HAL_GPIO_ERROR;
        }
        isr_service_installed = true;
    }

    if (isr_handler != NULL) {
        if (gpio_isr_handler_add(pin_num, isr_handler, args) != ESP_OK) {
            ESP_LOGE(TAG, "fallo isr_handler_add en pin %d", pin_num);
            return HAL_GPIO_ERROR;
        }
    }

    ESP_LOGI(TAG, "INT configurada en pin %d", pin_num);
    return HAL_GPIO_OK;
}

int8_t HalGpioRead(int pin_num)
{
    if (pin_num < 0) {
        return HAL_GPIO_ERROR;
    }
    return (int8_t)gpio_get_level((gpio_num_t)pin_num);
}

int8_t HalGpioCfgOutput(int pin_num, uint8_t initial_level)
{
    if (pin_num < 0) {
        return HAL_GPIO_ERROR;
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin_num),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };

    if (gpio_config(&io_conf) != ESP_OK) {
        ESP_LOGE(TAG, "fallo gpio_config (salida) en pin %d", pin_num);
        return HAL_GPIO_ERROR;
    }

    return HalGpioWrite(pin_num, initial_level);
}

int8_t HalGpioWrite(int pin_num, uint8_t level)
{
    if (pin_num < 0) {
        return HAL_GPIO_ERROR;
    }
    if (gpio_set_level((gpio_num_t)pin_num, level ? 1u : 0u) != ESP_OK) {
        return HAL_GPIO_ERROR;
    }
    return HAL_GPIO_OK;
}

/*==================[end of file]============================================*/
