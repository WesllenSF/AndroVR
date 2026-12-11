#pragma once

#include "nucleo/matematica.h"

namespace androvr {

enum class Olho { Esquerdo = 0, Direito = 1 };

/** Campo de visão de um olho, em graus, medido do centro até cada borda. */
struct CampoDeVisao {
    float esquerda = 40, direita = 40, baixo = 40, cima = 40;
};

struct ConfigEstereo {
    float ipdMetros = 0.064f;  // distância entre os olhos
    float perto = 0.05f;       // planos de corte da projeção, em metros
    float longe = 100.0f;
};

/**
 * Campo de visão simétrico para uma área de [aspecto] = largura / altura, dado o ângulo
 * vertical do centro até a borda de cima (e de baixo).
 */
CampoDeVisao campoPorAspecto(float meioVerticalGraus, float aspecto);

/** Matriz de visão do olho: desloca a cabeça meio IPD para o lado do olho. */
Mat4 visaoOlho(Olho olho, const ConfigEstereo& config, const Mat4& cabecaDoMundo);

Mat4 projecaoOlho(const CampoDeVisao& campo, const ConfigEstereo& config);

}  // namespace androvr
