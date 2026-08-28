#include <stdio.h>

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_SDA_GPIO 8
#define I2C_SCL_GPIO 9
#define MLX90614_ADDRESS 0x5A
#define MLX90614_OBJECT_TEMPERATURE 0x07
#define I2C_TIMEOUT_MS 100

static const char *TAG = "mlx90614";

void app_main(void)
{
	i2c_master_bus_config_t bus_config = {
		.i2c_port = I2C_NUM_0,
		.sda_io_num = I2C_SDA_GPIO,
		.scl_io_num = I2C_SCL_GPIO,
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = 7,
		.flags.enable_internal_pullup = true,
	};

	i2c_master_bus_handle_t bus_handle;
	ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

	i2c_device_config_t device_config = {
		.dev_addr_length = I2C_ADDR_BIT_LEN_7,
		.device_address = MLX90614_ADDRESS,
		.scl_speed_hz = 100000,
	};

	i2c_master_dev_handle_t device_handle;
	ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &device_config, &device_handle));
	ESP_LOGI(TAG, "MLX90614 found at 0x%02X; reading object temperature", MLX90614_ADDRESS);

	while (true) {
		uint8_t command = MLX90614_OBJECT_TEMPERATURE;
		uint8_t response[3];
		esp_err_t result = i2c_master_transmit_receive(
			device_handle, &command, 1, response, sizeof(response), I2C_TIMEOUT_MS);

		if (result == ESP_OK) {
			uint16_t raw_temperature = (uint16_t)response[0] | ((uint16_t)response[1] << 8);
			float temperature_celsius = (raw_temperature * 0.02f) - 273.15f;
			ESP_LOGI(TAG, "Object temperature: %.2f C", temperature_celsius);
		} else {
			ESP_LOGE(TAG, "Temperature read failed: %s", esp_err_to_name(result));
		}

		vTaskDelay(pdMS_TO_TICKS(1000));
	}

}
