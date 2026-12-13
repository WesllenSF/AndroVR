#pragma once

#include <android/native_window.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "android/contexto_egl.h"
#include "android/renderizador_estereo.h"
#include "nucleo/contador_quadros.h"
#include "nucleo/imagem.h"
#include "nucleo/modo_estereo.h"

namespace androvr {

struct InfoRenderizacao {
    std::string versaoGl;   // texto de glGetString(GL_VERSION)
    std::string placa;      // texto de glGetString(GL_RENDERER)
    int glMaior = 0, glMenor = 0;
    double qps = 0, piorQuadroMs = 0;
    int64_t quadros = 0;
    int largura = 0, altura = 0;
    ModoEstereo modoAtivo = ModoEstereo::Sequencial;
    bool multiviewDisponivel = false;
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

    /** Como desenhar os dois olhos (padrão: automático). Vale a partir do próximo quadro. */
    void definirModoEstereo(ModoEstereo modo);

    /**
     * Pede a imagem dos dois olhos do próximo quadro (lado a lado, de cima para baixo) e espera
     * até [limiteMs]. Usado nos testes e, no futuro, na captura de tela do VR.
     */
    bool capturarOlhos(int limiteMs, Imagem* saida);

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
    ModoEstereo modoPedido_ = ModoEstereo::Automatico;
    bool sair_ = false;

    ContextoEgl egl_;              // só usado pela linha de renderização
    RenderizadorEstereo estereo_;  // só usado pela linha de renderização
    bool capturaPedida_ = false;   // protegido pelo mutex_
    bool capturaPronta_ = false;   // protegido pelo mutex_
    Imagem captura_{1, 1};         // protegido pelo mutex_
    ContadorQuadros contador_;     // protegido pelo mutex_
    InfoRenderizacao info_;        // protegido pelo mutex_
};

}  // namespace androvr
