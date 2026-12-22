#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX.h>
#include <canvas/Arduino_Canvas.h>
#include <databus/Arduino_ESP32QSPI.h>
#include <display/Arduino_CO5300.h>
#include <touch/TouchDrvCST92xx.h>
#include <pin_config.h>

namespace amoled {
constexpr int cx = LCD_WIDTH / 2;
constexpr int cy = LCD_HEIGHT / 2;
constexpr uint8_t brightness = 110;

// The launcher also has a streaming SPI handle on this bus. Each transfer
// acquires it only for the duration of the transaction.
inline Arduino_ESP32QSPI bus(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3, true);
// The CO5300's active area starts six columns into display RAM.
inline Arduino_CO5300 panel(&bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
inline Arduino_Canvas screen(LCD_WIDTH, LCD_HEIGHT, &panel);
inline TouchDrvCST92xx touch;
inline volatile bool touchPending = false;
inline bool displayReady = false;
inline bool touchReady = false;
inline bool dimmed = false;
inline uint32_t lastActivity = 0;

inline void ARDUINO_ISR_ATTR onTouch() {
    touchPending = true;
}

inline bool startTouch() {
    if (!Wire.begin(IIC_SDA, IIC_SCL)) return false;
    touch.setPins(TP_RST, TP_INT);
    if (!touch.begin(Wire, CST92XX_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) return false;
    // Leave the controller's identification mode before accepting interrupts.
    touch.reset();
    delay(60);
    touch.setMaxCoordinates(LCD_WIDTH - 1, LCD_HEIGHT - 1);
    touch.setMirrorXY(true, true);
    attachInterrupt(TP_INT, onTouch, FALLING);
    return true;
}

inline void centered(const char *text, int y, int size, uint16_t color) {
    screen.setTextSize(size);
    screen.setTextColor(color);
    screen.setCursor(cx - static_cast<int>(strlen(text)) * 3 * size, y);
    screen.print(text);
}
}  // namespace amoled
