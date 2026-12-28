#pragma once

#include <stddef.h>
#include <stdint.h>

#include "grim/api.h"
#include "grim/arena.h"
#include "grim/error.h"

/* Máximo de listeners simultâneos por tipo de evento. */
constexpr size_t GRIM_EVENT_MAX_LISTENERS = 16;

/*
 * Tipos de eventos suportados pelo barramento da Grimoire.
 */
typedef enum {
    GRIM_EVENT_NONE = 0,

    /* Janela */
    GRIM_EVENT_QUIT,
    GRIM_EVENT_WINDOW_RESIZED,

    /* Teclado */
    GRIM_EVENT_KEY_DOWN,
    GRIM_EVENT_KEY_UP,

    /* Mouse */
    GRIM_EVENT_MOUSE_MOVE,
    GRIM_EVENT_MOUSE_BUTTON_DOWN,
    GRIM_EVENT_MOUSE_BUTTON_UP,
    GRIM_EVENT_MOUSE_WHEEL,

    /* Evento customizado para lógica do jogo */
    GRIM_EVENT_CUSTOM,

    GRIM_EVENT_TYPE_COUNT
} GrimEventType;

/*
 * Payload unificado de um evento.
 */
typedef struct {
    GrimEventType type;
    union {
        struct {
            int32_t width;
            int32_t height;
        } window;
        struct {
            int32_t scancode;
            int32_t keycode;
            bool repeat;
        } key;
        struct {
            float x;
            float y;
            float dx;
            float dy;
        } mouse_move;
        struct {
            uint8_t button;
            float x;
            float y;
        } mouse_button;
        struct {
            float x;
            float y;
        } mouse_wheel;
        struct {
            uint32_t id;
            void *data;
        } custom;
    } as;
} GrimEvent;

/*
 * Callback invocado quando um evento é emitido.
 *
 * event:     ponteiro para o evento disparado (válido apenas durante a chamada).
 * user_data: contexto opcional passado no momento da inscrição.
 *
 * Retorna true para consumir o evento e impedir que os próximos listeners o
 * recebam; false para permitir a propagação normal.
 */
typedef bool (*GrimEventFn)(const GrimEvent *event, void *user_data);

/*
 * Identificador retornado por grim_event_subscribe para permitir cancelar a
 * inscrição posteriormente.
 */
typedef struct {
    GrimEventType type;
    uint32_t slot;
    uint32_t generation;
} GrimEventHandle;

/*
 * Barramento de eventos opaco alocado em uma GrimArena.
 */
typedef struct GrimEventBus GrimEventBus;

/*
 * Inicializa um GrimEventBus dentro da arena informada.
 *
 * out_bus: ponteiro de saída que receberá a instância inicializada.
 * arena:   arena onde a estrutura será alocada.
 *
 * Retorna GRIM_OK em sucesso ou GRIM_ERR_INVALID_ARG / GRIM_ERR_OUT_OF_MEMORY.
 */
[[nodiscard]] GRIM_API GrimError grim_event_bus_init(GrimEventBus **out_bus, GrimArena *arena);

/*
 * Remove todos os listeners registrados no barramento.
 *
 * bus: instância do barramento.
 */
GRIM_API void grim_event_bus_clear(GrimEventBus *bus);

/*
 * Inscreve um callback para um tipo específico de evento.
 *
 * bus:        instância do barramento.
 * type:       tipo de evento desejado.
 * fn:         função de callback.
 * user_data:  ponteiro opcional repassado ao callback.
 * out_handle: saída opcional com o handle para cancelamento posterior.
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG ou GRIM_ERR_OUT_OF_MEMORY
 * se o limite de listeners para esse tipo de evento for atingido.
 */
[[nodiscard]] GRIM_API GrimError grim_event_subscribe(
    GrimEventBus *bus,
    GrimEventType type,
    GrimEventFn fn,
    void *user_data,
    GrimEventHandle *out_handle
);

/*
 * Cancela a inscrição de um listener usando o handle retornado em subscribe.
 *
 * bus:    instância do barramento.
 * handle: handle do listener a remover.
 *
 * Retorna true se o listener foi removido, false se o handle era inválido ou
 * já havia sido removido.
 */
GRIM_API bool grim_event_unsubscribe(GrimEventBus *bus, GrimEventHandle handle);

/*
 * Emite um evento imediatamente para todos os listeners inscritos no tipo.
 *
 * bus:   instância do barramento.
 * event: evento a ser propagado.
 *
 * Retorna true se algum listener consumiu o evento, false caso contrário.
 */
GRIM_API bool grim_event_emit(GrimEventBus *bus, const GrimEvent *event);
