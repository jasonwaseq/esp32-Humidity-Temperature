#include "DFRobot_RGBLCD1602.h"

static const char* TAG = "RGB_LCD";

DFRobot_RGBLCD1602::DFRobot_RGBLCD1602(i2c_port_t i2c_num, uint8_t lcdAddr, uint8_t rgbAddr)
: _i2c_num(i2c_num), _lcdAddr(lcdAddr), _rgbAddr(rgbAddr) {}

esp_err_t DFRobot_RGBLCD1602::init() {
    ESP_LOGI(TAG, "Initializing LCD at 0x%02X and RGB at 0x%02X", _lcdAddr, _rgbAddr);
    
    // RGB backlight init FIRST - do this before LCD
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Wake up RGB controller and configure it
    setReg(0x00, 0x01);  // MODE1 - wake from sleep
    vTaskDelay(pdMS_TO_TICKS(1));
    setReg(0x00, 0x00);  // MODE1 - normal operation
    vTaskDelay(pdMS_TO_TICKS(1));
    
    setReg(0x01, 0x20);  // MODE2 - OUTDRV = totem pole (bit 5 = 1)
    setReg(0x08, 0xFF);  // LEDOUT - PWM mode for all LEDs (11111111)
    
    // Set white backlight
    setReg(0x04, 255);   // Red
    setReg(0x03, 255);   // Green  
    setReg(0x02, 255);   // Blue
    
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // LCD initialization sequence
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Function set: 8-bit mode, 2 lines, 5x8 dots
    sendCommand(0x38);
    vTaskDelay(pdMS_TO_TICKS(5));
    sendCommand(0x38);
    vTaskDelay(pdMS_TO_TICKS(1));
    sendCommand(0x38);
    
    // Display control: display ON, cursor OFF, blink OFF
    sendCommand(0x0C);
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Clear display
    clear();
    
    // Entry mode: increment cursor, no shift
    sendCommand(0x06);
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Set contrast
    setContrast(50);
    
    vTaskDelay(pdMS_TO_TICKS(50));  // Extra delay before first use
    
    return ESP_OK;
}

void DFRobot_RGBLCD1602::clear() {
    sendCommand(LCD_CLEARDISPLAY);
    vTaskDelay(pdMS_TO_TICKS(2));
}

void DFRobot_RGBLCD1602::setCursor(uint8_t col, uint8_t row) {
    uint8_t addr = (row == 0 ? col : (0x40 + col));
    sendCommand(LCD_SETDDRAMADDR | addr);
}

void DFRobot_RGBLCD1602::print(const char* text) {
    for (size_t i = 0; i < strlen(text); i++) {
        sendData(text[i]);
        vTaskDelay(pdMS_TO_TICKS(1));  // Small delay between characters
    }
}

void DFRobot_RGBLCD1602::setRGB(uint8_t r, uint8_t g, uint8_t b) {
    setReg(0x04, r);  // Red PWM
    setReg(0x03, g);  // Green PWM
    setReg(0x02, b);  // Blue PWM
    ESP_LOGI(TAG, "RGB set to R=%d G=%d B=%d", r, g, b);
}

void DFRobot_RGBLCD1602::setContrast(uint8_t contrast) {
    // Contrast range: 0-63
    if (contrast > 63) contrast = 63;
    
    // Function set with extended instruction (0x39 = 0011 1001)
    sendCommand(0x39);  // 8-bit, 2-line, instruction table 1
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Set contrast (low 4 bits)
    sendCommand(0x70 | (contrast & 0x0F));
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Power/ICON/Contrast control (high 2 bits) + booster on
    sendCommand(0x5C | ((contrast >> 4) & 0x03));
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Follower control - internal follower circuit on
    sendCommand(0x6E);  // Follower on with amplification ratio
    vTaskDelay(pdMS_TO_TICKS(200));
    
    // Return to normal instruction set
    sendCommand(0x38);  // 8-bit, 2-line, instruction table 0
    vTaskDelay(pdMS_TO_TICKS(1));
}

esp_err_t DFRobot_RGBLCD1602::sendCommand(uint8_t cmd) {
    uint8_t data[2] = {0x80, cmd};
    esp_err_t ret = i2c_master_write_to_device(_i2c_num, _lcdAddr, data, 2, pdMS_TO_TICKS(100));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD command 0x%02X failed", cmd);
    }
    return ret;
}

esp_err_t DFRobot_RGBLCD1602::sendData(uint8_t dataByte) {
    uint8_t data[2] = {0x40, dataByte};
    return i2c_master_write_to_device(_i2c_num, _lcdAddr, data, 2, pdMS_TO_TICKS(100));
}

void DFRobot_RGBLCD1602::setReg(uint8_t addr, uint8_t data) {
    uint8_t buf[2] = {addr, data};
    esp_err_t ret = i2c_master_write_to_device(_i2c_num, _rgbAddr, buf, 2, pdMS_TO_TICKS(100));
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RGB register 0x%02X write failed", addr);
    }
}

void DFRobot_RGBLCD1602::delayMs(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}
