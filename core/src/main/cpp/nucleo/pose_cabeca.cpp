#include "nucleo/pose_cabeca.h"

#include <cmath>

namespace androvr {

namespace {
constexpr float kGraus = 180.0f / 3.14159265358979f;
}

float Quaternio::norma() const { return std::sqrt(x * x + y * y + z * z + w * w); }

Quaternio Quaternio::normalizado() const {
    const float n = norma();
    if (n <= 0.0f) return {};
    return {x / n, y / n, z / n, w / n};
}

Mat4 Quaternio::matriz() const {
    const Quaternio q = normalizado();
    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
    const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    Mat4 r = Mat4::identidade();
    r(0, 0) = 1 - 2 * (yy + zz);
    r(0, 1) = 2 * (xy - wz);
    r(0, 2) = 2 * (xz + wy);
    r(1, 0) = 2 * (xy + wz);
    r(1, 1) = 1 - 2 * (xx + zz);
    r(1, 2) = 2 * (yz - wx);
    r(2, 0) = 2 * (xz - wy);
    r(2, 1) = 2 * (yz + wx);
    r(2, 2) = 1 - 2 * (xx + yy);
    return r;
}

Mat4 visaoDaCabeca(const Vec3& posicao, const Quaternio& orientacao) {
    return Mat4::translacao(posicao.x, posicao.y, posicao.z) * orientacao.matriz();
}

Guinada guinadaDaVisao(const Mat4& visao) {
    // A rotação da visão leva do mundo para a cabeça; a frente da cabeça (-Z) no mundo é a
    // terceira linha dessa rotação com o sinal trocado.
    const float fx = -visao(2, 0), fz = -visao(2, 2);
    const float horizontal = std::sqrt(fx * fx + fz * fz);
    if (horizontal < 0.1f) return {};  // olhando quase reto para cima ou para baixo
    return {std::atan2(-fx, -fz) * kGraus, true};
}

}  // namespace androvr
