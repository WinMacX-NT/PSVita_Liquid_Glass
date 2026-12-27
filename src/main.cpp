#include "renderer.h"
#include "input.h"
#include "app.h"
#include <cstdint>

#ifdef __vita__
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/kernel/threadmgr.h>
int _newlib_heap_size_user = 64 * 1024 * 1024;
#endif

int main(int /*argc*/, char* /*argv*/[]) {
#ifdef __vita__
    // Slight CPU/GPU boost clocks for silky smooth shader rendering
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
#endif

    input_init();

    Renderer renderer;
    renderer.init();

    App app;
    app.init();

    InputState input;
    uint64_t prev_us = 0;
    uint64_t fps_timer_us = 0;
    int frame_count = 0;
    float current_fps = 60.0f;

#ifdef __vita__
    prev_us = sceKernelGetProcessTimeWide();
    fps_timer_us = prev_us;
#endif

    while (!app.should_exit()) {
        uint64_t now_us = prev_us + 16667;
#ifdef __vita__
        now_us = sceKernelGetProcessTimeWide();
#endif
        float dt = (float)(now_us - prev_us) / 1000000.0f;
        prev_us = now_us;

        input_update(input, dt);
        app.update(dt, input, current_fps);
        app.render(renderer, current_fps);

        // Draw analog cursor overlay if active
        if (input.cursor_active) {
            renderer.draw_cursor(input.cursor.x, input.cursor.y, input.pointer_down);
        }
        renderer.end_frame();

        // FPS counter
        frame_count++;
        if (now_us - fps_timer_us >= 500000) {
            current_fps = (float)frame_count * 1000000.0f / (float)(now_us - fps_timer_us);
            frame_count = 0;
            fps_timer_us = now_us;
        }

        // Frame limiter for 30 / 60 FPS target
#ifdef __vita__
        uint64_t target_us = (app.target_fps() <= 30) ? 33333 : 16667;
        uint64_t elapsed_us = sceKernelGetProcessTimeWide() - now_us;
        if (elapsed_us < target_us) {
            sceKernelDelayThread((SceUInt)(target_us - elapsed_us));
        }
#endif
    }

    renderer.shutdown();
#ifdef __vita__
    sceKernelExitProcess(0);
#endif
    return 0;
}
