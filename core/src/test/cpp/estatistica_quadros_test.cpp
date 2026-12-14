#include "nucleo/estatistica_quadros.h"

#include <gtest/gtest.h>

using androvr::EstatisticaQuadros;

namespace {
constexpr int64_t kMs = 1'000'000;
constexpr int64_t kPeriodo60 = 16'666'667;  // 60 Hz
}  // namespace

TEST(EstatisticaQuadros, SemMedicaoNaoRegistra) {
    EstatisticaQuadros e;
    e.registrar(0);
    e.registrar(kPeriodo60);
    EXPECT_EQ(e.resumo().quadros, 0);
}

TEST(EstatisticaQuadros, SessentaEstaveis) {
    EstatisticaQuadros e;
    e.iniciar(60);
    for (int i = 0; i <= 600; ++i) e.registrar(i * kPeriodo60);  // 10 s
    const auto r = e.resumo();
    EXPECT_EQ(r.quadros, 600);
    EXPECT_NEAR(r.segundos, 10.0, 1e-3);
    EXPECT_NEAR(r.qpsMedio, 60.0, 1e-3);
    EXPECT_NEAR(r.medianaMs, 16.667, 1e-3);
    EXPECT_NEAR(r.p99Ms, 16.667, 1e-3);
    EXPECT_NEAR(r.piorMs, 16.667, 1e-3);
    EXPECT_EQ(r.atrasados, 0);
}

TEST(EstatisticaQuadros, QuadroPerdidoContaComoAtrasado) {
    EstatisticaQuadros e;
    e.iniciar(60);
    int64_t t = 0;
    e.registrar(t);
    for (int i = 0; i < 99; ++i) e.registrar(t += kPeriodo60);
    e.registrar(t += 2 * kPeriodo60);  // perdeu uma vez na tela: 33 ms
    const auto r = e.resumo();
    EXPECT_EQ(r.quadros, 100);
    EXPECT_EQ(r.atrasados, 1);
    EXPECT_NEAR(r.piorMs, 33.333, 1e-3);
    EXPECT_NEAR(r.medianaMs, 16.667, 1e-3);
}

TEST(EstatisticaQuadros, VariacaoPequenaNaoEhAtraso) {
    // 20 ms numa tela de 60 Hz é variação do horário, não um quadro perdido (limite: 25 ms).
    EstatisticaQuadros e;
    e.iniciar(60);
    e.registrar(0);
    e.registrar(20 * kMs);
    e.registrar(45 * kMs + 1);  // 25,000001 ms: passou do limite
    EXPECT_EQ(e.resumo().atrasados, 1);
}

TEST(EstatisticaQuadros, Percentil99) {
    EstatisticaQuadros e;
    e.iniciar(60);
    int64_t t = 0;
    e.registrar(t);
    for (int i = 1; i <= 100; ++i) e.registrar(t += i * kMs);  // intervalos 1..100 ms
    const auto r = e.resumo();
    EXPECT_NEAR(r.medianaMs, 50, 1e-9);
    EXPECT_NEAR(r.p99Ms, 99, 1e-9);
    EXPECT_NEAR(r.piorMs, 100, 1e-9);
}

TEST(EstatisticaQuadros, IniciarDeNovoZera) {
    EstatisticaQuadros e;
    e.iniciar(60);
    e.registrar(0);
    e.registrar(kPeriodo60);
    e.iniciar(60);
    e.registrar(10 * kPeriodo60);  // o primeiro quadro da medição nova não gera intervalo
    EXPECT_EQ(e.resumo().quadros, 0);
}

TEST(EstatisticaQuadros, PararCongelaOResumo) {
    EstatisticaQuadros e;
    e.iniciar(60);
    e.registrar(0);
    e.registrar(kPeriodo60);
    e.parar();
    e.registrar(5 * kPeriodo60);
    EXPECT_FALSE(e.medindo());
    EXPECT_EQ(e.resumo().quadros, 1);
}

TEST(EstatisticaQuadros, TelaDe120HzTemLimiteMenor) {
    EstatisticaQuadros e;
    e.iniciar(120);
    e.registrar(0);
    e.registrar(16 * kMs);  // dois períodos de 120 Hz: perdeu a vez
    EXPECT_EQ(e.resumo().atrasados, 1);
}
