/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "sths34pf80.h"
#include "led.h"

/*==================[macros and definitions]=================================*/
#define I2C_PORT_NUM      (0)
#define I2C_SDA_PIN       (5)
#define I2C_SCL_PIN       (4)
#define I2C_CLK_HZ        (400000)

#define SENSOR_INT_PIN    (6)
#define LED_PIN           (8)

/* IMPORTANTE: Aumentar estos valores si el sensor siempre lee presencia */
#define PRESENCE_THS      (1500)  /* Umbral de presencia (aumentado) */
#define MOTION_THS        (800)   /* Umbral de movimiento (aumentado) */

#define POLL_INTERVAL_MS  (500)   /* Leer cada 500 ms */
#define INIT_WAIT_MS      (2000)  /* Esperar a que el sensor se estabilice */

/*==================[internal data declaration]==============================*/
static const char *TAG = "sensor_test";

/*==================[internal functions definition]==========================*/

void app_main(void)
{
    ESP_LOGI(TAG, "=== Test Sensor STHS34PF80 con LED ===");
    ESP_LOGI(TAG, "Inicializando sensor...");

    /* Configuración del sensor */
    sths_config_t sensor_cfg = {
        .i2c_num   = I2C_PORT_NUM,
        .sda_pin   = I2C_SDA_PIN,
        .scl_pin   = I2C_SCL_PIN,
        .clk_speed = I2C_CLK_HZ,
        .int_pin   = SENSOR_INT_PIN,
        .i2c_addr  = STHS_I2C_ADDR,
        .odr       = STHS_ODR_15Hz,
    };

    /* Inicializar sensor */
    if (Sths34pf80Init(&sensor_cfg) != STHS_OK) {
        ESP_LOGE(TAG, "FALLO: No se pudo inicializar el sensor");
        return;
    }
    ESP_LOGI(TAG, "OK: Sensor inicializado");

    /* Esperar a que el sensor se estabilice */
    ESP_LOGI(TAG, "Esperando estabilización del sensor (%u ms)...", INIT_WAIT_MS);
    vTaskDelay(pdMS_TO_TICKS(INIT_WAIT_MS));

    /* Configurar umbrales */
    if (Sths34pf80SetThresholds(PRESENCE_THS, MOTION_THS) != STHS_OK) {
        ESP_LOGE(TAG, "FALLO: No se pudieron configurar umbrales");
        return;
    }
    ESP_LOGI(TAG, "OK: Umbrales configurados");
    ESP_LOGI(TAG, "  Presencia: %u (aumentar si siempre lee 1)", PRESENCE_THS);
    ESP_LOGI(TAG, "  Movimiento: %u", MOTION_THS);

    /* Inicializar LED */
    if (LedInit(LED_PIN) != LED_OK) {
        ESP_LOGW(TAG, "ADVERTENCIA: LED no disponible");
    } else {
        ESP_LOGI(TAG, "OK: LED inicializado");
        LedOff();  /* Apagar LED inicialmente */
    }

    /* Esperar nuevamente para que se estabilice después de configurar umbrales */
    ESP_LOGI(TAG, "Estabilizando después de configuración...");
    vTaskDelay(pdMS_TO_TICKS(1000));

    /* Variables de estado */
    uint8_t pres = 0, mot = 0;
    uint8_t pres_prev = 0, mot_prev = 0;
    uint32_t read_count = 0;

    ESP_LOGI(TAG, "=== Iniciando lectura de sensor ===");
    ESP_LOGI(TAG, "Acerca/aleja tu mano del sensor para ver cambios");
    ESP_LOGI(TAG, "LED encendido = PRESENCIA DETECTADA");
    ESP_LOGI(TAG, "LED apagado  = SIN PRESENCIA\n");

    for (;;) {
        /* Leer estado del sensor */
        if (Sths34pf80GetStatus(&pres, &mot) != STHS_OK) {
            ESP_LOGW(TAG, "ERROR: Fallo leyendo sensor");
            vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
            continue;
        }

        read_count++;

        /* Log de valores raw cada lectura */
        ESP_LOGI(TAG, "[%u] Presencia:%u | Movimiento:%u",
                 read_count, pres, mot);

        /* Detectar cambios de presencia */
        if (pres != pres_prev) {
            if (pres) {
                ESP_LOGI(TAG, "╔════════════════════════════════════════╗");
                ESP_LOGI(TAG, "║ ✓ PRESENCIA DETECTADA - LED ENCENDIDO  ║");
                ESP_LOGI(TAG, "╚════════════════════════════════════════╝");
                LedOn();
            } else {
                ESP_LOGI(TAG, "╔════════════════════════════════════════╗");
                ESP_LOGI(TAG, "║ ✗ SIN PRESENCIA - LED APAGADO          ║");
                ESP_LOGI(TAG, "╚════════════════════════════════════════╝");
                LedOff();
            }
            pres_prev = pres;
        }

        /* Detectar cambios de movimiento */
        if (mot != mot_prev) {
            if (mot) {
                ESP_LOGI(TAG, "    >>> MOVIMIENTO DETECTADO <<<");
            } else {
                ESP_LOGI(TAG, "    --- Movimiento parado ---");
            }
            mot_prev = mot;
        }

        /* Esperar antes de la siguiente lectura */
        vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }
}

/*==================[end of file]============================================*/
