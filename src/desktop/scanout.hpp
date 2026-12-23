#pragma once
#include "app.hpp"

namespace desk {
// Board schematic: J3 pin 11 (LCD_TE) goes to GPIO13. CO5300 35h, mode 0
// sends one pulse per vertical blank. Keep a bounded fallback for other panels.
namespace vsync {
inline volatile uint32_t edge = 0, period = 0, ticks = 0;
inline void ARDUINO_ISR_ATTR pulse() {
    uint32_t now = micros();
    uint32_t elapsed = now-edge;
    if (elapsed >= 8000 && elapsed <= 40000) period = elapsed;
    edge = now;
    ticks = ticks + 1;
}
inline void begin() {
    pinMode(13, INPUT);
    attachInterrupt(13,pulse,RISING);
    amoled::bus.beginWrite();
    amoled::bus.writeC8D8(CO5300_WC_TEARON,0);
    amoled::bus.endWrite();
}
inline bool sync() {
    uint32_t start=micros(), interval=period;
    if (!interval || start-edge > 2*interval) return false;
    // At 40 MHz the transfer takes longer than the panel's scan of the
    // icon rows. Start behind the read cursor and finish before its next pass.
    uint32_t phase = interval*3/10;
    while (micros()-start < interval+1200) {
        uint32_t age = micros()-edge;
            // A DMA frame takes ~15.7 ms. Allow a late start within the
            // first half of the scan instead of waiting a full extra period
            // after a touch or IMU read. The whole strip stays behind scanout.
            if (age >= phase && age < interval/2) return true;
        int left = int(phase)-int(age);
        if (left < 0) left += interval;
        if (left > 1600) delay(1);
        else delayMicroseconds(25);
    }
    return false;
}
} // namespace vsync

// Single address window, two internal buffers. While DMA sends one strip,
// the CPU composes the next from the immutable, panel-order PSRAM caches.
class Scanout {
    static constexpr int rows = 16;
    spi_device_handle_t device = nullptr;
    uint16_t *buffer[2]{};
    spi_transaction_ext_t tx{};
    bool sending = false;

    void finish() {
        if (!sending) return;
        if (spi_device_polling_end(device,portMAX_DELAY) != ESP_OK) ++errors;
        sending=false;
    }
public:
    uint32_t duration=0, synced=0, errors=0, missed=0;
    void begin() {
        vsync::begin();
        spi_device_interface_config_t config{};
        config.command_bits=8;
        config.address_bits=24;
        config.clock_speed_hz=ESP32QSPI_FREQUENCY;
        config.spics_io_num=-1;
        config.flags=SPI_DEVICE_HALFDUPLEX;
        config.queue_size=1;
        for (auto &ptr : buffer) ptr = static_cast<uint16_t *>(
            heap_caps_malloc(rows*LCD_WIDTH*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));
        if (!buffer[0] || !buffer[1] ||
            spi_bus_add_device(ESP32QSPI_SPI_HOST,&config,&device) != ESP_OK) {
            for (auto &ptr : buffer) { free(ptr); ptr=nullptr; }
            device=nullptr;
        }
    }
    bool available() const { return device; }
    template<class Fill>
    void send(int top, int end, Fill fill) {
        auto copy = [&](int i,int y) {
            fill(buffer[i],y,min(rows,end-y));
        };
        copy(0,top);
        if (vsync::sync()) ++synced;
        else ++missed;
        uint32_t start = micros();
        amoled::panel.startWrite();
        amoled::panel.writeAddrWindow(0,top,LCD_WIDTH,end-top);
        amoled::panel.endWrite();
        if (spi_device_acquire_bus(device,portMAX_DELAY) != ESP_OK) { ++errors; return; }
        digitalWrite(LCD_CS,LOW);
        int i=0;
        for (int y=top; y<end; y+=rows) {
            finish();
            tx.base.flags = SPI_TRANS_MODE_QIO;
            tx.base.cmd=0x32;
            tx.base.addr=0x003C00;
            if (y!=top) tx.base.flags |= SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
            tx.base.tx_buffer=buffer[i];
            tx.base.length=LCD_WIDTH*min(rows,end-y)*16;
            if (spi_device_polling_start(device,&tx.base,portMAX_DELAY)!=ESP_OK) {
                ++errors;
                break;
            }
            sending=true;
            i^=1;
            if (y+rows<end) copy(i,y+rows);
        }
        finish();
        digitalWrite(LCD_CS,HIGH);
        spi_device_release_bus(device);
        duration=micros()-start;
    }
};
} // namespace desk
