#pragma once

#include "nucleo/matematica.h"

namespace androvr {

/** Quatérnio de rotação (x, y, z, w), na ordem que o Cardboard SDK usa. */
struct Quaternio {
    float x = 0, y = 0, z = 0, w = 1;

    float norma() const;
    /** Mesmo quatérnio com norma 1 (identidade se a norma for zero). */
    Quaternio normalizado() const;
    /** Matriz de rotação equivalente (aplica a rotação do quatérnio). */
    Mat4 matriz() const;
};

/**
 * Pose da cabeça como o rastreador do Cardboard entrega: [orientacao] leva do mundo para a
 * cabeça e [posicao] é o deslocamento do modelo de pescoço. Devolve a matriz de visão da
 * cabeça (mundo → cabeça), a mesma usada pelo exemplo oficial do Cardboard:
 * translação(posicao) × rotação(orientacao).
 */
Mat4 visaoDaCabeca(const Vec3& posicao, const Quaternio& orientacao);

/**
 * Para onde a cabeça olha no plano do chão, em graus: 0 = frente (-Z), positivo = virada para
 * a esquerda (giro em torno de +Y). [visao] é a matriz mundo → cabeça. Sem sentido quando se
 * olha reto para cima ou para baixo: aí [valida] fica falso.
 */
struct Guinada {
    float graus = 0;
    bool valida = false;
};
Guinada guinadaDaVisao(const Mat4& visao);

}  // namespace androvr
