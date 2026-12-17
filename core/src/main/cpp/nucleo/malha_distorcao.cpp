#include "nucleo/malha_distorcao.h"

#include <algorithm>
#include <cmath>

namespace androvr {
namespace {
constexpr float kGrausParaRad = 3.14159265358979f / 180.0f;
}

float distorcerRaio(float r, float k1, float k2) {
    const float r2 = r * r;
    return r * (1.0f + k1 * r2 + k2 * r2 * r2);
}

float desdistorcerRaio(float visto, float k1, float k2) {
    if (visto == 0.0f) return 0.0f;
    // Newton a partir do próprio valor; a função é crescente nos raios usados (até ~1,5).
    float r = visto;
    for (int i = 0; i < 20; ++i) {
        const float r2 = r * r;
        const float f = distorcerRaio(r, k1, k2) - visto;
        const float derivada = 1.0f + 3.0f * k1 * r2 + 5.0f * k2 * r2 * r2;
        if (std::fabs(derivada) < 1e-6f) break;
        const float passo = f / derivada;
        r -= passo;
        if (std::fabs(passo) < 1e-7f) break;
    }
    return r;
}

void centroDaLente(const PerfilCalibracao& perfil, const TelaFisica& tela, Olho olho, float* x, float* y) {
    const float sinal = olho == Olho::Esquerdo ? -1.0f : 1.0f;
    const float xMm = tela.larguraMm / 2 + sinal * perfil.distanciaLentesMm / 2;
    *x = xMm / tela.larguraMm * 2 - 1;
    *y = 0;
}

MalhaDistorcao gerarMalhaDistorcao(const PerfilCalibracao& perfil, const TelaFisica& tela,
                                   const CampoDeVisao& campo, Olho olho, int resolucao,
                                   bool curvatura) {
    resolucao = std::max(resolucao, 2);
    MalhaDistorcao m;
    float centroX = 0, centroY = 0;
    centroDaLente(perfil, tela, olho, &centroX, &centroY);
    const float esquerda = std::tan(campo.esquerda * kGrausParaRad);
    const float direita = std::tan(campo.direita * kGrausParaRad);
    const float baixo = std::tan(campo.baixo * kGrausParaRad);
    const float cima = std::tan(campo.cima * kGrausParaRad);
    // De mm na tela para as coordenadas -1 a 1 do OpenGL.
    const float escalaX = 2.0f / tela.larguraMm;
    const float escalaY = 2.0f / tela.alturaMm;
    const AjusteOlho& ajuste = olho == Olho::Esquerdo ? perfil.olhoEsquerdo : perfil.olhoDireito;
    const float deslocX = ajuste.horizontalMm * escalaX;
    const float deslocY = ajuste.verticalMm * escalaY;
    const float metadeX = olho == Olho::Esquerdo ? -1.0f : 0.0f;  // borda esquerda da metade

    m.posicoes.reserve(static_cast<size_t>(resolucao) * resolucao * 2);
    m.coordenadas.reserve(m.posicoes.capacity());
    for (int linha = 0; linha < resolucao; ++linha) {
        for (int coluna = 0; coluna < resolucao; ++coluna) {
            const float u = static_cast<float>(coluna) / (resolucao - 1);
            const float v = static_cast<float>(linha) / (resolucao - 1);
            m.coordenadas.push_back(u);
            m.coordenadas.push_back(v);
            if (!curvatura) {
                m.posicoes.push_back(metadeX + u + deslocX);
                m.posicoes.push_back(v * 2 - 1 + deslocY);
                continue;
            }
            // Direção vista (tangente) que este ponto da imagem do olho representa.
            const float tx = -esquerda + u * (esquerda + direita);
            const float ty = -baixo + v * (baixo + cima);
            const float raioVisto = std::sqrt(tx * tx + ty * ty);
            // Onde a tela precisa mostrar esse ponto para a lente levá-lo a essa direção.
            const float raioTela = desdistorcerRaio(raioVisto, perfil.k1, perfil.k2);
            const float fator = raioVisto > 0 ? raioTela / raioVisto : 1.0f;
            const float xMm = tx * fator * perfil.distanciaTelaLenteMm;
            const float yMm = ty * fator * perfil.distanciaTelaLenteMm;
            m.posicoes.push_back(centroX + xMm * escalaX + deslocX);
            m.posicoes.push_back(centroY + yMm * escalaY + deslocY);
        }
    }
    // Uma tira por linha da grade, ligadas por triângulos vazios (índice repetido).
    for (int linha = 0; linha < resolucao - 1; ++linha) {
        if (linha > 0) m.indices.push_back(static_cast<uint16_t>(linha * resolucao));
        for (int coluna = 0; coluna < resolucao; ++coluna) {
            m.indices.push_back(static_cast<uint16_t>(linha * resolucao + coluna));
            m.indices.push_back(static_cast<uint16_t>((linha + 1) * resolucao + coluna));
        }
        if (linha < resolucao - 2) m.indices.push_back(static_cast<uint16_t>((linha + 1) * resolucao + resolucao - 1));
    }
    return m;
}

}  // namespace androvr
