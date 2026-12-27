#include "app.h"
#include <cstdio>
#include <cstring>
#include <cmath>

static const char* kMenuItems[5] = {
    "OPTICAL REFRACTION",
    "FROSTED DIFFUSION",
    "CHROMATIC DISPERSION",
    "SPECULAR RIM LIGHT",
    "SPRING PHYSICS"
};

static const char* kSubTabs[4] = {
    "OVERVIEW", "OPTICS", "MOTION", "DEPTH"
};

static const char* kDemoTabNames[3] = {
    "BUTTONS & CARDS", "TABS & CONTROLS", "MENU & DIALOG"
};

static const Rect kHomeBtns[3] = {
    {132.0f, 368.0f, 220.0f, 68.0f},
    {370.0f, 368.0f, 220.0f, 68.0f},
    {608.0f, 368.0f, 220.0f, 68.0f}
};

static const Rect kDemoBtns[3] = {
    {70.0f, 178.0f, 240.0f, 68.0f},
    {360.0f, 178.0f, 240.0f, 68.0f},
    {650.0f, 178.0f, 240.0f, 68.0f}
};

static const Rect kSliderRects[2] = {
    {120.0f, 268.0f, 430.0f, 46.0f},
    {120.0f, 358.0f, 430.0f, 46.0f}
};

static const Rect kSwitchRects[2] = {
    {620.0f, 268.0f, 220.0f, 46.0f},
    {620.0f, 358.0f, 220.0f, 46.0f}
};

static const Rect kDialogBtns[2] = {
    {318.0f, 326.0f, 150.0f, 52.0f},
    {492.0f, 326.0f, 150.0f, 52.0f}
};

void App::init() {
    load_settings(m_settings);

    for (int i = 0; i < 3; ++i) {
        m_homeBtnScale[i] = Spring(1.0f, 340.0f, 18.0f);
        m_homeBtnGlow[i]  = Spring(0.0f, 220.0f, 20.0f);
        m_btnScale[i]     = Spring(1.0f, 360.0f, 16.0f);
        m_btnGlow[i]      = Spring(0.0f, 220.0f, 20.0f);
    }
    m_homeOrbScale = Spring(1.0f, 260.0f, 18.0f);
    m_lensScale    = Spring(1.0f, 280.0f, 18.0f);

    m_demoTabX       = Spring(0.0f, 260.0f, 20.0f);
    m_demoTabStretch = Spring(0.0f, 240.0f, 16.0f);

    m_subTabX        = Spring(0.0f, 260.0f, 20.0f);
    m_subTabStretch  = Spring(0.0f, 240.0f, 16.0f);

    m_demoSliderA = m_settings.refraction;
    m_demoSliderB = m_settings.dispersion;
    m_sliderThumbScale[0] = Spring(1.0f, 320.0f, 18.0f);
    m_sliderThumbScale[1] = Spring(1.0f, 320.0f, 18.0f);

    m_switchA = (m_settings.blur > 0.1f);
    m_switchB = m_settings.rear_touch_light;
    m_switchPos[0] = Spring(m_switchA ? 1.0f : 0.0f, 300.0f, 19.0f);
    m_switchPos[1] = Spring(m_switchB ? 1.0f : 0.0f, 300.0f, 19.0f);
    m_switchSquish[0] = Spring(0.0f, 340.0f, 17.0f);
    m_switchSquish[1] = Spring(0.0f, 340.0f, 17.0f);

    m_menuHighlightY = Spring(0.0f, 290.0f, 21.0f);
    m_dialogAnim     = Spring(0.0f, 280.0f, 20.0f);
    m_dialogBtnScale[0] = Spring(1.0f, 340.0f, 18.0f);
    m_dialogBtnScale[1] = Spring(1.0f, 340.0f, 18.0f);

    m_setValsDirty = true;
    m_cachedFps = -1.0f;
}

void App::show_toast(const char* msg) {
    std::snprintf(m_toast, sizeof(m_toast), "%s", msg);
    m_toastTimer = 2.0f;
}

void App::update(float dt, const InputState& in, float /*fps*/) {
    dt = clampf(dt, 0.001f, 0.05f);
    m_time += dt;
    m_bgTime += dt * m_settings.anim_speed;

    if (m_toastTimer > 0.0f) m_toastTimer = std::max(0.0f, m_toastTimer - dt);
    if (m_setStatusTimer > 0.0f) m_setStatusTimer = std::max(0.0f, m_setStatusTimer - dt);

    // SELECT toggles FPS / debug overlay globally
    if (in.btn_select) {
        m_settings.show_debug = !m_settings.show_debug;
        m_setValsDirty = true;
        show_toast(m_settings.show_debug ? "DEBUG OVERLAY: ON" : "DEBUG OVERLAY: OFF");
    }

    // Dynamic specular light direction from rear touch or front pointer
    Vec2 targetLight = {-0.62f, -0.78f};
    if (m_settings.rear_touch_light && in.rear_down) {
        float dx = in.rear_pos.x - 480.0f;
        float dy = in.rear_pos.y - 272.0f;
        float len2 = dx * dx + dy * dy;
        if (len2 > 100.0f) {
            float inv = 1.0f / std::sqrt(len2);
            targetLight = {dx * inv, dy * inv};
        }
    } else if (in.pointer_down || in.cursor_active) {
        float dx = in.pointer_pos.x - 480.0f;
        float dy = in.pointer_pos.y - 272.0f;
        float len2 = dx * dx + dy * dy;
        if (len2 > 400.0f) {
            float inv = 1.0f / std::sqrt(len2);
            targetLight = {dx * inv, dy * inv};
        }
    }
    float k = clampf(dt * 8.0f, 0.0f, 1.0f);
    m_lightDir.x = lerpf(m_lightDir.x, targetLight.x, k);
    m_lightDir.y = lerpf(m_lightDir.y, targetLight.y, k);

    // Gentle accent drift driven by sliders
    m_bgAccent.x = clampf(0.25f + m_demoSliderA * 0.25f, 0.0f, 1.0f);
    m_bgAccent.y = clampf(0.25f + m_demoSliderB * 0.25f, 0.0f, 1.0f);

    if (m_screen == SCREEN_HOME) update_home(dt, in);
    else if (m_screen == SCREEN_DEMO) update_demo(dt, in);
    else if (m_screen == SCREEN_SETTINGS) update_settings(dt, in);
}

void App::update_home(float dt, const InputState& in) {
    if (in.btn_left)  m_homeFocus = (m_homeFocus + 2) % 3;
    if (in.btn_right) m_homeFocus = (m_homeFocus + 1) % 3;

    // Gentle floating orb tracks touch/cursor inside hero area
    Vec2 orbTarget = {480.0f + std::sin(m_time * 0.9f) * 140.0f, 228.0f + std::cos(m_time * 1.1f) * 18.0f};
    if (in.touch_down || in.cursor_active) {
        orbTarget.x = clampf(in.pointer_pos.x, 150.0f, 810.0f);
        orbTarget.y = clampf(in.pointer_pos.y, 130.0f, 325.0f);
        m_homeOrbScale.target = in.pointer_down ? 1.26f : 1.08f;
    } else {
        m_homeOrbScale.target = 1.0f;
    }
    float k = clampf(dt * 7.5f, 0.0f, 1.0f);
    m_homeOrb.x = lerpf(m_homeOrb.x, orbTarget.x, k);
    m_homeOrb.y = lerpf(m_homeOrb.y, orbTarget.y, k);
    m_homeOrbScale.update(dt);

    int activated = -1;
    for (int i = 0; i < 3; ++i) {
        bool hit = kHomeBtns[i].contains(in.pointer_pos.x, in.pointer_pos.y);
        if (in.touch_down && hit) m_homeFocus = i;
        bool pressing = (hit && in.pointer_down);
        m_homeBtnScale[i].target = pressing ? 1.09f : (m_homeFocus == i ? 1.03f : 1.0f);
        m_homeBtnGlow[i].target  = pressing ? 0.36f : (m_homeFocus == i ? 0.14f : 0.0f);
        m_homeBtnScale[i].update(dt);
        m_homeBtnGlow[i].update(dt);
        if (in.pointer_released && hit) activated = i;
    }

    if (in.btn_circle && !in.pointer_released) activated = m_homeFocus;
    if (in.btn_start) activated = 0;

    if (activated == 0) {
        m_screen = SCREEN_DEMO;
        m_demoFocus = 0;
    } else if (activated == 1) {
        m_screen = SCREEN_SETTINGS;
        m_setFocus = 0;
        m_setValsDirty = true;
    } else if (activated == 2) {
        m_exit = true;
    }
}

void App::update_demo(float dt, const InputState& in) {
    if (m_dialogOpen) {
        m_dialogAnim.target = 1.0f;
        m_dialogAnim.update(dt);
        if (in.btn_left || in.btn_right) m_dialogFocus = 1 - m_dialogFocus;
        if (in.btn_cross) {
            m_dialogOpen = false;
            return;
        }
        for (int i = 0; i < 2; ++i) {
            bool hit = kDialogBtns[i].contains(in.pointer_pos.x, in.pointer_pos.y);
            if (in.touch_down && hit) m_dialogFocus = i;
            bool pressing = hit && in.pointer_down;
            m_dialogBtnScale[i].target = pressing ? 1.10f : (m_dialogFocus == i ? 1.04f : 1.0f);
            m_dialogBtnScale[i].update(dt);
            if (in.pointer_released && hit) {
                if (i == 1) show_toast("DIALOG CONFIRMED");
                m_dialogOpen = false;
                return;
            }
        }
        if (in.btn_circle) {
            if (m_dialogFocus == 1) show_toast("DIALOG CONFIRMED");
            m_dialogOpen = false;
        }
        return;
    }
    m_dialogAnim.target = 0.0f;
    m_dialogAnim.update(dt);

    if (in.btn_cross) {
        m_screen = SCREEN_HOME;
        return;
    }
    if (in.btn_start) {
        m_screen = SCREEN_SETTINGS;
        m_setFocus = 0;
        m_setValsDirty = true;
        return;
    }

    int prevTab = m_demoTab;
    if (in.btn_l) m_demoTab = (m_demoTab + 2) % 3;
    if (in.btn_r) m_demoTab = (m_demoTab + 1) % 3;

    static const Rect tabBar = {180.0f, 56.0f, 600.0f, 44.0f};
    if (in.pointer_pressed && tabBar.contains(in.pointer_pos.x, in.pointer_pos.y)) {
        m_demoTab = (int)clampf((in.pointer_pos.x - tabBar.x) * (3.0f / 600.0f), 0.0f, 2.0f);
    }
    if (m_demoTab != prevTab) {
        m_demoTabStretch.velocity += 240.0f;
        m_demoFocus = 0;
    }
    m_demoTabX.target = (float)m_demoTab;
    m_demoTabX.update(dt);
    m_demoTabStretch.target = 0.0f;
    m_demoTabStretch.update(dt);

    if (m_demoTab == 0) {
        if (in.btn_left)  m_demoFocus = (m_demoFocus + 2) % 3;
        if (in.btn_right) m_demoFocus = (m_demoFocus + 1) % 3;

        for (int i = 0; i < 3; ++i) {
            bool hit = kDemoBtns[i].contains(in.pointer_pos.x, in.pointer_pos.y);
            if (in.touch_down && hit) m_demoFocus = i;
            bool pressing = (hit && in.pointer_down) || (m_demoFocus == i && (in.buttons & 0x2000) != 0);
            m_btnScale[i].target = pressing ? 1.12f : (m_demoFocus == i ? 1.03f : 1.0f);
            m_btnGlow[i].target  = pressing ? 0.42f : (m_demoFocus == i ? 0.14f : 0.0f);
            m_btnScale[i].update(dt);
            m_btnGlow[i].update(dt);
            if ((in.pointer_released && hit) || (in.btn_circle && m_demoFocus == i && !in.pointer_released)) {
                m_btnClicks[i]++;
                char msg[64];
                std::snprintf(msg, sizeof(msg), "GLASS BUTTON %d PRESSED (%dx)", i + 1, m_btnClicks[i]);
                show_toast(msg);
            }
        }

        Rect lensRect = {m_lensPos.x - 105.0f, m_lensPos.y - 68.0f, 210.0f, 136.0f};
        if (in.pointer_pressed && lensRect.contains(in.pointer_pos.x, in.pointer_pos.y)) {
            m_draggingLens = true;
            m_lensGrabOffset = {m_lensPos.x - in.pointer_pos.x, m_lensPos.y - in.pointer_pos.y};
        }
        if (m_draggingLens && in.pointer_down) {
            m_lensPos.x = clampf(in.pointer_pos.x + m_lensGrabOffset.x, 125.0f, 835.0f);
            m_lensPos.y = clampf(in.pointer_pos.y + m_lensGrabOffset.y, 285.0f, 445.0f);
        } else {
            m_draggingLens = false;
        }
        m_lensScale.target = m_draggingLens ? 1.10f : 1.0f;
        m_lensScale.update(dt);

    } else if (m_demoTab == 1) {
        if (in.btn_up)   m_demoFocus = (m_demoFocus + 4) % 5;
        if (in.btn_down) m_demoFocus = (m_demoFocus + 1) % 5;

        static const Rect sBar = {120.0f, 152.0f, 720.0f, 52.0f};
        int prevSub = m_subTab;
        if (in.pointer_pressed && sBar.contains(in.pointer_pos.x, in.pointer_pos.y)) {
            m_subTab = (int)clampf((in.pointer_pos.x - sBar.x) * (4.0f / 720.0f), 0.0f, 3.0f);
            m_demoFocus = 0;
        }
        if (m_demoFocus == 0) {
            if (in.btn_left)  m_subTab = (m_subTab + 3) % 4;
            if (in.btn_right) m_subTab = (m_subTab + 1) % 4;
        }
        if (m_subTab != prevSub) m_subTabStretch.velocity += 280.0f;
        m_subTabX.target = (float)m_subTab;
        m_subTabX.update(dt);
        m_subTabStretch.target = 0.0f;
        m_subTabStretch.update(dt);

        for (int i = 0; i < 2; ++i) {
            if (in.pointer_pressed && kSliderRects[i].contains(in.pointer_pos.x, in.pointer_pos.y)) {
                m_draggingSlider = i;
                m_demoFocus = 1 + i;
            }
            if (m_draggingSlider == i && in.pointer_down) {
                float t = clampf((in.pointer_pos.x - (kSliderRects[i].x + 24.0f)) * (1.0f / 382.0f), 0.0f, 1.0f);
                if (i == 0) { m_demoSliderA = t * 2.0f; m_settings.refraction = m_demoSliderA; }
                else        { m_demoSliderB = t * 2.0f; m_settings.dispersion = m_demoSliderB; }
                m_setValsDirty = true;
            }
            if (m_demoFocus == 1 + i) {
                float delta = (in.held_right ? 1.0f : 0.0f) - (in.held_left ? 1.0f : 0.0f);
                if (i == 0 && delta != 0.0f) {
                    m_demoSliderA = clampf(m_demoSliderA + delta * dt * 1.1f, 0.0f, 2.0f);
                    m_settings.refraction = m_demoSliderA;
                    m_setValsDirty = true;
                } else if (i == 1 && delta != 0.0f) {
                    m_demoSliderB = clampf(m_demoSliderB + delta * dt * 1.1f, 0.0f, 2.0f);
                    m_settings.dispersion = m_demoSliderB;
                    m_setValsDirty = true;
                }
            }
            m_sliderThumbScale[i].target = (m_draggingSlider == i) ? 1.32f : (m_demoFocus == 1 + i ? 1.12f : 1.0f);
            m_sliderThumbScale[i].update(dt);
        }
        if (!in.pointer_down) m_draggingSlider = -1;

        for (int i = 0; i < 2; ++i) {
            bool hit = kSwitchRects[i].contains(in.pointer_pos.x, in.pointer_pos.y);
            bool toggled = (in.pointer_pressed && hit) || (in.btn_circle && m_demoFocus == 3 + i);
            if (in.touch_down && hit) m_demoFocus = 3 + i;
            if (toggled) {
                if (i == 0) {
                    m_switchA = !m_switchA;
                    m_settings.blur = m_switchA ? 1.0f : 0.0f;
                    show_toast(m_switchA ? "FROSTED BLUR: ON" : "FROSTED BLUR: OFF");
                } else {
                    m_switchB = !m_switchB;
                    m_settings.rear_touch_light = m_switchB;
                    show_toast(m_switchB ? "REAR LIGHT: ON" : "REAR LIGHT: OFF");
                }
                m_setValsDirty = true;
                m_switchSquish[i].velocity += 9.5f;
            }
            m_switchPos[i].target = (i == 0 ? m_switchA : m_switchB) ? 1.0f : 0.0f;
            m_switchPos[i].update(dt);
            m_switchSquish[i].target = 0.0f;
            m_switchSquish[i].update(dt);
        }

    } else {
        if (in.btn_up)   m_menuIndex = (m_menuIndex + 4) % 5;
        if (in.btn_down) m_menuIndex = (m_menuIndex + 1) % 5;

        for (int i = 0; i < 5; ++i) {
            Rect row = {92.0f, 168.0f + i * 54.0f, 416.0f, 46.0f};
            if (in.pointer_pressed && row.contains(in.pointer_pos.x, in.pointer_pos.y)) {
                m_menuIndex = i;
                m_menuConfirmed = i;
                show_toast(kMenuItems[i]);
            }
        }
        m_menuHighlightY.target = (float)m_menuIndex;
        m_menuHighlightY.update(dt);

        static const Rect openBtn = {566.0f, 260.0f, 300.0f, 76.0f};
        if ((in.pointer_released && openBtn.contains(in.pointer_pos.x, in.pointer_pos.y)) || in.btn_circle) {
            m_dialogOpen = true;
            m_dialogFocus = 1;
            m_dialogAnim.snap(0.0f);
        }
    }
}

void App::update_settings(float dt, const InputState& in) {
    static constexpr int kRows = 11;
    if (in.btn_cross) {
        save_settings(m_settings);
        m_screen = SCREEN_HOME;
        return;
    }
    if (in.btn_up)   m_setFocus = (m_setFocus + kRows - 1) % kRows;
    if (in.btn_down) m_setFocus = (m_setFocus + 1) % kRows;

    int step = (in.btn_right ? 1 : 0) - (in.btn_left ? 1 : 0);
    float hold = ((in.held_right ? 1.0f : 0.0f) - (in.held_left ? 1.0f : 0.0f)) * dt * 0.9f;

    for (int i = 0; i < 10; ++i) {
        int col = i / 5;
        int row = i % 5;
        Rect r = {68.0f + col * 424.0f, 128.0f + row * 60.0f, 400.0f, 48.0f};
        if (in.pointer_pressed && r.contains(in.pointer_pos.x, in.pointer_pos.y)) {
            m_setFocus = i;
            step = (in.pointer_pos.x > r.x + r.w * 0.65f) ? 1 : -1;
        }
    }

    if (step != 0 || std::fabs(hold) > 0.0f || in.btn_circle) {
        switch (m_setFocus) {
            case 0:
                if (step != 0 || in.btn_circle) {
                    m_settings.quality = (m_settings.quality + (step != 0 ? step : 1) + 3) % 3;
                    m_setValsDirty = true;
                }
                break;
            case 1:
                if (step != 0 || in.btn_circle) {
                    m_settings.target_fps = (m_settings.target_fps == 60) ? 30 : 60;
                    m_setValsDirty = true;
                }
                break;
            case 2:
                m_settings.refraction = clampf(m_settings.refraction + hold + step * 0.1f, 0.0f, 2.0f);
                m_demoSliderA = m_settings.refraction;
                m_setValsDirty = true;
                break;
            case 3:
                m_settings.blur = clampf(m_settings.blur + hold + step * 0.1f, 0.0f, 2.0f);
                m_switchA = (m_settings.blur > 0.1f);
                m_switchPos[0].snap(m_switchA ? 1.0f : 0.0f);
                m_setValsDirty = true;
                break;
            case 4:
                m_settings.reflection = clampf(m_settings.reflection + hold + step * 0.1f, 0.0f, 2.0f);
                m_setValsDirty = true;
                break;
            case 5:
                m_settings.dispersion = clampf(m_settings.dispersion + hold + step * 0.1f, 0.0f, 2.0f);
                m_demoSliderB = m_settings.dispersion;
                m_setValsDirty = true;
                break;
            case 6:
                m_settings.anim_speed = clampf(m_settings.anim_speed + hold + step * 0.1f, 0.5f, 2.0f);
                m_setValsDirty = true;
                break;
            case 7:
                if (step != 0 || in.btn_circle) {
                    m_settings.bg_theme = (m_settings.bg_theme + (step != 0 ? step : 1) + BG_COUNT) % BG_COUNT;
                    m_setValsDirty = true;
                }
                break;
            case 8:
                if (step != 0 || in.btn_circle) {
                    m_settings.show_debug = !m_settings.show_debug;
                    m_setValsDirty = true;
                }
                break;
            case 9:
                if (step != 0 || in.btn_circle) {
                    m_settings.rear_touch_light = !m_settings.rear_touch_light;
                    m_switchB = m_settings.rear_touch_light;
                    m_switchPos[1].snap(m_switchB ? 1.0f : 0.0f);
                    m_setValsDirty = true;
                }
                break;
            default: break;
        }
    }

    static const Rect resetBtn = {260.0f, 446.0f, 210.0f, 54.0f};
    static const Rect saveBtn  = {490.0f, 446.0f, 210.0f, 54.0f};
    if (in.pointer_released && resetBtn.contains(in.pointer_pos.x, in.pointer_pos.y)) {
        m_settings.reset_defaults();
        m_demoSliderA = m_settings.refraction;
        m_demoSliderB = m_settings.dispersion;
        m_switchA = (m_settings.blur > 0.1f);
        m_switchB = m_settings.rear_touch_light;
        m_switchPos[0].snap(m_switchA ? 1.0f : 0.0f);
        m_switchPos[1].snap(m_switchB ? 1.0f : 0.0f);
        m_setValsDirty = true;
        std::snprintf(m_setStatus, sizeof(m_setStatus), "DEFAULTS RESTORED");
        m_setStatusTimer = 2.0f;
    } else if ((in.pointer_released && saveBtn.contains(in.pointer_pos.x, in.pointer_pos.y)) ||
               (m_setFocus == 10 && in.btn_circle)) {
        bool ok = save_settings(m_settings);
        show_toast(ok ? "SETTINGS SAVED" : "SETTINGS APPLIED (SESSION)");
        m_screen = SCREEN_HOME;
    }
}

void App::render(Renderer& r, float fps) {
    // Single-pass backdrop: draw background + optional backdrop text inside the SAME FBO scene,
    // then optional tiny 1/4-res blur pass, then ONE blit to the screen framebuffer!
    r.begin_backdrop(m_bgTime, m_settings, m_bgAccent, m_lightDir);

    if (m_screen == SCREEN_HOME) {
        r.draw_text_centered(480.0f, 200.0f, "LIQUID GLASS", 4.0f, Color4(1.0f, 1.0f, 1.0f, 0.24f), false);
        r.draw_text_centered(480.0f, 254.0f, "OPTICAL REFRACTION DEMO", 2.0f, Color4(0.85f, 0.96f, 1.0f, 0.22f), false);
    } else if (m_screen == SCREEN_DEMO && m_demoTab == 0) {
        r.draw_text_centered(480.0f, 344.0f, "REFRACTION * LENS * CHROMA", 2.5f, Color4(1.0f, 1.0f, 1.0f, 0.34f), false);
        r.draw_text_centered(480.0f, 392.0f, "DRAG THE GLASS LENS OVER THIS TEXT", 1.7f, Color4(0.9f, 0.98f, 1.0f, 0.28f), false);
    }

    r.finish_backdrop(m_settings);

    if (m_screen == SCREEN_HOME) render_home(r, fps);
    else if (m_screen == SCREEN_DEMO) render_demo(r, fps);
    else if (m_screen == SCREEN_SETTINGS) render_settings(r, fps);

    // Debug FPS overlay (merges directly into the active UI text batch!)
    if (m_settings.show_debug) render_debug_hud(r, fps);

    // Toast notification
    if (m_toastTimer > 0.0f) {
        float a = clampf(m_toastTimer * 2.0f, 0.0f, 1.0f);
        GlassParams t;
        t.cx = 480.0f; t.cy = 514.0f; t.w = 340.0f; t.h = 34.0f; t.radius = 17.0f; t.bevel = 12.0f;
        t.tint_r = 0.08f; t.tint_g = 0.14f; t.tint_b = 0.26f; t.tint_a = 0.35f;
        t.opacity = a; t.shadow = 0.25f;
        r.draw_glass(t, m_settings);
        r.draw_text_centered(480.0f, 514.0f, m_toast, 1.35f, Color4(1.0f, 1.0f, 1.0f, a));
    }
}

void App::render_home(Renderer& r, float fps) {
    static const char* labels[3] = {"DEMO GALLERY", "SETTINGS", "EXIT"};
    static const float xs[3] = {242.0f, 480.0f, 718.0f};

    // Pass A: Frost glass panels grouped together (1 shader bind!)
    GlassParams top;
    top.cx = 480.0f; top.cy = 54.0f; top.w = 500.0f; top.h = 56.0f; top.radius = 28.0f; top.bevel = 16.0f;
    top.tint_a = 0.10f; top.blur = 4.5f; top.refract = 18.0f;
    r.draw_glass(top, m_settings);

    GlassParams hero;
    hero.cx = 480.0f; hero.cy = 224.0f; hero.w = 720.0f; hero.h = 200.0f; hero.radius = 36.0f; hero.bevel = 24.0f;
    hero.tint_a = 0.06f; hero.blur = 3.2f; hero.refract = 24.0f; hero.magnify = 0.72f; hero.dispersion = 1.2f;
    r.draw_glass(hero, m_settings);

    for (int i = 0; i < 3; ++i) {
        float sc = m_homeBtnScale[i].value;
        GlassParams b;
        b.cx = xs[i]; b.cy = 402.0f; b.w = 216.0f * sc; b.h = 68.0f * sc; b.radius = 34.0f * sc; b.bevel = 20.0f;
        b.refract = 22.0f; b.magnify = 0.7f; b.blur = 2.8f; b.dispersion = 1.15f;
        if (i == 0) { b.tint_r = 0.22f; b.tint_g = 0.72f; b.tint_b = 1.0f; b.tint_a = 0.24f; }
        else if (i == 2) { b.tint_r = 1.0f; b.tint_g = 0.34f; b.tint_b = 0.48f; b.tint_a = 0.20f; }
        else { b.tint_a = 0.12f; }
        b.glow_a = m_homeBtnGlow[i].value;
        b.glow_r = 95.0f;
        b.focused = (m_homeFocus == i);
        r.draw_glass(b, m_settings);
    }

    // Pass B: Clear glass orb on top of Hero
    GlassParams orb;
    float os = m_homeOrbScale.value;
    orb.cx = m_homeOrb.x; orb.cy = m_homeOrb.y;
    orb.w = 128.0f * os; orb.h = 128.0f * os; orb.radius = 64.0f * os; orb.bevel = 36.0f * os;
    orb.refract = 34.0f; orb.magnify = 1.25f; orb.dispersion = 1.7f; orb.blur = 0.0f;
    orb.tint_a = 0.02f; orb.rim = 1.45f; orb.fresnel = 1.45f; orb.caustic = 1.15f; orb.border_a = 0.85f;
    r.draw_glass(orb, m_settings);

    // Pass C: All Home text in ONE single UI draw batch!
    static float s_homeFps = -1.0f;
    static int s_homeQ = -1;
    if (std::fabs(fps - s_homeFps) > 0.4f || m_settings.quality != s_homeQ) {
        s_homeFps = fps;
        s_homeQ = m_settings.quality;
        std::snprintf(m_homeSubBuf, sizeof(m_homeSubBuf), "%s  |  %s  |  %.0f FPS",
                      r.backend_name(), quality_label(m_settings.quality), fps);
    }
    r.draw_text_centered(480.0f, 54.0f, "VITA LIQUID GLASS", 2.3f, Color4(1.0f, 1.0f, 1.0f, 0.96f));
    r.draw_text_centered(480.0f, 198.0f, "APPLE-INSPIRED OPTICAL UI", 2.0f, Color4(1.0f, 1.0f, 1.0f, 0.94f));
    r.draw_text_centered(480.0f, 236.0f, m_homeSubBuf, 1.4f, Color4(0.86f, 0.95f, 1.0f, 0.86f));
    r.draw_text_centered(480.0f, 272.0f, "TOUCH OR MOVE LEFT STICK TO BEND LIGHT", 1.25f, Color4(1.0f, 1.0f, 1.0f, 0.72f));
    for (int i = 0; i < 3; ++i) {
        r.draw_text_centered(xs[i], 402.0f, labels[i], 1.6f, Color4(1.0f, 1.0f, 1.0f, 0.96f));
    }
    r.draw_text_centered(480.0f, 474.0f, "[D-PAD/STICK] SELECT   [O] OPEN   [SELECT] FPS   [TOUCH] INTERACT",
                         1.25f, Color4(1.0f, 1.0f, 1.0f, 0.78f));
}

void App::render_demo(Renderer& r, float /*fps*/) {
    // Shared top tab bar (Frost first, Clear sliding indicator after)
    GlassParams bar;
    bar.cx = 480.0f; bar.cy = 78.0f; bar.w = 600.0f; bar.h = 46.0f; bar.radius = 23.0f; bar.bevel = 14.0f;
    bar.tint_r = 0.08f; bar.tint_g = 0.12f; bar.tint_b = 0.24f; bar.tint_a = 0.20f; bar.blur = 5.0f;
    r.draw_glass(bar, m_settings);

    float stretch = std::fabs(m_demoTabStretch.value) * 0.12f + std::fabs(m_demoTabX.velocity) * 6.0f;
    float pillW = 192.0f + clampf(stretch, 0.0f, 38.0f);
    float pillX = 186.0f + 96.0f + m_demoTabX.value * 198.0f;
    GlassParams pill;
    pill.cx = pillX; pill.cy = 78.0f; pill.w = pillW; pill.h = 38.0f; pill.radius = 19.0f; pill.bevel = 15.0f;
    pill.refract = 24.0f; pill.magnify = 0.95f; pill.dispersion = 1.4f; pill.blur = 0.0f;
    pill.tint_r = 0.88f; pill.tint_g = 0.96f; pill.tint_b = 1.0f; pill.tint_a = 0.24f; pill.border_a = 0.88f;

    if (m_demoTab == 0) {
        static const char* bNames[3] = {"CLEAR GLASS", "TINTED ACCENT", "WARM CORAL"};
        static const float bXs[3] = {190.0f, 480.0f, 770.0f};

        // Group Frost panels first
        for (int i = 0; i < 3; ++i) {
            float sc = m_btnScale[i].value;
            GlassParams b;
            b.cx = bXs[i]; b.cy = 212.0f; b.w = 240.0f * sc; b.h = 68.0f * sc; b.radius = 34.0f * sc; b.bevel = 22.0f;
            b.refract = 24.0f; b.magnify = 0.8f; b.dispersion = 1.35f; b.blur = 2.0f;
            if (i == 0) { b.tint_a = 0.08f; }
            else if (i == 1) { b.tint_r = 0.14f; b.tint_g = 0.74f; b.tint_b = 1.0f; b.tint_a = 0.28f; }
            else { b.tint_r = 1.0f; b.tint_g = 0.44f; b.tint_b = 0.48f; b.tint_a = 0.28f; }
            b.glow_a = m_btnGlow[i].value; b.glow_r = 100.0f;
            b.focused = (m_demoFocus == i);
            r.draw_glass(b, m_settings);
        }

        GlassParams card1;
        card1.cx = 230.0f; card1.cy = 374.0f; card1.w = 320.0f; card1.h = 134.0f; card1.radius = 28.0f; card1.bevel = 20.0f;
        card1.tint_a = 0.10f; card1.blur = 6.5f; card1.refract = 18.0f;
        r.draw_glass(card1, m_settings);

        // Group Clear panels after
        r.draw_glass(pill, m_settings);

        float ls = m_lensScale.value;
        GlassParams lens;
        lens.cx = m_lensPos.x; lens.cy = m_lensPos.y;
        lens.w = 220.0f * ls; lens.h = 136.0f * ls; lens.radius = 48.0f * ls; lens.bevel = 36.0f * ls;
        lens.refract = 34.0f; lens.magnify = 1.35f; lens.dispersion = 1.9f; lens.blur = 0.0f;
        lens.tint_a = 0.03f; lens.rim = 1.4f; lens.fresnel = 1.35f; lens.caustic = 1.15f; lens.border_a = 0.86f;
        r.draw_glass(lens, m_settings);

        // Single batched UI text pass!
        for (int i = 0; i < 3; ++i) {
            r.draw_text_centered(282.0f + i * 198.0f, 78.0f, kDemoTabNames[i], 1.25f,
                                 Color4(1.0f, 1.0f, 1.0f, (m_demoTab == i) ? 1.0f : 0.72f));
        }
        r.draw_text(802.0f, 71.0f, "[L/R]", 1.2f, Color4(1.0f, 1.0f, 1.0f, 0.72f));
        r.draw_text(72.0f, 144.0f, "A. GLASS BUTTONS (PRESS FOR ELASTIC SWELL)", 1.35f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        for (int i = 0; i < 3; ++i) {
            r.draw_text_centered(bXs[i], 212.0f, bNames[i], 1.45f, Color4(1.0f, 1.0f, 1.0f, 0.96f));
        }
        r.draw_text(72.0f, 272.0f, "B. GLASS CARDS & DRAGGABLE REFRACTION LENS", 1.35f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        r.draw_text(98.0f, 336.0f, "FROSTED GLASS CARD", 1.4f, Color4(1.0f, 1.0f, 1.0f, 0.95f));
        r.draw_text(98.0f, 368.0f, "Quarter-res Gaussian blur", 1.25f, Color4(0.88f, 0.95f, 1.0f, 0.85f));
        r.draw_text(98.0f, 392.0f, "with prism bevel rim", 1.25f, Color4(0.88f, 0.95f, 1.0f, 0.85f));
        r.draw_text_centered(m_lensPos.x, m_lensPos.y - 10.0f, "CLEAR LENS", 1.45f, Color4(1.0f, 1.0f, 1.0f, 0.96f));
        r.draw_text_centered(m_lensPos.x, m_lensPos.y + 18.0f, "(DRAG ME)", 1.2f, Color4(0.88f, 0.98f, 1.0f, 0.84f));

    } else if (m_demoTab == 1) {
        static const char* sNames[2] = {"REFRACTION", "CHROMA SPLIT"};
        static const char* swNames[2] = {"FROST BLUR", "REAR LIGHT"};
        float sVals[2] = {m_demoSliderA, m_demoSliderB};
        bool swStates[2] = {m_switchA, m_switchB};
        float thumbXs[2];

        // Frost group: sBar, tracks, switches
        GlassParams sBar;
        sBar.cx = 480.0f; sBar.cy = 178.0f; sBar.w = 720.0f; sBar.h = 52.0f; sBar.radius = 26.0f; sBar.bevel = 16.0f;
        sBar.tint_r = 0.08f; sBar.tint_g = 0.12f; sBar.tint_b = 0.24f; sBar.tint_a = 0.22f; sBar.blur = 4.5f;
        sBar.focused = (m_demoFocus == 0);
        r.draw_glass(sBar, m_settings);

        for (int i = 0; i < 2; ++i) {
            float sy = 290.0f + i * 90.0f;
            GlassParams track;
            track.cx = 335.0f; track.cy = sy; track.w = 430.0f; track.h = 22.0f; track.radius = 11.0f; track.bevel = 9.0f;
            track.tint_r = 0.08f; track.tint_g = 0.14f; track.tint_b = 0.26f; track.tint_a = 0.28f; track.blur = 3.0f;
            track.focused = (m_demoFocus == 1 + i);
            r.draw_glass(track, m_settings);

            float t = clampf(sVals[i] * 0.5f, 0.0f, 1.0f);
            thumbXs[i] = 144.0f + t * 382.0f;

            GlassParams sw;
            sw.cx = 766.0f; sw.cy = sy; sw.w = 104.0f; sw.h = 46.0f; sw.radius = 23.0f; sw.bevel = 14.0f;
            if (swStates[i]) { sw.tint_r = 0.18f; sw.tint_g = 0.85f; sw.tint_b = 0.56f; sw.tint_a = 0.42f; }
            else             { sw.tint_r = 0.2f;  sw.tint_g = 0.22f; sw.tint_b = 0.28f; sw.tint_a = 0.32f; }
            sw.focused = (m_demoFocus == 3 + i);
            r.draw_glass(sw, m_settings);
        }

        // Slider fill bars sit under Clear thumbs
        for (int i = 0; i < 2; ++i) {
            float sy = 290.0f + i * 90.0f;
            r.draw_rect(128.0f, sy - 4.0f, thumbXs[i] - 128.0f, 8.0f, Color4(0.32f, 0.84f, 1.0f, 0.65f));
        }

        // Clear group: pill, sPill, thumbs, knobs
        r.draw_glass(pill, m_settings);

        float st = clampf(std::fabs(m_subTabX.velocity) * 8.0f + std::fabs(m_subTabStretch.value) * 0.1f, 0.0f, 44.0f);
        GlassParams sPill;
        sPill.cx = 212.0f + m_subTabX.value * 178.0f; sPill.cy = 178.0f;
        sPill.w = 170.0f + st; sPill.h = 42.0f; sPill.radius = 21.0f; sPill.bevel = 16.0f;
        sPill.refract = 26.0f; sPill.magnify = 1.0f; sPill.dispersion = 1.5f; sPill.blur = 0.0f;
        sPill.tint_a = 0.24f; sPill.border_a = 0.9f;
        r.draw_glass(sPill, m_settings);

        for (int i = 0; i < 2; ++i) {
            float sy = 290.0f + i * 90.0f;
            float ts = m_sliderThumbScale[i].value;
            GlassParams thumb;
            thumb.cx = thumbXs[i]; thumb.cy = sy; thumb.w = 54.0f * ts; thumb.h = 34.0f * ts; thumb.radius = 17.0f * ts; thumb.bevel = 15.0f;
            thumb.refract = 28.0f; thumb.magnify = 1.25f; thumb.dispersion = 1.6f; thumb.blur = 0.0f;
            thumb.tint_a = 0.12f; thumb.border_a = 0.9f;
            r.draw_glass(thumb, m_settings);

            float sq = m_switchSquish[i].value;
            float tx = lerpf(740.0f, 792.0f, clampf(m_switchPos[i].value, -0.1f, 1.1f));
            GlassParams knob;
            knob.cx = tx; knob.cy = sy; knob.w = 42.0f + sq * 4.0f; knob.h = 36.0f - sq * 1.5f;
            knob.radius = 18.0f; knob.bevel = 14.0f;
            knob.refract = 24.0f; knob.magnify = 1.15f; knob.blur = 0.0f; knob.tint_a = 0.35f; knob.border_a = 0.92f;
            r.draw_glass(knob, m_settings);
        }

        // Single batched UI text pass!
        for (int i = 0; i < 3; ++i) {
            r.draw_text_centered(282.0f + i * 198.0f, 78.0f, kDemoTabNames[i], 1.25f,
                                 Color4(1.0f, 1.0f, 1.0f, (m_demoTab == i) ? 1.0f : 0.72f));
        }
        r.draw_text(802.0f, 71.0f, "[L/R]", 1.2f, Color4(1.0f, 1.0f, 1.0f, 0.72f));
        r.draw_text(120.0f, 128.0f, "C. LIQUID GLASS TABS (STRETCHY INDICATOR)", 1.3f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        for (int i = 0; i < 4; ++i) {
            r.draw_text_centered(212.0f + i * 178.0f, 178.0f, kSubTabs[i], 1.35f,
                                 Color4(1.0f, 1.0f, 1.0f, m_subTab == i ? 1.0f : 0.72f));
        }
        r.draw_text(120.0f, 244.0f, "D. GLASS SLIDERS (DRAG OR D-PAD L/R)", 1.3f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        r.draw_text(620.0f, 244.0f, "E. GLASS SWITCHES", 1.3f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        for (int i = 0; i < 2; ++i) {
            float sy = 290.0f + i * 90.0f;
            char buf[48];
            std::snprintf(buf, sizeof(buf), "%s: %.2f", sNames[i], sVals[i]);
            r.draw_text(124.0f, sy - 30.0f, buf, 1.25f, Color4(1.0f, 1.0f, 1.0f, 0.92f));
            r.draw_text(612.0f, sy - 6.0f, swNames[i], 1.25f, Color4(1.0f, 1.0f, 1.0f, 0.92f));
        }

    } else {
        // Frost group: menu, hl, openBtn
        GlassParams menu;
        menu.cx = 300.0f; menu.cy = 302.0f; menu.w = 440.0f; menu.h = 300.0f; menu.radius = 28.0f; menu.bevel = 20.0f;
        menu.tint_r = 0.08f; menu.tint_g = 0.12f; menu.tint_b = 0.24f; menu.tint_a = 0.22f; menu.blur = 6.0f;
        r.draw_glass(menu, m_settings);

        GlassParams hl;
        hl.cx = 300.0f; hl.cy = 191.0f + m_menuHighlightY.value * 54.0f;
        hl.w = 412.0f; hl.h = 44.0f; hl.radius = 22.0f; hl.bevel = 14.0f;
        hl.refract = 22.0f; hl.dispersion = 1.3f; hl.blur = 1.2f;
        hl.tint_r = 0.25f; hl.tint_g = 0.78f; hl.tint_b = 1.0f; hl.tint_a = 0.26f; hl.border_a = 0.85f;
        r.draw_glass(hl, m_settings);

        GlassParams openBtn;
        openBtn.cx = 716.0f; openBtn.cy = 298.0f; openBtn.w = 300.0f; openBtn.h = 76.0f; openBtn.radius = 38.0f; openBtn.bevel = 22.0f;
        openBtn.refract = 26.0f; openBtn.magnify = 0.9f; openBtn.dispersion = 1.4f; openBtn.blur = 2.5f;
        openBtn.tint_r = 0.62f; openBtn.tint_g = 0.34f; openBtn.tint_b = 1.0f; openBtn.tint_a = 0.28f;
        openBtn.focused = true;
        r.draw_glass(openBtn, m_settings);

        // Clear group: pill
        r.draw_glass(pill, m_settings);

        // Single batched UI text pass!
        for (int i = 0; i < 3; ++i) {
            r.draw_text_centered(282.0f + i * 198.0f, 78.0f, kDemoTabNames[i], 1.25f,
                                 Color4(1.0f, 1.0f, 1.0f, (m_demoTab == i) ? 1.0f : 0.72f));
        }
        r.draw_text(802.0f, 71.0f, "[L/R]", 1.2f, Color4(1.0f, 1.0f, 1.0f, 0.72f));
        r.draw_text(80.0f, 128.0f, "F. GLASS MENU (D-PAD OR TOUCH)", 1.3f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        for (int i = 0; i < 5; ++i) {
            float ry = 191.0f + i * 54.0f;
            r.draw_text(114.0f, ry - 6.0f, kMenuItems[i], 1.35f,
                        Color4(1.0f, 1.0f, 1.0f, (i == m_menuIndex) ? 1.0f : 0.76f));
        }
        r.draw_text(566.0f, 198.0f, "G. GLASS DIALOG", 1.35f, Color4(1.0f, 1.0f, 1.0f, 0.9f));
        r.draw_text_centered(716.0f, 298.0f, "OPEN GLASS DIALOG", 1.5f, Color4(1.0f, 1.0f, 1.0f, 0.98f));
        char sel[64];
        std::snprintf(sel, sizeof(sel), "SELECTED: %s", kMenuItems[m_menuConfirmed]);
        r.draw_text_centered(716.0f, 382.0f, sel, 1.15f, Color4(0.88f, 0.96f, 1.0f, 0.85f));
    }

    r.draw_text_centered(480.0f, 480.0f, "[L/R] TABS   [O] CONFIRM   [X] HOME   [START] SETTINGS   [SELECT] FPS",
                         1.2f, Color4(1.0f, 1.0f, 1.0f, 0.78f));

    if (m_dialogAnim.value > 0.01f) render_dialog(r);
}

void App::render_dialog(Renderer& r) {
    float a = clampf(m_dialogAnim.value, 0.0f, 1.0f);
    r.draw_rect(0.0f, 0.0f, (float)kScreenW, (float)kScreenH, Color4(0.0f, 0.0f, 0.04f, 0.48f * a));

    float sc = 0.82f + 0.18f * m_dialogAnim.value;
    GlassParams dlg;
    dlg.cx = 480.0f; dlg.cy = 272.0f; dlg.w = 500.0f * sc; dlg.h = 260.0f * sc;
    dlg.radius = 34.0f * sc; dlg.bevel = 24.0f;
    dlg.refract = 26.0f; dlg.magnify = 0.65f; dlg.dispersion = 1.4f; dlg.blur = 7.5f;
    dlg.tint_r = 0.12f; dlg.tint_g = 0.16f; dlg.tint_b = 0.30f; dlg.tint_a = 0.28f;
    dlg.rim = 1.4f; dlg.fresnel = 1.4f; dlg.border_a = 0.9f; dlg.opacity = a;
    r.draw_glass(dlg, m_settings);

    static const char* dl[2] = {"CANCEL", "CONFIRM"};
    static const float dx[2] = {393.0f, 567.0f};
    if (a > 0.35f) {
        for (int i = 0; i < 2; ++i) {
            float bs = m_dialogBtnScale[i].value * sc;
            GlassParams b;
            b.cx = dx[i]; b.cy = 352.0f; b.w = 150.0f * bs; b.h = 50.0f * bs; b.radius = 25.0f * bs; b.bevel = 15.0f;
            if (i == 1) { b.tint_r = 0.18f; b.tint_g = 0.78f; b.tint_b = 1.0f; b.tint_a = 0.34f; }
            else { b.tint_a = 0.14f; }
            b.focused = (m_dialogFocus == i); b.opacity = a;
            r.draw_glass(b, m_settings);
        }
        r.draw_text_centered(480.0f, 198.0f, "LIQUID GLASS DIALOG", 1.9f, Color4(1.0f, 1.0f, 1.0f, a));
        r.draw_text_centered(480.0f, 248.0f, "Centered frosted panel with", 1.35f, Color4(0.9f, 0.96f, 1.0f, 0.9f * a));
        r.draw_text_centered(480.0f, 276.0f, "spring bounce & rim reflection", 1.35f, Color4(0.9f, 0.96f, 1.0f, 0.9f * a));
        for (int i = 0; i < 2; ++i) {
            r.draw_text_centered(dx[i], 352.0f, dl[i], 1.35f, Color4(1.0f, 1.0f, 1.0f, a));
        }
    }
}

void App::render_settings(Renderer& r, float /*fps*/) {
    static const char* labels[10] = {
        "QUALITY", "FPS LIMIT", "REFRACTION", "BLUR", "REFLECTION",
        "CHROMA SPLIT", "ANIM SPEED", "BACKGROUND", "DEBUG HUD", "REAR LIGHT"
    };

    if (m_setValsDirty) {
        std::snprintf(m_setVals[0], 32, "%s", quality_label(m_settings.quality));
        std::snprintf(m_setVals[1], 32, "%d FPS", m_settings.target_fps);
        std::snprintf(m_setVals[2], 32, "%.2f", m_settings.refraction);
        std::snprintf(m_setVals[3], 32, "%.2f", m_settings.blur);
        std::snprintf(m_setVals[4], 32, "%.2f", m_settings.reflection);
        std::snprintf(m_setVals[5], 32, "%.2f", m_settings.dispersion);
        std::snprintf(m_setVals[6], 32, "%.2fx", m_settings.anim_speed);
        std::snprintf(m_setVals[7], 32, "%s", bg_theme_label(m_settings.bg_theme));
        std::snprintf(m_setVals[8], 32, "%s", m_settings.show_debug ? "ON" : "OFF");
        std::snprintf(m_setVals[9], 32, "%s", m_settings.rear_touch_light ? "ON" : "OFF");
        m_setValsDirty = false;
    }

    // ALL 13 glass panels rendered back-to-back (1 single shader program bind instead of 26 switches!)
    GlassParams title;
    title.cx = 480.0f; title.cy = 62.0f; title.w = 400.0f; title.h = 48.0f; title.radius = 24.0f; title.bevel = 14.0f;
    title.tint_a = 0.12f; title.blur = 4.0f;
    r.draw_glass(title, m_settings);

    for (int i = 0; i < 10; ++i) {
        int col = i / 5;
        int row = i % 5;
        GlassParams p;
        p.cx = 268.0f + col * 424.0f; p.cy = 152.0f + row * 60.0f;
        p.w = 400.0f; p.h = 48.0f; p.radius = 20.0f; p.bevel = 14.0f;
        p.tint_r = 0.08f; p.tint_g = 0.14f; p.tint_b = 0.28f;
        p.tint_a = (m_setFocus == i) ? 0.30f : 0.16f;
        p.blur = 4.5f; p.focused = (m_setFocus == i);
        r.draw_glass(p, m_settings);
    }

    GlassParams resetBtn;
    resetBtn.cx = 365.0f; resetBtn.cy = 472.0f; resetBtn.w = 210.0f; resetBtn.h = 50.0f; resetBtn.radius = 25.0f; resetBtn.bevel = 14.0f;
    resetBtn.tint_r = 1.0f; resetBtn.tint_g = 0.44f; resetBtn.tint_b = 0.46f; resetBtn.tint_a = 0.22f;
    r.draw_glass(resetBtn, m_settings);

    GlassParams saveBtn;
    saveBtn.cx = 595.0f; saveBtn.cy = 472.0f; saveBtn.w = 210.0f; saveBtn.h = 50.0f; saveBtn.radius = 25.0f; saveBtn.bevel = 14.0f;
    saveBtn.tint_r = 0.20f; saveBtn.tint_g = 0.80f; saveBtn.tint_b = 0.98f; saveBtn.tint_a = 0.28f;
    saveBtn.focused = (m_setFocus == 10);
    r.draw_glass(saveBtn, m_settings);

    // ALL Settings text in ONE single UI draw batch!
    r.draw_text_centered(480.0f, 62.0f, "SETTINGS", 2.0f, Color4(1.0f, 1.0f, 1.0f, 0.96f));
    for (int i = 0; i < 10; ++i) {
        int col = i / 5;
        int row = i % 5;
        float cx = 268.0f + col * 424.0f;
        float cy = 152.0f + row * 60.0f;
        r.draw_text(cx - 178.0f, cy - 6.0f, labels[i], 1.25f, Color4(1.0f, 1.0f, 1.0f, 0.90f));
        float vw = r.measure_text(m_setVals[i], 1.25f);
        r.draw_text(cx + 178.0f - vw, cy - 6.0f, m_setVals[i], 1.25f, Color4(0.55f, 0.90f, 1.0f, 0.98f));
    }
    r.draw_text_centered(365.0f, 472.0f, "RESET DEFAULTS", 1.3f, Color4(1.0f, 1.0f, 1.0f, 0.95f));
    r.draw_text_centered(595.0f, 472.0f, "SAVE & BACK", 1.35f, Color4(1.0f, 1.0f, 1.0f, 0.98f));
    if (m_setStatusTimer > 0.0f) {
        r.draw_text_centered(480.0f, 424.0f, m_setStatus, 1.3f, Color4(0.65f, 1.0f, 0.78f, 0.95f));
    }
}

void App::render_debug_hud(Renderer& r, float fps) {
    int gc = r.glass_draw_count();
    if (std::fabs(fps - m_cachedFps) > 0.05f || m_settings.quality != m_cachedQuality || gc != m_cachedGlassCount) {
        m_cachedFps = fps;
        m_cachedQuality = m_settings.quality;
        m_cachedGlassCount = gc;
        float ms = (fps > 0.1f) ? (1000.0f / fps) : 0.0f;
        std::snprintf(m_debugBuf, sizeof(m_debugBuf), "FPS %.1f (%.1fms) | %s %s | %dx%d | G:%d",
                      fps, ms, quality_label(m_settings.quality), r.fbo_format_name(),
                      r.fbo_width(), r.fbo_height(), gc);
    }
    float w = r.measure_text(m_debugBuf, 1.1f) + 18.0f;
    r.draw_rect(12.0f, 10.0f, w, 22.0f, Color4(0.0f, 0.04f, 0.12f, 0.52f));
    r.draw_text(20.0f, 16.0f, m_debugBuf, 1.1f, Color4(0.86f, 0.96f, 1.0f, 0.95f), false);
}
