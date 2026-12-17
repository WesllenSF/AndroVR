#pragma once

#include <string>

namespace androvr {

/** Ajuste de um olho: quanto a imagem dele se move na tela, em mm (+ = direita / para cima). */
struct AjusteOlho {
    float horizontalMm = 0;
    float verticalMm = 0;

    bool operator==(const AjusteOlho&) const = default;
};

/**
 * Perfil de calibração de uma combinação celular + óculos (tarefa 1.2.1). Medidas físicas em
 * mm e graus, para não depender da resolução da tela nem da escala de renderização. Os valores
 * padrão são os do Cardboard V1, que o app usava antes da calibração; o assistente (1.3) ajusta.
 */
struct PerfilCalibracao {
    /** Nome mostrado ao usuário (ex.: "VRBOX"). Letras (com acento), números, espaço e "-_.()". */
    std::string nome = "Padrão (Cardboard V1)";

    AjusteOlho olhoEsquerdo;
    AjusteOlho olhoDireito;

    /**
     * Distância entre as pupilas do usuário (IPD), em mm: separa as câmeras dos dois olhos.
     * Padrão 64 mm, o valor que o app usava antes do perfil (a imagem padrão não muda).
     */
    float ipdMm = 64.0f;
    /** Distância entre os centros das duas lentes, em mm: separa as imagens na tela. */
    float distanciaLentesMm = 60.0f;
    /** Distância da tela às lentes, em mm (liga o tamanho na tela ao ângulo visto). */
    float distanciaTelaLenteMm = 42.0f;

    /** Curvatura da lente (distorção radial r' = r(1 + k1 r² + k2 r⁴)), tira o "abaloado". */
    float k1 = 0.441f;
    float k2 = 0.156f;

    /** Campo de visão de cada olho, do centro até a borda, em graus (mesmo valor nos 4 lados). */
    float campoVisaoGraus = 40.0f;

    /**
     * Máscara das bordas (desligada por padrão, decisão do usuário; liga na calibração):
     * apaga em círculo o que fica fora da lente. [mascaraRaio] é o tamanho do círculo visível em
     * relação ao campo de visão (1 = até a borda do campo, menor corta mais); [mascaraSuavidade]
     * é a largura da transição para o preto, na mesma escala (0 = corte seco).
     */
    bool mascaraLigada = false;
    float mascaraRaio = 1.0f;
    float mascaraSuavidade = 0.05f;

    /** Deslocamento da câmera traseira em relação ao centro entre os olhos, em mm (fase 2). */
    float cameraHorizontalMm = 0;
    float cameraVerticalMm = 0;

    bool operator==(const PerfilCalibracao&) const = default;

    /** Cópia com cada valor preso aos limites aceitos (e o nome só com caracteres aceitos). */
    PerfilCalibracao limitado() const;

    /**
     * Texto para guardar em arquivo: primeira linha "androvr-perfil 1", depois "chave=valor" por
     * linha, com ponto decimal (independe do idioma do aparelho).
     */
    std::string paraTexto() const;

    /**
     * Lê o texto de [paraTexto]. Chaves desconhecidas e valores ilegíveis são ignorados (ficam no
     * padrão) e tudo é preso aos limites. [ok] fica falso se o cabeçalho não for de um perfil
     * (aí devolve o padrão).
     */
    static PerfilCalibracao deTexto(const std::string& texto, bool* ok = nullptr);
};

/** Falso se o perfil não muda nada na cópia para a tela além da curvatura (sem deslocamento por
 *  olho e sem máscara): aí a cópia direta basta. */
bool perfilMexeNaTela(const PerfilCalibracao& perfil);

/**
 * Quanto um ponto da imagem do olho fica visível com a máscara (1 = todo, 0 = preto).
 * [raioNormalizado]: distância ao centro em tangente ÷ tan(campo de visão). O shader da tela faz
 * a mesma conta.
 */
float visibilidadeMascara(const PerfilCalibracao& perfil, float raioNormalizado);

/** Limites aceitos de cada valor do perfil (os mesmos que o assistente usa). */
struct LimitesPerfil {
    static constexpr float kDeslocamentoMm = 10.0f;    // ± por olho
    static constexpr float kIpdMinMm = 50.0f, kIpdMaxMm = 80.0f;
    static constexpr float kLentesMinMm = 50.0f, kLentesMaxMm = 80.0f;
    static constexpr float kTelaLenteMinMm = 25.0f, kTelaLenteMaxMm = 70.0f;
    static constexpr float kKMin = -0.5f, kKMax = 1.5f;
    static constexpr float kCampoMinGraus = 20.0f, kCampoMaxGraus = 60.0f;
    static constexpr float kMascaraRaioMin = 0.5f, kMascaraRaioMax = 1.5f;
    static constexpr float kMascaraSuavidadeMax = 0.3f;
    static constexpr float kCameraMm = 100.0f;         // ±
    static constexpr std::size_t kNomeMax = 40;  // bytes (UTF-8)
};

}  // namespace androvr
