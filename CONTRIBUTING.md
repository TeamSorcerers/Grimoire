# Contribuindo com o Grimoire
Obrigado por contribuir com o **Grimoire**! Este guia explica como configurar o ambiente, compilar a engine, rodar os testes e enviar Pull Requests.

## Requisitos Mínimos
- **Git**
- **CMake** `>= 3.20`
- **Ninja**
- **Clang** com suporte a **C23**
- **Acesso à internet** na primeira configuração (para o `FetchContent` baixar SDL3 e Box2D)

## Clonando o Repositório
```bash
git clone [https://github.com/TeamSorcerers/Grimoire.git](https://github.com/TeamSorcerers/Grimoire.git)
cd Grimoire
```

## Compilando no Linux (Ubuntu / Linux Mint / Debian)
1. Instale as dependências de build e bibliotecas de desenvolvimento usadas pelo SDL3:
```bash
sudo apt-get update
sudo apt-get install -y \
  clang ninja-build cmake pkg-config \
  libasound2-dev libpulse-dev libpipewire-0.3-dev \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
  libxfixes-dev libxi-dev libxss-dev libdrm-dev libgbm-dev \
  libwayland-dev wayland-protocols libxkbcommon-dev \
  libegl1-mesa-dev libgles2-mesa-dev libudev-dev
```

2. Configure e compile em modo `Debug`:
```bash
cmake -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Compilando no Windows
1. Instale **LLVM (Clang)** e **Ninja** (via Chocolatey ou Winget):
```powershell
choco install llvm ninja cmake -y
```

Certifique-se de que `C:\Program Files\LLVM\bin` está no seu `PATH`.

2. Configure e compile em modo `Debug`:
```powershell
cmake -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Rodando os Testes
Após compilar, execute todos os testes unitários com o CTest:
```bash
ctest --test-dir build --output-on-failure
```

Para rodar apenas um teste específico (por exemplo, `test_arena`):

```bash
ctest --test-dir build -R test_arena --output-on-failure
```

## Padrões de Código e Contribuição
- Todo código deve compilar limpo em **C23 estrito** (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion`).
- Comentários em headers públicos (`include/grim/`) devem usar blocos C tradicionais (`/* ... */`), explicando comportamento, parâmetros e valor de retorno.
- Identificadores, logs e documentação de código devem seguir o padrão existente no módulo.
- Novos módulos devem incluir testes unitários em `tests/test_<modulo>.c` registrados no `CMakeLists.txt`.

## Fluxo de Pull Request
1. Crie uma branch a partir da `main`:
   ```bash
   git checkout -b feat/nome-da-feature
   ```
2. Faça suas alterações e garanta que o build e todos os testes passem localmente.
3. Abra um Pull Request para a `main`.
4. O merge só é liberado quando os checks obrigatórios do GitHub Actions passarem em **Linux (`ubuntu-latest`)** e **Windows (`windows-latest`)**.
