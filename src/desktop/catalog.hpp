#pragma once
#include "app.hpp"
#include "factory_icons.hpp"
#include "apps/focus.hpp"
#include "apps/motion.hpp"
#include "apps/touch.hpp"
#include "apps/sketch.hpp"
#include "apps/calculator.hpp"
#include "apps/stopwatch.hpp"
#include "apps/settings.hpp"
#include "apps/audio.hpp"
#include "apps/animation.hpp"
#include "apps/speed.hpp"
#include "apps/album.hpp"
#include "apps/farm.hpp"
#include "apps/pet.hpp"

namespace desk {
inline FocusApp pomodoro;
inline MotionApp motionViewer;
inline TouchApp crosshair;
inline SketchApp sketch;
inline CalculatorApp calculator;
inline ButtonApp buttons;
inline StopwatchApp stopwatch;
inline SettingsApp settings;
inline AudioApp audioPlayer;
inline AnimationApp animation;
inline SpeedApp speedometer;
inline AlbumApp album;
inline FarmApp farm;
inline PetApp pet;

// Initial order. IDs persist across updates and must be unique, without commas.
// With no factory image the launcher draws a colored tile and your glyph.
inline const Entry apps[] = {
    {"focus", "番茄钟", pomodoro, icons::Pomodoro},
    {"motion", "运动", motionViewer, icons::Motion},
    {"touch", "触摸", crosshair, icons::Crosshair},
    {"sketch", "画板", sketch, icons::DrawPanel},
    {"calc", "计算器", calculator, icons::Calculator},
    {"buttons", "按键", buttons, icons::ButtonTest},
    {"watch", "秒表", stopwatch, nullptr, RGB565(43, 181, 195), nullptr},
    {"settings", "设置", settings, icons::Settings},
    {"audio", "声音", audioPlayer, icons::MusicPlayer},
    {"clips", "动画", animation, nullptr, RGB565(103, 83, 229), nullptr},
    {"speed", "码表", speedometer, nullptr, RGB565(241, 96, 51), nullptr},
    {"album", "相册", album, nullptr, RGB565(86, 113, 229), nullptr},
    {"farm", "我的农场", farm, nullptr, RGB565(88, 188, 107), nullptr},
    {"pet", "我的宠物", pet, nullptr, RGB565(253, 175, 80), nullptr},
};
} // namespace desk
