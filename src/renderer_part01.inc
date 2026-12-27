#include "renderer.h"
#include "shaders.h"
#include "font.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>

#ifdef __vita__
#include <vitaGL.h>
#include <psp2/kernel/clib.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

static void boot_log(const char* msg) {
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir("ux0:data/VitaLiquidGlass", 0777);
    SceUID fd = sceIoOpen("ux0:data/VitaLiquidGlass/boot.log",
                          SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0777);
    if (fd >= 0) {
        sceIoWrite(fd, msg, std::strlen(msg));
        sceIoWrite(fd, "\n", 1);
        sceIoClose(fd);
    }
    sceClibPrintf("[VLG] %s\n", msg);
}
#else
#include <GL/gl.h>
static void boot_log(const char* msg) { std::printf("[VLG] %s\n", msg); }
#endif

static constexpr float kInvScreenW = 1.0f / (float)kScreenW;
static constexpr float kInvScreenH = 1.0f / (float)kScreenH;
static constexpr float kAspect = (float)kScreenW / (float)kScreenH;
static constexpr float kCellU = 8.0f / 128.0f;
static constexpr float kCellV = 8.0f / 64.0f;
static constexpr float kWhiteU = 124.0f / 128.0f;
static constexpr float kWhiteV = 60.0f / 64.0f;

static bool check_shader_log(GLuint shader, const char* label) {
    GLint status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (!status) {
        char log[1024];
        GLsizei len = 0;
        glGetShaderInfoLog(shader, sizeof(log) - 1, &len, log);
        log[len] = '\0';
        char msg[1100];
        std::snprintf(msg, sizeof(msg), "Shader %s compile failed: %s", label, log);
        boot_log(msg);
        return false;
    }
    return true;
}

void Renderer::use_program(unsigned int prog) {
    if (m_boundProg != prog) {
        glUseProgram(prog);
        m_boundProg = prog;
    }
}

void Renderer::bind_tex0(unsigned int tex) {
    if (m_boundTex0 != tex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        m_boundTex0 = tex;
    }
}

void Renderer::bind_tex1(unsigned int tex) {
    if (m_boundTex1 != tex) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, tex);
        m_boundTex1 = tex;
    }
}

void Renderer::set_blend(bool enabled) {
    if (m_blendEnabled != enabled) {
        if (enabled) glEnable(GL_BLEND);
        else glDisable(GL_BLEND);
        m_blendEnabled = enabled;
    }
}

void Renderer::set_attrib_mask(int mask) {
    int diff = m_attribMask ^ mask;
    if (diff & 1) { if (mask & 1) glEnableVertexAttribArray(0); else glDisableVertexAttribArray(0); }
    if (diff & 2) { if (mask & 2) glEnableVertexAttribArray(1); else glDisableVertexAttribArray(1); }
    if (diff & 4) { if (mask & 4) glEnableVertexAttribArray(2); else glDisableVertexAttribArray(2); }
    m_attribMask = mask;
}

bool Renderer::compile_program(unsigned int& prog, const char* vsrc, const char* fsrc, const char* label) {
    char msg[128];
    std::snprintf(msg, sizeof(msg), "Compiling shader: %s (VS)", label);
    boot_log(msg);

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vsrc, nullptr);
    glCompileShader(vs);
    if (!check_shader_log(vs, label)) {
        glDeleteShader(vs);
        return false;
    }

    std::snprintf(msg, sizeof(msg), "Compiling shader: %s (FS)", label);
    boot_log(msg);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fsrc, nullptr);
    glCompileShader(fs);
    if (!check_shader_log(fs, label)) {
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glBindAttribLocation(p, 0, "aPos");
    glBindAttribLocation(p, 1, "aUv");
    glBindAttribLocation(p, 2, "aCol");
    glLinkProgram(p);

    GLint linked = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024];
        GLsizei len = 0;
        glGetProgramInfoLog(p, sizeof(log) - 1, &len, log);
        log[len] = '\0';
        char lmsg[1100];
        std::snprintf(lmsg, sizeof(lmsg), "Program %s link failed: %s", label, log);
        boot_log(lmsg);
        glDeleteShader(vs);
        glDeleteShader(fs);
        glDeleteProgram(p);
        return false;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    prog = p;
    std::snprintf(msg, sizeof(msg), "Shader OK: %s", label);
    boot_log(msg);
    return true;
}

void Renderer::cache_glass_uniforms(unsigned int prog, GlassUniforms& u, bool hasBlur) {
    u.backTex  = glGetUniformLocation(prog, "uBackTex");
    u.blurTex  = hasBlur ? glGetUniformLocation(prog, "uBlurTex") : -1;
    u.centerUv = glGetUniformLocation(prog, "uCenterUv");
    u.uvScale  = glGetUniformLocation(prog, "uUvScale");
    u.shape    = glGetUniformLocation(prog, "uShape");
    u.optics   = glGetUniformLocation(prog, "uOptics");
    u.lighting = glGetUniformLocation(prog, "uLighting");
    u.tint     = glGetUniformLocation(prog, "uTint");
    u.border   = glGetUniformLocation(prog, "uBorder");
    u.lightDir = glGetUniformLocation(prog, "uLightDir");
    u.glow     = glGetUniformLocation(prog, "uGlow");
    u.misc     = glGetUniformLocation(prog, "uMisc");

    use_program(prog);
    if (u.backTex >= 0) glUniform1i(u.backTex, 0);
    if (u.blurTex >= 0) glUniform1i(u.blurTex, 1);
    if (u.uvScale >= 0) glUniform2f(u.uvScale, kInvScreenW, -kInvScreenH);
}
