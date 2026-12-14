#include "nucleo/medidor_latencia.h"

#include <gtest/gtest.h>

#include <map>
#include <vector>

using androvr::MedidorLatencia;

namespace {
constexpr int64_t kMs = 1'000'000;
}

TEST(MedidorLatencia, AtrasoEhTelaMenosPose) {
    MedidorLatencia m;
    m.iniciarSessao();
    m.quadroEnviado(1, 100 * kMs);
    m.consultar([](uint64_t) { return 135 * kMs; });
    const auto r = m.resumoSessao();
    EXPECT_EQ(r.amostras, 1);
    EXPECT_NEAR(r.medianaMs, 35, 1e-9);
    EXPECT_EQ(m.pendentes(), 0u);
}

TEST(MedidorLatencia, PendenteFicaParaDepois) {
    MedidorLatencia m;
    m.iniciarSessao();
    m.quadroEnviado(1, 0);
    m.consultar([](uint64_t) { return MedidorLatencia::kPendente; });
    EXPECT_EQ(m.pendentes(), 1u);
    EXPECT_EQ(m.resumoSessao().amostras, 0);
    m.consultar([](uint64_t) { return 30 * kMs; });
    EXPECT_EQ(m.pendentes(), 0u);
    EXPECT_EQ(m.resumoSessao().amostras, 1);
}

TEST(MedidorLatencia, InvalidoEhDescartadoSemAmostra) {
    MedidorLatencia m;
    m.iniciarSessao();
    m.quadroEnviado(1, 0);
    m.consultar([](uint64_t) { return MedidorLatencia::kInvalido; });
    EXPECT_EQ(m.pendentes(), 0u);
    EXPECT_EQ(m.resumoSessao().amostras, 0);
}

TEST(MedidorLatencia, ConsultaCadaQuadroPeloSeuNumero) {
    MedidorLatencia m;
    m.iniciarSessao();
    m.quadroEnviado(7, 0);
    m.quadroEnviado(8, 17 * kMs);
    m.quadroEnviado(9, 33 * kMs);
    // Só o 7 e o 8 já apareceram.
    const std::map<uint64_t, int64_t> naTela{{7, 30 * kMs}, {8, 50 * kMs}};
    m.consultar([&](uint64_t id) {
        const auto it = naTela.find(id);
        return it == naTela.end() ? MedidorLatencia::kPendente : it->second;
    });
    EXPECT_EQ(m.pendentes(), 1u);
    const auto r = m.resumoSessao();
    EXPECT_EQ(r.amostras, 2);
    EXPECT_NEAR(r.mediaMs, 31.5, 1e-9);
    EXPECT_NEAR(r.piorMs, 33, 1e-9);
}

TEST(MedidorLatencia, AtrasoAbsurdoEhIgnorado) {
    MedidorLatencia m;
    m.iniciarSessao();
    m.quadroEnviado(1, 100 * kMs);
    m.quadroEnviado(2, 100 * kMs);
    m.consultar([](uint64_t id) { return id == 1 ? 90 * kMs : 2000 * kMs; });  // negativo e 1,9 s
    EXPECT_EQ(m.resumoSessao().amostras, 0);
}

TEST(MedidorLatencia, PendentesTemLimite) {
    MedidorLatencia m;
    for (uint64_t i = 0; i < 100; ++i) m.quadroEnviado(i, 0);
    EXPECT_EQ(m.pendentes(), 16u);
}

TEST(MedidorLatencia, MedianaRecentePrecisaDeAmostrasSuficientes) {
    MedidorLatencia m(120);
    for (uint64_t i = 0; i < 29; ++i) {
        m.quadroEnviado(i, 0);
        m.consultar([](uint64_t) { return 40 * kMs; });
    }
    EXPECT_EQ(m.medianaRecenteNs(30), -1);
    m.quadroEnviado(99, 0);
    m.consultar([](uint64_t) { return 40 * kMs; });
    EXPECT_EQ(m.medianaRecenteNs(30), 40 * kMs);
}

TEST(MedidorLatencia, MedianaRecenteEsqueceAsAntigas) {
    MedidorLatencia m(10);
    for (uint64_t i = 0; i < 10; ++i) {
        m.quadroEnviado(i, 0);
        m.consultar([](uint64_t) { return 80 * kMs; });
    }
    for (uint64_t i = 10; i < 20; ++i) {
        m.quadroEnviado(i, 0);
        m.consultar([](uint64_t) { return 30 * kMs; });
    }
    EXPECT_EQ(m.medianaRecenteNs(1), 30 * kMs);
}

TEST(MedidorLatencia, SessaoSoContaDepoisDeIniciarEAntesDeParar) {
    MedidorLatencia m;
    m.quadroEnviado(1, 0);
    m.consultar([](uint64_t) { return 30 * kMs; });
    EXPECT_EQ(m.resumoSessao().amostras, 0);  // antes da sessão
    m.iniciarSessao();
    m.quadroEnviado(2, 0);
    m.consultar([](uint64_t) { return 30 * kMs; });
    m.pararSessao();
    m.quadroEnviado(3, 0);
    m.consultar([](uint64_t) { return 30 * kMs; });
    EXPECT_EQ(m.resumoSessao().amostras, 1);
    EXPECT_EQ(m.medianaRecenteNs(1), 30 * kMs);  // a mediana recente continua valendo
}

TEST(MedidorLatencia, EsquecerPendentes) {
    MedidorLatencia m;
    m.quadroEnviado(1, 0);
    m.esquecerPendentes();
    EXPECT_EQ(m.pendentes(), 0u);
}

TEST(MedidorLatencia, AvisaCadaAtrasoNovo) {
    MedidorLatencia m;
    m.quadroEnviado(1, 0);
    m.quadroEnviado(2, 0);
    std::vector<int64_t> vistos;
    m.consultar([](uint64_t id) { return id == 1 ? 30 * kMs : MedidorLatencia::kPendente; },
                [&](int64_t a) { vistos.push_back(a); });
    ASSERT_EQ(vistos.size(), 1u);
    EXPECT_EQ(vistos[0], 30 * kMs);
}
