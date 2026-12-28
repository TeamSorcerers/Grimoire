#pragma once

#include <stddef.h>
#include <stdint.h>

#include "grim/api.h"
#include "grim/error.h"
#include "grim/serde.h"

/* Níveis de severidade suportados pelo logger, do mais detalhado ao mais crítico. */
typedef enum : uint8_t {
    GRIM_LOG_TRACE = 0,
    GRIM_LOG_DEBUG,
    GRIM_LOG_INFO,
    GRIM_LOG_WARN,
    GRIM_LOG_ERROR,
    GRIM_LOG_FATAL,
} GrimLogLevel;

/* Máscara de bits que define os destinos de saída do logger. */
typedef enum : uint8_t {
    GRIM_LOG_OUT_NONE    = 0,
    GRIM_LOG_OUT_CONSOLE = 1 << 0,
    GRIM_LOG_OUT_FILE    = 1 << 1,
    GRIM_LOG_OUT_BOTH    = GRIM_LOG_OUT_CONSOLE | GRIM_LOG_OUT_FILE,
} GrimLogOutput;

/* Dados de uma mensagem de log repassados aos sinks registrados. */
typedef struct {
    GrimLogLevel level;
    const char *file;
    int line;
    const char *time_str;
    const char *message;
} GrimLogEvent;

/* Callback customizado chamado a cada mensagem emitida acima de min_level. */
typedef void (*GrimLogSinkFn)(const GrimLogEvent *event, void *user_data);

/* Configuração inicial do sistema de logging. */
typedef struct {
    GrimLogLevel min_level;   /* Mensagens abaixo deste nível são ignoradas. */
    GrimLogOutput output;     /* Destinos ativos (console, arquivo ou ambos). */
    bool use_colors;          /* Ativa códigos ANSI de cor no terminal. */

    const char *log_dir;      /* Diretório do arquivo de log (padrão "."). */
    const char *file_name;    /* Nome do arquivo (padrão "grimoire.log"). */

    bool enable_rotation;     /* Rotaciona arquivos quando max_file_size é atingido. */
    size_t max_file_size;     /* Limite em bytes antes de rotacionar o arquivo atual. */
    uint32_t max_backups;     /* Quantidade de backups numerados (.1, .2, ...) mantidos. */
} GrimLogConfig;

/*
 * Inicializa ou reinicializa o logger global com base em cfg. Quando a saída
 * em arquivo está ativa, garante a criação de log_dir e abre o arquivo em modo
 * append.
 *
 * cfg: ponteiro para a configuração desejada (não pode ser nulo).
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG se cfg for nulo,
 * GRIM_ERR_OUT_OF_MEMORY se o caminho exceder o limite interno ou
 * GRIM_ERR_IO_READ se não for possível criar a pasta ou abrir o arquivo.
 */
[[nodiscard]] GRIM_API GrimError grim_log_init(const GrimLogConfig *cfg);

/* Fecha o arquivo de log aberto, zera o tamanho acumulado e limpa os sinks. */
GRIM_API void grim_log_shutdown(void);

/* Atualiza o nível mínimo de severidade aceito pelo logger em tempo de execução. */
GRIM_API void grim_log_set_level(GrimLogLevel level);

/* Altera os destinos de saída (console, arquivo ou ambos) em tempo de execução. */
GRIM_API void grim_log_set_output(GrimLogOutput output);

/* Liga ou desliga o uso de cores ANSI na saída de console. */
GRIM_API void grim_log_set_colors(bool enabled);

/*
 * Registra um callback adicional para receber eventos de log.
 *
 * fn:        função de callback (não pode ser nula).
 * user_data: ponteiro opaco repassado em todas as chamadas a fn.
 *
 * Retorna GRIM_OK em sucesso, GRIM_ERR_INVALID_ARG se fn for nula ou
 * GRIM_ERR_OUT_OF_MEMORY se o limite interno de sinks for atingido.
 */
[[nodiscard]] GRIM_API GrimError grim_log_add_sink(GrimLogSinkFn fn, void *user_data);

/* Remove todos os sinks registrados. */
GRIM_API void grim_log_clear_sinks(void);

/*
 * Formata e despacha uma mensagem de log se level for maior ou igual ao nível
 * mínimo configurado. Mensagens de WARN ou acima vão para stderr; as demais
 * para stdout. Prefira a macro grim_log.
 *
 * level: severidade da mensagem.
 * file:  arquivo de origem (apenas o nome base é exibido).
 * line:  linha de origem.
 * fmt:   string de formato compatível com printf.
 * ...:   argumentos usados na formatação de fmt.
 */
GRIM_API void grim_log_write(GrimLogLevel level, const char *file, int line, const char *fmt, ...);

/*
 * Serializa uma struct em formato textual usando serialize_fn e envia o
 * resultado para o logger. Prefira a macro grim_log_struct.
 *
 * level:        severidade da mensagem.
 * file:         arquivo de origem.
 * line:         linha de origem.
 * label:        rótulo opcional exibido antes dos campos da struct.
 * data:         ponteiro para a instância a ser serializada.
 * serialize_fn: função de serialização compatível com GrimSerializeFn.
 */
GRIM_API void grim_log_write_struct(
    GrimLogLevel level,
    const char *file,
    int line,
    const char *label,
    const void *data,
    GrimSerializeFn serialize_fn
);

/* Macro principal para registrar mensagens com arquivo e linha automáticos. */
#define grim_log(level, fmt, ...)     grim_log_write((level), __FILE__, __LINE__, (fmt) __VA_OPT__(,) __VA_ARGS__)

/* Macro para logar qualquer struct que implemente uma função GrimSerializeFn. */
#define grim_log_struct(level, label, ptr, ser_fn)     grim_log_write_struct((level), __FILE__, __LINE__, (label), (ptr), (GrimSerializeFn)(ser_fn))
