#pragma once

#include <optional>

namespace androvr {

struct VersaoGl {
    int maior = 0;
    int menor = 0;
    bool atende(int m, int n) const { return maior > m || (maior == m && menor >= n); }
};

/**
 * Lê a versão do texto de glGetString(GL_VERSION), que no OpenGL ES tem o formato
 * "OpenGL ES <maior>.<menor> <texto do fabricante>". Vazio se o formato não bater.
 */
std::optional<VersaoGl> lerVersaoGlEs(const char* texto);

}  // namespace androvr
