#include "grim/arena.h"
#include "grim/event.h"
#include "grim/log.h"
#include "grim/window.h"

static bool on_window_resized(const GrimEvent *event, void *user_data) {
    (void)user_data;
    grim_log(GRIM_LOG_INFO, "Janela redimensionada: %dx%d",
             event->as.window.width, event->as.window.height);
    return false;
}

int main(void) {
    GrimArena arena = {};
    if (grim_arena_init(&arena, 1024 * 1024) != GRIM_OK) {
        return 1;
    }

    GrimEventBus *bus = nullptr;
    if (grim_event_bus_init(&bus, &arena) != GRIM_OK) {
        grim_arena_destroy(&arena);
        return 1;
    }

    GrimEventHandle resize_handle = {};
    if (grim_event_subscribe(bus, GRIM_EVENT_WINDOW_RESIZED, on_window_resized, nullptr, &resize_handle) != GRIM_OK) {
        grim_arena_destroy(&arena);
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

        grim_window_poll_events(win, bus);

        while (accumulator >= FIXED_DT) {
            /* Aqui entrará o step de física (Box2D) e lógica fixa. */
            accumulator -= FIXED_DT;
        }

        grim_window_clear(win, (GrimColor){ 24, 24, 32, 255 });
        grim_window_present(win);
    }

    grim_event_unsubscribe(bus, resize_handle);
    grim_window_shutdown(win);
    grim_arena_destroy(&arena);
    return 0;
}
