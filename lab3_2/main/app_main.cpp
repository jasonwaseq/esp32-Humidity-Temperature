#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "DFRobot_RGBLCD1602.h"
#define TAG "LCD_APP"
// I2C configuration for ESP32-C3
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_SDA_IO           10   // SDA -> connect to LCD SDA
#define I2C_MASTER_SCL_IO           8    // SCL -> connect to LCD SCL
#define I2C_MASTER_FREQ_HZ          100000
#define I2C_MASTER_TX_BUF_DISABLE   0
#define I2C_MASTER_RX_BUF_DISABLE   0
// I2C addresses (DFRobot RGB LCD1602 defaults)
#define LCD_ADDR 0x3E
#define RGB_ADDR 0x2D
// Initialize I2C
static void i2c_master_init()
{
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = (gpio_num_t)I2C_MASTER_SDA_IO;
    conf.scl_io_num = (gpio_num_t)I2C_MASTER_SCL_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ;
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, conf.mode,
                                       I2C_MASTER_RX_BUF_DISABLE,
                                       I2C_MASTER_TX_BUF_DISABLE, 0));
    ESP_LOGI(TAG, "I2C initialized on SDA=%d, SCL=%d", I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
}
extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting LCD demo...");
    // 1. Initialize I2C
    i2c_master_init();
    // 2. Initialize LCD driver (your custom ESP32 version)
    DFRobot_RGBLCD1602 lcd(I2C_MASTER_NUM, LCD_ADDR, RGB_ADDR);
    lcd.init();
    // 3. Set RGB backlight (white)
    lcd.setRGB(0, 0, 255);
    // 4. Print messages
    lcd.setCursor(0, 0);
    lcd.print("Hello CSE121!");
    lcd.setCursor(0, 1);
    lcd.print("Waseq");
    ESP_LOGI(TAG, "LCD text printed!");
    // 5. Keep running
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
