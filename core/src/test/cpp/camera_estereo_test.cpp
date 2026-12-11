#include "nucleo/camera_estereo.h"

#include <gtest/gtest.h>

using namespace androvr;

namespace {
float xNaTela(Olho olho, Vec3 ponto) {
    ConfigEstereo config;
    const Mat4 mvp = projecaoOlho(campoPorAspecto(40, 1.0f), config) *
                     visaoOlho(olho, config, Mat4::identidade());
    return projetar(mvp, ponto).x;
}
}  // namespace

TEST(CameraEstereo, PontoAFrenteApareceDeslocadoEmCadaOlho) {
    // Visto pelo olho esquerdo, um ponto à frente fica à direita do centro, e vice-versa.
    const float esquerdo = xNaTela(Olho::Esquerdo, {0, 0, -1});
    const float direito = xNaTela(Olho::Direito, {0, 0, -1});
    EXPECT_GT(esquerdo, 0);
    EXPECT_LT(direito, 0);
    EXPECT_NEAR(esquerdo, -direito, 1e-6);
}

TEST(CameraEstereo, PertoTemMaisDeslocamentoQueLonge) {
    auto disparidade = [](float z) {
        return xNaTela(Olho::Esquerdo, {0, 0, z}) - xNaTela(Olho::Direito, {0, 0, z});
    };
    EXPECT_GT(disparidade(-1), disparidade(-3));
    EXPECT_GT(disparidade(-3), disparidade(-8));
    EXPECT_NEAR(disparidade(-1) / disparidade(-8), 8.0f, 1e-3);  // cai com 1/distância
}

TEST(CameraEstereo, IpdZeroDaAMesmaImagemNosDoisOlhos) {
    ConfigEstereo config;
    config.ipdMetros = 0;
    const Mat4 e = visaoOlho(Olho::Esquerdo, config, Mat4::identidade());
    const Mat4 d = visaoOlho(Olho::Direito, config, Mat4::identidade());
    EXPECT_EQ(e.m, d.m);
}

TEST(CameraEstereo, CampoPorAspectoAlargaOHorizontal) {
    const CampoDeVisao c = campoPorAspecto(40, 1200.0f / 1080.0f);
    EXPECT_FLOAT_EQ(c.cima, 40);
    EXPECT_FLOAT_EQ(c.baixo, 40);
    EXPECT_GT(c.esquerda, 40);
    EXPECT_FLOAT_EQ(c.esquerda, c.direita);
}
