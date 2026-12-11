#pragma once

#include <cstdint>
#include <vector>

namespace androvr {

/** Cor RGBA de 8 bits por canal. */
struct Cor {
    uint8_t r = 0, g = 0, b = 0, a = 255;
    bool operator==(const Cor&) const = default;
};

/** Imagem RGBA na memória (linhas de cima para baixo, 4 bytes por pixel). */
class Imagem {
public:
    Imagem(int largura, int altura, Cor fundo = {});

    /** Cria a partir de bytes RGBA (largura * altura * 4). */
    static Imagem deRgba(int largura, int altura, const uint8_t* dados);

    int largura() const { return largura_; }
    int altura() const { return altura_; }
    const std::vector<uint8_t>& dados() const { return dados_; }

    Cor pixel(int x, int y) const;
    void definir(int x, int y, Cor cor);

    /** Pinta um retângulo; o que passar das bordas é cortado. */
    void retangulo(int x, int y, int largura, int altura, Cor cor);

private:
    int largura_;
    int altura_;
    std::vector<uint8_t> dados_;
};

/** Quanto duas imagens podem diferir e ainda serem consideradas iguais. */
struct Tolerancia {
    int porCanal = 0;                    // diferença máxima aceita em cada canal (0–255)
    int pixelsDiferentesPermitidos = 0;  // pixels acima da tolerância que ainda são aceitos
};

struct ResultadoComparacao {
    bool tamanhosIguais = false;
    int pixelsDiferentes = 0;  // pixels com algum canal acima da tolerância
    int maiorDiferenca = 0;    // maior diferença encontrada num canal
    Imagem diferencas{1, 1};   // imagem obtida esmaecida, com os pixels diferentes em vermelho
    bool iguais(const Tolerancia& t) const {
        return tamanhosIguais && pixelsDiferentes <= t.pixelsDiferentesPermitidos;
    }
};

ResultadoComparacao comparar(const Imagem& esperada, const Imagem& obtida,
                             const Tolerancia& tolerancia = {});

}  // namespace androvr
