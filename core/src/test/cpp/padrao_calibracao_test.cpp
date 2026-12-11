#include "nucleo/padrao_calibracao.h"

#include <gtest/gtest.h>

#include "referencia.h"

using androvr::Cor;
using androvr::gerarGradeCalibracao;
using androvr::teste::confereReferencia;

TEST(GradeCalibracao, CentroEhVerdeEBordaEhBranca) {
    const auto grade = gerarGradeCalibracao(640, 360);
    EXPECT_EQ(grade.pixel(320, 180), (Cor{0, 255, 0, 255}));
    EXPECT_EQ(grade.pixel(0, 0), (Cor{255, 255, 255, 255}));
    EXPECT_EQ(grade.pixel(639, 359), (Cor{255, 255, 255, 255}));
}

TEST(GradeCalibracao, CruzEhSimetrica) {
    const auto grade = gerarGradeCalibracao(641, 361);
    const int braco = 361 / 4;
    for (int d = 0; d <= braco; ++d) {
        EXPECT_EQ(grade.pixel(320 - d, 180), grade.pixel(320 + d, 180)) << "d=" << d;
        EXPECT_EQ(grade.pixel(320, 180 - d), grade.pixel(320, 180 + d)) << "d=" << d;
    }
}

// Imagens de referência: aprovadas visualmente; ver docs/testes-imagem-referencia.md.
TEST(GradeCalibracao, Referencia640x360) {
    EXPECT_TRUE(confereReferencia("grade_calibracao_640x360", gerarGradeCalibracao(640, 360)));
}

TEST(GradeCalibracao, ReferenciaOlhoRedmiNote8) {
    // Redmi Note 8: 2340 x 1080 → 1170 x 1080 por olho.
    EXPECT_TRUE(
        confereReferencia("grade_calibracao_1170x1080", gerarGradeCalibracao(1170, 1080)));
}
