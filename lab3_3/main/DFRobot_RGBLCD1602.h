#ifndef __DFRobot_RGBLCD1602_H__
#define __DFRobot_RGBLCD1602_H__

#include "driver/i2c.h"
#include "esp_log.h"
#include <string.h>

// Default I2C addresses
#define LCD_ADDRESS     0x3E
#define RGB_ADDRESS     0x2D

// Color presets
#define WHITE           0
#define RED             1
#define GREEN           2
#define BLUE            3

// RGB Controller registers
#define REG_MODE1       0x00
#define REG_MODE2       0x01
#define REG_OUTPUT      0x08

// LCD Commands
#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME   0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_FUNCTIONSET  0x20
#define LCD_SETDDRAMADDR 0x80

// LCD Flags
#define LCD_ENTRYLEFT 0x02
#define LCD_ENTRYSHIFTDECREMENT 0x00
#define LCD_DISPLAYON 0x04
#define LCD_CURSOROFF 0x00
#define LCD_BLINKOFF  0x00

class DFRobot_RGBLCD1602 {
public:
    DFRobot_RGBLCD1602(i2c_port_t i2c_num, uint8_t lcdAddr = LCD_ADDRESS, uint8_t rgbAddr = RGB_ADDRESS);
    
    esp_err_t init();
    void clear();
    void setCursor(uint8_t col, uint8_t row);
    void print(const char* text);
    void setRGB(uint8_t r, uint8_t g, uint8_t b);
    void setContrast(uint8_t contrast);

private:
    esp_err_t sendCommand(uint8_t cmd);
    esp_err_t sendData(uint8_t data);
    void setReg(uint8_t addr, uint8_t data);
    void delayMs(uint32_t ms);
    
    i2c_port_t _i2c_num;
    uint8_t _lcdAddr;
    uint8_t _rgbAddr;
};

#endif
