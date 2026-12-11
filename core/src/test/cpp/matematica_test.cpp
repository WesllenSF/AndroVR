#include "nucleo/matematica.h"

#include <gtest/gtest.h>

using androvr::Mat4;
using androvr::projetar;
using androvr::Vec3;
using androvr::Vec4;

TEST(Mat4, IdentidadeNaoMudaOPonto) {
    const Vec4 v = Mat4::identidade() * Vec4{1, 2, 3, 1};
    EXPECT_FLOAT_EQ(v.x, 1);
    EXPECT_FLOAT_EQ(v.y, 2);
    EXPECT_FLOAT_EQ(v.z, 3);
    EXPECT_FLOAT_EQ(v.w, 1);
}

TEST(Mat4, TranslacaoMoveOPonto) {
    const Vec4 v = Mat4::translacao(1, -2, 3) * Vec4{1, 1, 1, 1};
    EXPECT_FLOAT_EQ(v.x, 2);
    EXPECT_FLOAT_EQ(v.y, -1);
    EXPECT_FLOAT_EQ(v.z, 4);
}

TEST(Mat4, OrdemDeColunaComoOOpenGl) {
    const Mat4 t = Mat4::translacao(5, 6, 7);
    EXPECT_FLOAT_EQ(t.dados()[12], 5);  // a translação fica na quarta coluna
    EXPECT_FLOAT_EQ(t.dados()[13], 6);
    EXPECT_FLOAT_EQ(t.dados()[14], 7);
}

TEST(Mat4, MultiplicacaoCompoeNaOrdemCerta) {
    // (T1 * T2) * p == T1 * (T2 * p)
    const Mat4 a = Mat4::translacao(1, 0, 0), b = Mat4::translacao(0, 2, 0);
    const Vec4 p{0, 0, 0, 1};
    const Vec4 v1 = (a * b) * p, v2 = a * (b * p);
    EXPECT_FLOAT_EQ(v1.x, v2.x);
    EXPECT_FLOAT_EQ(v1.y, v2.y);
}

TEST(Perspectiva, PlanosPertoELongeViramMenosUmEUm) {
    const Mat4 p = Mat4::perspectivaTangentes(1, 1, 1, 1, 0.1f, 100);
    EXPECT_NEAR(projetar(p, {0, 0, -0.1f}).z, -1.0f, 1e-4);
    EXPECT_NEAR(projetar(p, {0, 0, -100}).z, 1.0f, 1e-4);
}

TEST(Perspectiva, BordaDoCampoDeVisaoViraBordaDaTela) {
    // tangente 1 = 45°: em z = -2, x = 2 fica exatamente na borda direita (x = 1).
    const Mat4 p = Mat4::perspectivaTangentes(1, 1, 0.5f, 0.5f, 0.1f, 100);
    EXPECT_NEAR(projetar(p, {2, 0, -2}).x, 1.0f, 1e-5);
    EXPECT_NEAR(projetar(p, {-2, 0, -2}).x, -1.0f, 1e-5);
    EXPECT_NEAR(projetar(p, {0, 1, -2}).y, 1.0f, 1e-5);
}

TEST(Perspectiva, CampoAssimetrico) {
    // Mais campo para a direita: o centro (x = 0) fica à esquerda do meio da tela.
    const Mat4 p = Mat4::perspectivaTangentes(0.5f, 1.5f, 1, 1, 0.1f, 100);
    EXPECT_NEAR(projetar(p, {0, 0, -1}).x, -0.5f, 1e-5);
}
