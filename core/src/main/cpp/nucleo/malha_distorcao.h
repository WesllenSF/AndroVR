#pragma once

#include <cstdint>
#include <vector>

#include "nucleo/camera_estereo.h"
#include "nucleo/perfil_calibracao.h"

namespace androvr {

/**
 * Curvatura da lente (tarefa 1.2.2), no modelo do Cardboard: um ponto da tela a [r] (em
 * "unidades de tangente": distância ao centro da lente ÷ distância tela–lente) é visto pelo olho
 * na direção r × (1 + k1 r² + k2 r⁴). Positivo em k1/k2 = a lente "estica" as bordas.
 */
float distorcerRaio(float r, float k1, float k2);

/** Inversa de [distorcerRaio]: qual raio na tela é visto na direção [visto]. */
float desdistorcerRaio(float visto, float k1, float k2);

/** Tamanho físico da tela inteira, deitada (paisagem), em mm. */
struct TelaFisica {
    float larguraMm = 0;
    float alturaMm = 0;
};

/**
 * Malha que leva a imagem de um olho (desenhada sem lente) para a tela já "pré-curvada", para
 * que a lente a desfaça. Grade de [resolucao] × [resolucao] vértices.
 * - [posicoes]: x, y na tela inteira, de -1 a 1 (coordenadas do OpenGL, y para cima).
 * - [coordenadas]: u, v na imagem do olho, de 0 a 1 (v para cima).
 * - [indices]: tiras de triângulos (GL_TRIANGLE_STRIP), com triângulos vazios entre as linhas.
 */
struct MalhaDistorcao {
    std::vector<float> posicoes;
    std::vector<float> coordenadas;
    std::vector<uint16_t> indices;
};

/**
 * Onde fica o centro da lente do [olho] na tela, em coordenadas do OpenGL (-1 a 1). As lentes
 * ficam a [PerfilCalibracao::distanciaLentesMm] uma da outra, simétricas em torno do meio da
 * tela, na altura do meio da tela. Não inclui o deslocamento por olho.
 */
void centroDaLente(const PerfilCalibracao& perfil, const TelaFisica& tela, Olho olho, float* x, float* y);

/**
 * Malha que leva a imagem do [olho] para a tela.
 * - [curvatura] ligada (1.2.2): a imagem cobre o [campo] de visão (o mesmo da projeção usada
 *   para desenhá-la), centrada no eixo da lente e pré-curvada para a lente desfazer.
 * - desligada: a imagem ocupa a metade da tela do olho, como a cópia direta.
 * Nos dois casos a imagem é movida pelo deslocamento do olho no perfil (1.2.3).
 */
MalhaDistorcao gerarMalhaDistorcao(const PerfilCalibracao& perfil, const TelaFisica& tela,
                                   const CampoDeVisao& campo, Olho olho, int resolucao = 40,
                                   bool curvatura = true);

}  // namespace androvr
