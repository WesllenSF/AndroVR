#include "nucleo/imagem.h"

#include <gtest/gtest.h>

using androvr::comparar;
using androvr::Cor;
using androvr::Imagem;
using androvr::Tolerancia;

TEST(Imagem, CriaComCorDeFundo) {
    Imagem imagem(3, 2, {10, 20, 30, 255});
    EXPECT_EQ(imagem.dados().size(), 3u * 2u * 4u);
    EXPECT_EQ(imagem.pixel(2, 1), (Cor{10, 20, 30, 255}));
}

TEST(Imagem, TamanhoInvalidoEhRecusado) {
    EXPECT_THROW(Imagem(0, 10), std::invalid_argument);
    EXPECT_THROW(Imagem(10, -1), std::invalid_argument);
}

TEST(Imagem, RetanguloEhCortadoNasBordas) {
    Imagem imagem(4, 4);
    imagem.retangulo(2, 2, 10, 10, {255, 255, 255, 255});
    EXPECT_EQ(imagem.pixel(3, 3), (Cor{255, 255, 255, 255}));
    EXPECT_EQ(imagem.pixel(1, 1), (Cor{0, 0, 0, 255}));
}

TEST(Comparar, ImagensIguais) {
    Imagem a(5, 5, {1, 2, 3, 255});
    const auto r = comparar(a, a);
    EXPECT_TRUE(r.iguais({}));
    EXPECT_EQ(r.pixelsDiferentes, 0);
    EXPECT_EQ(r.maiorDiferenca, 0);
}

TEST(Comparar, DetectaPixelDiferenteEMarcaEmVermelho) {
    Imagem a(5, 5), b(5, 5);
    b.definir(2, 3, {0, 50, 0, 255});
    const auto r = comparar(a, b);
    EXPECT_FALSE(r.iguais({}));
    EXPECT_EQ(r.pixelsDiferentes, 1);
    EXPECT_EQ(r.maiorDiferenca, 50);
    EXPECT_EQ(r.diferencas.pixel(2, 3), (Cor{255, 0, 0, 255}));
}

TEST(Comparar, ToleranciaPorCanal) {
    Imagem a(2, 2), b(2, 2);
    b.definir(0, 0, {3, 0, 0, 255});
    EXPECT_FALSE(comparar(a, b, {.porCanal = 2}).iguais({.porCanal = 2}));
    EXPECT_TRUE(comparar(a, b, {.porCanal = 3}).iguais({.porCanal = 3}));
}

TEST(Comparar, ToleranciaDePixelsDiferentes) {
    Imagem a(2, 2), b(2, 2);
    b.definir(0, 0, {255, 0, 0, 255});
    const Tolerancia t{.porCanal = 0, .pixelsDiferentesPermitidos = 1};
    EXPECT_TRUE(comparar(a, b, t).iguais(t));
}

TEST(Comparar, TamanhosDiferentesNuncaSaoIguais) {
    const auto r = comparar(Imagem(2, 2), Imagem(2, 3));
    EXPECT_FALSE(r.tamanhosIguais);
    EXPECT_FALSE(r.iguais({.porCanal = 255, .pixelsDiferentesPermitidos = 1000}));
}
