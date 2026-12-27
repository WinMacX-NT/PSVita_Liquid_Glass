#pragma once
#include "math_types.h"
#include "settings.h"
#include <cstdint>

static constexpr int kScreenW = 960;
static constexpr int kScreenH = 544;

struct GlassParams {
    float cx = 480.0f;
    float cy = 272.0f;
    float w = 220.0f;
    float h = 80.0f;
    float radius = 24.0f;
    float bevel = 18.0f;

    // Optical overrides (multiplied by user settings)
    float refract = 18.0f;
    float magnify = 0.55f;
    float dispersion = 1.0f;
    float blur = 5.0f;

    // Lighting
    float rim = 1.0f;
    float refl = 1.0f;
    float fresnel = 1.0f;
    float caustic = 0.8f;

    // Tint (rgb + cover alpha)
    float tint_r = 0.96f;
    float tint_g = 0.98f;
    float tint_b = 1.00f;
    float tint_a = 0.08f;

    // Border rim line (rgb + alpha + width)
    float border_r = 1.0f;
    float border_g = 1.0f;
    float border_b = 1.0f;
    float border_a = 0.65f;
    float border_w = 1.25f;

    // Interactive glow inside glass (relative to cx, cy)
    float glow_x = 0.0f;
    float glow_y = 0.0f;
    float glow_r = 80.0f;
    float glow_a = 0.0f;

    // Visibility / depth
    float opacity = 1.0f;
    float shadow = 0.38f;
    bool focused = false;
};

struct Color4 {
    float r, g, b, a;
    Color4(float r_ = 1.0f, float g_ = 1.0f, float b_ = 1.0f, float a_ = 1.0f)
        : r(r_), g(g_), b(b_), a(a_) {}
};

class Renderer {
public:
    bool init();
    void shutdown();

    void apply_quality(int quality);

    // Single-pass backdrop pipeline (eliminates redundant FBO scene switches & extra blit!)
    //   1. begin_backdrop(time, settings, accent, lightDir)  -> renders bg into m_backFbo
    //   2. (optional) draw text/rects directly into m_backFbo
    //   3. finish_backdrop(settings) -> optional tiny blur FBO pass, then blit ONCE to screen
    void begin_backdrop(float time_sec, const AppSettings& settings, Vec2 bg_accent, Vec2 light_dir);
    void finish_backdrop(const AppSettings& settings);
    void end_frame();

    // Draw a Liquid Glass surface refracting m_backTex (clear) or m_blurTex+m_backTex (frost)
    void draw_glass(const GlassParams& p, const AppSettings& settings);

    // 2D UI primitives & crisp text (merged into 1 texture atlas, 1 draw batch!)
    void draw_rect(float x, float y, float w, float h, const Color4& col);
    void draw_text(float x, float y, const char* text, float scale, const Color4& col, bool shadow = true);
    void draw_text_centered(float cx, float cy, const char* text, float scale, const Color4& col, bool shadow = true);
    float measure_text(const char* text, float scale) const;
    void draw_cursor(float x, float y, bool pressed);

    void flush_ui();

    // Info getters
    int fbo_width() const { return m_fboW; }
    int fbo_height() const { return m_fboH; }
    int blur_width() const { return m_blurW; }
    int blur_height() const { return m_blurH; }
    int glass_draw_count() const { return m_glassDraws; }
    bool shaders_ready() const { return m_shadersReady; }
    const char* fbo_format_name() const { return m_backIs565 ? "RGB565" : "RGBA8"; }
    const char* backend_name() const { return m_shadersReady ? "vitaGL / GLSL ES" : "vitaGL / Fallback"; }

private:
    struct GlassUniforms {
        int backTex = -1;
        int blurTex = -1;
        int centerUv = -1;
        int uvScale = -1;
        int shape = -1;
        int optics = -1;
        int lighting = -1;
        int tint = -1;
        int border = -1;
        int lightDir = -1;
        int glow = -1;
        int misc = -1;
    };

    bool compile_program(unsigned int& prog, const char* vsrc, const char* fsrc, const char* label);
    void cache_glass_uniforms(unsigned int prog, GlassUniforms& u, bool hasBlur);
    void create_fbos(int w, int h, int bw, int bh, bool use565);
    void destroy_fbos();
    void draw_fullscreen_quad(unsigned int tex);
    void emit_quad(float x0, float y0, float x1, float y1,
                   float u0, float v0, float u1, float v1,
                   const Color4& col);

    // Lightweight GL state cache to avoid redundant driver calls
    void use_program(unsigned int prog);
    void bind_tex0(unsigned int tex);
    void bind_tex1(unsigned int tex);
    void set_blend(bool enabled);
    void set_attrib_mask(int mask);

    bool m_initialized = false;
    bool m_shadersReady = false;
    bool m_bootLoggedBegin = false;
    bool m_bootLoggedGlass = false;
    bool m_bootLoggedEnd = false;

    // FBOs for live backdrop refraction & quarter-res Gaussian pre-blur
    unsigned int m_backFbo = 0;
    unsigned int m_backTex = 0;
    unsigned int m_blurFbo = 0;
    unsigned int m_blurTex = 0;
    int m_fboW = 480;
    int m_fboH = 272;
    int m_blurW = 240;
    int m_blurH = 136;
    bool m_backIs565 = true;
    bool m_blurReadyThisFrame = false;
    int m_currentQuality = -1;

    // Static VBO for fullscreen quads (GL_TRIANGLE_STRIP, 4 verts)
    unsigned int m_fsVbo = 0;

    // Shader programs
    unsigned int m_bgProg = 0;
    unsigned int m_blitProg = 0;
    unsigned int m_blurProg = 0;
    unsigned int m_glassClearProg = 0;
    unsigned int m_glassFrostProg = 0;
    unsigned int m_uiProg = 0;
    unsigned int m_fontTex = 0;

    // Cached GL state
    unsigned int m_boundProg = 0;
    unsigned int m_boundTex0 = 0;
    unsigned int m_boundTex1 = 0;
    bool m_blendEnabled = true;
    int m_attribMask = 0; // bit 0/1/2
    bool m_glassFrameSentClear = false;
    bool m_glassFrameSentFrost = false;

    // Uniform locations: blit & blur
    int m_blitLocTex = -1;
    int m_blurLocTex = -1;
    int m_blurLocOff = -1;

    // Uniform locations: background
    int m_bgLocTime = -1, m_bgLocAspect = -1, m_bgLocDither = -1;
    int m_bgLocBaseCol = -1, m_bgLocCol1 = -1, m_bgLocCol2 = -1, m_bgLocCol3 = -1, m_bgLocCol4 = -1;
    int m_bgLocBlob1 = -1, m_bgLocBlob2 = -1, m_bgLocBlob3 = -1, m_bgLocBlob4 = -1;

    // Uniform locations: glass (Clear & Frost)
    GlassUniforms m_clearU;
    GlassUniforms m_frostU;

    // Uniform locations: ui
    int m_uiLocScreenScale = -1, m_uiLocTex = -1;

    // Precomputed font UV lookup (95 ASCII chars)
    float m_glyphU0[95];
    float m_glyphV0[95];

    // Dynamic UI batch
    struct UiVertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };
    static constexpr int kMaxUiVerts = 6 * 2048;
    UiVertex* m_uiVerts = nullptr;
    int m_uiCount = 0;

    Vec2 m_lightDir = {-0.6f, -0.8f};
    int m_glassDraws = 0;
};
