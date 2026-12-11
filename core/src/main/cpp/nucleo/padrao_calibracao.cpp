#include "nucleo/padrao_calibracao.h"

#include <algorithm>

namespace androvr {

Imagem gerarGradeCalibracao(int largura, int altura, const OpcoesGrade& o) {
    Imagem imagem(largura, altura, o.fundo);
    const int cx = largura / 2, cy = altura / 2;
    const int esp = std::max(o.espacamento, 2);

    // Linhas da grade, simétricas em relação ao centro.
    for (int x = cx % esp; x < largura; x += esp) imagem.retangulo(x, 0, 1, altura, o.linha);
    for (int y = cy % esp; y < altura; y += esp) imagem.retangulo(0, y, largura, 1, o.linha);

    // Borda de 1 pixel.
    imagem.retangulo(0, 0, largura, 1, o.borda);
    imagem.retangulo(0, altura - 1, largura, 1, o.borda);
    imagem.retangulo(0, 0, 1, altura, o.borda);
    imagem.retangulo(largura - 1, 0, 1, altura, o.borda);

    // Cruz central.
    const int braco = o.bracoCruz > 0 ? o.bracoCruz : std::min(largura, altura) / 4;
    const int meia = o.espessuraCruz / 2;
    imagem.retangulo(cx - braco, cy - meia, 2 * braco + 1, o.espessuraCruz, o.cruz);
    imagem.retangulo(cx - meia, cy - braco, o.espessuraCruz, 2 * braco + 1, o.cruz);
    return imagem;
}

}  // namespace androvr
