#include "nucleo/contador_quadros.h"

#include <gtest/gtest.h>

using androvr::ContadorQuadros;

namespace {
constexpr int64_t kMs = 1'000'000;
}

TEST(ContadorQuadros, SemQuadrosDaZero) {
    ContadorQuadros c;
    EXPECT_EQ(c.qps(), 0.0);
    c.registrar(0);
    EXPECT_EQ(c.qps(), 0.0);
    EXPECT_EQ(c.total(), 1);
}

TEST(ContadorQuadros, SessentaQuadrosPorSegundo) {
    ContadorQuadros c;
    for (int i = 0; i < 120; ++i) c.registrar(i * 1'000'000'000LL / 60);
    EXPECT_NEAR(c.qps(), 60.0, 0.5);
    EXPECT_NEAR(c.piorQuadroMs(), 16.67, 0.1);
    EXPECT_EQ(c.total(), 120);
}

TEST(ContadorQuadros, DetectaQuadroAtrasado) {
    ContadorQuadros c;
    int64_t t = 0;
    for (int i = 0; i < 30; ++i) c.registrar(t += 16 * kMs);
    c.registrar(t += 50 * kMs);  // uma travada
    for (int i = 0; i < 10; ++i) c.registrar(t += 16 * kMs);
    EXPECT_NEAR(c.piorQuadroMs(), 50.0, 0.01);
}

TEST(ContadorQuadros, EsqueceQuadrosForaDaJanela) {
    ContadorQuadros c;
    int64_t t = 0;
    c.registrar(t);
    c.registrar(t += 500 * kMs);  // travada antiga
    for (int i = 0; i < 200; ++i) c.registrar(t += 10 * kMs);  // 2 s depois, 100 qps
    EXPECT_NEAR(c.qps(), 100.0, 1.0);
    EXPECT_NEAR(c.piorQuadroMs(), 10.0, 0.01);
}
