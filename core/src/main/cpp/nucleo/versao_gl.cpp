#include "nucleo/versao_gl.h"

#include <cstdio>
#include <cstring>

namespace androvr {

std::optional<VersaoGl> lerVersaoGlEs(const char* texto) {
    if (texto == nullptr) return std::nullopt;
    constexpr const char* kPrefixo = "OpenGL ES ";
    const char* inicio = std::strstr(texto, kPrefixo);
    if (inicio == nullptr) return std::nullopt;
    VersaoGl v;
    if (std::sscanf(inicio + std::strlen(kPrefixo), "%d.%d", &v.maior, &v.menor) != 2) {
        return std::nullopt;
    }
    return v;
}

}  // namespace androvr
