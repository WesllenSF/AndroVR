#include "nucleo/compositor_software.h"

#include <algorithm>
#include <cmath>

#include "nucleo/camera_estereo.h"
#include "nucleo/malha_distorcao.h"

namespace androvr {

namespace {

constexpr float kRad = 3.14159265358979f / 180.0f;

struct Vertice {
    float x, y;  // pixels da tela, origem embaixo à esquerda (como o OpenGL)
    float u, v;  // coordenada na imagem do olho (0 a 1, v para cima)
};

/** Amostragem bilinear com a borda presa (GL_LINEAR + GL_CLAMP_TO_EDGE); v para cima. */
void amostrar(const Imagem& img, float u, float v, float rgb[3]) {
    const int w = img.largura(), h = img.altura();
    const float s = u * static_cast<float>(w) - 0.5f;
    const float t = v * static_cast<float>(h) - 0.5f;
    const float fs = std::floor(s), ft = std::floor(t);
    const float a = s - fs, b = t - ft;
    const int x0 = std::clamp(static_cast<int>(fs), 0, w - 1);
    const int x1 = std::clamp(static_cast<int>(fs) + 1, 0, w - 1);
    // Linha j do OpenGL (de baixo para cima) = linha h-1-j da Imagem (de cima para baixo).
    const int y0 = h - 1 - std::clamp(static_cast<int>(ft), 0, h - 1);
    const int y1 = h - 1 - std::clamp(static_cast<int>(ft) + 1, 0, h - 1);
    const Cor c00 = img.pixel(x0, y0), c10 = img.pixel(x1, y0);
    const Cor c01 = img.pixel(x0, y1), c11 = img.pixel(x1, y1);
    const auto mistura = [&](uint8_t p00, uint8_t p10, uint8_t p01, uint8_t p11) {
        const float baixo = p00 + (p10 - p00) * a;
        const float cima = p01 + (p11 - p01) * a;
        return baixo + (cima - baixo) * b;
    };
    rgb[0] = mistura(c00.r, c10.r, c01.r, c11.r);
    rgb[1] = mistura(c00.g, c10.g, c01.g, c11.g);
    rgb[2] = mistura(c00.b, c10.b, c01.b, c11.b);
}

uint8_t paraByte(float valor) {
    return static_cast<uint8_t>(std::clamp(std::lround(valor), 0L, 255L));
}

}  // namespace

Imagem comporTela(const Imagem& olhos, const PerfilCalibracao& perfil, const TelaComposicao& tela,
                  bool curvatura) {
    Imagem saida(tela.largura, tela.altura, Cor{0, 0, 0, 255});
    if (tela.largura < 2 || tela.altura < 1 || tela.pixelsPorMm <= 0) return saida;

    const int larguraOlho = tela.largura / 2;
    const float aspecto = static_cast<float>(larguraOlho) / static_cast<float>(tela.altura);
    const CampoDeVisao campo = campoPorAspecto(perfil.campoVisaoGraus, aspecto);
    const TelaFisica fisica{tela.largura / tela.pixelsPorMm, tela.altura / tela.pixelsPorMm};
    // Máscara (mesma conta do shader): tangente da borda da imagem e do campo de visão.
    const float tanImagemX = std::tan(campo.direita * kRad);
    const float tanImagemY = std::tan(campo.cima * kRad);
    const float tanCampo = std::tan(perfil.campoVisaoGraus * kRad);

    for (int olho = 0; olho < 2; ++olho) {
        const MalhaDistorcao m =
            gerarMalhaDistorcao(perfil, fisica, campo, static_cast<Olho>(olho), 40, curvatura);
        std::vector<Vertice> v(m.posicoes.size() / 2);
        for (size_t i = 0; i < v.size(); ++i) {
            v[i] = {(m.posicoes[2 * i] + 1.0f) * 0.5f * static_cast<float>(tela.largura),
                    (m.posicoes[2 * i + 1] + 1.0f) * 0.5f * static_cast<float>(tela.altura),
                    m.coordenadas[2 * i], m.coordenadas[2 * i + 1]};
        }
        // Tesoura: cada olho só desenha na sua metade da tela (como no RenderizadorEstereo).
        const int xMin = olho * tela.largura / 2, xMax = (olho + 1) * tela.largura / 2;

        // Tiras de triângulos (GL_TRIANGLE_STRIP); os triângulos vazios entre as linhas são pulados.
        for (size_t i = 0; i + 2 < m.indices.size(); ++i) {
            const uint16_t ia = m.indices[i], ib = m.indices[i + 1], ic = m.indices[i + 2];
            if (ia == ib || ib == ic || ia == ic) continue;
            const Vertice &a = v[ia], &b = v[ib], &c = v[ic];
            const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (std::fabs(area) < 1e-9f) continue;
            const int px0 = std::max(xMin, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
            const int px1 = std::min(xMax - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
            const int py0 = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
            const int py1 =
                std::min(tela.altura - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
            for (int py = py0; py <= py1; ++py) {
                const float y = static_cast<float>(py) + 0.5f;
                for (int px = px0; px <= px1; ++px) {
                    const float x = static_cast<float>(px) + 0.5f;
                    // Coordenadas baricêntricas do centro do pixel.
                    const float wa = ((b.x - x) * (c.y - y) - (b.y - y) * (c.x - x)) / area;
                    const float wb = ((c.x - x) * (a.y - y) - (c.y - y) * (a.x - x)) / area;
                    const float wc = 1.0f - wa - wb;
                    constexpr float kFolga = -1e-5f;  // pixel exatamente na aresta: entra
                    if (wa < kFolga || wb < kFolga || wc < kFolga) continue;
                    const float u = wa * a.u + wb * b.u + wc * c.u;
                    const float vv = wa * a.v + wb * b.v + wc * c.v;
                    // Os dois olhos lado a lado numa imagem só, como no modo sequencial.
                    float rgb[3];
                    amostrar(olhos, u * 0.5f + 0.5f * static_cast<float>(olho), vv, rgb);
                    const float dx = (u * 2.0f - 1.0f) * tanImagemX;
                    const float dy = (vv * 2.0f - 1.0f) * tanImagemY;
                    const float vis = visibilidadeMascara(perfil, std::sqrt(dx * dx + dy * dy) / tanCampo);
                    saida.definir(px, tela.altura - 1 - py,
                                  Cor{paraByte(rgb[0] * vis), paraByte(rgb[1] * vis),
                                      paraByte(rgb[2] * vis), 255});
                }
            }
        }
    }
    return saida;
}

}  // namespace androvr
