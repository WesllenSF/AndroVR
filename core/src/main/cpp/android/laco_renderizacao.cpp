#include "android/laco_renderizacao.h"

#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <chrono>

#include "nucleo/versao_gl.h"

#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, "AndroVR", __VA_ARGS__)

namespace androvr {

namespace {
int64_t agoraNs() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

LacoRenderizacao& LacoRenderizacao::instancia() {
    static LacoRenderizacao laco;
    return laco;
}

void LacoRenderizacao::superficieCriada(ANativeWindow* janela) {
    std::unique_lock trava(mutex_);
    ANativeWindow_acquire(janela);
    if (janela_ != nullptr) ANativeWindow_release(janela_);
    janela_ = janela;
    ++versaoJanela_;
    if (!linha_.joinable()) {
        sair_ = false;
        linha_ = std::thread(&LacoRenderizacao::executar, this);
    }
    aviso_.notify_all();
}

void LacoRenderizacao::superficieDestruida() {
    std::unique_lock trava(mutex_);
    ANativeWindow* antiga = janela_;
    janela_ = nullptr;
    ++versaoJanela_;
    aviso_.notify_all();
    // Espera a linha de renderização destruir a superfície EGL antes de liberar a janela.
    if (linha_.joinable()) {
        aviso_.wait(trava, [&] { return versaoAplicada_ == versaoJanela_ || sair_; });
    }
    if (antiga != nullptr) ANativeWindow_release(antiga);
}

void LacoRenderizacao::pausar() {
    rastreador_.pausar();  // sensores desligados em segundo plano
    vsync_.pausar();
    std::unique_lock trava(mutex_);
    pausado_ = true;
    aviso_.notify_all();
}

void LacoRenderizacao::retomar() {
    rastreador_.retomar();
    vsync_.retomar();
    std::unique_lock trava(mutex_);
    pausado_ = false;
    aviso_.notify_all();
}

void LacoRenderizacao::recentralizar() {
    rastreador_.recentralizar();
    std::unique_lock trava(mutex_);
    ++info_.recentralizacoes;
}

void LacoRenderizacao::definirRastreamento(bool ligado) {
    std::unique_lock trava(mutex_);
    rastreamentoLigado_ = ligado;
}

void LacoRenderizacao::encerrar() {
    {
        std::unique_lock trava(mutex_);
        sair_ = true;
        aviso_.notify_all();
    }
    if (linha_.joinable()) linha_.join();
    std::unique_lock trava(mutex_);
    if (janela_ != nullptr) ANativeWindow_release(janela_);
    janela_ = nullptr;
    versaoAplicada_ = versaoJanela_;
}

InfoRenderizacao LacoRenderizacao::info() {
    std::unique_lock trava(mutex_);
    InfoRenderizacao copia = info_;
    copia.qps = contador_.qps();
    copia.piorQuadroMs = contador_.piorQuadroMs();
    copia.quadros = contador_.total();
    return copia;
}

void LacoRenderizacao::iniciarMedicao(double hzTela) {
    std::unique_lock trava(mutex_);
    medicao_.iniciar(hzTela);
    latencia_.iniciarSessao();
}

ResumoMedicao LacoRenderizacao::terminarMedicao() {
    std::unique_lock trava(mutex_);
    medicao_.parar();
    latencia_.pararSessao();
    return {medicao_.resumo(), latencia_.resumoSessao(), egl_.temCarimbos()};
}

void LacoRenderizacao::definirModoEstereo(ModoEstereo modo) {
    std::unique_lock trava(mutex_);
    modoPedido_ = modo;
}

void LacoRenderizacao::definirCorrecaoLente(bool ligada, float pixelsPorMm) {
    std::unique_lock trava(mutex_);
    correcaoLentePedida_ = ligada;
    pixelsPorMm_ = pixelsPorMm;
}

void LacoRenderizacao::definirPerfil(const PerfilCalibracao& perfil) {
    std::unique_lock trava(mutex_);
    perfil_ = perfil.limitado();
}

void LacoRenderizacao::definirGrade(bool ligada) {
    std::unique_lock trava(mutex_);
    gradePedida_ = ligada;
}

bool LacoRenderizacao::capturarOlhos(int limiteMs, Imagem* saida, bool tela) {
    std::unique_lock trava(mutex_);
    capturaPedida_ = true;
    capturaDaTela_ = tela;
    capturaPronta_ = false;
    aviso_.notify_all();
    const bool ok = aviso_.wait_for(trava, std::chrono::milliseconds(limiteMs),
                                    [&] { return capturaPronta_; });
    capturaPedida_ = false;
    if (ok) *saida = captura_;
    return ok;
}

void LacoRenderizacao::executar() {
    if (!egl_.iniciar()) {
        std::unique_lock trava(mutex_);
        sair_ = true;
        aviso_.notify_all();
        return;
    }
    bool informacoesLidas = false;
    while (true) {
        int largura = 0, altura = 0;
        bool rastrear = true;
        {
            std::unique_lock trava(mutex_);
            aviso_.wait(trava, [&] {
                return sair_ || versaoJanela_ != versaoAplicada_ ||
                       (janela_ != nullptr && !pausado_ && egl_.temSuperficie());
            });
            if (sair_) break;
            if (versaoJanela_ != versaoAplicada_) {
                egl_.destruirSuperficie();
                if (janela_ != nullptr) egl_.criarSuperficie(janela_);
                latencia_.esquecerPendentes();  // os números dos quadros recomeçam
                latenciaCaptura_.esquecerPendentes();
                fila_.recomecar();
                versaoAplicada_ = versaoJanela_;
                aviso_.notify_all();
                continue;
            }
            largura = egl_.largura();
            altura = egl_.altura();
            estereo_.definirModo(modoPedido_);
            estereo_.definirCorrecaoLente(correcaoLentePedida_, pixelsPorMm_, perfil_);
            estereo_.definirGrade(gradePedida_);
            rastrear = rastreamentoLigado_;
            info_.largura = largura;
            info_.altura = altura;
            if (!informacoesLidas) {
                const char* versao = reinterpret_cast<const char*>(glGetString(GL_VERSION));
                const char* placa = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
                info_.versaoGl = versao ? versao : "";
                info_.placa = placa ? placa : "";
                if (const auto v = lerVersaoGlEs(versao)) {
                    info_.glMaior = v->maior;
                    info_.glMenor = v->menor;
                }
                LOG_I("OpenGL: %s | %s", info_.versaoGl.c_str(), info_.placa.c_str());
                informacoesLidas = true;
            }
        }

        // Espera a próxima atualização da tela para ler a pose e desenhar (BUG-009). Com um
        // quadro sobrando na fila, espera uma a mais: a tela repete um quadro e a sobra sai.
        bool pular = false;
        {
            std::unique_lock trava(mutex_);
            pular = pularVsync_;
            pularVsync_ = false;
        }
        ultimoVsync_ = vsync_.esperarDepoisDe(ultimoVsync_, kEsperaMaximaVsyncMs);
        if (pular) ultimoVsync_ = vsync_.esperarDepoisDe(ultimoVsync_, kEsperaMaximaVsyncMs);
        desenharQuadro(largura, altura, rastrear);
        bool capturar = false, daTela = false;
        {
            std::unique_lock trava(mutex_);
            capturar = capturaPedida_ && !capturaPronta_;
            daTela = capturaDaTela_;
        }
        if (capturar) {
            Imagem imagem(1, 1);
            const bool lida = daTela ? estereo_.capturarTela(&imagem) : estereo_.capturar(&imagem);
            std::unique_lock trava(mutex_);
            if (lida) {
                captura_ = std::move(imagem);
                capturaPronta_ = true;
                aviso_.notify_all();
            }
        }
        uint64_t idQuadro = 0;
        const bool comId = egl_.proximoQuadro(&idQuadro);
        const bool ok = egl_.trocarBuffers();
        // Atualizações que passaram enquanto o quadro era desenhado não contam: o próximo quadro
        // espera uma nova. Assim um quadro atrasado faz pular uma vez e a fila não cresce.
        ultimoVsync_ = vsync_.atual();

        std::unique_lock trava(mutex_);
        if (comId) latencia_.quadroEnviado(idQuadro, poseLidaNs_);
        if (comId && egl_.temCaptura()) latenciaCaptura_.quadroEnviado(idQuadro, poseLidaNs_);
        if (egl_.temCarimbos()) {
            latencia_.consultar([this](uint64_t id) { return egl_.momentoNaTela(id); });
        }
        if (egl_.temCaptura()) {
            const double qps = contador_.qps();
            const int64_t periodo = qps > 20 ? static_cast<int64_t>(1e9 / qps) : 16'666'667;
            latenciaCaptura_.consultar([this](uint64_t id) { return egl_.momentoCaptura(id); },
                               [&](int64_t atraso) {
                                   if (fila_.registrar(atraso, periodo)) {
                                       pularVsync_ = true;
                                       LOG_I("fila: pulo %lld (patamar %.1f ms, atraso %.1f ms)",
                                             static_cast<long long>(fila_.pulos()),
                                             fila_.patamarNs() / 1e6, atraso / 1e6);
                                   }
                               });
            const int64_t c = latenciaCaptura_.medianaRecenteNs();
            info_.capturaRecenteMs = c >= 0 ? static_cast<double>(c) / 1e6 : -1;
        }
        const int64_t recente = latencia_.medianaRecenteNs();
        info_.atrasoMedido = egl_.temCarimbos();
        info_.atrasoRecenteMs = recente >= 0 ? static_cast<double>(recente) / 1e6 : -1;
        const int64_t agora = agoraNs();
        if (ok && info_.primeiroQuadroMs == 0) info_.primeiroQuadroMs = agora / 1'000'000;
        contador_.registrar(agora);
        medicao_.registrar(agora);
        info_.modoAtivo = estereo_.modoAtivo();
        info_.correcaoLenteAtiva = estereo_.correcaoAtiva();
        info_.multiviewDisponivel = estereo_.suporte().disponivel();
        if (!ok) egl_.destruirSuperficie();  // espera uma nova superfície
    }
    estereo_.esquecerRecursos();  // o contexto vai ser destruído junto com eles
    egl_.encerrar();
}

void LacoRenderizacao::desenharQuadro(int largura, int altura, bool rastrear) {
    if (!estereo_.preparar(largura, altura)) {
        // Sem o renderizador estéreo, ao menos limpa a tela (o erro já foi para o log).
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, largura, altura);
        glClearColor(0.3f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }
    // Pose prevista para quando o quadro aparecer: pelo atraso medido, se o aparelho informa,
    // senão o valor fixo. Sem rastreador, a cabeça fica parada.
    int64_t previsao = kPrevisaoNs;
    {
        std::unique_lock trava(mutex_);
        const int64_t medido = latencia_.medianaRecenteNs();
        if (medido > 0) previsao = std::clamp(medido, kPrevisaoMinimaNs, kPrevisaoMaximaNs);
        info_.previsaoMs = static_cast<double>(previsao) / 1e6;
    }
    poseLidaNs_ = agoraNs();
    RastreadorCabeca::Pose pose;
    if (rastrear) pose = rastreador_.pose(RastreadorCabeca::agoraNs() + previsao);
    {
        std::unique_lock trava(mutex_);
        info_.rastreamentoAtivo = pose.ativa;
        info_.orientacao = pose.orientacao;
    }
    estereo_.desenhar(pose.ativa ? visaoDaCabeca(pose.posicao, pose.orientacao)
                                 : Mat4::identidade());
}

}  // namespace androvr
