#include "nucleo/cena_teste.h"

namespace androvr {

void adicionarCubo(Malha& malha, Vec3 c, float lado, Vec3 cor) {
    const float h = lado / 2;
    // Cada face: 4 cantos (em ordem anti-horária vista de fora) e o tom da face.
    struct Face {
        Vec3 v[4];
        float tom;
    };
    const Face faces[6] = {
        {{{-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}}, 1.00f},      // frente (+z)
        {{{h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h}}, 0.50f},  // trás
        {{{-h, h, h}, {h, h, h}, {h, h, -h}, {-h, h, -h}}, 0.85f},      // cima
        {{{-h, -h, -h}, {h, -h, -h}, {h, -h, h}, {-h, -h, h}}, 0.40f},  // baixo
        {{{-h, -h, -h}, {-h, -h, h}, {-h, h, h}, {-h, h, -h}}, 0.70f},  // esquerda
        {{{h, -h, h}, {h, -h, -h}, {h, h, -h}, {h, h, h}}, 0.70f},      // direita
    };
    for (const Face& f : faces) {
        const int ordem[6] = {0, 1, 2, 0, 2, 3};
        for (int i : ordem) {
            malha.triangulos.push_back({c.x + f.v[i].x, c.y + f.v[i].y, c.z + f.v[i].z,
                                        cor.x * f.tom, cor.y * f.tom, cor.z * f.tom});
        }
    }
}

Malha criarCenaTeste() {
    using namespace cena_teste;
    Malha malha;
    // Chão: linhas a cada 1 m, de -10 a 10 m.
    const float y = kAlturaChao;
    const float r = 0.35f, g = 0.35f, b = 0.42f;
    for (int i = -10; i <= 10; ++i) {
        const float p = static_cast<float>(i);
        malha.linhas.push_back({p, y, -10, r, g, b});
        malha.linhas.push_back({p, y, 10, r, g, b});
        malha.linhas.push_back({-10, y, p, r, g, b});
        malha.linhas.push_back({10, y, p, r, g, b});
    }
    adicionarCubo(malha, kCuboVermelho, kLadoVermelho, {1, 0, 0});
    adicionarCubo(malha, kCuboVerde, kLadoMedio, {0, 1, 0});
    adicionarCubo(malha, kCuboAzul, kLadoMedio, {0.2f, 0.4f, 1});
    adicionarCubo(malha, kCuboAmarelo, kLadoAmarelo, {1, 1, 0});
    return malha;
}

}  // namespace androvr
