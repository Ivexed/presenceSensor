/*==================[inclusions]=============================================*/
#include "hal_i2c.h"

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"

/*==================[macros and definitions]=================================*/
#define HAL_I2C_TIMEOUT_MS   (1000)

/*==================[internal data declaration]==============================*/
static const char *TAG = "hal_i2c";

/*==================[internal functions declaration]=========================*/

/*==================[internal data definition]===============================*/
static i2c_master_bus_handle_t bus_handle = NULL;
static i2c_master_dev_handle_t dev_handle = NULL;
static uint8_t                 current_dev_addr = 0xFF;
static uint32_t                bus_clk_speed = 100000;
static bool                    is_initialized = false;

/*==================[external data definition]===============================*/

/*==================[internal functions definition]==========================*/

/** \brief Garantiza que exista un handle de dispositivo para dev_addr.
 *
 * El driver nuevo de ESP-IDF asocia un handle por dirección de esclavo.
 * Como en este proyecto hay un único esclavo (el sensor), se crea on-demand.
 */
static int8_t ensure_device(uint8_t dev_addr)
{
    if (dev_handle != NULL && current_dev_addr == dev_addr) {
        return HAL_I2C_OK;
    }

    if (dev_handle != NULL) {
        i2c_master_bus_rm_device(dev_handle);
        dev_handle = NULL;
    }

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = dev_addr,
        .scl_speed_hz    = bus_clk_speed,
    };

    if (i2c_master_bus_add_device(bus_handle, &dev_cfg, &dev_handle) != ESP_OK) {
        ESP_LOGE(TAG, "no se pudo agregar dispositivo 0x%02X", dev_addr);
        return HAL_I2C_ERROR;
    }

    current_dev_addr = dev_addr;
    return HAL_I2C_OK;
}

/*==================[external functions definition]==========================*/

int8_t HalI2cInit(uint8_t i2c_num, int sda_pin, int scl_pin, uint32_t clk_speed)
{
    if (is_initialized) {
        return HAL_I2C_OK;
    }

    bus_clk_speed = clk_speed;

    i2c_master_bus_config_t bus_cfg = {
        .i2c_port          = (i2c_port_num_t)i2c_num,
        .sda_io_num        = sda_pin,
        .scl_io_num        = scl_pin,
        .clk_source        = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    if (i2c_new_master_bus(&bus_cfg, &bus_handle) != ESP_OK) {
        ESP_LOGE(TAG, "fallo al crear el bus I2C");
        return HAL_I2C_ERROR;
    }

    is_initialized = true;
    ESP_LOGI(TAG, "bus I2C %u listo (SDA=%d SCL=%d %lu Hz)",
             i2c_num, sda_pin, scl_pin, (unsigned long)clk_speed);
    return HAL_I2C_OK;
}

int8_t HalI2cWrite(uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len)
{
    if (!is_initialized || data == NULL || len == 0) {
        return HAL_I2C_ERROR;
    }
    if (ensure_device(dev_addr) != HAL_I2C_OK) {
        return HAL_I2C_ERROR;
    }

    /* Buffer: [reg_addr][data...]. El auto-increment del sensor está siempre activo. */
    uint8_t buffer[1 + 32];
    if (len > (uint16_t)(sizeof(buffer) - 1)) {
        return HAL_I2C_ERROR;
    }

    buffer[0] = reg_addr;
    for (uint16_t i = 0; i < len; i++) {
        buffer[1 + i] = data[i];
    }

    esp_err_t err = i2c_master_transmit(dev_handle, buffer, (size_t)(len + 1),
                                        HAL_I2C_TIMEOUT_MS);
    return (err == ESP_OK) ? HAL_I2C_OK : HAL_I2C_ERROR;
}

int8_t HalI2cRead(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    if (!is_initialized || data == NULL || len == 0) {
        return HAL_I2C_ERROR;
    }
    if (ensure_device(dev_addr) != HAL_I2C_OK) {
        return HAL_I2C_ERROR;
    }

    esp_err_t err = i2c_master_transmit_receive(dev_handle,
                                                &reg_addr, 1,
                                                data, (size_t)len,
                                                HAL_I2C_TIMEOUT_MS);
    return (err == ESP_OK) ? HAL_I2C_OK : HAL_I2C_ERROR;
}

/*==================[end of file]============================================*/
