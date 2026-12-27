static void setup_fbo_target(unsigned int& fbo, unsigned int& tex, int w, int h, bool use565) {
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (use565) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, nullptr);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::create_fbos(int w, int h, int bw, int bh, bool use565) {
    destroy_fbos();
    m_fboW = w;
    m_fboH = h;
    m_blurW = bw;
    m_blurH = bh;
    m_backIs565 = use565;

    char msg[128];
    std::snprintf(msg, sizeof(msg), "Creating FBOs back=%dx%d(%s) blur=%dx%d(RGB565)",
                  w, h, use565 ? "RGB565" : "RGBA8", bw, bh);
    boot_log(msg);

    glActiveTexture(GL_TEXTURE0);
    setup_fbo_target(m_backFbo, m_backTex, w, h, use565);
    setup_fbo_target(m_blurFbo, m_blurTex, bw, bh, true);
    m_boundTex0 = 0;
    m_boundTex1 = 0;
    boot_log("FBOs created OK");
}

void Renderer::destroy_fbos() {
    if (m_backFbo) { glDeleteFramebuffers(1, &m_backFbo); m_backFbo = 0; }
    if (m_backTex) { glDeleteTextures(1, &m_backTex); m_backTex = 0; }
    if (m_blurFbo) { glDeleteFramebuffers(1, &m_blurFbo); m_blurFbo = 0; }
    if (m_blurTex) { glDeleteTextures(1, &m_blurTex); m_blurTex = 0; }
    m_boundTex0 = 0;
    m_boundTex1 = 0;
}

void Renderer::apply_quality(int quality) {
    if (quality == m_currentQuality) return;
    m_currentQuality = quality;
    if (quality == QUALITY_LOW) {
        create_fbos(384, 218, 192, 109, true);
    } else if (quality == QUALITY_MEDIUM) {
        create_fbos(480, 272, 240, 136, true);
    } else {
        create_fbos(720, 408, 240, 136, false);
    }
}

bool Renderer::init() {
#ifdef __vita__
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir("ux0:data/VitaLiquidGlass", 0777);
    sceIoRemove("ux0:data/VitaLiquidGlass/boot.log");
    boot_log("Renderer::init v1.03 start");
    GLboolean ok = vglInitExtended(0, kScreenW, kScreenH, 0x1000000, SCE_GXM_MULTISAMPLE_NONE);
    boot_log(ok ? "vglInitExtended OK" : "vglInitExtended FAILED");
    vglWaitVblankStart(GL_FALSE);
    // Enable fastprecision in SceShaccCg (safe speed boost on SGX543 without altering GLSL coords)
    vglSetupRuntimeShaderCompiler(SHARK_OPT_FAST, GL_TRUE, GL_TRUE, GL_TRUE);
    boot_log("Shader compiler: SHARK_OPT_FAST + fastmath + fastprecision + fastint");
#endif

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_blendEnabled = true;

    m_uiVerts = new UiVertex[kMaxUiVerts];

    // Precompute font UV lookup table
    for (int i = 0; i < 95; ++i) {
        m_glyphU0[i] = (float)(i & 15) * kCellU;
        m_glyphV0[i] = (float)(i >> 4) * kCellV;
    }

    // Build merged 128x64 font + solid white rect atlas
    boot_log("Building merged font+solid atlas");
    const int atlasW = 128;
    const int atlasH = 64;
    uint8_t* atlas = new uint8_t[atlasW * atlasH * 4];
    build_font_atlas_rgba(atlas, atlasW, atlasH);
    glGenTextures(1, &m_fontTex);
    glBindTexture(GL_TEXTURE_2D, m_fontTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, atlasW, atlasH, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);
    delete[] atlas;
    boot_log("Font atlas OK");

    // Static fullscreen quad VBO (GL_TRIANGLE_STRIP, 4 verts)
    static const float fsVerts[16] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f
    };
    glGenBuffers(1, &m_fsVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_fsVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(fsVerts), fsVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Compile GLSL shaders
    bool okBlit  = compile_program(m_blitProg,       kQuadVertSrc,  kBlitFragSrc,       "Blit");
    bool okBlur  = compile_program(m_blurProg,       kQuadVertSrc,  kBlurFragSrc,       "Blur");
    bool okBg    = compile_program(m_bgProg,         kQuadVertSrc,  kBgFragSrc,         "Background");
    bool okClear = compile_program(m_glassClearProg, kGlassVertSrc, kGlassClearFragSrc, "LiquidGlassClear");
    bool okFrost = compile_program(m_glassFrostProg, kGlassVertSrc, kGlassFrostFragSrc, "LiquidGlassFrost");
    bool okUi    = compile_program(m_uiProg,         kUiVertSrc,    kUiFragSrc,         "UI");
    m_shadersReady = okBlit && okBlur && okBg && okClear && okFrost && okUi;

    if (okBlit) {
        m_blitLocTex = glGetUniformLocation(m_blitProg, "uTex");
        use_program(m_blitProg);
        if (m_blitLocTex >= 0) glUniform1i(m_blitLocTex, 0);
    }

    if (okBlur) {
