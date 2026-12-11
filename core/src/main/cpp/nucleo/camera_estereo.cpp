#include "nucleo/camera_estereo.h"

#include <cmath>

namespace androvr {

namespace {
constexpr float kRadianos = 3.14159265358979f / 180.0f;
}

CampoDeVisao campoPorAspecto(float meioVerticalGraus, float aspecto) {
    const float tanV = std::tan(meioVerticalGraus * kRadianos);
    const float meioHorizontal = std::atan(tanV * aspecto) / kRadianos;
    return {meioHorizontal, meioHorizontal, meioVerticalGraus, meioVerticalGraus};
}

Mat4 visaoOlho(Olho olho, const ConfigEstereo& config, const Mat4& cabecaDoMundo) {
    // O olho esquerdo fica em -IPD/2; para a câmera estar lá, o mundo anda +IPD/2.
    const float meio = config.ipdMetros / 2.0f;
    const float deslocamento = olho == Olho::Esquerdo ? meio : -meio;
    return Mat4::translacao(deslocamento, 0, 0) * cabecaDoMundo;
}

Mat4 projecaoOlho(const CampoDeVisao& c, const ConfigEstereo& config) {
    return Mat4::perspectivaTangentes(std::tan(c.esquerda * kRadianos),
                                      std::tan(c.direita * kRadianos),
                                      std::tan(c.baixo * kRadianos), std::tan(c.cima * kRadianos),
                                      config.perto, config.longe);
}

}  // namespace androvr
