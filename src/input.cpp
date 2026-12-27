#include "input.h"
#include <cmath>

#ifdef __vita__
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#endif

static uint32_t s_prev_buttons = 0;
static bool s_prev_touch = false;
static bool s_prev_circle = false;

void input_init() {
#ifdef __vita__
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
#endif
}

static float normalize_axis(uint8_t raw) {
    static constexpr float kInvHalf = 1.0f / 127.5f;
    float v = ((float)raw - 127.5f) * kInvHalf;
    if (std::fabs(v) < 0.16f) return 0.0f;
    return v;
}

void input_update(InputState& st, float dt) {
    uint32_t curr = 0;
    st.stick_l = {0.0f, 0.0f};
    st.touch_down = false;
    st.rear_down = false;

#ifdef __vita__
    SceCtrlData pad;
    if (sceCtrlPeekBufferPositive(0, &pad, 1) >= 0) {
        curr = pad.buttons;
        st.stick_l.x = normalize_axis(pad.lx);
        st.stick_l.y = normalize_axis(pad.ly);
    }

    SceTouchData touch;
    if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) > 0 && touch.reportNum > 0) {
        st.touch_down = true;
        st.touch_pos.x = (float)touch.report[0].x * 0.5f;
        st.touch_pos.y = (float)touch.report[0].y * 0.5f;
        st.cursor = st.touch_pos;
        st.cursor_active = false;
    }

    SceTouchData rear;
    if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &rear, 1) > 0 && rear.reportNum > 0) {
        st.rear_down = true;
        st.rear_pos.x = (float)rear.report[0].x * 0.5f;
        st.rear_pos.y = (float)rear.report[0].y * 0.5f;
    }
#endif

    st.buttons = curr;
    st.pressed = curr & ~s_prev_buttons;
    st.released = ~curr & s_prev_buttons;
    s_prev_buttons = curr;

    st.touch_pressed = st.touch_down && !s_prev_touch;
    st.touch_released = !st.touch_down && s_prev_touch;
    s_prev_touch = st.touch_down;

    if (std::fabs(st.stick_l.x) > 0.0f || std::fabs(st.stick_l.y) > 0.0f) {
        st.cursor.x = clampf(st.cursor.x + st.stick_l.x * 520.0f * dt, 10.0f, 950.0f);
        st.cursor.y = clampf(st.cursor.y + st.stick_l.y * 520.0f * dt, 10.0f, 534.0f);
        st.cursor_active = true;
    }

#ifdef __vita__
    st.btn_up       = (st.pressed & SCE_CTRL_UP) != 0;
    st.btn_down     = (st.pressed & SCE_CTRL_DOWN) != 0;
    st.btn_left     = (st.pressed & SCE_CTRL_LEFT) != 0;
    st.btn_right    = (st.pressed & SCE_CTRL_RIGHT) != 0;
    st.btn_circle   = (st.pressed & SCE_CTRL_CIRCLE) != 0;
    st.btn_cross    = (st.pressed & SCE_CTRL_CROSS) != 0;
    st.btn_triangle = (st.pressed & SCE_CTRL_TRIANGLE) != 0;
    st.btn_square   = (st.pressed & SCE_CTRL_SQUARE) != 0;
    st.btn_start    = (st.pressed & SCE_CTRL_START) != 0;
    st.btn_select   = (st.pressed & SCE_CTRL_SELECT) != 0;
    st.btn_l        = (st.pressed & SCE_CTRL_LTRIGGER) != 0;
    st.btn_r        = (st.pressed & SCE_CTRL_RTRIGGER) != 0;

    st.held_left    = (st.buttons & SCE_CTRL_LEFT) != 0;
    st.held_right   = (st.buttons & SCE_CTRL_RIGHT) != 0;
    bool circle_held = (st.buttons & SCE_CTRL_CIRCLE) != 0;
#else
    bool circle_held = false;
#endif

    // Unified pointer: front touch directly, OR analog cursor + circle button
    if (st.touch_down || st.touch_released) {
        st.pointer_down = st.touch_down;
        st.pointer_pressed = st.touch_pressed;
        st.pointer_released = st.touch_released;
        st.pointer_pos = st.touch_pos;
    } else if (st.cursor_active) {
        st.pointer_pos = st.cursor;
        st.pointer_down = circle_held;
        st.pointer_pressed = circle_held && !s_prev_circle;
        st.pointer_released = !circle_held && s_prev_circle;
    } else {
        st.pointer_down = false;
        st.pointer_pressed = false;
        st.pointer_released = false;
    }
    s_prev_circle = circle_held;
}
