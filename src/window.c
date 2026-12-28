#include "grim/window.h"

#include <SDL3/SDL.h>

#include "grim/log.h"

struct GrimWindow {
    SDL_Window *handle;
    SDL_Renderer *renderer;
    int32_t width;
    int32_t height;
    bool should_close;
};

GrimError grim_window_init(
    GrimWindow **out_win,
    GrimArena *arena,
    const GrimWindowConfig *cfg
) {
    if (!out_win || !arena || !cfg || cfg->width <= 0 || cfg->height <= 0) {
        return GRIM_ERR_INVALID_ARG;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        grim_log(GRIM_LOG_ERROR, "Falha ao inicializar SDL3: %s", SDL_GetError());
        return GRIM_ERR_IO_READ;
    }

    void *raw = nullptr;
    GrimPtrResult alloc_res = grim_arena_alloc_zero(arena, sizeof(GrimWindow), alignof(GrimWindow));
    if (GRIM_IS_ERR(alloc_res)) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return alloc_res.err;
    }
    raw = alloc_res.value;

    SDL_WindowFlags flags = 0;
    if (cfg->resizable) {
        flags |= SDL_WINDOW_RESIZABLE;
    }

    const char *title = (cfg->title && cfg->title[0] != '\0') ? cfg->title : "Grimoire";
    SDL_Window *handle = SDL_CreateWindow(title, cfg->width, cfg->height, flags);
    if (!handle) {
        grim_log(GRIM_LOG_ERROR, "Falha ao criar janela SDL3: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return GRIM_ERR_IO_READ;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(handle, nullptr);
    if (!renderer) {
        grim_log(GRIM_LOG_ERROR, "Falha ao criar renderer SDL3: %s", SDL_GetError());
        SDL_DestroyWindow(handle);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return GRIM_ERR_IO_READ;
    }

    if (cfg->vsync) {
        SDL_SetRenderVSync(renderer, 1);
    }

    GrimWindow *win = (GrimWindow *)raw;
    *win = (GrimWindow){
        .handle = handle,
        .renderer = renderer,
        .width = cfg->width,
        .height = cfg->height,
        .should_close = false,
    };

    *out_win = win;
    return GRIM_OK;
}

void grim_window_shutdown(GrimWindow *win) {
    if (!win) {
        return;
    }

    if (win->renderer) {
        SDL_DestroyRenderer(win->renderer);
        win->renderer = nullptr;
    }
    if (win->handle) {
        SDL_DestroyWindow(win->handle);
        win->handle = nullptr;
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void grim_window_poll_events(GrimWindow *win) {
    if (!win) {
        return;
    }

    SDL_Event event = {};
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                win->should_close = true;
                break;
            case SDL_EVENT_WINDOW_RESIZED:
                win->width = event.window.data1;
                win->height = event.window.data2;
                break;
            default:
                break;
        }
    }
}

bool grim_window_should_close(const GrimWindow *win) {
    return win ? win->should_close : true;
}

void grim_window_get_size(
    const GrimWindow *win,
    int32_t *out_width,
    int32_t *out_height
) {
    if (!win) {
        return;
    }
    if (out_width) {
        *out_width = win->width;
    }
    if (out_height) {
        *out_height = win->height;
    }
}

void grim_window_clear(GrimWindow *win, GrimColor color) {
    if (!win || !win->renderer) {
        return;
    }
    SDL_SetRenderDrawColor(win->renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(win->renderer);
}

void grim_window_present(GrimWindow *win) {
    if (!win || !win->renderer) {
        return;
    }
    SDL_RenderPresent(win->renderer);
}

double grim_time_now_sec(void) {
    uint64_t freq = SDL_GetPerformanceFrequency();
    uint64_t counter = SDL_GetPerformanceCounter();
    if (freq == 0) {
        return 0.0;
    }
    return (double)counter / (double)freq;
}
