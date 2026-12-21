#pragma once

#include "nucleo/camera_estereo.h"
#include "nucleo/imagem.h"

namespace androvr {

/** Aparência da grade de calibração (tarefa 1.3.1). */
struct OpcoesGrade {
    int espacamento = 40;     // distância entre as linhas da grade, em pixels
    int espessuraCruz = 3;    // espessura dos braços da cruz central
    int bracoCruz = 0;        // comprimento de cada braço; 0 = 1/4 do lado menor
    Cor fundo{0, 0, 0, 255};
    Cor linha{90, 90, 90, 255};
    Cor cruz{0, 255, 0, 255};
    Cor borda{255, 255, 255, 255};
};

/**
 * Grade com cruz central para um olho: linhas simétricas a partir do centro, cruz verde no
 * centro e borda branca de 1 pixel (mostra onde a imagem termina). Só usa contas inteiras,
 * então o resultado é idêntico no PC e no celular.
 */
Imagem gerarGradeCalibracao(int largura, int altura, const OpcoesGrade& opcoes = {});

/** Cores do padrão de alinhamento: cada olho tem a sua (decisão do usuário, 2026-12-18). */
inline constexpr Cor kCorOlhoEsquerdo{255, 50, 50, 255};  // vermelho
inline constexpr Cor kCorOlhoDireito{40, 140, 255, 255};  // azul

/**
 * Padrão para alinhar os dois olhos (assistente de calibração, tarefa 1.3), em cima da grade:
 * - igual nos dois olhos: a grade, a borda e um círculo branco no centro (ajudam o cérebro a
 *   juntar as duas imagens numa só);
 * - só neste olho, na cor dele: uma cruz pequena no centro e dois tracinhos de alinhamento fora do
 *   círculo. O olho esquerdo tem o tracinho de cima e o da esquerda; o direito, o de baixo e o
 *   da direita.
 * Alinhado, as duas cruzes viram uma só e os tracinhos de cima/baixo e esquerda/direita formam
 * linhas retas contínuas; desalinhado, o desvio mostra para que lado mover a imagem de cada olho.
 * Só contas inteiras: idêntico no PC e no celular.
 */
Imagem gerarPadraoAlinhamento(int largura, int altura, Olho olho);

/** Medidas do padrão de alinhamento, em pixels (para os testes e o assistente). */
struct MedidasAlinhamento {
    int bracoCruz;        // comprimento de cada braço da cruz
    int raioCirculo;      // raio do círculo central
    int inicioTracinho;   // distância do centro onde o tracinho começa
    int fimTracinho;      // distância do centro onde o tracinho termina
    int espessura;        // espessura da cruz e dos tracinhos
};
MedidasAlinhamento medidasAlinhamento(int largura, int altura);

}  // namespace androvr
