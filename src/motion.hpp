#pragma once
#include <Wire.h>
#include "qmi8658.hpp"

namespace motion {
using factory::MotionSensor;
struct MotionBus {
    bool write(uint8_t reg, uint8_t value) {
        Wire.beginTransmission(MotionSensor::address);
        Wire.write(reg);
        Wire.write(value);
        return Wire.endTransmission() == 0;
    }

    bool read(uint8_t reg, uint8_t *bytes, size_t n) {
        Wire.beginTransmission(MotionSensor::address);
        Wire.write(reg);
        if (Wire.endTransmission(false) || Wire.requestFrom(MotionSensor::address, n) != n)
            return false;
        return Wire.readBytes(bytes, n) == n;
    }
};
inline MotionBus motionBus;
inline MotionSensor imu;
inline bool imuReady = false;
} // namespace motion
