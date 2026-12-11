#include "nucleo/imagem.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace androvr {

Imagem::Imagem(int largura, int altura, Cor fundo) : largura_(largura), altura_(altura) {
    if (largura <= 0 || altura <= 0) throw std::invalid_argument("tamanho de imagem inválido");
    dados_.resize(static_cast<size_t>(largura) * altura * 4);
    for (size_t i = 0; i < dados_.size(); i += 4) {
        dados_[i] = fundo.r;
        dados_[i + 1] = fundo.g;
        dados_[i + 2] = fundo.b;
        dados_[i + 3] = fundo.a;
    }
}

Imagem Imagem::deRgba(int largura, int altura, const uint8_t* dados) {
    Imagem imagem(largura, altura);
    std::copy(dados, dados + imagem.dados_.size(), imagem.dados_.begin());
    return imagem;
}

Cor Imagem::pixel(int x, int y) const {
    const size_t i = (static_cast<size_t>(y) * largura_ + x) * 4;
    return {dados_[i], dados_[i + 1], dados_[i + 2], dados_[i + 3]};
}

void Imagem::definir(int x, int y, Cor cor) {
    if (x < 0 || y < 0 || x >= largura_ || y >= altura_) return;
    const size_t i = (static_cast<size_t>(y) * largura_ + x) * 4;
    dados_[i] = cor.r;
    dados_[i + 1] = cor.g;
    dados_[i + 2] = cor.b;
    dados_[i + 3] = cor.a;
}

void Imagem::retangulo(int x, int y, int largura, int altura, Cor cor) {
    const int x0 = std::max(x, 0), y0 = std::max(y, 0);
    const int x1 = std::min(x + largura, largura_), y1 = std::min(y + altura, altura_);
    for (int py = y0; py < y1; ++py)
        for (int px = x0; px < x1; ++px) definir(px, py, cor);
}

ResultadoComparacao comparar(const Imagem& esperada, const Imagem& obtida,
                             const Tolerancia& tolerancia) {
    ResultadoComparacao r;
    r.tamanhosIguais =
        esperada.largura() == obtida.largura() && esperada.altura() == obtida.altura();
    if (!r.tamanhosIguais) return r;

    r.diferencas = Imagem(obtida.largura(), obtida.altura());
    for (int y = 0; y < obtida.altura(); ++y) {
        for (int x = 0; x < obtida.largura(); ++x) {
            const Cor e = esperada.pixel(x, y), o = obtida.pixel(x, y);
            const int d = std::max({std::abs(e.r - o.r), std::abs(e.g - o.g),
                                    std::abs(e.b - o.b), std::abs(e.a - o.a)});
            r.maiorDiferenca = std::max(r.maiorDiferenca, d);
            if (d > tolerancia.porCanal) {
                ++r.pixelsDiferentes;
                r.diferencas.definir(x, y, {255, 0, 0, 255});
            } else {
                const auto cinza = static_cast<uint8_t>((o.r + o.g + o.b) / 3 / 4);
                r.diferencas.definir(x, y, {cinza, cinza, cinza, 255});
            }
        }
    }
    return r;
}

}  // namespace androvr
