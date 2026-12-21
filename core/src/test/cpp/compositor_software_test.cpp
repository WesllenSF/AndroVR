#include "nucleo/compositor_software.h"

#include <gtest/gtest.h>

#include "nucleo/padrao_calibracao.h"
#include "referencia.h"

using androvr::comporTela;
using androvr::Cor;
using androvr::gerarPadraoAlinhamento;
using androvr::Imagem;
using androvr::PerfilCalibracao;
using androvr::TelaComposicao;
using androvr::teste::confereReferencia;

namespace {

const Cor kPreto{0, 0, 0, 255};

/** Os dois olhos lado a lado, cada um com o seu padrão de alinhamento (o que a GPU mostra). */
Imagem alinhamentoNosDoisOlhos(int larguraOlho, int altura) {
    const Imagem esq = gerarPadraoAlinhamento(larguraOlho, altura, androvr::Olho::Esquerdo);
    const Imagem dir = gerarPadraoAlinhamento(larguraOlho, altura, androvr::Olho::Direito);
    Imagem olhos(larguraOlho * 2, altura);
    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < larguraOlho; ++x) {
            olhos.definir(x, y, esq.pixel(x, y));
            olhos.definir(larguraOlho + x, y, dir.pixel(x, y));
        }
    }
    return olhos;
}

/** Imagem com uma cor diferente em cada pixel (pega troca de linha, coluna ou olho). */
Imagem degradeNosDoisOlhos(int largura, int altura) {
    Imagem img(largura, altura);
    for (int y = 0; y < altura; ++y) {
        for (int x = 0; x < largura; ++x) {
            img.definir(x, y, Cor{static_cast<uint8_t>(x * 7), static_cast<uint8_t>(y * 5),
                                  static_cast<uint8_t>(x < largura / 2 ? 40 : 200), 255});
        }
    }
    return img;
}

PerfilCalibracao perfil(const char* texto) {
    bool ok = false;
    PerfilCalibracao p = PerfilCalibracao::deTexto(texto, &ok);
    EXPECT_TRUE(ok);
    return p;
}

}  // namespace

// Os mesmos textos estão em ReferenciaPerfilTest.kt (celular).
constexpr const char* kPerfilPadrao = "androvr-perfil 1\n";
constexpr const char* kPerfilAjustado =
    "androvr-perfil 1\n"
    "olho_esquerdo_horizontal_mm=1.5\nolho_esquerdo_vertical_mm=-1\n"
    "olho_direito_horizontal_mm=-2\nolho_direito_vertical_mm=0.5\n"
    "distancia_lentes_mm=63\nk1=0.3\nk2=0.1\n"
    "mascara_ligada=1\nmascara_raio=0.9\nmascara_suavidade=0.05\n";

TEST(CompositorSoftware, SemCurvaturaNemAjusteEhCopiaDireta) {
    // Cada olho ocupa a sua metade da tela pixel a pixel: o centro de cada pixel da tela cai no
    // centro de um pixel da imagem, então a amostragem bilinear devolve a cor exata.
    const Imagem olhos = degradeNosDoisOlhos(64, 36);
    const Imagem tela = comporTela(olhos, PerfilCalibracao{}, TelaComposicao{64, 36, 10.0f}, false);
    const auto r = androvr::comparar(olhos, tela);
    EXPECT_TRUE(r.tamanhosIguais);
    EXPECT_EQ(r.pixelsDiferentes, 0) << "maior diferença " << r.maiorDiferenca;
}

TEST(CompositorSoftware, DeslocamentoMoveSoOOlhoEscolhido) {
    // 10 pixels por mm: 2 mm para a direita = 20 pixels.
    const Imagem olhos = degradeNosDoisOlhos(200, 50);
    const Imagem tela = comporTela(
        olhos, perfil("androvr-perfil 1\nolho_esquerdo_horizontal_mm=2\n"), TelaComposicao{200, 50, 10.0f}, false);
    for (int y = 0; y < 50; y += 7) {
        EXPECT_EQ(tela.pixel(10, y), kPreto) << "faixa descoberta à esquerda, y=" << y;
        EXPECT_EQ(tela.pixel(40, y), olhos.pixel(20, y)) << "y=" << y;
        EXPECT_EQ(tela.pixel(99, y), olhos.pixel(79, y)) << "y=" << y;
        EXPECT_EQ(tela.pixel(150, y), olhos.pixel(150, y)) << "olho direito não mexe, y=" << y;
    }
}

TEST(CompositorSoftware, MascaraApagaOsCantosEMantemOCentro) {
    const Imagem olhos(200, 100, Cor{200, 200, 200, 255});
    const Imagem tela = comporTela(
        olhos, perfil("androvr-perfil 1\nmascara_ligada=1\nmascara_raio=0.7\nmascara_suavidade=0\n"),
        TelaComposicao{200, 100, 10.0f}, false);
    EXPECT_EQ(tela.pixel(50, 50), (Cor{200, 200, 200, 255}));
    EXPECT_EQ(tela.pixel(150, 50), (Cor{200, 200, 200, 255}));
    for (const auto& [x, y] : {std::pair{0, 0}, {99, 99}, {100, 0}, {199, 99}}) {
        EXPECT_EQ(tela.pixel(x, y), kPreto) << x << "," << y;
    }
}

TEST(CompositorSoftware, CurvaturaPuxaABordaParaODentro) {
    // Com a lente, a borda da imagem do olho fica mais perto do centro da lente que sem ela
    // (a imagem é "encolhida" nas bordas): a coluna da tela no meio entre o centro da lente e a
    // borda externa mostra um ponto mais de fora da imagem.
    const Imagem olhos = degradeNosDoisOlhos(1170, 1080);
    const TelaComposicao redmi{2340, 1080, 409.0f / 25.4f};
    const Imagem sem = comporTela(olhos, PerfilCalibracao{}, redmi, false);
    const Imagem com = comporTela(olhos, PerfilCalibracao{}, redmi, true);
    EXPECT_NE(sem.pixel(300, 540), com.pixel(300, 540));
    EXPECT_GT(com.pixel(300, 540).r, 0);  // o meio da lente continua coberto
}

// Imagens de referência (tarefa 1.2.4): o padrão de alinhamento nos dois olhos levada para a tela
// do Redmi Note 8 (2340 × 1080, 409 ppi) com a curvatura da lente ligada. Aprovadas visualmente;
// ver docs/testes-imagem-referencia.md.
TEST(CompositorSoftware, ReferenciaAlinhamentoPerfilPadrao) {
    const TelaComposicao redmi{2340, 1080, 409.0f / 25.4f};
    EXPECT_TRUE(confereReferencia("tela_alinhamento_perfil_padrao_2340x1080",
                                  comporTela(alinhamentoNosDoisOlhos(1170, 1080), perfil(kPerfilPadrao), redmi, true)));
}

TEST(CompositorSoftware, ReferenciaAlinhamentoPerfilAjustado) {
    const TelaComposicao redmi{2340, 1080, 409.0f / 25.4f};
    EXPECT_TRUE(confereReferencia("tela_alinhamento_perfil_ajustado_2340x1080",
                                  comporTela(alinhamentoNosDoisOlhos(1170, 1080), perfil(kPerfilAjustado), redmi, true)));
}
