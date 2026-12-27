    if (u.lighting >= 0) glUniform4f(u.lighting,
                                     p.rim * settings.reflection * focusBoost,
                                     p.refl * settings.reflection,
                                     p.fresnel * settings.reflection * focusBoost,
                                     p.caustic * settings.reflection);
    if (u.tint >= 0)     glUniform4f(u.tint, p.tint_r, p.tint_g, p.tint_b, p.tint_a);
    if (u.border >= 0)   glUniform4f(u.border, p.border_r, p.border_g, p.border_b, bAlpha);
    if (u.glow >= 0)     glUniform4f(u.glow, p.glow_x, p.glow_y, invGlowR, p.glow_a);
    if (u.misc >= 0)     glUniform4f(u.misc, (float)settings.quality, p.opacity, p.shadow, bWidth);

    set_attrib_mask(0x3);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts + 2);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    if (!m_bootLoggedGlass) {
        boot_log("First draw_glass OK");
        m_bootLoggedGlass = true;
    }

    ++m_glassDraws;
}

void Renderer::emit_quad(float x0, float y0, float x1, float y1,
                         float u0, float v0, float u1, float v1,
                         const Color4& c) {
    if (m_uiCount + 6 > kMaxUiVerts) {
        flush_ui();
    }
    UiVertex* v = m_uiVerts + m_uiCount;
    v[0] = {x0, y0, u0, v0, c.r, c.g, c.b, c.a};
    v[1] = {x1, y0, u1, v0, c.r, c.g, c.b, c.a};
    v[2] = {x0, y1, u0, v1, c.r, c.g, c.b, c.a};
    v[3] = {x1, y0, u1, v0, c.r, c.g, c.b, c.a};
    v[4] = {x1, y1, u1, v1, c.r, c.g, c.b, c.a};
    v[5] = {x0, y1, u0, v1, c.r, c.g, c.b, c.a};
    m_uiCount += 6;
}

void Renderer::flush_ui() {
    if (m_uiCount == 0) return;

    if (m_shadersReady) {
        use_program(m_uiProg);
        bind_tex0(m_fontTex);
        set_attrib_mask(0x7);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), &m_uiVerts[0].x);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), &m_uiVerts[0].u);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), &m_uiVerts[0].r);
        glDrawArrays(GL_TRIANGLES, 0, m_uiCount);
    }

    m_uiCount = 0;
}

void Renderer::draw_rect(float x, float y, float w, float h, const Color4& col) {
    // Sample solid white cell inside the merged font atlas -> zero shader switch / batch split!
    emit_quad(x, y, x + w, y + h, kWhiteU, kWhiteV, kWhiteU, kWhiteV, col);
}

float Renderer::measure_text(const char* text, float scale) const {
    if (!text) return 0.0f;
    return (float)std::strlen(text) * 8.0f * scale;
}

void Renderer::draw_text(float x, float y, const char* text, float scale, const Color4& col, bool shadow) {
    if (!text || !text[0]) return;
    const float step = 8.0f * scale;

    if (shadow) {
        Color4 sh(0.0f, 0.0f, 0.0f, col.a * 0.45f);
        float cx = x + std::max(1.0f, scale * 0.8f);
        float cy = y + std::max(1.0f, scale * 0.9f);
        for (const char* p = text; *p; ++p) {
            int idx = (int)(*p) - 32;
            if (idx < 0 || idx >= 95) idx = 0;
            float u0 = m_glyphU0[idx];
            float v0 = m_glyphV0[idx];
            emit_quad(cx, cy, cx + step, cy + step, u0, v0, u0 + kCellU, v0 + kCellV, sh);
            cx += step;
        }
    }

    float cx = x;
    for (const char* p = text; *p; ++p) {
        int idx = (int)(*p) - 32;
        if (idx < 0 || idx >= 95) idx = 0;
        float u0 = m_glyphU0[idx];
        float v0 = m_glyphV0[idx];
        emit_quad(cx, y, cx + step, y + step, u0, v0, u0 + kCellU, v0 + kCellV, col);
        cx += step;
    }
}

void Renderer::draw_text_centered(float cx, float cy, const char* text, float scale, const Color4& col, bool shadow) {
    float tw = measure_text(text, scale);
    float th = 8.0f * scale;
    draw_text(cx - tw * 0.5f, cy - th * 0.5f, text, scale, col, shadow);
}

void Renderer::draw_cursor(float x, float y, bool pressed) {
    float s = pressed ? 10.0f : 7.0f;
    draw_rect(x - s, y - 1.5f, s * 2.0f, 3.0f, Color4(1.0f, 1.0f, 1.0f, 0.92f));
    draw_rect(x - 1.5f, y - s, 3.0f, s * 2.0f, Color4(1.0f, 1.0f, 1.0f, 0.92f));
}

void Renderer::end_frame() {
    flush_ui();
#ifdef __vita__
    vglSwapBuffers(GL_FALSE);
#endif
    if (!m_bootLoggedEnd) {
        boot_log("First vglSwapBuffers OK");
        m_bootLoggedEnd = true;
    }
}
