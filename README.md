# Grimoire
Engine 2D multiplataforma escrita em **C23 puro**, projetada pela **TeamSorcerers** com foco em simplicidade, previsibilidade de memória e portabilidade entre Linux e Windows.

## Objetivo
O Grimoire nasceu para ser uma base enxuta e modular para jogos 2D, evitando abstrações pesadas e dependências ocultas. Toda a gestão de memória, tratamento de erros, logging e serialização é explícita, testável e sem alocadores dinâmicos escondidos no hot path.

## Stack Principal
- **Linguagem:** C23 puro (`-std=c23`, sem extensões GNU)
- **Compilador:** Clang
- **Build System:** CMake (3.20+) + Ninja
- **Janela, Áudio, Input e Renderização:** [SDL3](https://github.com/libsdl-org/SDL) (`release-3.2.8`)
- **Física 2D:** [Box2D v3](https://github.com/erincatto/box2d) (`v3.1.0`)
- **Testes:** CTest (testes unitários isolados por módulo em `tests/`)
- **CI:** GitHub Actions (build e testes obrigatórios em `ubuntu-latest` e `windows-latest`)

> SDL3 e Box2D são mantidos como dependências `PRIVATE` no CMake para não vazar headers internos para jogos que consomem a engine.

## Arquitetura Atual (Core)
| Módulo | Header | Descrição |
| :--- | :--- | :--- |
| **API** | `include/grim/api.h` | Macros de exportação de símbolos (`GRIM_API`) e interrupção de debug (`GRIM_TRAP`). |
| **Error** | `include/grim/error.h` | Enum tipado `GrimError` e conversão para string legível (`grim_error_str`). |
| **Panic** | `include/grim/panic.h` | `GRIM_PANIC` e `GRIM_ASSERT` com arquivo, linha e trap em debug. |
| **Result / Option** | `include/grim/result.h` | Tipos genéricos estilo `Result<T, GrimError>` e `Option<T>` com `GRIM_TRY` e `GRIM_UNWRAP_*`. |
| **Arena** | `include/grim/arena.h` | Alocador linear O(1) com suporte a alinhamento, `mark`/`rewind` e `GrimMemory` (`persistent`, `scene`, `scratch`). |
| **Serde** | `include/grim/serde.h` | Interfaces genéricas `GrimWriter` / `GrimReader` com backend em buffer binário (`GrimBufStream`). |
| **Log** | `include/grim/log.h` | Logger com níveis, cores ANSI, saída em arquivo com rotação, sinks customizados e dump de structs. |

## Modos de Assets
Configuráveis via `-DGRIM_ASSET_MODE=<MODO>` no CMake:
- `DIR` *(padrão)* — lê assets direto de diretórios no disco (ideal para desenvolvimento).
- `PAK` — leitura a partir de pacotes `.pak` em camadas.
- `EMBED` — embute assets diretamente no binário via `#embed` (C23).

## Como Começar
Consulte o [CONTRIBUTING.md](CONTRIBUTING.md) para os requisitos mínimos, instruções de compilação no Linux e no Windows e como rodar a suíte de testes.