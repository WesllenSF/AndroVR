#pragma once

#include <android/native_window.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "android/contexto_egl.h"
#include "android/rastreador_cabeca.h"
#include "android/renderizador_estereo.h"
#include "android/sinal_vsync.h"
#include "nucleo/contador_quadros.h"
#include "nucleo/estatistica_quadros.h"
#include "nucleo/controle_fila_quadros.h"
#include "nucleo/medidor_latencia.h"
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
    bool rastreamentoAtivo = false;  // a pose do último quadro veio do rastreador
    Quaternio orientacao;            // orientação da cabeça no último quadro
    int64_t recentralizacoes = 0;
    bool atrasoMedido = false;   // o aparelho informa quando o quadro aparece na tela
    double atrasoRecenteMs = -1; // mediana recente do atraso pose → tela (-1: ainda sem)
    double previsaoMs = 0;       // quanto à frente a pose está sendo prevista
    /** Mediana recente do atraso pose → compositor pegar o quadro (a parte do app; -1: sem). */
    double capturaRecenteMs = -1;
    /** Quando o primeiro quadro da cena foi entregue à tela neste processo (CLOCK_MONOTONIC,
     *  ms; o mesmo relógio do SystemClock.uptimeMillis). 0 = ainda nenhum. */
    int64_t primeiroQuadroMs = 0;
    /** A correção da curvatura da lente está sendo aplicada (1.2.2). */
    bool correcaoLenteAtiva = false;
};

/** Medição longa: quadros (0.5.1) e atraso pose → tela (0.5.2). */
struct ResumoMedicao {
    ResumoQuadros quadros;
    ResumoLatencia atraso;
    bool atrasoMedido = false;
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

    /** A direção para onde a cabeça olha agora vira a frente. */
    void recentralizar();

    /**
     * Liga ou desliga o rastreamento da cabeça (padrão: ligado). Desligado, a cabeça fica parada
     * olhando para a frente: usado nos testes que medem a imagem.
     */
    void definirRastreamento(bool ligado);

    /**
     * Começa uma medição longa dos quadros (tarefa 0.5.1) para uma tela de [hzTela]; o resultado
     * sai em terminarMedicao.
     */
    void iniciarMedicao(double hzTela);
    ResumoMedicao terminarMedicao();

    /** Como desenhar os dois olhos (padrão: automático). Vale a partir do próximo quadro. */
    void definirModoEstereo(ModoEstereo modo);

    /** Liga/desliga a correção da lente; [pixelsPorMm]: densidade física da tela. */
    void definirCorrecaoLente(bool ligada, float pixelsPorMm);

    /**
     * Pede a imagem dos dois olhos do próximo quadro (lado a lado, de cima para baixo) e espera
     * até [limiteMs]. Usado nos testes e, no futuro, na captura de tela do VR.
     */
    bool capturarOlhos(int limiteMs, Imagem* saida, bool tela = false);

    /** Perfil de calibração em uso (1.2.3); vale a partir do próximo quadro. */
    void definirPerfil(const PerfilCalibracao& perfil);

    /** Grade de calibração no lugar da cena (1.2.4/1.3.1); vale a partir do próximo quadro. */
    void definirGrade(bool ligada);

private:
    void executar();
    void desenharQuadro(int largura, int altura, bool rastrear);

    std::mutex mutex_;
    std::condition_variable aviso_;
    std::thread linha_;
    ANativeWindow* janela_ = nullptr;
    uint64_t versaoJanela_ = 0;    // muda a cada superfície criada/destruída
    uint64_t versaoAplicada_ = 0;  // última versão tratada pela linha de renderização
    bool pausado_ = false;
    ModoEstereo modoPedido_ = ModoEstereo::Automatico;
    bool correcaoLentePedida_ = false;
    float pixelsPorMm_ = 0;
    PerfilCalibracao perfil_;  // padrão até alguém definir (perfil salvo: 1.4.1)
    bool gradePedida_ = false;
    bool sair_ = false;
    bool rastreamentoLigado_ = true;

    /**
     * Quanto à frente prever a pose da cabeça: o tempo até o quadro aparecer na tela. 50 ms é o
     * valor do exemplo oficial do Cardboard (sem sincronia com a tela); ajustar ao medir o
     * atraso movimento → imagem (tarefa 0.5.2).
     */
    static constexpr int64_t kPrevisaoNs = 50'000'000;
    /**
     * Com o atraso medido (tarefa 0.5.2), a previsão passa a ser a mediana recente dele, dentro
     * destes limites.
     */
    static constexpr int64_t kPrevisaoMinimaNs = 10'000'000;
    static constexpr int64_t kPrevisaoMaximaNs = 100'000'000;
    MedidorLatencia latencia_;     // protegido pelo mutex_; pose → tela
    MedidorLatencia latenciaCaptura_;  // protegido pelo mutex_; pose → compositor pegar (BUG-010)
    int64_t poseLidaNs_ = 0;       // só usado pela linha de renderização
    RastreadorCabeca rastreador_;  // tem a sua própria trava
    /**
     * Um quadro por atualização da tela, começando logo depois dela (BUG-009): sem isso o laço
     * enche a fila da superfície e cada quadro espera 3 a 4 períodos depois de ler a pose.
     */
    SinalVsync vsync_;             // tem a sua própria trava
    uint64_t ultimoVsync_ = 0;     // só usado pela linha de renderização
    /** Esvazia a sobra na fila (BUG-009), olhando o atraso até o compositor pegar (BUG-010). */
    ControleFilaQuadros fila_;     // protegido pelo mutex_
    bool pularVsync_ = false;      // protegido pelo mutex_
    /** Sem aviso do vsync por este tempo, desenha assim mesmo (nunca trava a tela). */
    static constexpr int kEsperaMaximaVsyncMs = 50;

    ContextoEgl egl_;              // só usado pela linha de renderização
    RenderizadorEstereo estereo_;  // só usado pela linha de renderização
    bool capturaPedida_ = false;   // protegido pelo mutex_
    bool capturaDaTela_ = false;   // protegido pelo mutex_
    bool capturaPronta_ = false;   // protegido pelo mutex_
    Imagem captura_{1, 1};         // protegido pelo mutex_
    ContadorQuadros contador_;     // protegido pelo mutex_
    EstatisticaQuadros medicao_;   // protegido pelo mutex_
    InfoRenderizacao info_;        // protegido pelo mutex_
};

}  // namespace androvr
