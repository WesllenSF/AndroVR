#pragma once

#include <android/native_window.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "android/contexto_egl.h"
#include "nucleo/contador_quadros.h"

namespace androvr {

struct InfoRenderizacao {
    std::string versaoGl;   // texto de glGetString(GL_VERSION)
    std::string placa;      // texto de glGetString(GL_RENDERER)
    int glMaior = 0, glMenor = 0;
    double qps = 0, piorQuadroMs = 0;
    int64_t quadros = 0;
    int largura = 0, altura = 0;
};

/**
 * Laço de renderização numa linha de execução própria, com o contexto EGL. Os métodos públicos
 * são chamados pela linha principal do Android (ciclo de vida da tela e da SurfaceView).
 */
class LacoRenderizacao {
public:
    static LacoRenderizacao& instancia();

    /** Nova superfície para desenhar (guarda uma referência à janela). */
    void superficieCriada(ANativeWindow* janela);
    /** Só volta depois que a linha de renderização largou a superfície. */
    void superficieDestruida();
    void pausar();
    void retomar();
    /** Para a linha de renderização e libera o contexto. */
    void encerrar();

    InfoRenderizacao info();

private:
    void executar();
    void desenharQuadro(int largura, int altura);

    std::mutex mutex_;
    std::condition_variable aviso_;
    std::thread linha_;
    ANativeWindow* janela_ = nullptr;
    uint64_t versaoJanela_ = 0;    // muda a cada superfície criada/destruída
    uint64_t versaoAplicada_ = 0;  // última versão tratada pela linha de renderização
    bool pausado_ = false;
    bool sair_ = false;

    ContextoEgl egl_;              // só usado pela linha de renderização
    ContadorQuadros contador_;     // protegido pelo mutex_
    InfoRenderizacao info_;        // protegido pelo mutex_
};

}  // namespace androvr
