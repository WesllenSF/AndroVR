# Testes unitários do núcleo C++ (core/src/main/cpp/nucleo), compilados e rodados no PC.
# Uso: scripts/testes-cpp.sh
cmake_minimum_required(VERSION 3.22.1)
project(androvr_testes_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Núcleo portátil (o CMakeLists principal só compila a parte Android quando ANDROID está ligado).
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../main/cpp nucleo)

include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
# stb (domínio público): ler e gravar PNG das imagens de referência. Sem avisos (código externo).
add_library(stb_png STATIC stb_impl.cpp)
target_include_directories(stb_png SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../third_party/stb)

file(GLOB TESTES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp)
add_executable(testes_nucleo ${TESTES} referencia.cpp)
target_link_libraries(testes_nucleo PRIVATE androvr_nucleo stb_png GTest::gtest_main)
target_compile_options(testes_nucleo PRIVATE -Wall -Wextra)
target_compile_definitions(testes_nucleo PRIVATE
    REFERENCIAS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../referencias"
    FALHAS_DIR="${CMAKE_BINARY_DIR}/referencias-falhas"
)
if(MINGW)
    # Executável autossuficiente: não depende das DLLs do LLVM-MinGW no PATH.
    target_link_options(testes_nucleo PRIVATE -static)
endif()

include(GoogleTest)
# DISCOVERY_MODE PRE_TEST e prazo maior: no Windows o antivírus analisa o executável novo
# na primeira execução e o prazo padrão (5 s) não basta.
gtest_discover_tests(testes_nucleo DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 60)
