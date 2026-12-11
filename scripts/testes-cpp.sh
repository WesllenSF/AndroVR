#!/usr/bin/env bash
# Compila e roda os testes unitários C++ do núcleo no PC.
# Windows (Git Bash): usa o LLVM-MinGW em %LOCALAPPDATA%\Programs\llvm-mingw e o CMake/Ninja do SDK.
# Linux (GitHub Actions): usa o compilador e o CMake do sistema.
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
saida="$raiz/build/testes-cpp"

if [[ "${OS:-}" == "Windows_NT" ]]; then
    llvm="$LOCALAPPDATA/Programs/llvm-mingw/bin"
    cmake_dir="$(ls -d "$LOCALAPPDATA"/Android/Sdk/cmake/*/bin | sort -V | tail -1)"
    [[ -x "$llvm/clang++.exe" ]] || { echo "LLVM-MinGW não encontrado em $llvm"; exit 1; }
    export PATH="$llvm:$cmake_dir:$PATH"
    export CC=clang CXX=clang++
fi

gerador=()
command -v ninja >/dev/null 2>&1 && gerador=(-G Ninja)
cmake -S "$raiz/core/src/test/cpp" -B "$saida" "${gerador[@]}" -DCMAKE_BUILD_TYPE=Debug >/dev/null
cmake --build "$saida"
ctest --test-dir "$saida" --output-on-failure
