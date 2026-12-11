#pragma once

#include <array>

namespace androvr {

struct Vec3 {
    float x = 0, y = 0, z = 0;
};

struct Vec4 {
    float x = 0, y = 0, z = 0, w = 0;
};

/** Matriz 4x4 em ordem de coluna (o formato do OpenGL): m[coluna * 4 + linha]. */
struct Mat4 {
    std::array<float, 16> m{};

    static Mat4 identidade();
    static Mat4 translacao(float x, float y, float z);

    /**
     * Projeção em perspectiva a partir das tangentes dos ângulos do campo de visão (cada uma
     * medida a partir do centro), como o Cardboard usa. Aceita campo de visão assimétrico.
     */
    static Mat4 perspectivaTangentes(float tanEsquerda, float tanDireita, float tanBaixo,
                                     float tanCima, float perto, float longe);

    float operator()(int linha, int coluna) const { return m[coluna * 4 + linha]; }
    float& operator()(int linha, int coluna) { return m[coluna * 4 + linha]; }
    Mat4 operator*(const Mat4& b) const;
    Vec4 operator*(const Vec4& v) const;
    const float* dados() const { return m.data(); }
};

/** Leva um ponto do espaço 3D para coordenadas normalizadas da tela (-1 a 1). */
Vec3 projetar(const Mat4& mvp, const Vec3& ponto);

}  // namespace androvr
