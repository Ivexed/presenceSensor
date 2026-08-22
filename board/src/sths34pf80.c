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
static int8_t emb_write(uint8_t emb_addr, const uint8_t *data, uint8_t len);
static int8_t emb_read(uint8_t emb_addr, uint8_t *data, uint8_t len);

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

/** \brief Escribe uno o mas bytes consecutivos en la pagina de funciones
 * embebidas, en una sola sesion de acceso.
 *
 * Secuencia (datasheet seccion 11 + AN5867, igual que el driver oficial de
 * ST sths34pf80_func_cfg_write): FUNC_CFG_ADDR se fija UNA sola vez y el
 * puntero interno del sensor auto-incrementa con cada byte escrito en
 * FUNC_CFG_DATA. Escribir cada byte con su propio ciclo de
 * entrada/salida de CTRL2.FUNC_CFG_ACCESS (como se hacia antes) dejaba mal
 * aplicados los bytes que no fueran los primeros (ej. MOTION_THS nunca
 * quedaba escrito de verdad).
 *
 *  1) CTRL2.FUNC_CFG_ACCESS = 1
 *  2) FUNC_CFG_ADDR = dirección embebida inicial
 *  3) PAGE_RW.FUNC_CFG_WRITE = 1
 *  4) FUNC_CFG_DATA = data[0], data[1], ... (auto-incrementa)
 *  5) PAGE_RW = 0
 *  6) CTRL2.FUNC_CFG_ACCESS = 0
 */
static int8_t emb_write(uint8_t emb_addr, const uint8_t *data, uint8_t len)
{
    if (write_reg(REG_CTRL2, CTRL2_FUNC_CFG_ACCESS) != STHS_OK) return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);

    if (write_reg(REG_FUNC_CFG_ADDR, emb_addr) != STHS_OK)        return STHS_ERROR;
    if (write_reg(REG_PAGE_RW, PAGE_RW_FUNC_CFG_WRITE) != STHS_OK) return STHS_ERROR;

    int8_t ret = STHS_OK;
    for (uint8_t i = 0; i < len; i++) {
        if (write_reg(REG_FUNC_CFG_DATA, data[i]) != STHS_OK) {
            ret = STHS_ERROR;
            break;
        }
    }

    if (write_reg(REG_PAGE_RW, 0x00u) != STHS_OK)               return STHS_ERROR;
    if (write_reg(REG_CTRL2, 0x00u) != STHS_OK)                 return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);
    return ret;
}

/** \brief Relee uno o mas bytes consecutivos de la pagina de funciones
 * embebidas, en una sola sesion de acceso (mismo patron que emb_write pero
 * con PAGE_RW_FUNC_CFG_READ). Solo para diagnostico: el llamador debe
 * asegurarse de estar en power-down antes de invocarla. */
static int8_t emb_read(uint8_t emb_addr, uint8_t *data, uint8_t len)
{
    if (write_reg(REG_CTRL2, CTRL2_FUNC_CFG_ACCESS) != STHS_OK) return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);

    if (write_reg(REG_FUNC_CFG_ADDR, emb_addr) != STHS_OK)       return STHS_ERROR;
    if (write_reg(REG_PAGE_RW, PAGE_RW_FUNC_CFG_READ) != STHS_OK) return STHS_ERROR;

    int8_t ret = STHS_OK;
    for (uint8_t i = 0; i < len; i++) {
        if (read_reg(REG_FUNC_CFG_DATA, &data[i]) != STHS_OK) {
            ret = STHS_ERROR;
            break;
        }
    }

    if (write_reg(REG_PAGE_RW, 0x00u) != STHS_OK)               return STHS_ERROR;
    if (write_reg(REG_CTRL2, 0x00u) != STHS_OK)                 return STHS_ERROR;
    HalGpTimerDelayMs(EMB_WRITE_DELAY_MS);
    return ret;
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

    /* SEL_ABS: compara en valor absoluto en vez de con signo. Sin este bit
     * (default de fabrica: 0) los flags de presencia/movimiento pueden
     * quedar pegados o no dispararse segun el signo de la senial compensada
     * (reportado en el foro de ST para PRES_FLAG).
     *
     * COMP_TYPE: habilita la compensacion embebida de variaciones de
     * temperatura ambiente en la temperatura de objeto (datasheet 12.6).
     * Solo funciona con CTRL0 en modo de ganancia default (F1h, que es el
     * que deja el sensor de fabrica y no tocamos). Sin esto, una deriva
     * lenta de temperatura ambiente se lee como si fuera senial de objeto y
     * PRES_FLAG puede quedar activo indefinidamente aunque no haya nadie.
     *
     * Se escribe aca porque el sensor todavia esta en power-down (el primer
     * set_odr recien viene despues). */
    uint8_t algo_config = ALGO_CONFIG_SEL_ABS | ALGO_CONFIG_COMP_TYPE;
    if (emb_write(EMB_ALGO_CONFIG, &algo_config, 1) != STHS_OK) return STHS_ERROR;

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

    /* La escritura de la pagina de funciones embebidas solo es efectiva con
     * el sensor en power-down: si se escribe con el algoritmo corriendo (ODR
     * activa) el valor no queda garantizado y el sensor puede seguir usando
     * el umbral previo/de fabrica (asi lo hace el driver oficial de ST,
     * sths34pf80_motion_threshold_set -> func_cfg_write). Por eso los cuatro
     * bytes de umbral y el reset de algoritmo se hacen en una sola ventana
     * de power-down, restaurando la ODR recien al final. */
    sths_odr_t saved = last_odr;
    if (set_odr(STHS_ODR_POWER_DOWN) != STHS_OK) return STHS_ERROR;

    uint8_t presence_buf[2] = { (uint8_t)(presence_ths & 0xFFu), (uint8_t)(presence_ths >> 8) };
    uint8_t motion_buf[2]   = { (uint8_t)(motion_ths & 0xFFu),   (uint8_t)(motion_ths >> 8) };
    uint8_t reset_val = 0x01u;

    int8_t ret = STHS_OK;
    if (ret == STHS_OK && emb_write(EMB_PRESENCE_THS, presence_buf, 2) != STHS_OK) ret = STHS_ERROR;
    if (ret == STHS_OK && emb_write(EMB_MOTION_THS,   motion_buf,   2) != STHS_OK) ret = STHS_ERROR;
    if (ret == STHS_OK && emb_write(EMB_RESET_ALGO,   &reset_val,   1) != STHS_OK) ret = STHS_ERROR;

    /* Restaura la ODR previa para reanudar el modo continuo. */
    if (set_odr(saved) != STHS_OK) return STHS_ERROR;

    return ret;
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

int8_t Sths34pf80GetRawSignals(int16_t *tpresence, int16_t *tmotion, uint8_t *func_status_raw, uint8_t *ctrl0_raw)
{
    if (tpresence == NULL || tmotion == NULL || func_status_raw == NULL || ctrl0_raw == NULL) {
        return STHS_ERROR;
    }

    uint8_t lo = 0, hi = 0;
    if (read_reg(REG_TPRESENCE_L, &lo) != STHS_OK) return STHS_ERROR;
    if (read_reg(REG_TPRESENCE_H, &hi) != STHS_OK) return STHS_ERROR;
    *tpresence = (int16_t)((uint16_t)lo | ((uint16_t)hi << 8));

    if (read_reg(REG_TMOTION_L, &lo) != STHS_OK) return STHS_ERROR;
    if (read_reg(REG_TMOTION_H, &hi) != STHS_OK) return STHS_ERROR;
    *tmotion = (int16_t)((uint16_t)lo | ((uint16_t)hi << 8));

    if (read_reg(REG_FUNC_STATUS, func_status_raw) != STHS_OK) return STHS_ERROR;
    if (read_reg(REG_CTRL0, ctrl0_raw) != STHS_OK) return STHS_ERROR;

    return STHS_OK;
}

int8_t Sths34pf80DebugReadEmbedded(uint16_t *presence_ths, uint16_t *motion_ths, uint8_t *algo_config)
{
    if (presence_ths == NULL || motion_ths == NULL || algo_config == NULL) {
        return STHS_ERROR;
    }

    sths_odr_t saved = last_odr;
    if (set_odr(STHS_ODR_POWER_DOWN) != STHS_OK) return STHS_ERROR;

    uint8_t pbuf[2] = {0}, mbuf[2] = {0};
    int8_t ret = STHS_OK;
    if (ret == STHS_OK && emb_read(EMB_PRESENCE_THS, pbuf, 2) != STHS_OK) ret = STHS_ERROR;
    if (ret == STHS_OK && emb_read(EMB_MOTION_THS,   mbuf, 2) != STHS_OK) ret = STHS_ERROR;
    if (ret == STHS_OK && emb_read(EMB_ALGO_CONFIG,  algo_config, 1) != STHS_OK) ret = STHS_ERROR;

    if (set_odr(saved) != STHS_OK) return STHS_ERROR;

    *presence_ths = (uint16_t)pbuf[0] | ((uint16_t)pbuf[1] << 8);
    *motion_ths   = (uint16_t)mbuf[0] | ((uint16_t)mbuf[1] << 8);

    return ret;
}

/*==================[end of file]============================================*/
