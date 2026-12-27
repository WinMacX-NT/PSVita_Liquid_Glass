#pragma once
#include "settings.h"
#include "input.h"
#include "renderer.h"
#include "math_types.h"

enum AppScreen {
    SCREEN_HOME = 0,
    SCREEN_DEMO = 1,
    SCREEN_SETTINGS = 2
};

class App {
public:
    void init();
    void update(float dt, const InputState& in, float fps);
    void render(Renderer& r, float fps);
    bool should_exit() const { return m_exit; }
    int target_fps() const { return m_settings.target_fps; }
    const AppSettings& settings() const { return m_settings; }

private:
    void update_home(float dt, const InputState& in);
    void update_demo(float dt, const InputState& in);
    void update_settings(float dt, const InputState& in);

    void render_home(Renderer& r, float fps);
    void render_demo(Renderer& r, float fps);
    void render_settings(Renderer& r, float fps);
    void render_dialog(Renderer& r);
    void render_debug_hud(Renderer& r, float fps);

    AppScreen m_screen = SCREEN_HOME;
    AppSettings m_settings;
    bool m_exit = false;
    float m_time = 0.0f;
    float m_bgTime = 0.0f;
    Vec2 m_bgAccent = {0.5f, 0.5f};
    Vec2 m_lightDir = {-0.62f, -0.78f};

    // Home state
    int m_homeFocus = 0;
    Spring m_homeBtnScale[3];
    Spring m_homeBtnGlow[3];
    Vec2 m_homeOrb = {480.0f, 232.0f};
    Spring m_homeOrbScale;

    // Demo state
    int m_demoTab = 0;            // 0: Buttons & Cards, 1: Tabs & Controls, 2: Menu & Dialog
    Spring m_demoTabX;
    Spring m_demoTabStretch;
    int m_demoFocus = 0;

    // A. Glass Buttons
    Spring m_btnScale[3];
    Spring m_btnGlow[3];
    int m_btnClicks[3] = {0, 0, 0};

    // B. Draggable Glass Lens
    Vec2 m_lensPos = {680.0f, 345.0f};
    bool m_draggingLens = false;
    Vec2 m_lensGrabOffset = {0.0f, 0.0f};
    Spring m_lensScale;

    // C. Extra Glass Tabs
    int m_subTab = 0;
    Spring m_subTabX;
    Spring m_subTabStretch;

    // D. Glass Sliders
    float m_demoSliderA = 1.0f;   // Maps to live refraction preview (0..2)
    float m_demoSliderB = 1.0f;   // Maps to live dispersion preview (0..2)
    Spring m_sliderThumbScale[2];
    int m_draggingSlider = -1;

    // E. Glass Switches
    bool m_switchA = true;
    bool m_switchB = true;
    Spring m_switchPos[2];
    Spring m_switchSquish[2];

    // F. Glass Menu
    int m_menuIndex = 0;
    Spring m_menuHighlightY;
    int m_menuConfirmed = 0;

    // G. Glass Dialog
    bool m_dialogOpen = false;
    int m_dialogFocus = 0;
    Spring m_dialogAnim;
    Spring m_dialogBtnScale[2];

    // Settings state
    int m_setFocus = 0;
    float m_setStatusTimer = 0.0f;
    char m_setStatus[64] = "";

    // Toast message
    float m_toastTimer = 0.0f;
    char m_toast[64] = "";
    void show_toast(const char* msg);

    // Cached formatted UI strings (avoid snprintf every frame)
    float m_cachedFps = -1.0f;
    int m_cachedQuality = -1;
    int m_cachedGlassCount = -1;
    char m_homeSubBuf[96] = "";
    char m_debugBuf[96] = "";
    bool m_setValsDirty = true;
    char m_setVals[10][32];
};
