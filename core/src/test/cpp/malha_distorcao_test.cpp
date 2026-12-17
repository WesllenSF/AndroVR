#include "nucleo/malha_distorcao.h"

#include <gtest/gtest.h>

#include <cmath>

using namespace androvr;

namespace {
const TelaFisica kTela{150.0f, 68.0f};  // tamanho parecido com o do S20, deitado

/** Posição na tela (x, y) do vértice da linha/coluna. */
std::pair<float, float> vertice(const MalhaDistorcao& m, int resolucao, int linha, int coluna) {
    const size_t i = static_cast<size_t>(linha * resolucao + coluna) * 2;
    return {m.posicoes[i], m.posicoes[i + 1]};
}
}  // namespace

TEST(Distorcao, SemCurvaturaNaoMudaORaio) {
    for (float r : {0.0f, 0.3f, 1.0f}) EXPECT_FLOAT_EQ(r, distorcerRaio(r, 0, 0));
    EXPECT_FLOAT_EQ(0.0f, distorcerRaio(0, 0.441f, 0.156f));
}

TEST(Distorcao, InversaDesfazADistorcao) {
    for (float r = 0.0f; r <= 1.5f; r += 0.05f) {
        EXPECT_NEAR(r, desdistorcerRaio(distorcerRaio(r, 0.441f, 0.156f), 0.441f, 0.156f), 1e-5f) << r;
        EXPECT_NEAR(r, desdistorcerRaio(distorcerRaio(r, -0.2f, 0.05f), -0.2f, 0.05f), 1e-5f) << r;
    }
}

TEST(Distorcao, LentePositivaPuxaABordaParaOCentroNaTela) {
    // Com k1/k2 positivos, a direção vista é maior que a posição na tela: a tela mostra o
    // ponto mais perto do centro (imagem "em barril", que a lente desfaz).
    EXPECT_LT(desdistorcerRaio(0.8f, 0.441f, 0.156f), 0.8f);
}

TEST(MalhaDistorcao, CentroDaLenteSimetricoEntreOsOlhos) {
    PerfilCalibracao p;
    float xe = 0, ye = 0, xd = 0, yd = 0;
    centroDaLente(p, kTela, Olho::Esquerdo, &xe, &ye);
    centroDaLente(p, kTela, Olho::Direito, &xd, &yd);
    EXPECT_NEAR(-30.0f / 75.0f, xe, 1e-6f);  // 30 mm à esquerda do meio de 150 mm
    EXPECT_NEAR(-xe, xd, 1e-6f);
    EXPECT_FLOAT_EQ(0.0f, ye);
}

TEST(MalhaDistorcao, TamanhoEIndicesValidos) {
    const int n = 10;
    const MalhaDistorcao m = gerarMalhaDistorcao(PerfilCalibracao{}, kTela, CampoDeVisao{}, Olho::Esquerdo, n);
    EXPECT_EQ(static_cast<size_t>(n * n * 2), m.posicoes.size());
    EXPECT_EQ(m.posicoes.size(), m.coordenadas.size());
    // (n-1) tiras de 2n índices + 2 índices de ligação entre tiras.
    EXPECT_EQ(static_cast<size_t>((n - 1) * 2 * n + 2 * (n - 2)), m.indices.size());
    for (uint16_t i : m.indices) EXPECT_LT(i, n * n);
    EXPECT_FLOAT_EQ(0.0f, m.coordenadas[0]);
    EXPECT_FLOAT_EQ(1.0f, m.coordenadas.back());
}

TEST(MalhaDistorcao, CentroDaImagemCaiNoCentroDaLente) {
    const int n = 11;  // vértice central exato
    PerfilCalibracao p;
    const MalhaDistorcao m = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Direito, n);
    float cx = 0, cy = 0;
    centroDaLente(p, kTela, Olho::Direito, &cx, &cy);
    const auto [x, y] = vertice(m, n, 5, 5);
    EXPECT_NEAR(cx, x, 1e-6f);
    EXPECT_NEAR(cy, y, 1e-6f);
}

TEST(MalhaDistorcao, SemCurvaturaEhUmaGradeRetaComOTamanhoDaLente) {
    const int n = 3;
    PerfilCalibracao p;
    p.k1 = p.k2 = 0;
    CampoDeVisao campo;  // 40° nos 4 lados
    const MalhaDistorcao m = gerarMalhaDistorcao(p, kTela, campo, Olho::Esquerdo, n);
    float cx = 0, cy = 0;
    centroDaLente(p, kTela, Olho::Esquerdo, &cx, &cy);
    // Canto de cima à direita: tan(40°) × 42 mm de cada lado do centro da lente.
    const float meioMm = std::tan(40.0f * 3.14159265f / 180) * p.distanciaTelaLenteMm;
    const auto [x, y] = vertice(m, n, 2, 2);
    EXPECT_NEAR(cx + meioMm * 2 / kTela.larguraMm, x, 1e-5f);
    EXPECT_NEAR(cy + meioMm * 2 / kTela.alturaMm, y, 1e-5f);
    // Meio da borda de cima: mesmo x do centro (linha reta, sem curva).
    EXPECT_NEAR(cx, vertice(m, n, 2, 1).first, 1e-6f);
}

TEST(MalhaDistorcao, CurvaturaAproximaOsCantosDoCentro) {
    const int n = 5;
    PerfilCalibracao reto;
    reto.k1 = reto.k2 = 0;
    const PerfilCalibracao lente;  // Cardboard V1
    const auto semLente = gerarMalhaDistorcao(reto, kTela, CampoDeVisao{}, Olho::Esquerdo, n);
    const auto comLente = gerarMalhaDistorcao(lente, kTela, CampoDeVisao{}, Olho::Esquerdo, n);
    float cx = 0, cy = 0;
    centroDaLente(lente, kTela, Olho::Esquerdo, &cx, &cy);
    const auto [x0, y0] = vertice(semLente, n, 4, 4);
    const auto [x1, y1] = vertice(comLente, n, 4, 4);
    EXPECT_LT(std::fabs(x1 - cx), std::fabs(x0 - cx));
    EXPECT_LT(std::fabs(y1 - cy), std::fabs(y0 - cy));
    // E a curva é maior no canto que no meio da borda (efeito barril).
    const float razaoCanto = (x1 - cx) / (x0 - cx);
    const float razaoBorda = (vertice(comLente, n, 2, 4).first - cx) / (vertice(semLente, n, 2, 4).first - cx);
    EXPECT_LT(razaoCanto, razaoBorda);
}

TEST(MalhaDistorcao, OlhosEspelhados) {
    const int n = 6;
    const PerfilCalibracao p;
    const auto e = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Esquerdo, n);
    const auto d = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Direito, n);
    for (int l = 0; l < n; ++l)
        for (int c = 0; c < n; ++c) {
            EXPECT_NEAR(-vertice(e, n, l, c).first, vertice(d, n, l, n - 1 - c).first, 1e-5f);
            EXPECT_NEAR(vertice(e, n, l, c).second, vertice(d, n, l, n - 1 - c).second, 1e-5f);
        }
}

TEST(MalhaDistorcao, DeslocamentoDoOlhoMoveAImagemToda) {
    const int n = 4;
    PerfilCalibracao p;
    PerfilCalibracao movido = p;
    movido.olhoEsquerdo = {3.0f, -1.5f};  // mm
    for (bool curvatura : {true, false}) {
        const auto a = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Esquerdo, n, curvatura);
        const auto b = gerarMalhaDistorcao(movido, kTela, CampoDeVisao{}, Olho::Esquerdo, n, curvatura);
        const auto d = gerarMalhaDistorcao(movido, kTela, CampoDeVisao{}, Olho::Direito, n, curvatura);
        const auto dSem = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Direito, n, curvatura);
        for (size_t i = 0; i < a.posicoes.size(); i += 2) {
            EXPECT_NEAR(a.posicoes[i] + 3.0f * 2 / kTela.larguraMm, b.posicoes[i], 1e-5f);
            EXPECT_NEAR(a.posicoes[i + 1] - 1.5f * 2 / kTela.alturaMm, b.posicoes[i + 1], 1e-5f);
            EXPECT_FLOAT_EQ(dSem.posicoes[i], d.posicoes[i]);  // o outro olho não mexe
        }
    }
}

TEST(MalhaDistorcao, SemCurvaturaOcupaAMetadeDaTela) {
    const int n = 2;
    const PerfilCalibracao p;
    const auto e = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Esquerdo, n, false);
    const auto d = gerarMalhaDistorcao(p, kTela, CampoDeVisao{}, Olho::Direito, n, false);
    EXPECT_EQ(std::make_pair(-1.0f, -1.0f), vertice(e, n, 0, 0));
    EXPECT_EQ(std::make_pair(0.0f, 1.0f), vertice(e, n, 1, 1));
    EXPECT_EQ(std::make_pair(0.0f, -1.0f), vertice(d, n, 0, 0));
    EXPECT_EQ(std::make_pair(1.0f, 1.0f), vertice(d, n, 1, 1));
}
