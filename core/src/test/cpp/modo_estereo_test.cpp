#include "nucleo/modo_estereo.h"

#include <gtest/gtest.h>

using namespace androvr;

TEST(Extensoes, ProcuraONomeInteiro) {
    const char* lista = "GL_OES_EGL_image GL_OVR_multiview2 GL_EXT_debug_marker";
    EXPECT_TRUE(temExtensao(lista, "GL_OVR_multiview2"));
    EXPECT_TRUE(temExtensao(lista, "GL_OES_EGL_image"));
    EXPECT_TRUE(temExtensao(lista, "GL_EXT_debug_marker"));
    // "GL_OVR_multiview" é pedaço de "GL_OVR_multiview2", mas não está na lista.
    EXPECT_FALSE(temExtensao(lista, "GL_OVR_multiview"));
    EXPECT_FALSE(temExtensao(lista, "GL_OES_EGL"));
}

TEST(Extensoes, ListaVaziaOuNula) {
    EXPECT_FALSE(temExtensao(nullptr, "GL_OVR_multiview"));
    EXPECT_FALSE(temExtensao("", "GL_OVR_multiview"));
    EXPECT_FALSE(temExtensao("GL_OVR_multiview", ""));
}

TEST(Extensoes, LeSuporteMultiview) {
    const auto s = lerSuporteMultiview("GL_OVR_multiview GL_OVR_multiview2");
    EXPECT_TRUE(s.multiview);
    EXPECT_TRUE(s.multiview2);
    EXPECT_FALSE(s.disponivel());  // maxVisoes ainda não foi lido
}

TEST(ModoEstereo, AutomaticoUsaMultiviewQuandoTem) {
    SuporteMultiview com{.multiview = true, .multiview2 = true, .maxVisoes = 2};
    SuporteMultiview sem{};
    EXPECT_EQ(escolherModo(ModoEstereo::Automatico, com), ModoEstereo::Multiview);
    EXPECT_EQ(escolherModo(ModoEstereo::Automatico, sem), ModoEstereo::Sequencial);
}

TEST(ModoEstereo, MultiviewSemSuporteCaiNoSequencial) {
    SuporteMultiview sem{};
    EXPECT_EQ(escolherModo(ModoEstereo::Multiview, sem), ModoEstereo::Sequencial);
    SuporteMultiview umaVisao{.multiview = true, .multiview2 = false, .maxVisoes = 1};
    EXPECT_EQ(escolherModo(ModoEstereo::Multiview, umaVisao), ModoEstereo::Sequencial);
}

TEST(ModoEstereo, SequencialForcadoSempreVale) {
    SuporteMultiview com{.multiview = true, .multiview2 = true, .maxVisoes = 4};
    EXPECT_EQ(escolherModo(ModoEstereo::Sequencial, com), ModoEstereo::Sequencial);
}
