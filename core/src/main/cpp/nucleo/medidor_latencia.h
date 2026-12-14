#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <vector>

namespace androvr {

/** Resumo do atraso medido (tempos em milissegundos). */
struct ResumoLatencia {
    int64_t amostras = 0;
    double mediaMs = 0;
    double medianaMs = 0;
    double p99Ms = 0;
    double piorMs = 0;
};

/**
 * Atraso entre ler a pose da cabeça e o quadro desenhado com ela aparecer na tela (tarefa 0.5.2).
 *
 * Cada quadro enviado à tela entra com o seu número (dado pelo EGL) e o instante em que a pose
 * foi lida; o EGL só sabe quando ele apareceu alguns quadros depois, então os quadros ficam
 * pendentes até [consultar] achar a resposta. Instantes em nanossegundos, no mesmo relógio
 * (CLOCK_MONOTONIC no Android). Puro, testado no PC.
 */
class MedidorLatencia {
public:
    /** Resposta da consulta de quando um quadro apareceu. */
    static constexpr int64_t kPendente = -2;  // ainda não apareceu (ou o EGL ainda não sabe)
    static constexpr int64_t kInvalido = -1;  // nunca vai saber (quadro descartado etc.)

    /** [recentes]: quantas amostras usar na mediana recente (para a previsão da pose). */
    explicit MedidorLatencia(size_t recentes = 120) : maxRecentes_(recentes) {}

    void quadroEnviado(uint64_t id, int64_t poseNs);

    /**
     * Pergunta a [momentoNaTela] (id → instante, kPendente ou kInvalido) pelos quadros
     * pendentes e registra os atrasos já conhecidos; [aoMedir] (opcional) recebe cada atraso novo.
     */
    void consultar(const std::function<int64_t(uint64_t)>& momentoNaTela,
                   const std::function<void(int64_t)>& aoMedir = nullptr);

    /** Esquece os quadros pendentes (superfície nova: os números recomeçam). */
    void esquecerPendentes() { pendentes_.clear(); }

    /** Mediana das últimas amostras, ou -1 com menos de [minimo] amostras. */
    int64_t medianaRecenteNs(size_t minimo = 30) const;

    /** Medição longa: começa do zero e acumula até [pararSessao]. */
    void iniciarSessao();
    void pararSessao() { sessaoAtiva_ = false; }
    ResumoLatencia resumoSessao() const;

    size_t pendentes() const { return pendentes_.size(); }

private:
    struct Pendente {
        uint64_t id;
        int64_t poseNs;
    };
    void registrar(int64_t atrasoNs);

    static constexpr size_t kMaximoPendentes = 16;
    static constexpr size_t kMaximoSessao = 120'000;
    static constexpr int64_t kAtrasoMaximoNs = 500'000'000;  // acima disso é erro de medida

    size_t maxRecentes_;
    std::deque<Pendente> pendentes_;
    std::deque<int64_t> recentes_;
    bool sessaoAtiva_ = false;
    std::vector<int64_t> sessao_;
};

}  // namespace androvr
