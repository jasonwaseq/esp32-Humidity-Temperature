#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "DFRobot_RGBLCD1602.h"

#define TAG "SHTC3_LCD"

// I2C Configuration
#define I2C_MASTER_SCL_IO 8
#define I2C_MASTER_SDA_IO 10
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 100000
#define I2C_MASTER_TIMEOUT_MS 1000

// SHTC3 Sensor
#define SHTC3_ADDR 0x70
#define SHTC3_CMD_WAKE  0x3517
#define SHTC3_CMD_SLEEP 0xB098
#define SHTC3_CMD_MEAS  0x7CA2

class SHTC3Sensor {
private:
    i2c_port_t i2c_num;
    
    bool checkCRC(uint8_t *data, uint8_t len, uint8_t crc) {
        uint8_t crc_calc = 0xFF;
        for (int i = 0; i < len; i++) {
            crc_calc ^= data[i];
            for (int j = 0; j < 8; j++) {
                crc_calc = (crc_calc & 0x80) ? ((crc_calc << 1) ^ 0x31) : (crc_calc << 1);
            }
        }
        return crc_calc == crc;
    }

public:
    SHTC3Sensor(i2c_port_t port) : i2c_num(port) {}

    void wake() {
        uint8_t cmd[2] = {static_cast<uint8_t>(SHTC3_CMD_WAKE >> 8), 
                          static_cast<uint8_t>(SHTC3_CMD_WAKE & 0xFF)};
        i2c_master_write_to_device(i2c_num, SHTC3_ADDR, cmd, 2, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    void sleep() {
        uint8_t cmd[2] = {static_cast<uint8_t>(SHTC3_CMD_SLEEP >> 8), 
                          static_cast<uint8_t>(SHTC3_CMD_SLEEP & 0xFF)};
        i2c_master_write_to_device(i2c_num, SHTC3_ADDR, cmd, 2, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
    }

    esp_err_t readMeasurement(uint16_t *temp_raw, uint16_t *hum_raw) {
        uint8_t cmd[2] = {static_cast<uint8_t>(SHTC3_CMD_MEAS >> 8), 
                          static_cast<uint8_t>(SHTC3_CMD_MEAS & 0xFF)};
        esp_err_t ret = i2c_master_write_to_device(i2c_num, SHTC3_ADDR, cmd, 2, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
        if (ret != ESP_OK) return ret;
        
        vTaskDelay(pdMS_TO_TICKS(20));
        
        uint8_t data[6];
        ret = i2c_master_read_from_device(i2c_num, SHTC3_ADDR, data, 6, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
        if (ret != ESP_OK) return ret;
        
        if (!checkCRC(data, 2, data[2])) {
            ESP_LOGE(TAG, "Temperature CRC failed");
            return ESP_FAIL;
        }
        if (!checkCRC(data + 3, 2, data[5])) {
            ESP_LOGE(TAG, "Humidity CRC failed");
            return ESP_FAIL;
        }
        
        *temp_raw = (data[0] << 8) | data[1];
        *hum_raw  = (data[3] << 8) | data[4];
        return ESP_OK;
    }

    float convertTemp(uint16_t raw) {
        return ((175.0f * raw) / 65535.0f) - 45.0f;
    }

    float convertHumidity(uint16_t raw) {
        return (100.0f * raw) / 65535.0f;
    }
};

extern "C" void app_main(void)
{
    // Initialize I2C bus
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = static_cast<gpio_num_t>(I2C_MASTER_SDA_IO),
        .scl_io_num = static_cast<gpio_num_t>(I2C_MASTER_SCL_IO),
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master = {
            .clk_speed = I2C_MASTER_FREQ_HZ,
        },
        .clk_flags = 0,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0));
    ESP_LOGI(TAG, "I2C initialized");

    // Create sensor and LCD objects
    SHTC3Sensor sensor(I2C_MASTER_NUM);
    DFRobot_RGBLCD1602 lcd(I2C_MASTER_NUM, 0x3E, 0x2D);

    // Initialize LCD
    lcd.init();
    vTaskDelay(pdMS_TO_TICKS(100));  // Give LCD time to fully initialize
    
    lcd.clear();
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Set white backlight
    lcd.setRGB(255, 255, 255);
    
    ESP_LOGI(TAG, "LCD initialized with white backlight");
    
    // Give everything time to stabilize
    vTaskDelay(pdMS_TO_TICKS(100));

    while (1) {
        sensor.wake();
        
        uint16_t temp_raw, hum_raw;
        if (sensor.readMeasurement(&temp_raw, &hum_raw) == ESP_OK) {
            float temp_c = sensor.convertTemp(temp_raw);
            float hum = sensor.convertHumidity(hum_raw);
            
            // Display on LCD
            lcd.setCursor(0, 0);
            lcd.print("Temp: ");
            
            char temp_str[16];
            snprintf(temp_str, sizeof(temp_str), "%dC   ", (int)roundf(temp_c));
            lcd.print(temp_str);
            
            lcd.setCursor(0, 1);
            lcd.print("Humidity: ");
            
            char hum_str[16];
            snprintf(hum_str, sizeof(hum_str), "%d%%   ", (int)roundf(hum));
            lcd.print(hum_str);
            
            // Also log to serial
            ESP_LOGI(TAG, "Temperature: %dC, Humidity: %d%%",
                     (int)roundf(temp_c),
                     (int)roundf(hum));
        } else {
            ESP_LOGE(TAG, "Measurement failed");
            lcd.setCursor(0, 0);
            lcd.print("Sensor Error    ");
            lcd.setCursor(0, 1);
            lcd.print("                ");
        }
        
        sensor.sleep();
        vTaskDelay(pdMS_TO_TICKS(1000)); // Update every 1 second lmao
    }
}
