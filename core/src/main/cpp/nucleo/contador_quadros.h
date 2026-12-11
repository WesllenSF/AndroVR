#pragma once

#include <cstdint>
#include <deque>

namespace androvr {

/**
 * Mede quadros por segundo e o pior intervalo entre quadros na última janela de tempo
 * (1 segundo por padrão). Recebe o horário de cada quadro em nanossegundos, então pode ser
 * testado no PC com horários inventados.
 */
class ContadorQuadros {
public:
    explicit ContadorQuadros(int64_t janelaNs = 1'000'000'000) : janelaNs_(janelaNs) {}

    void registrar(int64_t agoraNs);

    /** Quadros por segundo na janela; 0 com menos de 2 quadros. */
    double qps() const;

    /** Maior intervalo entre dois quadros seguidos na janela, em milissegundos. */
    double piorQuadroMs() const;

    int64_t total() const { return total_; }

private:
    int64_t janelaNs_;
    std::deque<int64_t> tempos_;
    int64_t total_ = 0;
};

}  // namespace androvr
