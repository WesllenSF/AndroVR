#include "nucleo/perfil_calibracao.h"

#include <gtest/gtest.h>

#include <limits>

using androvr::LimitesPerfil;
using androvr::PerfilCalibracao;

namespace {
/** Perfil com todos os valores diferentes do padrão (e dentro dos limites). */
PerfilCalibracao perfilAjustado() {
    PerfilCalibracao p;
    p.nome = "VRBOX (teste)";
    p.olhoEsquerdo = {1.25f, -0.5f};
    p.olhoDireito = {-2.0f, 0.75f};
    p.ipdMm = 61.5f;
    p.distanciaLentesMm = 62.0f;
    p.distanciaTelaLenteMm = 39.0f;
    p.k1 = 0.22f;
    p.k2 = 0.09f;
    p.campoVisaoGraus = 45.0f;
    p.mascaraRaio = 0.9f;
    p.mascaraSuavidade = 0.1f;
    p.cameraHorizontalMm = 30.0f;
    p.cameraVerticalMm = -12.5f;
    return p;
}
}  // namespace

TEST(PerfilCalibracao, PadraoEhOCardboardV1) {
    const PerfilCalibracao p;
    EXPECT_FLOAT_EQ(p.k1, 0.441f);
    EXPECT_FLOAT_EQ(p.k2, 0.156f);
    EXPECT_FLOAT_EQ(p.campoVisaoGraus, 40.0f);
    EXPECT_FLOAT_EQ(p.distanciaLentesMm, 60.0f);
    EXPECT_FLOAT_EQ(p.distanciaTelaLenteMm, 42.0f);
    EXPECT_FLOAT_EQ(p.olhoEsquerdo.horizontalMm, 0.0f);
    EXPECT_FLOAT_EQ(p.olhoDireito.verticalMm, 0.0f);
    EXPECT_EQ(p, p.limitado());  // o padrão está dentro dos limites
}

TEST(PerfilCalibracao, TextoIdaEVolta) {
    const PerfilCalibracao p = perfilAjustado();
    bool ok = false;
    const PerfilCalibracao lido = PerfilCalibracao::deTexto(p.paraTexto(), &ok);
    EXPECT_TRUE(ok);
    EXPECT_EQ(p, lido);
}

TEST(PerfilCalibracao, TextoTemCabecalhoEPontoDecimal) {
    const std::string t = perfilAjustado().paraTexto();
    EXPECT_EQ(0u, t.rfind("androvr-perfil 1\n", 0));
    EXPECT_NE(std::string::npos, t.find("\nipd_mm=61.5\n"));
    EXPECT_NE(std::string::npos, t.find("\nolho_esquerdo_horizontal_mm=1.25\n"));
    EXPECT_NE(std::string::npos, t.find("\nnome=VRBOX (teste)\n"));
    EXPECT_EQ(std::string::npos, t.find(','));  // nunca vírgula decimal
}

TEST(PerfilCalibracao, TextoSemCabecalhoDevolveOPadrao) {
    bool ok = true;
    EXPECT_EQ(PerfilCalibracao{}, PerfilCalibracao::deTexto("ipd_mm=70\n", &ok));
    EXPECT_FALSE(ok);
    EXPECT_EQ(PerfilCalibracao{}, PerfilCalibracao::deTexto("", &ok));
    EXPECT_FALSE(ok);
}

TEST(PerfilCalibracao, ChavesDesconhecidasEValoresIlegiveisSaoIgnorados) {
    bool ok = false;
    const PerfilCalibracao p = PerfilCalibracao::deTexto(
        "androvr-perfil 2\r\n"
        "chave_do_futuro=1\r\n"
        "ipd_mm=abc\r\n"
        "k1=0,3\r\n"          // vírgula: ilegível
        "k2=0.2 x\r\n"
        "linha sem igual\r\n"
        "campo_visao_graus= 45 \r\n"
        "distancia_lentes_mm=64\r\n",
        &ok);
    EXPECT_TRUE(ok);
    EXPECT_FLOAT_EQ(p.ipdMm, 63.0f);
    EXPECT_FLOAT_EQ(p.k1, 0.441f);
    EXPECT_FLOAT_EQ(p.k2, 0.156f);
    EXPECT_FLOAT_EQ(p.campoVisaoGraus, 45.0f);
    EXPECT_FLOAT_EQ(p.distanciaLentesMm, 64.0f);
}

TEST(PerfilCalibracao, ValoresForaDosLimitesSaoPresos) {
    PerfilCalibracao p;
    p.olhoEsquerdo.horizontalMm = 50;
    p.olhoDireito.verticalMm = -50;
    p.ipdMm = 10;
    p.distanciaLentesMm = 500;
    p.k1 = 9;
    p.k2 = -9;
    p.campoVisaoGraus = 170;
    p.mascaraRaio = 0;
    p.mascaraSuavidade = -1;
    p.cameraHorizontalMm = 1000;
    const PerfilCalibracao l = p.limitado();
    EXPECT_FLOAT_EQ(l.olhoEsquerdo.horizontalMm, LimitesPerfil::kDeslocamentoMm);
    EXPECT_FLOAT_EQ(l.olhoDireito.verticalMm, -LimitesPerfil::kDeslocamentoMm);
    EXPECT_FLOAT_EQ(l.ipdMm, LimitesPerfil::kIpdMinMm);
    EXPECT_FLOAT_EQ(l.distanciaLentesMm, LimitesPerfil::kLentesMaxMm);
    EXPECT_FLOAT_EQ(l.k1, LimitesPerfil::kKMax);
    EXPECT_FLOAT_EQ(l.k2, LimitesPerfil::kKMin);
    EXPECT_FLOAT_EQ(l.campoVisaoGraus, LimitesPerfil::kCampoMaxGraus);
    EXPECT_FLOAT_EQ(l.mascaraRaio, LimitesPerfil::kMascaraRaioMin);
    EXPECT_FLOAT_EQ(l.mascaraSuavidade, 0.0f);
    EXPECT_FLOAT_EQ(l.cameraHorizontalMm, LimitesPerfil::kCameraMm);
    // E o texto também passa pelos limites.
    EXPECT_EQ(l, PerfilCalibracao::deTexto(p.paraTexto()));
}

TEST(PerfilCalibracao, ValorNaoNumericoVoltaAoPadrao) {
    PerfilCalibracao p;
    p.k1 = std::numeric_limits<float>::quiet_NaN();
    p.ipdMm = std::numeric_limits<float>::infinity();
    const PerfilCalibracao l = p.limitado();
    EXPECT_FLOAT_EQ(l.k1, 0.441f);
    EXPECT_FLOAT_EQ(l.ipdMm, 63.0f);
}

TEST(PerfilCalibracao, NomeSoComCaracteresAceitos) {
    PerfilCalibracao p;
    p.nome = "  VR\nBOX=2\t;ação  ";
    EXPECT_EQ("VRBOX2ação", p.limitado().nome);
    p.nome = std::string(100, 'a');
    EXPECT_EQ(LimitesPerfil::kNomeMax, p.limitado().nome.size());
    // Corte no meio de uma letra acentuada (2 bytes): a letra sai inteira.
    p.nome = std::string(LimitesPerfil::kNomeMax - 1, 'a') + "ã";
    EXPECT_EQ(std::string(LimitesPerfil::kNomeMax - 1, 'a'), p.limitado().nome);
    p.nome = std::string(LimitesPerfil::kNomeMax - 2, 'a') + "ã";
    EXPECT_EQ(p.nome, p.limitado().nome);
    p.nome = " \n ";
    EXPECT_EQ(PerfilCalibracao{}.nome, p.limitado().nome);
    // Um nome com quebra de linha não consegue injetar outra chave no texto.
    p.nome = "x\nipd_mm=70";
    EXPECT_FLOAT_EQ(63.0f, PerfilCalibracao::deTexto(p.paraTexto()).ipdMm);
}
