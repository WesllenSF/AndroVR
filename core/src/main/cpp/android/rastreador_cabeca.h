#pragma once

#include <cstdint>
#include <mutex>

#include "nucleo/pose_cabeca.h"

struct CardboardHeadTracker;

namespace androvr {

/**
 * Rastreamento 3DoF da cabeça com o rastreador do Cardboard SDK (fusão do giroscópio e do
 * acelerômetro, correção do desvio do giroscópio, previsão e modelo de pescoço).
 * Pode ser chamado de qualquer linha de execução. Precisa do Cardboard inicializado
 * (Nucleo.iniciarCardboard); sem ele, fica inativo e a cabeça fica parada.
 */
class RastreadorCabeca {
public:
    ~RastreadorCabeca();

    /** Liga os sensores (cria o rastreador na primeira vez). */
    void retomar();
    /** Desliga os sensores (app em segundo plano). */
    void pausar();
    /** A direção para onde a cabeça olha agora vira a frente. */
    void recentralizar();

    /** Pose prevista para [instanteNs] no relógio CLOCK_BOOTTIME (o dos sensores). */
    struct Pose {
        Vec3 posicao;
        Quaternio orientacao;
        bool ativa = false;  // falso: sem rastreador (cabeça parada na origem)
    };
    Pose pose(int64_t instanteNs);

    /** Agora no relógio CLOCK_BOOTTIME, em nanossegundos. */
    static int64_t agoraNs();

private:
    std::mutex mutex_;
    CardboardHeadTracker* rastreador_ = nullptr;
    bool tentouCriar_ = false;
    bool rodando_ = false;
};

}  // namespace androvr
