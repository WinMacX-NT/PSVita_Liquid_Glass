#include "settings.h"
#include "math_types.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

#ifdef __vita__
#include <psp2/io/stat.h>
#endif

static const char* kSettingsDir = "ux0:data/VitaLiquidGlass";
static const char* kSettingsPath = "ux0:data/VitaLiquidGlass/settings.cfg";

const char* quality_label(int q) {
    switch (q) {
        case QUALITY_LOW: return "LOW";
        case QUALITY_MEDIUM: return "MEDIUM";
        case QUALITY_HIGH: return "HIGH";
        default: return "MEDIUM";
    }
}

const char* bg_theme_label(int t) {
    switch (t) {
        case BG_AURORA: return "AURORA MIST";
        case BG_OCEAN: return "OCEAN PRISM";
        case BG_SUNSET: return "SUNSET SILK";
        case BG_EMERALD: return "EMERALD GARDEN";
        case BG_MIDNIGHT: return "MIDNIGHT NEON";
        default: return "AURORA MIST";
    }
}

bool load_settings(AppSettings& s) {
    s.reset_defaults();
    FILE* f = std::fopen(kSettingsPath, "r");
    if (!f) return false;

    char line[128];
    while (std::fgets(line, sizeof(line), f)) {
        char key[64];
        float val = 0.0f;
        if (std::sscanf(line, "%63[^=]=%f", key, &val) == 2) {
            if (std::strcmp(key, "quality") == 0) s.quality = (int)clampf(val, 0.0f, 2.0f);
            else if (std::strcmp(key, "target_fps") == 0) s.target_fps = (val < 45.0f) ? 30 : 60;
            else if (std::strcmp(key, "refraction") == 0) s.refraction = clampf(val, 0.0f, 2.0f);
            else if (std::strcmp(key, "blur") == 0) s.blur = clampf(val, 0.0f, 2.0f);
            else if (std::strcmp(key, "reflection") == 0) s.reflection = clampf(val, 0.0f, 2.0f);
            else if (std::strcmp(key, "dispersion") == 0) s.dispersion = clampf(val, 0.0f, 2.0f);
            else if (std::strcmp(key, "anim_speed") == 0) s.anim_speed = clampf(val, 0.5f, 2.0f);
            else if (std::strcmp(key, "bg_theme") == 0) s.bg_theme = (int)clampf(val, 0.0f, (float)(BG_COUNT - 1));
            else if (std::strcmp(key, "show_debug") == 0) s.show_debug = (val > 0.5f);
            else if (std::strcmp(key, "rear_touch_light") == 0) s.rear_touch_light = (val > 0.5f);
        }
    }
    std::fclose(f);
    return true;
}

bool save_settings(const AppSettings& s) {
#ifdef __vita__
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir(kSettingsDir, 0777);
#endif
    FILE* f = std::fopen(kSettingsPath, "w");
    if (!f) return false;

    std::fprintf(f, "quality=%d\n", s.quality);
    std::fprintf(f, "target_fps=%d\n", s.target_fps);
    std::fprintf(f, "refraction=%.3f\n", s.refraction);
    std::fprintf(f, "blur=%.3f\n", s.blur);
    std::fprintf(f, "reflection=%.3f\n", s.reflection);
    std::fprintf(f, "dispersion=%.3f\n", s.dispersion);
    std::fprintf(f, "anim_speed=%.3f\n", s.anim_speed);
    std::fprintf(f, "bg_theme=%d\n", s.bg_theme);
    std::fprintf(f, "show_debug=%d\n", s.show_debug ? 1 : 0);
    std::fprintf(f, "rear_touch_light=%d\n", s.rear_touch_light ? 1 : 0);
    std::fclose(f);
    return true;
}
