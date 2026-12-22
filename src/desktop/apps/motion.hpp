#pragma once
#include "../app.hpp"
#include "../../motion.hpp"

namespace desk {
class MotionApp final : public App {
    factory::MotionSensor::Sample sample{};
    bool valid = false;
    uint32_t next = 0;
    float offsetX = 0, offsetY = 0;

    void read() {
        sample = {};
        valid = motion::imuReady && motion::imu.read(motion::motionBus, sample);
        invalidate();
    }
public:
    void enter() override {
        motion::imuReady = motion::imu.init(motion::motionBus);
        offsetX = offsetY = 0;
        next = millis() + 50;
        valid = false;
    }
    void tick(uint32_t now, bool active) override {
        if (!active || int32_t(now - next) < 0) return;
        read();
        next = now + (valid ? 100 : 500);
    }
    void tap(Point p) override {
        if (!valid) { enter(); return; }
        if (near(p, cx, 176, 90, 85)) {
            offsetX = sample.accel[0];
            offsetY = sample.accel[1];
            invalidate();
        }
    }
    void report() const {
        Serial.printf("IMU ok=%d ticks=%u a=%.2f,%.2f,%.2f g=%.2f,%.2f,%.2f temp=%.1f\n",
            valid, unsigned(sample.timestamp), sample.accel[0], sample.accel[1], sample.accel[2],
            sample.gyro[0], sample.gyro[1], sample.gyro[2], sample.celsius);
    }
    void draw() override {
        label(cx, 51, "运动传感器");
        if (!valid) {
            text(cx, cy - 22, "QMI8658", 4, pink);
            label(cx, cy + 32, "点击重试", soft);
            return;
        }
        constexpr int y = 167;
        screen.fillCircle(cx, y, 85, tile);
        for (int r : {38, 75}) screen.drawCircle(cx, y, r, 0x4B0B);
        screen.drawFastHLine(cx - 78, y, 157, soft);
        screen.drawFastVLine(cx, y - 78, 157, soft);
        float dx = sample.accel[0] - offsetX, dy = sample.accel[1] - offsetY;
        float k = 67 / fmaxf(9.807f, hypotf(dx, dy));
        int x1 = cx + lroundf(dx * k), y1 = y - lroundf(dy * k);
        screen.fillCircle(x1, y1, 14, pink);
        screen.fillCircle(x1 - 4, y1 - 4, 4, white);
        text(103, 144, "QMI", 2, soft);
        text(103, 169, "8658", 3);
        char buf[32];
        snprintf(buf, sizeof(buf), "%.1f", sample.celsius);
        text(364, 144, "TEMP C", 2, soft);
        text(364, 169, buf, 3, gold);
        text(cx, 275, "X        Y        Z", 2, soft);
        for (int axis = 0; axis < 3; ++axis) {
            int x = cx + (axis - 1) * 108;
            snprintf(buf, sizeof(buf), "%+.2f", sample.accel[axis]);
            text(x, 304, buf, 2, cyan);
            snprintf(buf, sizeof(buf), "%+.1f", sample.gyro[axis]);
            text(x, 341, buf, 2, gold);
        }
        text(cx - 66, 374, "m/s^2", 2, cyan);
        text(cx + 66, 374, "deg/s", 2, gold);
        label(cx, 402, "点圆心设参考点", soft, 1);
    }
};
} // namespace desk
