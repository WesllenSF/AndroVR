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

// Padrão de alinhamento dos dois olhos (assistente 1.3; desenho escolhido pelo usuário em
// 2026-12-18): cruz e tracinhos na cor de cada olho, grade e círculo iguais nos dois.
namespace {
using androvr::gerarPadraoAlinhamento;
using androvr::kCorOlhoDireito;
using androvr::kCorOlhoEsquerdo;
using androvr::medidasAlinhamento;
using androvr::Olho;
const Cor kFundo{0, 0, 0, 255};
const Cor kBranco{255, 255, 255, 255};
}  // namespace

TEST(PadraoAlinhamento, CruzNaCorDeCadaOlho) {
    EXPECT_EQ(gerarPadraoAlinhamento(1170, 1080, Olho::Esquerdo).pixel(585, 540), kCorOlhoEsquerdo);
    EXPECT_EQ(gerarPadraoAlinhamento(1170, 1080, Olho::Direito).pixel(585, 540), kCorOlhoDireito);
}

TEST(PadraoAlinhamento, TracinhosEmLadosOpostosEmCadaOlho) {
    const auto esq = gerarPadraoAlinhamento(1170, 1080, Olho::Esquerdo);
    const auto dir = gerarPadraoAlinhamento(1170, 1080, Olho::Direito);
    const auto m = medidasAlinhamento(1170, 1080);
    const int meio = (m.inicioTracinho + m.fimTracinho) / 2;
    const int cx = 585, cy = 540;
    // Esquerdo: cima e esquerda; direito: baixo e direita.
    EXPECT_EQ(esq.pixel(cx, cy - meio), kCorOlhoEsquerdo);
    EXPECT_EQ(esq.pixel(cx - meio, cy), kCorOlhoEsquerdo);
    EXPECT_NE(esq.pixel(cx, cy + meio), kCorOlhoEsquerdo);
    EXPECT_NE(esq.pixel(cx + meio, cy), kCorOlhoEsquerdo);
    EXPECT_EQ(dir.pixel(cx, cy + meio), kCorOlhoDireito);
    EXPECT_EQ(dir.pixel(cx + meio, cy), kCorOlhoDireito);
    EXPECT_NE(dir.pixel(cx, cy - meio), kCorOlhoDireito);
    EXPECT_NE(dir.pixel(cx - meio, cy), kCorOlhoDireito);
}

TEST(PadraoAlinhamento, TracinhosDosDoisOlhosFormamUmaLinhaSoQuandoAlinhados) {
    // Sobrepondo os dois olhos sem deslocamento, a coluna central fica coberta (na cor de um ou
    // de outro olho) do fim do tracinho de cima até o fim do de baixo, fora do círculo.
    const auto esq = gerarPadraoAlinhamento(1170, 1080, Olho::Esquerdo);
    const auto dir = gerarPadraoAlinhamento(1170, 1080, Olho::Direito);
    const auto m = medidasAlinhamento(1170, 1080);
    for (int d = m.inicioTracinho; d <= m.fimTracinho; ++d) {
        EXPECT_EQ(esq.pixel(585, 540 - d), kCorOlhoEsquerdo) << d;
        EXPECT_EQ(dir.pixel(585, 540 + d), kCorOlhoDireito) << d;
        EXPECT_EQ(esq.pixel(585 - d, 540), kCorOlhoEsquerdo) << d;
        EXPECT_EQ(dir.pixel(585 + d, 540), kCorOlhoDireito) << d;
    }
}

TEST(PadraoAlinhamento, CirculoEGradeIguaisNosDoisOlhos) {
    const auto esq = gerarPadraoAlinhamento(1170, 1080, Olho::Esquerdo);
    const auto dir = gerarPadraoAlinhamento(1170, 1080, Olho::Direito);
    const auto m = medidasAlinhamento(1170, 1080);
    EXPECT_EQ(esq.pixel(585 + m.raioCirculo, 540 + 5), kBranco);
    EXPECT_EQ(esq.pixel(585, 540 + m.raioCirculo), kBranco);
    EXPECT_EQ(dir.pixel(585, 540 - m.raioCirculo), kBranco);
    // Longe do centro, os dois olhos são a mesma grade.
    for (int y = 0; y < 1080; y += 13) {
        EXPECT_EQ(esq.pixel(20, y), dir.pixel(20, y)) << y;
        EXPECT_EQ(esq.pixel(1150, y), dir.pixel(1150, y)) << y;
    }
    EXPECT_EQ(esq.pixel(585 + m.raioCirculo / 2, 540 + m.raioCirculo / 2), kFundo);
}

TEST(PadraoAlinhamento, ReferenciaOsDoisOlhosDoRedmiNote8) {
    const auto esq = gerarPadraoAlinhamento(1170, 1080, Olho::Esquerdo);
    const auto dir = gerarPadraoAlinhamento(1170, 1080, Olho::Direito);
    androvr::Imagem lado(2340, 1080);
    for (int y = 0; y < 1080; ++y) {
        for (int x = 0; x < 1170; ++x) {
            lado.definir(x, y, esq.pixel(x, y));
            lado.definir(1170 + x, y, dir.pixel(x, y));
        }
    }
    EXPECT_TRUE(confereReferencia("padrao_alinhamento_2340x1080", lado));
}
