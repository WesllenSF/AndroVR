#pragma once

#include <vector>

#include "nucleo/matematica.h"

namespace androvr {

struct Vertice {
    float x, y, z;  // posição em metros
    float r, g, b;  // cor (0 a 1)
};

struct Malha {
    std::vector<Vertice> triangulos;
    std::vector<Vertice> linhas;
};

/**
 * Cena de teste da fase 0, vista de uma cabeça na origem olhando para -Z: chão em grade a
 * 1,6 m abaixo dos olhos e cubos a distâncias conhecidas (usados nos testes de estéreo).
 */
namespace cena_teste {
inline constexpr Vec3 kCuboVermelho{0.0f, 0.0f, -1.0f};  // perto, no centro
inline constexpr float kLadoVermelho = 0.2f;
inline constexpr Vec3 kCuboVerde{-1.0f, 0.0f, -3.0f};
inline constexpr Vec3 kCuboAzul{1.0f, 0.0f, -3.0f};
inline constexpr float kLadoMedio = 0.5f;
inline constexpr Vec3 kCuboAmarelo{0.0f, 1.2f, -8.0f};  // longe, acima do vermelho
inline constexpr float kLadoAmarelo = 0.6f;
inline constexpr float kAlturaChao = -1.6f;
}  // namespace cena_teste

/** Cubo com faces em tons diferentes da mesma cor (para dar noção de volume). */
void adicionarCubo(Malha& malha, Vec3 centro, float lado, Vec3 cor);

Malha criarCenaTeste();

}  // namespace androvr
