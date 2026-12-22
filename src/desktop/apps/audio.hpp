#pragma once
#include "../app.hpp"
#include <driver/i2s_std.h>
#include "../../../examples/arduino/examples/07_ES8311/es8311.h"

namespace desk {
class AudioApp final : public App {
    // A local two-voice chime. The UI feeds small PCM blocks to the DMA ring.
    static constexpr unsigned rate = 16000, beat = 4000;
    static constexpr uint16_t notes[] = {
        392,494,587,740,659,587,494,440, 330,392,494,587,523,494,440,392,
        392,494,587,784,740,587,494,440, 330,440,523,659,587,494,392,392
    };
    static constexpr unsigned frames = sizeof(notes)/sizeof(notes[0]) * beat;
    i2s_chan_handle_t tx = nullptr;
    es8311_handle_t codec = nullptr;
    bool enabled = false, failed = false;
    unsigned sent = 0, volume = 45;
    uint32_t drainedAt = 0, drawnAt = 0;
    int16_t wave[256]{};
    int16_t block[2*256]{};

    bool start() {
        i2s_chan_config_t cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
        cfg.dma_desc_num = 10;
        cfg.dma_frame_num = 256;
        cfg.auto_clear = true;
        if (i2s_new_channel(&cfg, &tx, nullptr) != ESP_OK) return false;
        i2s_std_config_t fmt = {
            .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate),
            .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
            .gpio_cfg = {
                .mclk = gpio_num_t(PIN_ES7210_MCLK), .bclk = gpio_num_t(PIN_ES7210_BCLK),
                .ws = gpio_num_t(PIN_ES7210_LRCK), .dout = gpio_num_t(PIN_ES8311_DOUT),
                .din = I2S_GPIO_UNUSED, .invert_flags = {}
            }
        };
        if (i2s_channel_init_std_mode(tx, &fmt) != ESP_OK || i2s_channel_enable(tx) != ESP_OK) return false;
        enabled = true;
        codec = es8311_create(0, ES8311_ADDRESS_0);
        es8311_clock_config_t clock{false, false, true, rate*256, rate};
        if (!codec || es8311_init(codec, &clock, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK ||
            es8311_voice_volume_set(codec, 78, nullptr) != ESP_OK ||
            es8311_voice_mute(codec, false) != ESP_OK) return false;
        digitalWrite(PA, HIGH);
        sent = drainedAt = 0;
        Serial.println("AUDIO ES8311 ready 16000 Hz stereo");
        return true;
    }
    void stop() {
        digitalWrite(PA, LOW);
        if (codec) {
            es8311_voice_mute(codec, true);
            es8311_delete(codec);
            codec = nullptr;
        }
        if (enabled) i2s_channel_disable(tx);
        enabled = false;
        if (tx) { i2s_del_channel(tx); tx = nullptr; }
        invalidate();
        Serial.printf("AUDIO stopped sent=%u error=%d\n", sent, failed);
    }
    void adjust(Point p) {
        if (near(p, cx, 330, 170, 38)) {
            volume = constrain(p.x - 83, 0, 300) / 3;
            invalidate();
        }
    }
public:
    void begin() override {
        pinMode(PA, OUTPUT);
        digitalWrite(PA, LOW);
        for (unsigned i = 0; i < 256; ++i) wave[i] = roundf(16000 * sinf(i*PI/128));
    }
    void leave() override { if (tx) stop(); }
    void tap(Point p) override {
        if (near(p, cx, 245, 94, 35)) {
            if (tx) stop();
            else { failed = !start(); if (failed) stop(); }
            invalidate();
        } else adjust(p);
    }
    void drag(Point, Point p, bool) override { adjust(p); }
    void tick(uint32_t now, bool active) override {
        if (!active || !tx) return;
        if (sent >= frames) {
            if (now - drainedAt >= 170) stop();
            return;
        }
        // No waiting for DMA space. Never block touch or the background timer.
        for (int pass = 0; pass < 10 && sent < frames; ++pass) {
            unsigned n = min(256u, frames - sent);
            for (unsigned i = 0; i < n; ++i) {
                unsigned j = sent + i, t = j % beat, hz = notes[j / beat];
                unsigned phase = t * hz * 256u / rate;
                int sample = wave[phase & 255] + wave[(phase/2) & 255]/3;
                int envelope = min(120u, t) * (beat-t) / beat;
                int16_t out = sample * envelope * int(volume) / 12000;
                block[2*i] = block[2*i+1] = out;
            }
            size_t wrote = 0;
            auto err = i2s_channel_write(tx, block, n * 4, &wrote, 0);
            sent += wrote / 4;
            if (err == ESP_ERR_TIMEOUT) break;
            if (err != ESP_OK) { failed = true; stop(); return; }
        }
        if (sent == frames) drainedAt = now;
        if (now - drawnAt >= 80) { drawnAt = now; invalidate(); }
    }
    void report() const {
        Serial.printf("AUDIO playing=%d sent=%u volume=%u error=%d\n", enabled, sent, volume, failed);
    }
    void draw() override {
        label(cx, 54, "声音测试");
        text(cx, 97, "ES8311  /  16 kHz", 2, soft);
        for (int i=0; i<25; ++i) {
            int h = enabled ? 12 + int(55*fabsf(sinf(i*.63f + sent*.0003f))) : 10 + (i%3)*4;
            screen.fillRoundRect(cx+(i-12)*11-3, 154-h/2, 7, h, 3, enabled ? pink : soft);
        }
        pill(cx, 245, 186, failed ? "重试" : enabled ? "停止" : "播放音乐", pink);
        screen.fillRoundRect(83, 325, 300, 10, 5, tile);
        if (volume) screen.fillRoundRect(83, 325, 3*volume, 10, 5, pink);
        screen.fillCircle(83 + 3*volume, 330, 14, white);
        char buf[32];
        snprintf(buf, sizeof(buf), "音量 %u%%", volume);
        label(cx, 380, buf, soft);
    }
};
} // namespace desk
