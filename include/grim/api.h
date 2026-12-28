#pragma once

/*
 * Macros de visibilidade de símbolos da API pública e interrupção para debug.
 * No Windows controla __declspec(dllexport/dllimport) conforme o tipo de build;
 * em plataformas POSIX expõe o símbolo com visibilidade default.
 */
#if defined(_WIN32)
    #if defined(GRIM_BUILD_SHARED)
        #define GRIM_API __declspec(dllexport)
    #elif defined(GRIM_USE_SHARED)
        #define GRIM_API __declspec(dllimport)
    #else
        #define GRIM_API
    #endif
    #define GRIM_TRAP() __debugbreak()
#else
    #define GRIM_API __attribute__((visibility("default")))
    #define GRIM_TRAP() __builtin_trap()
#endif
