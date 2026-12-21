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

MedidasAlinhamento medidasAlinhamento(int largura, int altura) {
    const int menor = std::max(std::min(largura, altura), 36);
    const int raio = menor / 6;
    const int inicio = raio + menor / 36;
    return {menor / 12, raio, inicio, inicio + menor / 8, 3};
}

Imagem gerarPadraoAlinhamento(int largura, int altura, Olho olho) {
    const MedidasAlinhamento m = medidasAlinhamento(largura, altura);
    const bool esquerdo = olho == Olho::Esquerdo;
    const Cor cor = esquerdo ? kCorOlhoEsquerdo : kCorOlhoDireito;
    OpcoesGrade opcoes;
    opcoes.cruz = cor;
    opcoes.bracoCruz = m.bracoCruz;
    opcoes.espessuraCruz = m.espessura;
    Imagem imagem = gerarGradeCalibracao(largura, altura, opcoes);
    const int cx = largura / 2, cy = altura / 2;

    // Círculo branco central (os dois olhos), com uns 3 pixels de espessura.
    const int r2Min = (m.raioCirculo - 1) * (m.raioCirculo - 1);
    const int r2Max = (m.raioCirculo + 1) * (m.raioCirculo + 1);
    for (int dy = -m.raioCirculo - 1; dy <= m.raioCirculo + 1; ++dy) {
        for (int dx = -m.raioCirculo - 1; dx <= m.raioCirculo + 1; ++dx) {
            const int d2 = dx * dx + dy * dy;
            const int x = cx + dx, y = cy + dy;
            if (d2 >= r2Min && d2 <= r2Max && x >= 0 && y >= 0 && x < largura && y < altura) {
                imagem.definir(x, y, opcoes.borda);
            }
        }
    }

    // Tracinhos de alinhamento, só neste olho (y da Imagem cresce para baixo).
    const int meia = m.espessura / 2;
    const int comprimento = m.fimTracinho - m.inicioTracinho + 1;
    if (esquerdo) {
        imagem.retangulo(cx - meia, cy - m.fimTracinho, m.espessura, comprimento, cor);  // cima
        imagem.retangulo(cx - m.fimTracinho, cy - meia, comprimento, m.espessura, cor);  // esquerda
    } else {
        imagem.retangulo(cx - meia, cy + m.inicioTracinho, m.espessura, comprimento, cor);  // baixo
        imagem.retangulo(cx + m.inicioTracinho, cy - meia, comprimento, m.espessura, cor);  // direita
    }
    return imagem;
}

}  // namespace androvr
