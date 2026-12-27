#pragma once

enum QualityLevel {
    QUALITY_LOW = 0,
    QUALITY_MEDIUM = 1,
    QUALITY_HIGH = 2
};

enum BackgroundTheme {
    BG_AURORA = 0,
    BG_OCEAN = 1,
    BG_SUNSET = 2,
    BG_EMERALD = 3,
    BG_MIDNIGHT = 4,
    BG_COUNT = 5
};

struct AppSettings {
    int quality = QUALITY_MEDIUM;       // 0: Low, 1: Medium, 2: High
    int target_fps = 60;                // 30 or 60
    float refraction = 1.0f;            // 0.0 .. 2.0
    float blur = 1.0f;                  // 0.0 .. 2.0
    float reflection = 1.0f;            // 0.0 .. 2.0
    float dispersion = 1.0f;            // 0.0 .. 2.0 (chromatic aberration)
    float anim_speed = 1.0f;            // 0.5 .. 2.0
    int bg_theme = BG_AURORA;           // 0 .. BG_COUNT-1
    bool show_debug = true;             // FPS & debug overlay
    bool rear_touch_light = true;       // Rear touchpad shifts specular light

    void reset_defaults() {
        quality = QUALITY_MEDIUM;
        target_fps = 60;
        refraction = 1.0f;
        blur = 1.0f;
        reflection = 1.0f;
        dispersion = 1.0f;
        anim_speed = 1.0f;
        bg_theme = BG_AURORA;
        show_debug = true;
        rear_touch_light = true;
    }
};

const char* quality_label(int q);
const char* bg_theme_label(int t);
bool load_settings(AppSettings& s);
bool save_settings(const AppSettings& s);
