#include "nucleo/pose_cabeca.h"

#include <gtest/gtest.h>

#include <cmath>

using androvr::guinadaDaVisao;
using androvr::Mat4;
using androvr::Quaternio;
using androvr::Vec3;
using androvr::Vec4;
using androvr::visaoDaCabeca;

namespace {
constexpr float kRad = 3.14159265358979f / 180.0f;

/** Giro de [graus] em torno do eixo unitário (ex, ey, ez). */
Quaternio giro(float graus, float ex, float ey, float ez) {
    const float m = graus * kRad / 2;
    return {ex * std::sin(m), ey * std::sin(m), ez * std::sin(m), std::cos(m)};
}

Vec4 aplicar(const Mat4& m, float x, float y, float z) { return m * Vec4{x, y, z, 1}; }
}  // namespace

TEST(Quaternio, IdentidadeDaMatrizIdentidade) {
    const Mat4 m = Quaternio{}.matriz();
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) EXPECT_FLOAT_EQ(m(i, j), i == j ? 1.0f : 0.0f);
}

TEST(Quaternio, GiroDe90GrausEmY) {
    // Girar +90° em torno de +Y leva +X para -Z (regra da mão direita).
    const Vec4 v = aplicar(giro(90, 0, 1, 0).matriz(), 1, 0, 0);
    EXPECT_NEAR(v.x, 0, 1e-5);
    EXPECT_NEAR(v.y, 0, 1e-5);
    EXPECT_NEAR(v.z, -1, 1e-5);
}

TEST(Quaternio, GiroDe90GrausEmX) {
    // Girar +90° em torno de +X leva +Y para +Z.
    const Vec4 v = aplicar(giro(90, 1, 0, 0).matriz(), 0, 1, 0);
    EXPECT_NEAR(v.y, 0, 1e-5);
    EXPECT_NEAR(v.z, 1, 1e-5);
}

TEST(Quaternio, NormalizaAntesDeVirarMatriz) {
    // Um quatérnio com norma 2 tem que dar a mesma rotação que o normalizado.
    const Quaternio q = giro(30, 0, 0, 1);
    const Quaternio dobro{q.x * 2, q.y * 2, q.z * 2, q.w * 2};
    EXPECT_NEAR(dobro.norma(), 2, 1e-5);
    const Mat4 a = q.matriz(), b = dobro.matriz();
    for (int i = 0; i < 16; ++i) EXPECT_NEAR(a.m[i], b.m[i], 1e-5);
}

TEST(Quaternio, NormaZeroViraIdentidade) {
    const Quaternio q = Quaternio{0, 0, 0, 0}.normalizado();
    EXPECT_FLOAT_EQ(q.w, 1);
    EXPECT_FLOAT_EQ(q.x, 0);
}

TEST(PoseCabeca, RotacaoAntesDoPescoco) {
    // visão = translação(pescoço) × rotação: o ponto gira e depois anda.
    const Mat4 v = visaoDaCabeca({0, -0.1f, 0}, giro(90, 0, 1, 0));
    const Vec4 p = aplicar(v, 1, 0, 0);
    EXPECT_NEAR(p.x, 0, 1e-5);
    EXPECT_NEAR(p.y, -0.1f, 1e-5);
    EXPECT_NEAR(p.z, -1, 1e-5);
}

TEST(PoseCabeca, CabecaParadaOlhaParaFrente) {
    const auto g = guinadaDaVisao(visaoDaCabeca({}, {}));
    ASSERT_TRUE(g.valida);
    EXPECT_NEAR(g.graus, 0, 1e-4);
}

TEST(PoseCabeca, CabecaViradaParaAEsquerda) {
    // Virar a cabeça 30° para a esquerda (giro +30° em Y) faz o mundo girar -30° na visão.
    const auto g = guinadaDaVisao(visaoDaCabeca({}, giro(-30, 0, 1, 0)));
    ASSERT_TRUE(g.valida);
    EXPECT_NEAR(g.graus, 30, 1e-3);
}

TEST(PoseCabeca, GuinadaSemSentidoOlhandoParaBaixo) {
    // Cabeça inclinada 90° para baixo: a frente aponta para o chão.
    EXPECT_FALSE(guinadaDaVisao(visaoDaCabeca({}, giro(90, 1, 0, 0))).valida);
}

TEST(PoseCabeca, GuinadaNaoMudaComInclinacaoParaCima) {
    // Olhar 45° para cima continua olhando "para a frente" no plano do chão.
    const auto g = guinadaDaVisao(visaoDaCabeca({}, giro(-45, 1, 0, 0)));
    ASSERT_TRUE(g.valida);
    EXPECT_NEAR(g.graus, 0, 1e-3);
}
