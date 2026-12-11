#pragma once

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

}  // namespace androvr
