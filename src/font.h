#pragma once
#include <cstdint>

// 8x8 ASCII bitmap font (32..126) for guaranteed zero-dependency crisp rendering
const uint8_t* get_font_glyph(char c);
void build_font_atlas_rgba(uint8_t* out_rgba, int atlas_w, int atlas_h);
