/*==================[inclusions]=============================================*/
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "hal_i2c.h"
#include "hal_gpio.h"
#include "sths34pf80.h"
#include "led.h"
#include "halLed.h"

/*==================[macros and definitions]=================================*/
/* Bus I2C: mismos pines/velocidad que usa presenceSensor (main/main.c). */
#define I2C_PORT_NUM            (0)
#define I2C_SDA_PIN             (5)
#define I2C_SCL_PIN             (4)
#define I2C_CLK_HZ              (400000)

/* Pin de INT del sensor, igual que en main/main.c (LED_PIN lo define halLed.h). */
#define SENSOR_INT_PIN          (6)

/* Tiempo que se deja cada color prendido, para poder filmar/ver el ciclo. */
#define LED_VISIBLE_MS          (800)

/* Umbrales por defecto de main/main.c. */
#define PRESENCE_THS_DEFAULT    (200u)
#define MOTION_THS_DEFAULT      (100u)

/* Sensor STHS34PF80 real en el bus (ver board/src/sths34pf80_regs.h). */
#define SENSOR_I2C_ADDR         (0x5Au)
#define REG_WHO_AM_I            (0x0Fu)
#define REG_AVG_TRIM            (0x10u)
#define REG_CTRL2               (0x21u)
#define REG_CTRL3               (0x22u)
#define WHO_AM_I_EXPECTED       (0xD3u)
#define AVG_TRIM_PRODUCTION     (0x02u)  /* 32 muestras: valor que deja Sths34pf80Init */
#define CTRL3_PRODUCTION        (0x1Eu)  /* INT_MSK_ALL (0x07<<2) | IEN_INT_OR (0x02), ver Sths34pf80Init */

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
static void dummy_int_cb(void *args);
static bool test_bsp_led_before_init(void);
static bool test_bsp_sensor_init(void);
static bool test_bsp_sensor_attach_interrupt(void);
static bool test_bsp_sensor_thresholds(void);
static bool test_bsp_led_lifecycle(void);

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

/** \brief Callback dummy solo para verificar que Sths34pf80AttachInterrupt
 *  configura el pin INT via HAL GPIO; no se espera que se dispare (requiere
 *  un evento fisico real, ver TC-BSENS-03 en casos_bsp_sensor.md). */
static void IRAM_ATTR dummy_int_cb(void *args)
{
    (void)args;
}

/** \brief TC-BLED-04: LedOn/LedOff deben fallar con LED_ERROR si se llaman
 *  antes de LedInit, sin colgar el sistema. Debe correr antes que cualquier
 *  otra prueba que llame a LedInit. */
static bool test_bsp_led_before_init(void)
{
    ESP_LOGI(TAG, "--- TC-BLED-04: LedOn/LedOff antes de LedInit ---");

    bool pass = (LedOn() == LED_ERROR) && (LedOff() == LED_ERROR);

    report("TC-BLED-04 uso antes de LedInit", pass);
    return pass;
}

/** \brief TC-BSENS-01: Sths34pf80Init (capa BSP) responde WHO_AM_I, y deja
 *  AVG_TRIM/CTRL3 con los valores de produccion escritos por I2C. */
static bool test_bsp_sensor_init(void)
{
    ESP_LOGI(TAG, "--- TC-BSENS-01: inicializacion del sensor via BSP ---");

    sths_config_t cfg = {
        .i2c_num   = I2C_PORT_NUM,
        .sda_pin   = I2C_SDA_PIN,
        .scl_pin   = I2C_SCL_PIN,
        .clk_speed = I2C_CLK_HZ,
        .int_pin   = SENSOR_INT_PIN,
        .i2c_addr  = STHS_I2C_ADDR,
        .odr       = STHS_ODR_15Hz,
    };

    bool pass = (Sths34pf80Init(&cfg) == STHS_OK);

    uint8_t avg_trim = 0, ctrl3 = 0;
    pass = pass && (HalI2cRead(SENSOR_I2C_ADDR, REG_AVG_TRIM, &avg_trim, 1) == HAL_I2C_OK);
    pass = pass && (HalI2cRead(SENSOR_I2C_ADDR, REG_CTRL3, &ctrl3, 1) == HAL_I2C_OK);
    ESP_LOGI(TAG, "AVG_TRIM=0x%02X (esperado 0x%02X) CTRL3=0x%02X (esperado 0x%02X)",
             avg_trim, AVG_TRIM_PRODUCTION, ctrl3, CTRL3_PRODUCTION);
    pass = pass && (avg_trim == AVG_TRIM_PRODUCTION) && (ctrl3 == CTRL3_PRODUCTION);

    report("TC-BSENS-01 init sensor (BSP)", pass);
    return pass;
}

/** \brief TC-BSENS-01 (INT): AttachInterrupt configura el pin INT via HAL
 *  GPIO cuando recibe un callback valido, y rechaza un callback NULL. Debe
 *  correr despues de test_bsp_sensor_init (necesita el int_pin de la config). */
static bool test_bsp_sensor_attach_interrupt(void)
{
    ESP_LOGI(TAG, "--- TC-BSENS-01: enganche de interrupcion (AttachInterrupt) ---");

    bool pass = true;
    pass = pass && (Sths34pf80AttachInterrupt(NULL, NULL) == STHS_ERROR);
    pass = pass && (Sths34pf80AttachInterrupt(dummy_int_cb, NULL) == STHS_OK);

    report("TC-BSENS-01 AttachInterrupt", pass);
    return pass;
}

/** \brief TC-BSENS-02 (parcial): Sths34pf80SetThresholds() devuelve exito y
 *  el sensor sigue respondiendo GetStatus tras el reset_algo() que exige el
 *  datasheet. No verifica el valor escrito byte a byte: la lectura de la
 *  pagina de funciones embebidas (FUNC_CFG_DATA via PAGE_RW_FUNC_CFG_READ)
 *  requiere el procedimiento exacto de AN5867, que no esta disponible aqui;
 *  esa relectura queda pendiente como caso manual (ver casos_bsp_sensor.md). */
static bool test_bsp_sensor_thresholds(void)
{
    ESP_LOGI(TAG, "--- TC-BSENS-02: configuracion de umbrales (SetThresholds) ---");

    bool pass = (Sths34pf80SetThresholds(PRESENCE_THS_DEFAULT, MOTION_THS_DEFAULT) == STHS_OK);

    uint8_t pres_flag = 0, mot_flag = 0;
    bool status_ok = (Sths34pf80GetStatus(&pres_flag, &mot_flag) == STHS_OK);
    ESP_LOGI(TAG, "sensor responde tras reset_algo: %s (pres=%u mot=%u)",
             status_ok ? "si" : "NO", pres_flag, mot_flag);
    pass = pass && status_ok;

    report("TC-BSENS-02 SetThresholds (sin releido)", pass);
    return pass;
}

/** \brief TC-BLED-01/02/03: ciclo de vida del LED por la capa BSP. Valida los
 *  codigos de retorno (escritura via hal_led/RMT) y deja tiempo/color de
 *  sobra para poder filmarlo: un rojo directo por hal_led (marca visualmente
 *  que este test corrio) y despues el verde real de LedOn() (BSP). El color
 *  se verifica a simple vista, ver casos_bsp_led.md. */
static bool test_bsp_led_lifecycle(void)
{
    ESP_LOGI(TAG, "--- TC-BLED-01/02/03: LedInit/LedOn/LedOff ---");

    bool pass = (LedInit(LED_PIN) == LED_OK);

    /* Rojo (via hal_led directo): solo como marca visual de que el test de
     * LED esta corriendo; LedOn()/LedOff() (BSP) no exponen color. */
    ledOn(255, 0, 0);
    vTaskDelay(pdMS_TO_TICKS(LED_VISIBLE_MS));

    pass = pass && (LedOn() == LED_OK);
    vTaskDelay(pdMS_TO_TICKS(LED_VISIBLE_MS));

    pass = pass && (LedOff() == LED_OK);

    report("TC-BLED-01/02/03 ciclo LED", pass);
    return pass;
}

/*==================[external functions definition]==========================*/

void app_main(void)
{
    ESP_LOGI(TAG, "=== Test de hardware presenceSensor: hal_i2c / hal_gpio / BSP ===");

    /* Antes de LedInit, para verificar TC-BLED-04 (uso previo a la init). */
    test_bsp_led_before_init();

    if (HalI2cInit(I2C_PORT_NUM, I2C_SDA_PIN, I2C_SCL_PIN, I2C_CLK_HZ) != HAL_I2C_OK) {
        ESP_LOGE(TAG, "fallo HalI2cInit, se omiten las pruebas de I2C");
    } else {
        test_i2c_who_am_i();
        test_i2c_write_read_roundtrip();
    }

    test_gpio_error_handling();
    test_gpio_output_input_loopback();

    /* Capa BSP (board/): mismas funciones que usa main/main.c, ejercitadas
     * de punta a punta para verificar sus escrituras de registros I2C y de
     * GPIO reales. */
    if (test_bsp_sensor_init()) {
        test_bsp_sensor_attach_interrupt();
        test_bsp_sensor_thresholds();
    }
    test_bsp_led_lifecycle();

    ESP_LOGI(TAG, "=== Resumen: %u OK / %u FAIL ===", (unsigned)g_pass_count, (unsigned)g_fail_count);

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

/*==================[end of file]============================================*/
