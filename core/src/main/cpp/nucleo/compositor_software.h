#pragma once

#include "nucleo/imagem.h"
#include "nucleo/perfil_calibracao.h"

namespace androvr {

/** Tela de destino da composição. */
struct TelaComposicao {
    int largura = 0;          // pixels, tela deitada (paisagem)
    int altura = 0;
    float pixelsPorMm = 0;    // densidade física da tela
};

/**
 * Faz no processador o mesmo que a GPU faz ao levar a imagem dos olhos para a tela
 * (RenderizadorEstereo::desenharCorrecao, tarefas 1.2.2 e 1.2.3): passa a imagem de cada olho pela
 * mesma MalhaDistorcao, com amostragem bilinear (GL_LINEAR, borda presa), aplica a máscara das
 * bordas e deixa preto o que a malha não cobre. Cada olho fica na sua metade da tela.
 *
 * Serve de referência para os testes de imagem (tarefa 1.2.4): no PC gera a imagem aprovada; no
 * celular é comparado com o que a GPU desenhou de fato (com tolerância, porque cada GPU arredonda
 * de um jeito).
 *
 * - [olhos]: os dois olhos lado a lado (largura = 2 × olho), de cima para baixo, como
 *   RenderizadorEstereo::capturar devolve. O olho tem metade da largura da tela e a altura dela.
 * - [curvatura]: correção da curvatura da lente ligada (senão só deslocamento e máscara).
 * Devolve a tela inteira, de cima para baixo.
 */
Imagem comporTela(const Imagem& olhos, const PerfilCalibracao& perfil, const TelaComposicao& tela,
                  bool curvatura);

}  // namespace androvr
