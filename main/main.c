/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"

#include "hal_gptimer.h"
#include "sths34pf80.h"
#include "occupancy_manager.h"
#include "led.h"

/*==================[macros and definitions]=================================*/
#define I2C_PORT_NUM      (0)
#define I2C_SDA_PIN       (5)
#define I2C_SCL_PIN       (4)
#define I2C_CLK_HZ        (400000)

#define SENSOR_INT_PIN    (6)    /* pin conectado a INT del sensor */

#define LED_PIN           (8)   /* pin conectado al LED indicador de presencia */

#define PRESENCE_THS      (200)  /* default datasheet (00C8h) */
#define MOTION_THS        (100)

#define POLL_FALLBACK_MS  (200)  /* si la INT no llega, se sondea igual */
#define SENSOR_TASK_STACK (4096)
#define SENSOR_TASK_PRIO  (5)

/*==================[internal data declaration]==============================*/
static const char *TAG = "app";

/*==================[internal functions declaration]=========================*/
static void sensor_isr(void *arg);
static void sensor_task(void *arg);
static uint32_t now_ms(void);

/*==================[internal data definition]===============================*/
static SemaphoreHandle_t int_sem = NULL;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

/** \brief ISR del pin INT: solo libera el semáforo (trabajo mínimo en ISR). */
static void IRAM_ATTR sensor_isr(void *arg)
{
    (void)arg;
    BaseType_t hp_task_woken = pdFALSE;
    xSemaphoreGiveFromISR(int_sem, &hp_task_woken);
    if (hp_task_woken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

static uint32_t now_ms(void)
{
    return HalGpTimerGetMs();
}

/** \brief Task principal: espera INT o cae a polling, y actualiza ocupación. */
static void sensor_task(void *arg)
{
    (void)arg;
    area_state_t prev = AREA_VACANT;

    for (;;) {
        /* Espera la interrupción; si vence el timeout, hace polling igual.
         * Esto implementa "INT con fallback a polling". */
        (void)xSemaphoreTake(int_sem, pdMS_TO_TICKS(POLL_FALLBACK_MS));

        uint8_t pres = 0, mot = 0;
        if (Sths34pf80GetStatus(&pres, &mot) != STHS_OK) {
            ESP_LOGW(TAG, "lectura de estado fallida");
            continue;
        }

        /* Traza de cada lectura cruda (no solo en los cambios), para ver el
         * comportamiento del sensor en tiempo real, ej. durante el arranque. */
        ESP_LOGI(TAG, "raw pres=%u mot=%u", pres, mot);

        area_state_t state = OccupancyUpdate(pres, mot, now_ms());

        if (state != prev) {
            ESP_LOGI(TAG, "Area %s (pres=%u mot=%u)",
                     (state == AREA_OCCUPIED) ? "OCUPADA" : "VACANTE",
                     pres, mot);
            /* LED prendido mientras el área esté ocupada; apagado si está vacante. */
            if (state == AREA_OCCUPIED) {
                LedOn();
            } else {
                LedOff();
            }
            prev = state;
        }
    }
}

/*==================[external functions definition]==========================*/

void app_main(void)
{
    ESP_LOGI(TAG, "Iniciando STHS34PF80");

    int_sem = xSemaphoreCreateBinary();
    if (int_sem == NULL) {
        ESP_LOGE(TAG, "no se pudo crear el semáforo");
        return;
    }

    /* La Aplicación solo conoce la configuración deseada; el BSP se encarga
     * de inicializar el bus I2C y el sensor a través de la HAL. */
    sths_config_t sensor_cfg = {
        .i2c_num   = I2C_PORT_NUM,
        .sda_pin   = I2C_SDA_PIN,
        .scl_pin   = I2C_SCL_PIN,
        .clk_speed = I2C_CLK_HZ,
        .int_pin   = SENSOR_INT_PIN,
        .i2c_addr  = STHS_I2C_ADDR,
        .odr       = STHS_ODR_15Hz,
    };

    if (Sths34pf80Init(&sensor_cfg) != STHS_OK) {
        ESP_LOGE(TAG, "fallo init sensor");
        return;
    }

    if (Sths34pf80SetThresholds(PRESENCE_THS, MOTION_THS) != STHS_OK) {
        ESP_LOGE(TAG, "fallo set thresholds");
        return;
    }

    OccupancyInit(OCCUPANCY_DEFAULT_ENTER_MS, OCCUPANCY_DEFAULT_EXIT_MS);

    /* LED indicador de presencia: el BSP configura el pin vía la HAL. */
    if (LedInit(LED_PIN) != LED_OK) {
        ESP_LOGW(TAG, "fallo init LED indicador");
    }

    /* Engancha la ISR al pin INT vía el BSP (que internamente usa la HAL). */
    if (Sths34pf80AttachInterrupt(sensor_isr, NULL) != STHS_OK) {
        ESP_LOGW(TAG, "INT no disponible, se opera por polling");
    }

    xTaskCreate(sensor_task, "sensor_task", SENSOR_TASK_STACK, NULL,
                SENSOR_TASK_PRIO, NULL);

    ESP_LOGI(TAG, "Sistema en marcha");
}

/*==================[end of file]============================================*/
