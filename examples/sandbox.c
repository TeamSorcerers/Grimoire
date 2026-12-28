#include "grim/arena.h"
#include "grim/window.h"

int main(void) {
    GrimArena arena = {};

    if (grim_arena_init(&arena, 1024 * 1024) != GRIM_OK) {
        return 1;
    }

    GrimWindow *win = nullptr;
    GrimError err = grim_window_init(&win, &arena, &(GrimWindowConfig){
        .title = "Grimoire Sandbox",
        .width = 1280,
        .height = 720,
        .resizable = true,
        .vsync = true,
    });

    if (err != GRIM_OK) {
        grim_arena_destroy(&arena);
        return 1;
    }

    constexpr double FIXED_DT = 1.0 / 60.0;
    double last_time = grim_time_now_sec();
    double accumulator = 0.0;

    while (!grim_window_should_close(win)) {
        double now = grim_time_now_sec();
        double frame_dt = now - last_time;

        last_time = now;

        /* Evita spiral of death caso a janela fique pausada/arrastada. */
        if (frame_dt > 0.25) {
            frame_dt = 0.25;
        }
		
        accumulator += frame_dt;

        grim_window_poll_events(win);

        while (accumulator >= FIXED_DT) {
            /* Aqui entrará o step de física (Box2D) e lógica fixa. */
            accumulator -= FIXED_DT;
        }

        grim_window_clear(win, (GrimColor){ 24, 24, 32, 255 });
        grim_window_present(win);
    }

    grim_window_shutdown(win);
    grim_arena_destroy(&arena);
    return 0;
}
