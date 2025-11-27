#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/printk.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>

#define SLEEP_TIME_MS  1000
#define MCP9808_I2C_ADDRESS   0x18
#define MCP9808_TEMPERATURE_REGISTER  0x05

// Sử dụng device_get_binding thay vì devicetree
static const struct device *i2c_dev = DEVICE_DT_GET_OR_NULL(DT_NODELABEL(i2c0));

static uint8_t i2c_buffer[2];

float mcp9808_calculateTemperature(uint8_t upperByte, uint8_t lowerByte) {
    float temperature = (upperByte & 0x0F) * 16.0f + (float)(lowerByte) / 16.0f;
    if ((upperByte & 0x10) == 0x10) {
        temperature = 256.0f - temperature;
    }
    return temperature;    
}

int main(void) {
    int err;

    // Fallback nếu devicetree không hoạt động
    if (i2c_dev == NULL || !device_is_ready(i2c_dev)) {
        i2c_dev = device_get_binding("I2C_0");
        if (i2c_dev == NULL) {
            printk("I2C device not found\n");
            return -1;
        }
    }	

    printk("MCP9808 Temperature Sensor on nRF54L15 DK\n");

    while (true) {
        i2c_buffer[0] = MCP9808_TEMPERATURE_REGISTER;
        
        do {
            err = i2c_write(i2c_dev, i2c_buffer, 1, MCP9808_I2C_ADDRESS);
            if (err < 0) {
                printk("MCP9808 write failed: %d\n", err);
                break;
            }

            err = i2c_read(i2c_dev, i2c_buffer, 2, MCP9808_I2C_ADDRESS);
            if (err < 0) {
                printk("MCP9808 read failed: %d\n", err);
                break;
            }
            
            float temperature = mcp9808_calculateTemperature(i2c_buffer[0], i2c_buffer[1]);
            printk("Temperature: %.2f °C\n", (double)temperature);

        } while (false);

        k_msleep(SLEEP_TIME_MS);
    }
    
    return 0;
}
