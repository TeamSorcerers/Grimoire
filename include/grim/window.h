#pragma once

#include <stdint.h>

#include "grim/api.h"
#include "grim/arena.h"
#include "grim/error.h"
#include "grim/event.h"

/*
 * Estrutura opaca que encapsula a janela e o contexto de renderização (SDL3)
 * sem vazar headers da biblioteca para quem consome a engine.
 */
typedef struct GrimWindow GrimWindow;

/*
 * Cor RGBA em bytes (0..255).
 */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} GrimColor;

/*
 * Configuração inicial para criação de uma janela Grimoire.
 */
typedef struct {
    const char *title;
    int32_t width;
    int32_t height;
    bool resizable;
    bool vsync;
} GrimWindowConfig;

/*
 * Inicializa o subsistema de vídeo do SDL3, cria a janela e o renderizador.
 * A struct GrimWindow é alocada dentro da arena informada.
 *
 * out_win: ponteiro de saída que receberá a instância criada.
 * arena:   arena onde a estrutura GrimWindow será alocada.
 * cfg:     configurações da janela (título, dimensões, flags).
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG para argumentos inválidos ou
 * GRIM_ERR_OUT_OF_MEMORY / GRIM_ERR_IO_READ em falha de alocação ou do SDL3.
 */
[[nodiscard]] GRIM_API GrimError grim_window_init(
    GrimWindow **out_win,
    GrimArena *arena,
    const GrimWindowConfig *cfg
);

/*
 * Destrói o renderizador, a janela e encerra o SDL3.
 * Não libera a memória da arena.
 *
 * win: instância da janela.
 */
GRIM_API void grim_window_shutdown(GrimWindow *win);

/*
 * Processa todos os eventos pendentes do sistema operacional.
 * Atualiza o estado interno da janela (should_close, dimensões) e, se bus não
 * for nulo, emite cada evento traduzido no barramento.
 *
 * win: instância da janela.
 * bus: barramento de eventos opcional (pode ser nullptr).
 */
GRIM_API void grim_window_poll_events(GrimWindow *win, GrimEventBus *bus);

/*
 * Informa se o usuário solicitou o fechamento da janela (ex.: botão X).
 *
 * win: instância da janela.
 *
 * Retorna true se a janela deve fechar, false caso contrário.
 */
[[nodiscard]] GRIM_API bool grim_window_should_close(const GrimWindow *win);

/*
 * Retorna as dimensões atuais da janela em pixels.
 *
 * win:        instância da janela.
 * out_width:  saída opcional para largura.
 * out_height: saída opcional para altura.
 */
GRIM_API void grim_window_get_size(
    const GrimWindow *win,
    int32_t *out_width,
    int32_t *out_height
);

/*
 * Limpa o frame atual com a cor especificada.
 *
 * win:   instância da janela.
 * color: cor de fundo RGBA.
 */
GRIM_API void grim_window_clear(GrimWindow *win, GrimColor color);

/*
 * Apresenta o frame renderizado na tela (swap buffers).
 *
 * win: instância da janela.
 */
GRIM_API void grim_window_present(GrimWindow *win);

/*
 * Retorna o tempo atual em segundos a partir de um relógio monotônico de alta
 * precisão, ideal para cálculo de delta time e fixed timestep.
 */
[[nodiscard]] GRIM_API double grim_time_now_sec(void);
