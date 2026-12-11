#include "nucleo/versao.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <string>

TEST(Versao, NucleoInformaVersaoNoFormatoXYZ) {
    const std::string versao = androvr::versaoNucleo();
    int x = -1, y = -1, z = -1;
    ASSERT_EQ(std::sscanf(versao.c_str(), "%d.%d.%d", &x, &y, &z), 3) << versao;
    EXPECT_GE(x, 0);
    EXPECT_GE(y, 0);
    EXPECT_GE(z, 0);
}
