    if (m_bgLocBaseCol >= 0) glUniform3f(m_bgLocBaseCol, pal.base[0], pal.base[1], pal.base[2]);
    if (m_bgLocCol1 >= 0)    glUniform3f(m_bgLocCol1, pal.c1[0], pal.c1[1], pal.c1[2]);
    if (m_bgLocCol2 >= 0)    glUniform3f(m_bgLocCol2, pal.c2[0], pal.c2[1], pal.c2[2]);
    if (m_bgLocCol3 >= 0)    glUniform3f(m_bgLocCol3, pal.c3[0], pal.c3[1], pal.c3[2]);
    if (m_bgLocCol4 >= 0)    glUniform3f(m_bgLocCol4, pal.c4[0], pal.c4[1], pal.c4[2]);
    // Precompute 1 / (radius^2) for fast quadratic falloff (slightly wider radius to match exp() glow)
    if (m_bgLocBlob1 >= 0)   glUniform4f(m_bgLocBlob1, p1x, p1y, 1.0f / (0.62f * 0.62f), 0.90f);
    if (m_bgLocBlob2 >= 0)   glUniform4f(m_bgLocBlob2, p2x, p2y, 1.0f / (0.68f * 0.68f), 0.84f);
    if (m_bgLocBlob3 >= 0)   glUniform4f(m_bgLocBlob3, p3x, p3y, 1.0f / (0.58f * 0.58f), 0.74f);
    if (m_bgLocBlob4 >= 0)   glUniform4f(m_bgLocBlob4, p4x, p4y, 1.0f / (0.56f * 0.56f), 0.64f);

    set_attrib_mask(0x3);
    glBindBuffer(GL_ARRAY_BUFFER, m_fsVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Leave blending on so optional backdrop text renders directly into the SAME FBO scene
    set_blend(true);
}

void Renderer::finish_backdrop(const AppSettings& settings) {
    if (!m_shadersReady) return;
    flush_ui();

    // Pass 2 (optional): tiny 1/4-res 5-tap bilinear Gaussian blur (25-tap effective smooth frost)
    if (settings.blur > 0.05f && m_blurProg) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_blurFbo);
        glViewport(0, 0, m_blurW, m_blurH);
        set_blend(false);
        use_program(m_blurProg);
        bind_tex0(m_backTex);
        float spread = 0.85f + settings.blur * 1.15f;
        if (m_blurLocOff >= 0) {
            glUniform2f(m_blurLocOff, spread / (float)m_fboW, spread / (float)m_fboH);
        }
        set_attrib_mask(0x3);
        glBindBuffer(GL_ARRAY_BUFFER, m_fsVbo);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)(2 * sizeof(float)));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        m_blurReadyThisFrame = true;
    }

    // Pass 3: Bind screen framebuffer and blit m_backTex ONCE
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, kScreenW, kScreenH);
    draw_fullscreen_quad(m_backTex);
    set_blend(true);

    if (!m_bootLoggedBegin) {
        boot_log("First begin/finish_backdrop OK");
        m_bootLoggedBegin = true;
    }
}

void Renderer::draw_glass(const GlassParams& p, const AppSettings& settings) {
    if (p.opacity <= 0.01f) return;
    flush_ui();

    if (!m_shadersReady) {
        draw_rect(p.cx - p.w * 0.5f, p.cy - p.h * 0.5f, p.w, p.h,
                  Color4(p.tint_r, p.tint_g, p.tint_b, 0.25f * p.opacity));
        return;
    }

    if (!m_bootLoggedGlass) boot_log("First draw_glass start");

    bool useFrost = (p.blur * settings.blur > 0.35f) && m_blurReadyThisFrame;
    unsigned int prog = useFrost ? m_glassFrostProg : m_glassClearProg;
    const GlassUniforms& u = useFrost ? m_frostU : m_clearU;
    bool& sentFrame = useFrost ? m_glassFrameSentFrost : m_glassFrameSentClear;

    set_blend(true);
    use_program(prog);
    bind_tex0(m_backTex);
    if (useFrost) bind_tex1(m_blurTex);

    if (!sentFrame) {
        if (u.lightDir >= 0) glUniform2f(u.lightDir, m_lightDir.x, m_lightDir.y);
        sentFrame = true;
    }

    // Asymmetric tight shadow margin (shadow falls downward +Y)
    float mSide = (p.shadow > 0.01f) ? 16.0f : 2.0f;
    float mTop  = (p.shadow > 0.01f) ? 12.0f : 2.0f;
    float mBot  = (p.shadow > 0.01f) ? 22.0f : 2.0f;
    float hw = p.w * 0.5f;
    float hh = p.h * 0.5f;

    float lx0 = -hw - mSide;
    float lx1 =  hw + mSide;
    float ly0 = -hh - mTop;
    float ly1 =  hh + mBot;

    float nx0 = ((p.cx + lx0) * kInvScreenW) * 2.0f - 1.0f;
    float nx1 = ((p.cx + lx1) * kInvScreenW) * 2.0f - 1.0f;
    float ny0 = 1.0f - ((p.cy + ly0) * kInvScreenH) * 2.0f;
    float ny1 = 1.0f - ((p.cy + ly1) * kInvScreenH) * 2.0f;

    // 4-vertex GL_TRIANGLE_STRIP (33% fewer vertex invocations than 6-vert GL_TRIANGLES)
    float verts[16] = {
        nx0, ny0, lx0, ly0,
        nx1, ny0, lx1, ly0,
        nx0, ny1, lx0, ly1,
        nx1, ny1, lx1, ly1
    };

    float rad = std::min(p.radius, std::min(hw, hh));
    float invBevel = 1.0f / std::max(p.bevel, 1.0f);
    float invMagFlat = 1.0f / (1.0f + p.magnify * (0.4f + 0.6f * settings.refraction) * 0.25f);
    float focusBoost = p.focused ? 1.38f : 1.0f;
    float bAlpha = p.focused ? std::min(1.0f, p.border_a * 1.45f) : p.border_a;
    float bWidth = p.focused ? (p.border_w + 0.8f) : p.border_w;
    float invGlowR = 1.0f / std::max(p.glow_r, 1.0f);

    if (u.centerUv >= 0) glUniform2f(u.centerUv, p.cx * kInvScreenW, 1.0f - p.cy * kInvScreenH);
    if (u.shape >= 0)    glUniform4f(u.shape, hw, hh, rad, invBevel);
    if (u.optics >= 0)   glUniform4f(u.optics,
                                     p.refract * settings.refraction,
                                     invMagFlat,
                                     p.dispersion * settings.dispersion * 0.38f,
                                     p.bevel);
