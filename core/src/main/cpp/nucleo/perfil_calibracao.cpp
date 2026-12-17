#include "nucleo/perfil_calibracao.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace androvr {
namespace {

constexpr const char* kCabecalho = "androvr-perfil";
constexpr int kVersaoFormato = 1;

float prender(float v, float minimo, float maximo, float padrao) {
    if (!std::isfinite(v)) return padrao;
    return std::clamp(v, minimo, maximo);
}

/** Byte aceito no nome: letras, números, "-_.()", espaço e letras acentuadas (UTF-8). */
bool caractereAceito(char c) {
    return static_cast<unsigned char>(c) >= 0x80 || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == ' ' || c == '-' || c == '_' || c == '.' || c == '(' || c == ')';
}

/** Lê um número com ponto decimal, sem depender do idioma; false se não for só um número. */
bool lerNumero(const std::string& texto, float* valor) {
    std::istringstream entrada(texto);
    entrada.imbue(std::locale::classic());
    double v = 0;
    entrada >> v;
    if (entrada.fail()) return false;
    entrada >> std::ws;
    if (!entrada.eof()) return false;
    *valor = static_cast<float>(v);
    return true;
}

/** Ponteiro para cada campo numérico, pela chave do texto (uma lista só para ler e escrever). */
struct Campo {
    const char* chave;
    float PerfilCalibracao::*membro;
};
struct CampoOlho {
    const char* chave;
    AjusteOlho PerfilCalibracao::*olho;
    float AjusteOlho::*membro;
};

constexpr CampoOlho kCamposOlho[] = {
    {"olho_esquerdo_horizontal_mm", &PerfilCalibracao::olhoEsquerdo, &AjusteOlho::horizontalMm},
    {"olho_esquerdo_vertical_mm", &PerfilCalibracao::olhoEsquerdo, &AjusteOlho::verticalMm},
    {"olho_direito_horizontal_mm", &PerfilCalibracao::olhoDireito, &AjusteOlho::horizontalMm},
    {"olho_direito_vertical_mm", &PerfilCalibracao::olhoDireito, &AjusteOlho::verticalMm},
};
constexpr Campo kCampos[] = {
    {"ipd_mm", &PerfilCalibracao::ipdMm},
    {"distancia_lentes_mm", &PerfilCalibracao::distanciaLentesMm},
    {"distancia_tela_lente_mm", &PerfilCalibracao::distanciaTelaLenteMm},
    {"k1", &PerfilCalibracao::k1},
    {"k2", &PerfilCalibracao::k2},
    {"campo_visao_graus", &PerfilCalibracao::campoVisaoGraus},
    {"mascara_raio", &PerfilCalibracao::mascaraRaio},
    {"mascara_suavidade", &PerfilCalibracao::mascaraSuavidade},
    {"camera_horizontal_mm", &PerfilCalibracao::cameraHorizontalMm},
    {"camera_vertical_mm", &PerfilCalibracao::cameraVerticalMm},
};

}  // namespace

bool perfilMexeNaTela(const PerfilCalibracao& p) {
    return p.mascaraLigada || !(p.olhoEsquerdo == AjusteOlho{}) || !(p.olhoDireito == AjusteOlho{});
}

float visibilidadeMascara(const PerfilCalibracao& p, float r) {
    if (!p.mascaraLigada) return 1.0f;
    // Igual ao 1 - smoothstep(raio - suavidade, raio, r) do shader.
    const float suavidade = std::max(p.mascaraSuavidade, 1e-4f);
    const float inicio = p.mascaraRaio - suavidade;
    const float t = std::clamp((r - inicio) / suavidade, 0.0f, 1.0f);
    return 1.0f - t * t * (3.0f - 2.0f * t);
}

PerfilCalibracao PerfilCalibracao::limitado() const {
    using L = LimitesPerfil;
    const PerfilCalibracao p0;
    PerfilCalibracao p = *this;
    for (AjusteOlho* o : {&p.olhoEsquerdo, &p.olhoDireito}) {
        o->horizontalMm = prender(o->horizontalMm, -L::kDeslocamentoMm, L::kDeslocamentoMm, 0);
        o->verticalMm = prender(o->verticalMm, -L::kDeslocamentoMm, L::kDeslocamentoMm, 0);
    }
    p.ipdMm = prender(p.ipdMm, L::kIpdMinMm, L::kIpdMaxMm, p0.ipdMm);
    p.distanciaLentesMm = prender(p.distanciaLentesMm, L::kLentesMinMm, L::kLentesMaxMm, p0.distanciaLentesMm);
    p.distanciaTelaLenteMm =
        prender(p.distanciaTelaLenteMm, L::kTelaLenteMinMm, L::kTelaLenteMaxMm, p0.distanciaTelaLenteMm);
    p.k1 = prender(p.k1, L::kKMin, L::kKMax, p0.k1);
    p.k2 = prender(p.k2, L::kKMin, L::kKMax, p0.k2);
    p.campoVisaoGraus = prender(p.campoVisaoGraus, L::kCampoMinGraus, L::kCampoMaxGraus, p0.campoVisaoGraus);
    p.mascaraRaio = prender(p.mascaraRaio, L::kMascaraRaioMin, L::kMascaraRaioMax, p0.mascaraRaio);
    p.mascaraSuavidade = prender(p.mascaraSuavidade, 0, L::kMascaraSuavidadeMax, p0.mascaraSuavidade);
    p.cameraHorizontalMm = prender(p.cameraHorizontalMm, -L::kCameraMm, L::kCameraMm, 0);
    p.cameraVerticalMm = prender(p.cameraVerticalMm, -L::kCameraMm, L::kCameraMm, 0);

    std::string nome;
    for (char c : p.nome)
        if (caractereAceito(c) && nome.size() < L::kNomeMax) nome += c;
    // O corte no tamanho máximo não pode deixar uma letra acentuada pela metade.
    std::size_t inicioLetra = nome.size();
    while (inicioLetra > 0 && (static_cast<unsigned char>(nome[inicioLetra - 1]) & 0xC0) == 0x80) --inicioLetra;
    if (inicioLetra > 0 && static_cast<unsigned char>(nome[inicioLetra - 1]) >= 0xC0) {
        const unsigned char lider = static_cast<unsigned char>(nome[inicioLetra - 1]);
        const std::size_t tamanho = lider >= 0xF0 ? 4 : lider >= 0xE0 ? 3 : 2;
        if (nome.size() - (inicioLetra - 1) < tamanho) nome.resize(inicioLetra - 1);
    }
    // Sem espaços nas pontas; nome vazio volta ao padrão.
    const auto inicio = nome.find_first_not_of(' ');
    nome = inicio == std::string::npos ? "" : nome.substr(inicio, nome.find_last_not_of(' ') - inicio + 1);
    p.nome = nome.empty() ? p0.nome : nome;
    return p;
}

std::string PerfilCalibracao::paraTexto() const {
    const PerfilCalibracao p = limitado();
    std::ostringstream saida;
    saida.imbue(std::locale::classic());
    saida << kCabecalho << ' ' << kVersaoFormato << '\n';
    saida << "nome=" << p.nome << '\n';
    saida << "mascara_ligada=" << (p.mascaraLigada ? 1 : 0) << '\n';
    saida << std::setprecision(6);
    for (const auto& c : kCamposOlho) saida << c.chave << '=' << (p.*(c.olho)).*(c.membro) << '\n';
    for (const auto& c : kCampos) saida << c.chave << '=' << p.*(c.membro) << '\n';
    return saida.str();
}

PerfilCalibracao PerfilCalibracao::deTexto(const std::string& texto, bool* ok) {
    PerfilCalibracao p;
    std::istringstream entrada(texto);
    std::string linha;
    std::getline(entrada, linha);
    if (!linha.empty() && linha.back() == '\r') linha.pop_back();
    const std::string esperado = std::string(kCabecalho) + ' ';
    int versao = 0;
    const bool cabecalhoOk = linha.rfind(esperado, 0) == 0 &&
                             (versao = std::atoi(linha.c_str() + esperado.size())) >= 1;
    if (ok) *ok = cabecalhoOk;
    if (!cabecalhoOk) return p;
    // Versões futuras do formato: lê o que reconhece (chaves novas são ignoradas).

    while (std::getline(entrada, linha)) {
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        const auto igual = linha.find('=');
        if (igual == std::string::npos) continue;
        const std::string chave = linha.substr(0, igual);
        const std::string valor = linha.substr(igual + 1);
        if (chave == "nome") {
            p.nome = valor;
            continue;
        }
        if (chave == "mascara_ligada") {
            if (valor == "1") p.mascaraLigada = true;
            if (valor == "0") p.mascaraLigada = false;
            continue;
        }
        float v = 0;
        if (!lerNumero(valor, &v)) continue;
        for (const auto& c : kCamposOlho)
            if (chave == c.chave) (p.*(c.olho)).*(c.membro) = v;
        for (const auto& c : kCampos)
            if (chave == c.chave) p.*(c.membro) = v;
    }
    return p.limitado();
}

}  // namespace androvr
