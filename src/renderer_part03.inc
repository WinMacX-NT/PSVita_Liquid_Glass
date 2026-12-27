        m_blurLocTex = glGetUniformLocation(m_blurProg, "uTex");
        m_blurLocOff = glGetUniformLocation(m_blurProg, "uTexelOff");
        use_program(m_blurProg);
        if (m_blurLocTex >= 0) glUniform1i(m_blurLocTex, 0);
    }

    if (okBg) {
        m_bgLocTime    = glGetUniformLocation(m_bgProg, "uTime");
        m_bgLocAspect  = glGetUniformLocation(m_bgProg, "uAspect");
        m_bgLocDither  = glGetUniformLocation(m_bgProg, "uDither");
        m_bgLocBaseCol = glGetUniformLocation(m_bgProg, "uBaseCol");
        m_bgLocCol1    = glGetUniformLocation(m_bgProg, "uCol1");
        m_bgLocCol2    = glGetUniformLocation(m_bgProg, "uCol2");
        m_bgLocCol3    = glGetUniformLocation(m_bgProg, "uCol3");
        m_bgLocCol4    = glGetUniformLocation(m_bgProg, "uCol4");
        m_bgLocBlob1   = glGetUniformLocation(m_bgProg, "uBlob1");
        m_bgLocBlob2   = glGetUniformLocation(m_bgProg, "uBlob2");
        m_bgLocBlob3   = glGetUniformLocation(m_bgProg, "uBlob3");
        m_bgLocBlob4   = glGetUniformLocation(m_bgProg, "uBlob4");
        use_program(m_bgProg);
        if (m_bgLocAspect >= 0) glUniform1f(m_bgLocAspect, kAspect);
    }

    if (okClear) cache_glass_uniforms(m_glassClearProg, m_clearU, false);
    if (okFrost) cache_glass_uniforms(m_glassFrostProg, m_frostU, true);

    if (okUi) {
        m_uiLocScreenScale = glGetUniformLocation(m_uiProg, "uScreenScale");
        m_uiLocTex         = glGetUniformLocation(m_uiProg, "uTex");
        use_program(m_uiProg);
        if (m_uiLocScreenScale >= 0) glUniform2f(m_uiLocScreenScale, 2.0f * kInvScreenW, 2.0f * kInvScreenH);
        if (m_uiLocTex >= 0)         glUniform1i(m_uiLocTex, 0);
    }

    apply_quality(QUALITY_MEDIUM);
    m_initialized = true;
    boot_log(m_shadersReady ? "Renderer::init v1.03 COMPLETE (shaders ready)" : "Renderer::init COMPLETE (fallback)");
    return true;
}

void Renderer::shutdown() {
    if (!m_initialized) return;
    destroy_fbos();
    if (m_fsVbo)          glDeleteBuffers(1, &m_fsVbo);
    if (m_blitProg)       glDeleteProgram(m_blitProg);
    if (m_blurProg)       glDeleteProgram(m_blurProg);
    if (m_bgProg)         glDeleteProgram(m_bgProg);
    if (m_glassClearProg) glDeleteProgram(m_glassClearProg);
    if (m_glassFrostProg) glDeleteProgram(m_glassFrostProg);
    if (m_uiProg)         glDeleteProgram(m_uiProg);
    if (m_fontTex)        glDeleteTextures(1, &m_fontTex);
    delete[] m_uiVerts;
    m_uiVerts = nullptr;
    m_initialized = false;
}

void Renderer::draw_fullscreen_quad(unsigned int tex) {
    set_blend(false);
    use_program(m_blitProg);
    bind_tex0(tex);
    set_attrib_mask(0x3);
    glBindBuffer(GL_ARRAY_BUFFER, m_fsVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

struct ThemePalette {
    float base[3], c1[3], c2[3], c3[3], c4[3];
};

static const ThemePalette kThemes[BG_COUNT] = {
    // Aurora Mist
    {{0.08f, 0.11f, 0.24f}, {0.16f, 0.72f, 0.98f}, {0.62f, 0.30f, 0.98f}, {0.98f, 0.44f, 0.66f}, {0.24f, 0.92f, 0.78f}},
    // Ocean Prism
    {{0.03f, 0.10f, 0.22f}, {0.05f, 0.56f, 0.95f}, {0.04f, 0.85f, 0.86f}, {0.32f, 0.44f, 0.98f}, {0.55f, 0.96f, 0.82f}},
    // Sunset Silk
    {{0.18f, 0.06f, 0.18f}, {0.99f, 0.42f, 0.28f}, {0.98f, 0.72f, 0.24f}, {0.88f, 0.22f, 0.58f}, {0.52f, 0.20f, 0.86f}},
    // Emerald Garden
    {{0.04f, 0.14f, 0.14f}, {0.10f, 0.84f, 0.56f}, {0.58f, 0.92f, 0.28f}, {0.10f, 0.62f, 0.78f}, {0.95f, 0.82f, 0.30f}},
    // Midnight Neon
    {{0.03f, 0.03f, 0.08f}, {0.00f, 0.88f, 1.00f}, {1.00f, 0.18f, 0.68f}, {0.46f, 0.22f, 1.00f}, {0.20f, 1.00f, 0.58f}},
};

void Renderer::begin_backdrop(float time_sec, const AppSettings& settings, Vec2 bg_accent, Vec2 light_dir) {
    if (!m_bootLoggedBegin) boot_log("First begin_backdrop start");

    apply_quality(settings.quality);
    m_lightDir = light_dir;
    m_glassDraws = 0;
    m_uiCount = 0;
    m_blurReadyThisFrame = false;
    m_glassFrameSentClear = false;
    m_glassFrameSentFrost = false;

    if (!m_shadersReady) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, kScreenW, kScreenH);
        glClearColor(0.08f, 0.14f, 0.28f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }

    // Pass 1: Render animated background once into m_backFbo
    glBindFramebuffer(GL_FRAMEBUFFER, m_backFbo);
    glViewport(0, 0, m_fboW, m_fboH);
    set_blend(false);
    use_program(m_bgProg);

    int tIdx = settings.bg_theme;
    if (tIdx < 0 || tIdx >= BG_COUNT) tIdx = 0;
    const ThemePalette& pal = kThemes[tIdx];

    float t = time_sec * 0.45f;
    float sx = (bg_accent.x - 0.5f);
    float sy = (bg_accent.y - 0.5f);
    float p1x = 0.25f + 0.18f * std::sin(t * 1.1f) + sx * 0.15f;
    float p1y = 0.32f + 0.20f * std::cos(t * 0.8f) + sy * 0.15f;
    float p2x = 0.76f + 0.16f * std::cos(t * 0.9f + 1.2f) - sx * 0.12f;
    float p2y = 0.66f + 0.18f * std::sin(t * 1.05f) - sy * 0.12f;
    float p3x = 0.52f + 0.24f * std::sin(t * 0.7f + 2.4f);
    float p3y = 0.24f + 0.18f * std::sin(t * 1.3f);
    float p4x = 0.32f + 0.20f * std::cos(t * 0.85f + 3.6f);
    float p4y = 0.76f + 0.14f * std::cos(t * 1.15f);

    if (m_bgLocTime >= 0)    glUniform1f(m_bgLocTime, t);
    if (m_bgLocDither >= 0)  glUniform1f(m_bgLocDither, m_backIs565 ? 0.015f : 0.0f);
