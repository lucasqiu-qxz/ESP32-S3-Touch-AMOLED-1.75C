#include "amoled.hpp"

using namespace amoled;
namespace {
constexpr uint16_t mint = 0x5FF9;
constexpr uint16_t slate = 0x9D36;
int16_t lastX = -1, lastY = -1;
uint32_t samples = 0;

void drawScreen() {
    screen.fillScreen(RGB565_BLACK);
    screen.drawCircle(cx, cy, 223, 0x2227);
    screen.fillArc(cx, cy, 224, 219, 252, 288, mint);
    centered("W A V E S H A R E", 64, 2, mint);
    centered("ESP32-S3", 98, 4, RGB565_WHITE);

    const uint16_t colors[] = {RGB565_RED, RGB565_GREEN, RGB565_BLUE};
    for (int i = 0; i < 3; ++i) {
        screen.fillRoundRect(cx - 137 + 94 * i, 157, 86, 42, 10, colors[i]);
    }

    if (samples) {
        char coords[24];
        snprintf(coords, sizeof(coords), "X %03d  Y %03d", lastX, lastY);
        centered(coords, 231, 4, RGB565_WHITE);
        centered("TOUCH DETECTED", 297, 3, mint);
    } else {
        centered(touchReady ? "TAP TO TEST" : "TOUCH ERROR", 231, 5, RGB565_WHITE);
        centered(touchReady ? touch.getModelName() : "CHECK I2C", 297, 3,
                 touchReady ? mint : RGB565_RED);
    }
    centered("466 x 466  AMOLED", 369, 2, slate);
    if (samples) {
        screen.fillCircle(lastX, lastY, 14, RGB565_BLACK);
        screen.fillCircle(lastX, lastY, 11, RGB565_WHITE);
        screen.fillCircle(lastX, lastY, 7, mint);
    }
    // A full frame keeps the origin and dimensions even, as required by CO5300.
    screen.flush();
}

void reportStatus() {
    Serial.printf("up=%lus flash=%luMiB psram=%luMiB CO5300=%s touch=%s samples=%lu x=%d y=%d\n",
                  millis() / 1000UL, ESP.getFlashChipSize() / 1048576UL,
                  ESP.getPsramSize() / 1048576UL, displayReady ? "frame-sent" : "init-failed",
                  touchReady ? touch.getModelName() : "offline",
                  static_cast<unsigned long>(samples), lastX, lastY);
}
}  // namespace

void setup() {
    Serial.begin(115200);
    touchReady = startTouch();
    displayReady = screen.begin();
    if (displayReady) {
        panel.setBrightness(brightness);
        drawScreen();
    }
    lastActivity = millis();
    reportStatus();
}

void loop() {
    static uint32_t lastReport = 0;
    const uint32_t now = millis();
    if (touchReady && touchPending) {
        touchPending = false;
        // SensorLib writes all reported points, including a possible second finger.
        int16_t x[2], y[2];
        if (touch.getPoint(x, y, 2) && x[0] >= 0 && x[0] < LCD_WIDTH &&
            y[0] >= 0 && y[0] < LCD_HEIGHT) {
            lastX = x[0];
            lastY = y[0];
            ++samples;
            lastActivity = now;
            Serial.printf("TOUCH x=%d y=%d\n", lastX, lastY);
            if (displayReady) {
                if (dimmed) panel.setBrightness(brightness);
                dimmed = false;
                drawScreen();
            }
        }
    }
    if (displayReady && !dimmed && now - lastActivity >= 60000) {
        panel.setBrightness(16);
        dimmed = true;
    }
    if (now - lastReport >= 3000) {
        lastReport = now;
        reportStatus();
    }
    delay(5);
}
