#pragma once
#include "../app.hpp"

// Optional example. Register it in catalog.hpp to fill the last tile on page three.
namespace desk {
class CounterApp final : public App {
    unsigned value = 0;
public:
    void tap(Point p) override {
        if (near(p, cx, 315, 80, 30)) ++value;
        else if (near(p, cx, 380, 70, 25)) value = 0;
        else return;
        invalidate();
    }
    void draw() override {
        label(cx, 80, "计数器");
        char buf[16];
        snprintf(buf, sizeof(buf), "%u", value);
        text(cx, 195, buf, 6, cyan);
        pill(cx, 315, 160, "加一", cyan);
        pill(cx, 380, 140, "清零");
    }
};
} // namespace desk
