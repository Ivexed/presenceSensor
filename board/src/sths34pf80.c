/*==================[inclusions]=============================================*/
#include "sths34pf80.h"
#include "sths34pf80_regs.h"

#include "hal_i2c.h"
#include "hal_gpio.h"
#include "hal_gptimer.h"

#include "esp_log.h"

/*==================[macros and definitions]=================================*/
#define BOOT_TIME_MS         (3)   
#define EMB_WRITE_DELAY_MS   (1)

/*==================[internal data declaration]==============================*/
static const char *TAG = "sths34pf80";

/*==================[internal functions declaration]=========================*/
static int8_t write_reg(uint8_t reg, uint8_t val);
static int8_t read_reg(uint8_t reg, uint8_t *val);
static int8_t set_odr(sths_odr_t odr);
static int8_t emb_write(uint8_t emb_addr, uint8_t val);
static int8_t reset_algo(void);

/*==================[internal data definition]===============================*/
static uint8_t   dev_addr = STHS_I2C_ADDR;
static sths_odr_t last_odr = STHS_ODR_POWER_DOWN;
static int       sensor_int_pin = -1;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

static int8_t write_reg(uint8_t reg, uint8_t val)
{
    return HalI2cWrite(dev_addr, reg, &val, 1);
}

static int8_t read_reg(uint8_t reg, uint8_t *val)
{
    return HalI2cRead(dev_addr, reg, val, 1);
}

/** \brief Fija la ODR en CTRL1 preservando los demás bits. */
static int8_t set_odr(sths_odr_t odr)
{
    uint8_t ctrl1 = 0;
    if (read_reg(REG_CTRL1, &ctrl1) != STHS_OK) {
        return STHS_ERROR;
    }
    ctrl1 = (uint8_t)((ctrl1 & 0xF0u) | ((uint8_t)odr & 0x0Fu));
    if (write_reg(REG_CTRL1, ctrl1) != STHS_OK) {
        return STHS_ERROR;
    }
    last_odr = odr;
    return STHS_OK;
}

/** \brief Escribe un byte en la página de funciones embebidas.
 *
 * Secuencia (datasheet sección 11 + AN5867):
 *  1) CTRL2.FUNC_CFG_ACCESS = 1
 *  2) FUNC_CFG_ADDR = dirección embebida
 *  3) PAGE_RW.FUNC_CFG_WRITE = 1
 *  4) FUNC_CFG_DATA = valor
 *  5) PAGE_RW = 0
 *  6) CTRL2.FUNC_CFG_ACCESS = 0
 */
static int8_t emb_write(uint8_t emb_addr, uint8_t val)
{
    if (write_reg(REG_CTRL2, CTRL2_FUNC_CFG_ACCESS) != STHS_OK) return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);

    if (write_reg(REG_FUNC_CFG_ADDR, emb_addr) != STHS_OK)       return STHS_ERROR;
    if (write_reg(REG_PAGE_RW, PAGE_RW_FUNC_CFG_WRITE) != STHS_OK) return STHS_ERROR;
    if (write_reg(REG_FUNC_CFG_DATA, val) != STHS_OK)            return STHS_ERROR;

    if (write_reg(REG_PAGE_RW, 0x00u) != STHS_OK)               return STHS_ERROR;
    if (write_reg(REG_CTRL2, 0x00u) != STHS_OK)                 return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);
    return STHS_OK;
}

/** \brief Reset del algoritmo en power-down (RESET_ALGO.ALGO_ENABLE_RESET=1).
 *
 * Requerido tras cambiar umbrales/histéresis/filtros (datasheet 12.8).
 */
static int8_t reset_algo(void)
{
    sths_odr_t saved = last_odr;

    if (set_odr(STHS_ODR_POWER_DOWN) != STHS_OK) return STHS_ERROR;
    if (emb_write(EMB_RESET_ALGO, 0x01u) != STHS_OK) return STHS_ERROR;

    /* Restaura la ODR previa para reanudar el modo continuo. */
    return set_odr(saved);
}

/*==================[external functions definition]==========================*/

int8_t Sths34pf80Init(const sths_config_t *config)
{
    if (config == NULL) {
        return STHS_ERROR;
    }

    /* La inicialización del periférico I2C se delega en la HAL: la capa de
     * Aplicación no toca el bus directamente. */
    if (HalI2cInit(config->i2c_num, config->sda_pin, config->scl_pin,
                   config->clk_speed) != HAL_I2C_OK) {
        ESP_LOGE(TAG, "fallo init bus I2C");
        return STHS_ERROR;
    }

    /* El timer de hardware es necesario para los retardos de inicialización. */
    if (HalGpTimerInit() != HAL_GPTIMER_OK) {
        ESP_LOGE(TAG, "fallo init GPTimer");
        return STHS_ERROR;
    }

    dev_addr       = config->i2c_addr;
    sensor_int_pin = config->int_pin;

    uint8_t who = 0;
    if (read_reg(REG_WHO_AM_I, &who) != STHS_OK) {
        ESP_LOGE(TAG, "sin respuesta I2C del sensor");
        return STHS_ERROR;
    }
    if (who != STHS_WHO_AM_I_VAL) {
        ESP_LOGE(TAG, "WHO_AM_I inesperado: 0x%02X (esperado 0x%02X)",
                 who, STHS_WHO_AM_I_VAL);
        return STHS_ERROR;
    }

    /* Reboot del contenido OTP. */
    if (write_reg(REG_CTRL2, CTRL2_BOOT) != STHS_OK) return STHS_ERROR;
    HalGpTimerDelayMs(BOOT_TIME_MS);

    /* Promediado de objeto: 32 muestras -> ~25 LSBrms (Tabla 19). */
    if (write_reg(REG_AVG_TRIM, AVG_TRIM_TMOS_32) != STHS_OK) return STHS_ERROR;

    /* Ruteo de INT: OR de los flags de funciones (Figura 16 + Tabla 22). */
    if (write_reg(REG_CTRL3, (uint8_t)(CTRL3_INT_MSK_ALL | CTRL3_IEN_INT_OR)) != STHS_OK) {
        return STHS_ERROR;
    }

    if (set_odr(config->odr) != STHS_OK) return STHS_ERROR;

    ESP_LOGI(TAG, "sensor OK (WHO_AM_I=0x%02X)", who);
    return STHS_OK;
}

int8_t Sths34pf80AttachInterrupt(sths_int_callback_t callback, void *args)
{
    if (sensor_int_pin < 0 || callback == NULL) {
        return STHS_ERROR;
    }

    /* INT del sensor: activa-alta, push-pull por defecto (CTRL3). Flanco subida.
     * La configuración del GPIO se delega en la HAL. */
    if (HalGpioCfgInterrupt(sensor_int_pin, HAL_GPIO_EDGE_RISING, false,
                            callback, args) != HAL_GPIO_OK) {
        ESP_LOGW(TAG, "no se pudo configurar la INT del sensor");
        return STHS_ERROR;
    }
    return STHS_OK;
}

int8_t Sths34pf80SetThresholds(uint16_t presence_ths, uint16_t motion_ths)
{
    presence_ths &= 0x7FFFu; /* 15-bit sin signo */
    motion_ths   &= 0x7FFFu;

    if (emb_write(EMB_PRESENCE_THS,     (uint8_t)(presence_ths & 0xFFu)) != STHS_OK) return STHS_ERROR;
    if (emb_write(EMB_PRESENCE_THS + 1, (uint8_t)(presence_ths >> 8))    != STHS_OK) return STHS_ERROR;
    if (emb_write(EMB_MOTION_THS,       (uint8_t)(motion_ths & 0xFFu))   != STHS_OK) return STHS_ERROR;
    if (emb_write(EMB_MOTION_THS + 1,   (uint8_t)(motion_ths >> 8))      != STHS_OK) return STHS_ERROR;

    return reset_algo();
}

int8_t Sths34pf80GetStatus(uint8_t *presence_flag, uint8_t *motion_flag)
{
    if (presence_flag == NULL || motion_flag == NULL) {
        return STHS_ERROR;
    }

    uint8_t func_status = 0;
    if (read_reg(REG_FUNC_STATUS, &func_status) != STHS_OK) {
        return STHS_ERROR;
    }

    *presence_flag = (func_status & FUNC_STATUS_PRES_FLAG) ? 1u : 0u;
    *motion_flag   = (func_status & FUNC_STATUS_MOT_FLAG)  ? 1u : 0u;
    return STHS_OK;
}

int8_t Sths34pf80DataReady(uint8_t *data_ready)
{
    if (data_ready == NULL) {
        return STHS_ERROR;
    }
    uint8_t status = 0;
    if (read_reg(REG_STATUS, &status) != STHS_OK) {
        return STHS_ERROR;
    }
    *data_ready = (status & STATUS_DRDY) ? 1u : 0u;
    return STHS_OK;
}

/*==================[end of file]============================================*/
