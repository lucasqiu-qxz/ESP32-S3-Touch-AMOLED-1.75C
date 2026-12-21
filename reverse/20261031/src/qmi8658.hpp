#pragma once
#include <cstdint>

namespace factory {
// 按 Motion 使用的路径还原。Bus 的 read(reg, dst, n) 和 write(reg, value)
// 由调用方提供。原 I2C 适配器使用 400000 Hz，每次请求的超时参数为 1000。
struct MotionSensor {
    static constexpr uint8_t address = 0x6b; // 0x4201CA9C
    uint32_t last24 = 0, ticks = 0;

    template<class Bus>
    static constexpr bool updateRate(Bus& bus, uint8_t reg, uint8_t value) {
        uint8_t old = 0;
        return bus.read(reg, &old, 1) && bus.write(reg, (old & 0xf0) | value);
    }

    template<class Bus>
    constexpr bool init(Bus& bus) {
        // 0x4202B7F4，首个字节为寄存器号，第二个字节为值。
        uint8_t who = 0;
        ticks = last24 = 0;
        if (!bus.read(0, &who, 1) || who != 0x05) return false;
        if (!(bus.write(2, 0x60) && bus.write(3, 0x23) && updateRate(bus, 3, 3) &&
              bus.write(4, 0x43) && updateRate(bus, 4, 3) && bus.write(8, 3))) return false;
        // Motion 的调用者还会重配加速度采样率和单位，见 0x4201CAA9..0x4201CADF。
        return bus.write(3, 0x23) && updateRate(bus, 3, 4) && bus.write(6, 3);
    }

    struct Sample {
        float accel[3]{};   // Motion 选择 m/s²
        float gyro[3]{};    // Motion 选择 °/s
        float celsius = 0;
        uint32_t timestamp = 0;
    };

    static constexpr int32_t signedPair(const uint8_t* d) {
        const int32_t w = d[0] | (int32_t(d[1]) << 8);
        return w >= 32768 ? w - 65536 : w;
    }

    template<class Bus>
    constexpr bool read(Bus& bus, Sample& out) {             // 0x4202B9E8
        uint8_t d[12]{};
        if (bus.read(0x30, d, 3)) {
            const uint32_t t = d[0] | uint32_t(d[1]) << 8 | uint32_t(d[2]) << 16;
            ticks += (t - last24) & 0xffffffu;
            last24 = t;
            out.timestamp = ticks;
        }
        if (!bus.read(0x35, d, 12)) return false;
        for (int i = 0; i < 3; ++i) {
            out.accel[i] = signedPair(d + 2*i) * 9.807f / 4096.0f;
            out.gyro[i] = signedPair(d + 6 + 2*i) / 64.0f;
        }
        if (!bus.read(0x33, d, 2)) return false;            // 0x4202B9A0
        out.celsius = signedPair(d) / 256.0f;
        return true;
    }
};
} // namespace factory
