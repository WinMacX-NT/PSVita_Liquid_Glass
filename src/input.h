#pragma once
#include "math_types.h"
#include <cstdint>

struct InputState {
    uint32_t buttons = 0;
    uint32_t pressed = 0;
    uint32_t released = 0;

    // Analog cursor (960x544 space)
    Vec2 cursor = {480.0f, 272.0f};
    bool cursor_active = false;
    Vec2 stick_l = {0.0f, 0.0f};

    // Front touch
    bool touch_down = false;
    bool touch_pressed = false;
    bool touch_released = false;
    Vec2 touch_pos = {0.0f, 0.0f};

    // Rear touch (used to steer glass specular light direction)
    bool rear_down = false;
    Vec2 rear_pos = {480.0f, 272.0f};

    // Convenience unified pointer (front touch overrides analog cursor)
    bool pointer_down = false;
    bool pointer_pressed = false;
    bool pointer_released = false;
    Vec2 pointer_pos = {480.0f, 272.0f};

    bool btn_up = false;
    bool btn_down = false;
    bool btn_left = false;
    bool btn_right = false;
    bool btn_circle = false;   // Confirm
    bool btn_cross = false;    // Back
    bool btn_triangle = false;
    bool btn_square = false;
    bool btn_start = false;
    bool btn_select = false;
    bool btn_l = false;
    bool btn_r = false;

    bool held_left = false;
    bool held_right = false;
};

void input_init();
void input_update(InputState& st, float dt);
