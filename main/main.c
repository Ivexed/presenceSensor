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
#define MOTION_THS        (100)  /* default datasheet (0064h) */
#define POLL_FALLBACK_MS  (200)  /* si la INT no llega, se sondea igual */
#define SENSOR_TASK_STACK (4096)
#define SENSOR_TASK_PRIO  (5)

/*==================[typedef]==================================================*/
typedef enum {
    LED_INDICATOR_VACANT = 0, /**< Verde: sin presencia ni movimiento. */
    LED_INDICATOR_PRESENCE,   /**< Amarillo: presencia sin movimiento. */
    LED_INDICATOR_MOTION      /**< Rojo: movimiento. */
} led_indicator_t;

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

/** \brief ISR del pin INT: solo libera el semáforo. */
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

/** \brief Main task:espera INT o cae a polling y actualiza ocupacion. */
static void sensor_task(void *arg)
{
    (void)arg;
    led_indicator_t prev_led = LED_INDICATOR_VACANT;

    for (;;) {
        /* Espera la interrupcion si se pasa el timeout hace polling igual
         * Esto implementa "INT con fallback a polling" */
        (void)xSemaphoreTake(int_sem, pdMS_TO_TICKS(POLL_FALLBACK_MS));

        uint8_t pres = 0, mot = 0;
        if (Sths34pf80GetStatus(&pres, &mot) != STHS_OK) {
            ESP_LOGW(TAG, "lectura de estado fallida");
            continue;
        }

        /* Antirrebote logico: recien pasa a AREA_OCCUPIED tras persistencia
         * sostenida, y recien vuelve a AREA_VACANT tras ausencia sostenida
         * (ver middleware/occupancy_manager). El LED sigue este estado
         * confirmado, no el flag crudo del sensor. */
        area_state_t occ_state = OccupancyUpdate(pres, mot, now_ms());

        /* LED indicador: verde = area vacante confirmada. Ya ocupada,
         * rojo = movimiento, amarillo = presencia sin movimiento (esta
         * distincion si se toma en tiempo real, sin antirrebote adicional). */
        led_indicator_t led_state = (occ_state != AREA_OCCUPIED) ? LED_INDICATOR_VACANT
                                    : mot ? LED_INDICATOR_MOTION
                                    : LED_INDICATOR_PRESENCE;
        if (led_state != prev_led) {
            switch (led_state) {
                case LED_INDICATOR_MOTION:
                    LedMotion();
                    ESP_LOGI(TAG, "Movimiento detectado (LED rojo)");
                    break;
                case LED_INDICATOR_PRESENCE:
                    LedPresence();
                    ESP_LOGI(TAG, "Area ocupada (LED amarillo)");
                    break;
                default:
                    LedOn();
                    ESP_LOGI(TAG, "Area vacante (LED verde)");
                    break;
            }
            prev_led = led_state;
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

    /* La Aplicacioon solo conoce la configuración deseada el BSP (board) se encarga
     * de inicializar el bus I2C y el sensor  */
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

    /* LED indicador de presencia el BSP configura el pin*/
    if (LedInit(LED_PIN) != LED_OK) {
        ESP_LOGW(TAG, "fallo init LED indicador");
    } else {
        /* Arranca en verde "estado inicial"  asume sensor_task (prev_led = LED_INDICATOR_VACANT). */
        LedOn();
    }

    /* Engancha la ISR al pin INT via el BSP. */
    if (Sths34pf80AttachInterrupt(sensor_isr, NULL) != STHS_OK) {
        ESP_LOGW(TAG, "INT no disponible, se opera por polling");
    }

    xTaskCreate(sensor_task, "sensor_task", SENSOR_TASK_STACK, NULL,
                SENSOR_TASK_PRIO, NULL);

    ESP_LOGI(TAG, "Sistema en marcha");
}

/*==================[end of file]============================================*/