#include "nucleo/versao_gl.h"

#include <gtest/gtest.h>

using androvr::lerVersaoGlEs;

TEST(VersaoGl, LeVersaoDaAdreno) {
    const auto v = lerVersaoGlEs("OpenGL ES 3.2 V@0502.0 (GIT@xxxx, Date:01/01/22)");
    ASSERT_TRUE(v.has_value());
    EXPECT_EQ(v->maior, 3);
    EXPECT_EQ(v->menor, 2);
    EXPECT_TRUE(v->atende(3, 0));
}

TEST(VersaoGl, LeVersaoDaMali) {
    const auto v = lerVersaoGlEs("OpenGL ES 3.0 v1.r26p0-01rel0");
    ASSERT_TRUE(v.has_value());
    EXPECT_TRUE(v->atende(3, 0));
    EXPECT_FALSE(v->atende(3, 1));
}

TEST(VersaoGl, Es2NaoAtende3) {
    const auto v = lerVersaoGlEs("OpenGL ES 2.0 build 1.9");
    ASSERT_TRUE(v.has_value());
    EXPECT_FALSE(v->atende(3, 0));
}

TEST(VersaoGl, TextoInvalido) {
    EXPECT_FALSE(lerVersaoGlEs(nullptr).has_value());
    EXPECT_FALSE(lerVersaoGlEs("").has_value());
    EXPECT_FALSE(lerVersaoGlEs("OpenGL 4.6 NVIDIA").has_value());
    EXPECT_FALSE(lerVersaoGlEs("OpenGL ES x.y").has_value());
}
