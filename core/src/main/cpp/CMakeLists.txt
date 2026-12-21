cmake_minimum_required(VERSION 3.22.1)
project(androvr_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Núcleo portátil: C++ puro, sem cabeçalhos do Android, para rodar testes também no PC.
add_library(androvr_nucleo STATIC
    nucleo/versao.cpp
    nucleo/imagem.cpp
    nucleo/padrao_calibracao.cpp
    nucleo/perfil_calibracao.cpp
    nucleo/malha_distorcao.cpp
    nucleo/compositor_software.cpp
    nucleo/contador_quadros.cpp
    nucleo/versao_gl.cpp
    nucleo/matematica.cpp
    nucleo/camera_estereo.cpp
    nucleo/cena_teste.cpp
    nucleo/modo_estereo.cpp
    nucleo/pose_cabeca.cpp
    nucleo/estatistica_quadros.cpp
    nucleo/medidor_latencia.cpp
    nucleo/controle_fila_quadros.cpp
)
target_include_directories(androvr_nucleo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(androvr_nucleo PRIVATE -Wall -Wextra)

if(ANDROID)
    # --- Cardboard SDK v1.36.0 (third_party/cardboard), sem Unity e sem Vulkan ---
    set(CARDBOARD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../third_party/cardboard/sdk)
    file(GLOB CARDBOARD_SRCS
        ${CARDBOARD_DIR}/*.cc
        ${CARDBOARD_DIR}/qrcode/cardboard_v1/*.cc
        ${CARDBOARD_DIR}/qrcode/android/*.cc
        ${CARDBOARD_DIR}/sensors/*.cc
        ${CARDBOARD_DIR}/sensors/android/*.cc
        ${CARDBOARD_DIR}/jni_utils/android/*.cc
        ${CARDBOARD_DIR}/util/*.cc
        ${CARDBOARD_DIR}/screen_params/android/*.cc
        ${CARDBOARD_DIR}/device_params/android/*.cc
        ${CARDBOARD_DIR}/rendering/opengl_*.cc
    )
    add_library(cardboard_sdk STATIC ${CARDBOARD_SRCS})
    set_target_properties(cardboard_sdk PROPERTIES CXX_STANDARD 17)
    target_include_directories(cardboard_sdk
        PUBLIC ${CARDBOARD_DIR}/include
        PRIVATE ${CARDBOARD_DIR}
    )
    target_link_libraries(cardboard_sdk PUBLIC android GLESv2 GLESv3 log)

    # Biblioteca carregada pelo app (ponte JNI e partes dependentes do Android).
    add_library(androvr SHARED
        android/ponte.cpp
        android/ponte_renderizador.cpp
        android/contexto_egl.cpp
        android/laco_renderizacao.cpp
        android/renderizador_estereo.cpp
        android/rastreador_cabeca.cpp
        android/sinal_vsync.cpp
    )
    target_link_libraries(androvr PRIVATE androvr_nucleo cardboard_sdk android EGL GLESv3 log)
    target_compile_options(androvr PRIVATE -Wall -Wextra)
endif()
