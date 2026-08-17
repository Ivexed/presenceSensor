/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "hal_i2c.h"
#include "hal_gpio.h"

/*==================[macros and definitions]=================================*/
/* Bus I2C: mismos pines/velocidad que usa presenceSensor (main/main.c). */
#define I2C_PORT_NUM            (0)
#define I2C_SDA_PIN             (5)
#define I2C_SCL_PIN             (4)
#define I2C_CLK_HZ              (400000)

/* Sensor STHS34PF80 real en el bus (ver board/src/sths34pf80_regs.h). */
#define SENSOR_I2C_ADDR         (0x5Au)
#define REG_WHO_AM_I            (0x0Fu)
#define REG_AVG_TRIM            (0x10u)
#define WHO_AM_I_EXPECTED       (0xD3u)
#define AVG_TRIM_PRODUCTION     (0x02u)  /* 32 muestras: valor que deja Sths34pf80Init */

/* Par de pines libres de la ESP32-C6-DevKitC-1 unidos por un jumper externo
 * para el test de loopback de hal_gpio (TC-HGPIO-04/05). Ajustar si en la
 * placa de prueba estos pines estuvieran ocupados. */
#define GPIO_LOOPBACK_OUT       (2)
#define GPIO_LOOPBACK_IN        (3)
#define GPIO_SETTLE_MS          (10)

/*==================[internal data declaration]==============================*/
static const char *TAG = "hw_test";

/*==================[internal functions declaration]=========================*/
static void report(const char *test_id, bool pass);
static bool test_i2c_who_am_i(void);
static bool test_i2c_write_read_roundtrip(void);
static bool test_gpio_error_handling(void);
static bool test_gpio_output_input_loopback(void);

/*==================[internal data definition]===============================*/
static uint32_t g_pass_count = 0;
static uint32_t g_fail_count = 0;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

static void report(const char *test_id, bool pass)
{
    if (pass) {
        g_pass_count++;
        ESP_LOGI(TAG, "[PASS] %s", test_id);
    } else {
        g_fail_count++;
        ESP_LOGE(TAG, "[FAIL] %s", test_id);
    }
}

/** \brief TC-HI2C-02: lee WHO_AM_I y lo muestra, comparándolo con el valor
 *  esperado por el datasheet del STHS34PF80. */
static bool test_i2c_who_am_i(void)
{
    ESP_LOGI(TAG, "--- TC-HI2C-02: lectura de WHO_AM_I ---");

    uint8_t who_am_i = 0;
    int8_t ret = HalI2cRead(SENSOR_I2C_ADDR, REG_WHO_AM_I, &who_am_i, 1);

    ESP_LOGI(TAG, "WHO_AM_I leido = 0x%02X (esperado 0x%02X)", who_am_i, WHO_AM_I_EXPECTED);

    bool pass = (ret == HAL_I2C_OK) && (who_am_i == WHO_AM_I_EXPECTED);
    report("TC-HI2C-02 WHO_AM_I", pass);
    return pass;
}

/** \brief TC-HI2C-03: escribe un patrón en AVG_TRIM, lo relee para confirmar
 *  que el bus I2C escribe y lee correctamente, y restaura el valor de
 *  producción para no dejar el sensor mal configurado. */
static bool test_i2c_write_read_roundtrip(void)
{
    ESP_LOGI(TAG, "--- TC-HI2C-03: escritura y relectura de AVG_TRIM ---");

    uint8_t original = 0;
    if (HalI2cRead(SENSOR_I2C_ADDR, REG_AVG_TRIM, &original, 1) != HAL_I2C_OK) {
        report("TC-HI2C-03 write/read roundtrip", false);
        return false;
    }
    ESP_LOGI(TAG, "AVG_TRIM original = 0x%02X", original);

    uint8_t pattern = (original == 0x05u) ? 0x03u : 0x05u;
    int8_t wr = HalI2cWrite(SENSOR_I2C_ADDR, REG_AVG_TRIM, &pattern, 1);

    uint8_t readback = 0;
    int8_t rd = HalI2cRead(SENSOR_I2C_ADDR, REG_AVG_TRIM, &readback, 1);
    ESP_LOGI(TAG, "AVG_TRIM escrito = 0x%02X, releido = 0x%02X", pattern, readback);

    bool pass = (wr == HAL_I2C_OK) && (rd == HAL_I2C_OK) && (readback == pattern);
    report("TC-HI2C-03 write/read roundtrip", pass);

    uint8_t restore = AVG_TRIM_PRODUCTION;
    HalI2cWrite(SENSOR_I2C_ADDR, REG_AVG_TRIM, &restore, 1);
    HalI2cRead(SENSOR_I2C_ADDR, REG_AVG_TRIM, &readback, 1);
    ESP_LOGI(TAG, "AVG_TRIM restaurado = 0x%02X (releido 0x%02X)", restore, readback);

    return pass;
}

/** \brief TC-HGPIO-06: las cuatro funciones de hal_gpio deben retornar
 *  HAL_GPIO_ERROR ante un pin_num invalido, sin bloquear el sistema. */
static bool test_gpio_error_handling(void)
{
    ESP_LOGI(TAG, "--- TC-HGPIO-06: manejo de pin_num invalido ---");

    bool pass = true;
    pass = pass && (HalGpioCfgInterrupt(-1, HAL_GPIO_EDGE_RISING, false, NULL, NULL) == HAL_GPIO_ERROR);
    pass = pass && (HalGpioRead(-1) == HAL_GPIO_ERROR);
    pass = pass && (HalGpioCfgOutput(-1, 0) == HAL_GPIO_ERROR);
    pass = pass && (HalGpioWrite(-1, 1) == HAL_GPIO_ERROR);

    report("TC-HGPIO-06 pin invalido", pass);
    return pass;
}

/** \brief TC-HGPIO-04/05: escribe una secuencia de niveles en GPIO_LOOPBACK_OUT
 *  y los relee en GPIO_LOOPBACK_IN a traves del jumper externo, verificando
 *  HalGpioCfgOutput/HalGpioWrite/HalGpioRead de punta a punta. */
static bool test_gpio_output_input_loopback(void)
{
    ESP_LOGI(TAG, "--- TC-HGPIO-04/05: salida y lectura por loopback ---");
    ESP_LOGW(TAG, "Requiere un jumper entre GPIO%d (salida) y GPIO%d (entrada)",
             GPIO_LOOPBACK_OUT, GPIO_LOOPBACK_IN);

    if (HalGpioCfgOutput(GPIO_LOOPBACK_OUT, 0) != HAL_GPIO_OK) {
        report("TC-HGPIO-04/05 loopback", false);
        return false;
    }
    /* isr_handler=NULL: solo se usa para dejar el pin como entrada, sin ISR. */
    if (HalGpioCfgInterrupt(GPIO_LOOPBACK_IN, HAL_GPIO_EDGE_BOTH, false, NULL, NULL) != HAL_GPIO_OK) {
        report("TC-HGPIO-04/05 loopback", false);
        return false;
    }

    const uint8_t pattern[] = {0, 1, 0, 1, 1, 0};
    bool pass = true;

    for (size_t i = 0; i < sizeof(pattern); i++) {
        HalGpioWrite(GPIO_LOOPBACK_OUT, pattern[i]);
        vTaskDelay(pdMS_TO_TICKS(GPIO_SETTLE_MS));

        int8_t level = HalGpioRead(GPIO_LOOPBACK_IN);
        ESP_LOGI(TAG, "escrito=%u leido=%d", pattern[i], level);

        if (level != pattern[i]) {
            pass = false;
        }
    }

    report("TC-HGPIO-04/05 loopback", pass);
    return pass;
}

/*==================[external functions definition]==========================*/

void app_main(void)
{
    ESP_LOGI(TAG, "=== Test de hardware presenceSensor: hal_i2c / hal_gpio ===");

    if (HalI2cInit(I2C_PORT_NUM, I2C_SDA_PIN, I2C_SCL_PIN, I2C_CLK_HZ) != HAL_I2C_OK) {
        ESP_LOGE(TAG, "fallo HalI2cInit, se omiten las pruebas de I2C");
    } else {
        test_i2c_who_am_i();
        test_i2c_write_read_roundtrip();
    }

    test_gpio_error_handling();
    test_gpio_output_input_loopback();

    ESP_LOGI(TAG, "=== Resumen: %u OK / %u FAIL ===", (unsigned)g_pass_count, (unsigned)g_fail_count);

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

/*==================[end of file]============================================*/
