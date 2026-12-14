#pragma once

#include <cstdint>
#include <vector>

namespace androvr {

/** Resultado de uma medição de quadros (tarefa 0.5.1). Tempos em milissegundos. */
struct ResumoQuadros {
    int64_t quadros = 0;     // intervalos medidos
    double segundos = 0;     // duração da medição
    double qpsMedio = 0;
    double medianaMs = 0;    // intervalo típico entre quadros
    double p99Ms = 0;        // 99% dos intervalos ficam abaixo disto
    double piorMs = 0;
    int64_t atrasados = 0;   // intervalos acima de 1,5 período da tela (perdeu a vez na tela)
};

/**
 * Acumula os intervalos entre quadros de uma medição longa (ao contrário do ContadorQuadros, que
 * só guarda o último segundo). Recebe o horário de cada quadro em nanossegundos, então pode ser
 * testada no PC com horários inventados.
 */
class EstatisticaQuadros {
public:
    /** Começa uma medição nova, para uma tela de [hzTela] (define o que é quadro atrasado). */
    void iniciar(double hzTela);
    void registrar(int64_t agoraNs);
    ResumoQuadros resumo() const;
    bool medindo() const { return medindo_; }
    void parar() { medindo_ = false; }

private:
    bool medindo_ = false;
    double periodoNs_ = 1e9 / 60;
    int64_t primeiro_ = -1, ultimo_ = -1;
    std::vector<int64_t> intervalos_;
};

}  // namespace androvr
