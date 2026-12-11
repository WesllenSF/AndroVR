#include "nucleo/matematica.h"

namespace androvr {

Mat4 Mat4::identidade() {
    Mat4 r;
    r(0, 0) = r(1, 1) = r(2, 2) = r(3, 3) = 1.0f;
    return r;
}

Mat4 Mat4::translacao(float x, float y, float z) {
    Mat4 r = identidade();
    r(0, 3) = x;
    r(1, 3) = y;
    r(2, 3) = z;
    return r;
}

Mat4 Mat4::perspectivaTangentes(float tanEsquerda, float tanDireita, float tanBaixo,
                                float tanCima, float perto, float longe) {
    const float l = -tanEsquerda * perto, r = tanDireita * perto;
    const float b = -tanBaixo * perto, t = tanCima * perto;
    Mat4 p;
    p(0, 0) = 2.0f * perto / (r - l);
    p(1, 1) = 2.0f * perto / (t - b);
    p(0, 2) = (r + l) / (r - l);
    p(1, 2) = (t + b) / (t - b);
    p(2, 2) = -(longe + perto) / (longe - perto);
    p(2, 3) = -2.0f * longe * perto / (longe - perto);
    p(3, 2) = -1.0f;
    return p;
}

Mat4 Mat4::operator*(const Mat4& b) const {
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += (*this)(i, k) * b(k, j);
            r(i, j) = s;
        }
    return r;
}

Vec4 Mat4::operator*(const Vec4& v) const {
    const auto& a = *this;
    return {a(0, 0) * v.x + a(0, 1) * v.y + a(0, 2) * v.z + a(0, 3) * v.w,
            a(1, 0) * v.x + a(1, 1) * v.y + a(1, 2) * v.z + a(1, 3) * v.w,
            a(2, 0) * v.x + a(2, 1) * v.y + a(2, 2) * v.z + a(2, 3) * v.w,
            a(3, 0) * v.x + a(3, 1) * v.y + a(3, 2) * v.z + a(3, 3) * v.w};
}

Vec3 projetar(const Mat4& mvp, const Vec3& p) {
    const Vec4 c = mvp * Vec4{p.x, p.y, p.z, 1.0f};
    return {c.x / c.w, c.y / c.w, c.z / c.w};
}

}  // namespace androvr
