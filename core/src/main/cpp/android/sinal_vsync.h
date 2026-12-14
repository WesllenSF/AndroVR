#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

struct ALooper;

namespace androvr {

/**
 * Avisa a cada atualização da tela (vsync), pelo Choreographer do Android, numa linha de
 * execução própria (o Choreographer precisa de um ALooper). Usado para desenhar um quadro por
 * atualização, na hora certa, em vez de encher a fila da superfície (BUG-009).
 */
class SinalVsync {
public:
    ~SinalVsync() { encerrar(); }

    /** Começa a receber os avisos (cria a linha na primeira vez). */
    void retomar();
    /** Para de receber os avisos (app em segundo plano); a linha fica dormindo. */
    void pausar();
    void encerrar();

    /** Número da última atualização avisada (0 = nenhuma ainda). */
    uint64_t atual();

    /**
     * Espera uma atualização depois da [ultima] vista, por até [limiteMs]. Devolve o número dela,
     * ou [ultima] se o tempo acabou (sem avisos: quem chama desenha assim mesmo).
     */
    uint64_t esperarDepoisDe(uint64_t ultima, int limiteMs);

private:
    void executar();
    static void aoAtualizar(int64_t, void* dados);
    static void aoAtualizar32(long, void* dados);  // Android 8 e 9
    void pedirProximo();

    std::mutex mutex_;
    std::condition_variable aviso_;
    uint64_t contagem_ = 0;

    std::thread linha_;
    ALooper* looper_ = nullptr;          // da linha do sinal; protegido pelo mutex_
    std::atomic<bool> ativo_{false};
    std::atomic<bool> sair_{false};
    bool pedidoPendente_ = false;        // só usado pela linha do sinal
};

}  // namespace androvr
