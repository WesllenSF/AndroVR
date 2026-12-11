#include "nucleo/cena_teste.h"

#include <gtest/gtest.h>

using namespace androvr;

TEST(CenaTeste, TriangulosELinhasCompletos) {
    const Malha m = criarCenaTeste();
    EXPECT_EQ(m.triangulos.size() % 3, 0u);
    EXPECT_EQ(m.linhas.size() % 2, 0u);
    EXPECT_EQ(m.triangulos.size(), 4u * 36u);  // 4 cubos x 12 triângulos
    EXPECT_EQ(m.linhas.size(), 21u * 4u);
}

TEST(CenaTeste, CuboTemOLadoPedido) {
    Malha m;
    adicionarCubo(m, {1, 2, 3}, 0.5f, {1, 1, 1});
    float minX = 1e9f, maxX = -1e9f, minZ = 1e9f, maxZ = -1e9f;
    for (const auto& v : m.triangulos) {
        minX = std::min(minX, v.x);
        maxX = std::max(maxX, v.x);
        minZ = std::min(minZ, v.z);
        maxZ = std::max(maxZ, v.z);
    }
    EXPECT_FLOAT_EQ(minX, 0.75f);
    EXPECT_FLOAT_EQ(maxX, 1.25f);
    EXPECT_FLOAT_EQ(minZ, 2.75f);
    EXPECT_FLOAT_EQ(maxZ, 3.25f);
}

TEST(CenaTeste, FrenteDoCuboEhAFaceMaisClara) {
    Malha m;
    adicionarCubo(m, {0, 0, 0}, 1, {1, 0, 0});
    float frente = 0, outras = 0;
    for (const auto& v : m.triangulos) {
        if (v.z == 0.5f && (&v - m.triangulos.data()) < 6) frente = v.r;
        else outras = std::max(outras, v.r);
    }
    EXPECT_FLOAT_EQ(frente, 1.0f);
    EXPECT_LT(outras, 1.0f);
}

TEST(CenaTeste, AmareloLongeNaoFicaAtrasDoVermelho) {
    // O teste de estéreo no celular procura os dois cubos: o amarelo tem que ficar acima.
    using namespace cena_teste;
    const float topoVermelho = (kCuboVermelho.y + kLadoVermelho / 2) / -kCuboVermelho.z;
    const float baseAmarelo = (kCuboAmarelo.y - kLadoAmarelo / 2) / -kCuboAmarelo.z;
    EXPECT_GT(baseAmarelo, topoVermelho);
}
