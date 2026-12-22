#pragma once
#include "../app.hpp"

namespace desk {
class CalculatorApp final : public App {
    static constexpr const char *keys[] = {
        "C", "<", "%", "/", "7", "8", "9", "*", "4", "5", "6", "-",
        "1", "2", "3", "+", "+/-", "0", ".", "="
    };
    double lhs = 0;
    char op = 0, value[24] = "0";
    bool fresh = true, error = false;

    void clear() {
        op = 0;
        lhs = 0;
        fresh = true;
        error = false;
        strcpy(value, "0");
    }
    void result(double n) {
        error = !isfinite(n);
        if (error) { strcpy(value, "Error"); op = 0; }
        else snprintf(value, sizeof(value), "%.9g", n);
        fresh = true;
    }
    void press(int i) {
        if (error) clear();
        char c = keys[i][0];
        double n = atof(value);
        if (c == 'C') clear();
        else if (i == 16) {
            if (n != 0) {
                bool replace = fresh;
                result(-n);
                fresh = replace;
            }
        } else if (c == '<') {
            if (!fresh && strlen(value) > 1) value[strlen(value) - 1] = 0;
            else strcpy(value, "0");
            if (!strcmp(value, "-")) strcpy(value, "0");
        } else if (c == '%') {
            result(n / 100);
            fresh = false;
        } else if (isdigit(c) || c == '.') {
            if (fresh || strchr(value, 'e')) strcpy(value, "0");
            fresh = false;
            if (c == '.' && strchr(value, '.')) return;
            if (!strcmp(value, "0") && c != '.') value[0] = 0;
            size_t len = strlen(value);
            if (len < 10) { value[len] = c; value[len + 1] = 0; }
        } else {
            if (op && !fresh) {
                if (op == '+') n = lhs + n;
                if (op == '-') n = lhs - n;
                if (op == '*') n = lhs * n;
                if (op == '/') n = n == 0 ? NAN : lhs / n;
                result(n);
                if (error) return;
            }
            lhs = n;
            op = c == '=' ? 0 : c;
            fresh = true;
        }
    }
    static int x(int i) { return 116 + i % 4 * 78; }
    static int y(int i) { return 135 + i / 4 * 57; }
public:
    void tap(Point p) override {
        for (int i = 0; i < 20; ++i) {
            if (near(p, x(i), y(i), 37, 27)) {
                press(i);
                Serial.printf("CALC key=%s value=%s\n", keys[i], value);
                invalidate();
                return;
            }
        }
    }
    void draw() override {
        char symbol[] = {op, 0};
        text(cx, 32, op ? symbol : "CALC", 2, gold);
        text(cx, 76, value, strlen(value) <= 11 ? 4 : 3, error ? pink : white);
        for (int i = 0; i < 20; ++i) {
            bool action = i % 4 == 3;
            screen.fillRoundRect(x(i)-35, y(i)-25, 70, 50, 19, action ? gold : tile);
            text(x(i), y(i), keys[i], 3, action ? base : i < 3 ? cyan : white);
        }
    }
};
} // namespace desk
