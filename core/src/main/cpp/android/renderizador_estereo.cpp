#include "android/renderizador_estereo.h"

#include <EGL/egl.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "nucleo/cena_teste.h"
#include "nucleo/padrao_calibracao.h"

#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, "AndroVR", __VA_ARGS__)
#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, "AndroVR", __VA_ARGS__)

#ifndef GL_MAX_VIEWS_OVR
#define GL_MAX_VIEWS_OVR 0x9631
#endif

namespace androvr {

namespace {

using FuncTexturaMultiview = void (*)(GLenum, GLenum, GLuint, GLint, GLint, GLsizei);
FuncTexturaMultiview glFramebufferTextureMultiviewOVR_ = nullptr;

constexpr const char* kVerticesSequencial = R"(#version 300 es
layout(location = 0) in vec3 aPosicao;
layout(location = 1) in vec3 aCor;
uniform mat4 uMvp;
out vec3 vCor;
void main() {
    vCor = aCor;
    gl_Position = uMvp * vec4(aPosicao, 1.0);
}
)";

// Multiview: o mesmo desenho vai para as duas camadas; gl_ViewID_OVR diz qual olho é.
constexpr const char* kVerticesMultiview = R"(
layout(num_views = 2) in;
layout(location = 0) in vec3 aPosicao;
layout(location = 1) in vec3 aCor;
uniform mat4 uMvps[2];
out vec3 vCor;
void main() {
    vCor = aCor;
    gl_Position = uMvps[gl_ViewID_OVR] * vec4(aPosicao, 1.0);
}
)";

constexpr const char* kPixels = R"(#version 300 es
precision mediump float;
in vec3 vCor;
out vec4 corFinal;
void main() {
    corFinal = vec4(vCor, 1.0);
}
)";

// Correção da lente: cada vértice da malha leva um ponto da imagem do olho a um ponto da tela.
// vUvOlho: posição na imagem do próprio olho (0 a 1), para a máscara das bordas.
constexpr const char* kVerticesCorrecao = R"(#version 300 es
layout(location = 0) in vec2 aPosicao;
layout(location = 1) in vec2 aUv;
uniform float uEscalaU;
uniform float uDeslocU;
out vec2 vUv;
out vec2 vUvOlho;
void main() {
    vUv = vec2(aUv.x * uEscalaU + uDeslocU, aUv.y);
    vUvOlho = aUv;
    gl_Position = vec4(aPosicao, 0.0, 1.0);
}
)";

// Máscara das bordas (1.2.3): a mesma conta de visibilidadeMascara() no núcleo. uTanImagem é a
// tangente da borda da imagem (horizontal, vertical); uTanCampo, a do campo de visão.
// Em highp: com a suavidade perto de zero, o mediump arredonda os dois limites para o mesmo valor.
constexpr const char* kFuncaoMascara = R"(
uniform highp float uMascaraLigada;
uniform highp vec2 uTanImagem;
uniform highp float uTanCampo;
uniform highp float uMascaraRaio;
uniform highp float uMascaraSuavidade;
in highp vec2 vUvOlho;
float visibilidade() {
    if (uMascaraLigada < 0.5) return 1.0;
    highp float r = length((vUvOlho * 2.0 - 1.0) * uTanImagem) / uTanCampo;
    return 1.0 - smoothstep(uMascaraRaio - uMascaraSuavidade, uMascaraRaio, r);
}
)";

constexpr const char* kPixelsCorrecao2d = R"(
uniform sampler2D uImagem;
in vec2 vUv;
out vec4 corFinal;
void main() {
    corFinal = vec4(texture(uImagem, vUv).rgb * visibilidade(), 1.0);
}
)";

constexpr const char* kPixelsCorrecaoCamadas = R"(
precision mediump sampler2DArray;
uniform sampler2DArray uImagem;
uniform float uCamada;
in vec2 vUv;
out vec4 corFinal;
void main() {
    corFinal = vec4(texture(uImagem, vec3(vUv, uCamada)).rgb * visibilidade(), 1.0);
}
)";

std::string pixelsCorrecao(const char* corpo) {
    return std::string("#version 300 es\nprecision mediump float;\n") + kFuncaoMascara + corpo;
}

GLuint compilar(GLenum tipo, const std::string& fonte) {
    GLuint shader = glCreateShader(tipo);
    const char* texto = fonte.c_str();
    glShaderSource(shader, 1, &texto, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        LOG_E("erro ao compilar shader: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint ligar(const std::string& vertices, const std::string& pixels) {
    GLuint v = compilar(GL_VERTEX_SHADER, vertices);
    GLuint p = compilar(GL_FRAGMENT_SHADER, pixels);
    if (v == 0 || p == 0) {
        if (v) glDeleteShader(v);
        if (p) glDeleteShader(p);
        return 0;
    }
    GLuint programa = glCreateProgram();
    glAttachShader(programa, v);
    glAttachShader(programa, p);
    glLinkProgram(programa);
    glDeleteShader(v);
    glDeleteShader(p);
    GLint ok = 0;
    glGetProgramiv(programa, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(programa, sizeof(log), nullptr, log);
        LOG_E("erro ao ligar programa: %s", log);
        glDeleteProgram(programa);
        return 0;
    }
    return programa;
}

void enviarMalha(const std::vector<Vertice>& vertices, GLuint* vao, GLuint* vbo) {
    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertice)),
                 vertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice),
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glBindVertexArray(0);
}

void configurarTextura(GLenum alvo) {
    glTexParameteri(alvo, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(alvo, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(alvo, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(alvo, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

}  // namespace

bool RenderizadorEstereo::criarProgramas() {
    programaSequencial_ = ligar(kVerticesSequencial, kPixels);
    if (programaSequencial_ == 0) return false;
    uMvpSequencial_ = glGetUniformLocation(programaSequencial_, "uMvp");

    if (suporte_.disponivel()) {
        // multiview2 permite usar gl_ViewID_OVR livremente; o multiview simples só na posição,
        // que é o nosso caso.
        const std::string extensao = suporte_.multiview2 ? "GL_OVR_multiview2" : "GL_OVR_multiview";
        const std::string fonte =
            "#version 300 es\n#extension " + extensao + " : require\n" + kVerticesMultiview;
        programaMultiview_ = ligar(fonte, kPixels);
        if (programaMultiview_ == 0) {
            LOG_E("shader multiview falhou; usando só o modo sequencial");
            suporte_ = SuporteMultiview{};
        } else {
            uMvpsMultiview_ = glGetUniformLocation(programaMultiview_, "uMvps");
        }
    }
    return true;
}

void RenderizadorEstereo::definirCorrecaoLente(bool ligada, float pixelsPorMm, const PerfilCalibracao& perfil) {
    // Sem a densidade da tela não há como converter mm: fica na cópia direta.
    const bool curvatura = ligada && pixelsPorMm > 0;
    const bool composicao = pixelsPorMm > 0 && (curvatura || perfilMexeNaTela(perfil));
    if (curvatura != correcaoPedida_ || composicao != composicaoPedida_ || pixelsPorMm != pixelsPorMm_ ||
        !(perfil == perfil_)) {
        malhasCorrecaoValidas_ = false;
    }
    correcaoPedida_ = curvatura;
    composicaoPedida_ = composicao;
    pixelsPorMm_ = pixelsPorMm;
    perfil_ = perfil;
}

bool RenderizadorEstereo::criarProgramasCorrecao() {
    if (programaCorrecao2d_ == 0) {
        programaCorrecao2d_ = ligar(kVerticesCorrecao, pixelsCorrecao(kPixelsCorrecao2d));
        if (programaCorrecao2d_ == 0) return false;
        uEscalaU2d_ = glGetUniformLocation(programaCorrecao2d_, "uEscalaU");
        uDeslocU2d_ = glGetUniformLocation(programaCorrecao2d_, "uDeslocU");
    }
    if (programaCorrecaoCamadas_ == 0) {
        programaCorrecaoCamadas_ = ligar(kVerticesCorrecao, pixelsCorrecao(kPixelsCorrecaoCamadas));
        if (programaCorrecaoCamadas_ == 0) return false;
        uCamada_ = glGetUniformLocation(programaCorrecaoCamadas_, "uCamada");
        glUseProgram(programaCorrecaoCamadas_);
        glUniform1f(glGetUniformLocation(programaCorrecaoCamadas_, "uEscalaU"), 1.0f);
        glUniform1f(glGetUniformLocation(programaCorrecaoCamadas_, "uDeslocU"), 0.0f);
        glUseProgram(0);
    }
    return true;
}

void RenderizadorEstereo::apagarMalhasCorrecao() {
    for (int olho = 0; olho < 2; ++olho) {
        if (vaoCorrecao_[olho] != 0) glDeleteVertexArrays(1, &vaoCorrecao_[olho]);
        if (vboCorrecao_[olho] != 0) glDeleteBuffers(1, &vboCorrecao_[olho]);
        if (iboCorrecao_[olho] != 0) glDeleteBuffers(1, &iboCorrecao_[olho]);
        vaoCorrecao_[olho] = vboCorrecao_[olho] = iboCorrecao_[olho] = 0;
        indicesCorrecao_[olho] = 0;
    }
}

void RenderizadorEstereo::enviarMascara(GLuint programa) {
    const float aspecto = static_cast<float>(larguraOlho_) / static_cast<float>(alturaOlho_);
    const CampoDeVisao campo = campoPorAspecto(perfil_.campoVisaoGraus, aspecto);
    constexpr float kRad = 3.14159265358979f / 180.0f;
    glUseProgram(programa);
    glUniform1f(glGetUniformLocation(programa, "uMascaraLigada"), perfil_.mascaraLigada ? 1.0f : 0.0f);
    glUniform2f(glGetUniformLocation(programa, "uTanImagem"), std::tan(campo.direita * kRad),
                std::tan(campo.cima * kRad));
    glUniform1f(glGetUniformLocation(programa, "uTanCampo"), std::tan(perfil_.campoVisaoGraus * kRad));
    glUniform1f(glGetUniformLocation(programa, "uMascaraRaio"), perfil_.mascaraRaio);
    glUniform1f(glGetUniformLocation(programa, "uMascaraSuavidade"), std::max(perfil_.mascaraSuavidade, 1e-4f));
    glUseProgram(0);
}

void RenderizadorEstereo::criarMalhasCorrecao() {
    apagarMalhasCorrecao();
    const TelaFisica tela{larguraTela_ / pixelsPorMm_, alturaTela_ / pixelsPorMm_};
    const float aspecto = static_cast<float>(larguraOlho_) / static_cast<float>(alturaOlho_);
    const CampoDeVisao campo = campoPorAspecto(perfil_.campoVisaoGraus, aspecto);
    enviarMascara(programaCorrecao2d_);
    enviarMascara(programaCorrecaoCamadas_);
    for (int olho = 0; olho < 2; ++olho) {
        const MalhaDistorcao m =
            gerarMalhaDistorcao(perfil_, tela, campo, static_cast<Olho>(olho), 40, correcaoPedida_);
        // Intercala posição (x, y) e coordenada (u, v) por vértice.
        std::vector<float> dados;
        dados.reserve(m.posicoes.size() * 2);
        for (size_t i = 0; i < m.posicoes.size(); i += 2) {
            dados.insert(dados.end(), {m.posicoes[i], m.posicoes[i + 1], m.coordenadas[i], m.coordenadas[i + 1]});
        }
        glGenVertexArrays(1, &vaoCorrecao_[olho]);
        glGenBuffers(1, &vboCorrecao_[olho]);
        glGenBuffers(1, &iboCorrecao_[olho]);
        glBindVertexArray(vaoCorrecao_[olho]);
        glBindBuffer(GL_ARRAY_BUFFER, vboCorrecao_[olho]);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(dados.size() * sizeof(float)), dados.data(),
                     GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                              reinterpret_cast<const void*>(2 * sizeof(float)));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboCorrecao_[olho]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(m.indices.size() * sizeof(uint16_t)),
                     m.indices.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);
        indicesCorrecao_[olho] = static_cast<GLsizei>(m.indices.size());
    }
    LOG_I("cópia para a tela pelo perfil: curvatura %s, máscara %s, tela %.1f x %.1f mm, k1 %.3f k2 %.3f",
          correcaoPedida_ ? "ligada" : "desligada", perfil_.mascaraLigada ? "ligada" : "desligada",
          tela.larguraMm, tela.alturaMm, perfil_.k1, perfil_.k2);
}

void RenderizadorEstereo::criarMalhas() {
    const Malha cena = criarCenaTeste();
    enviarMalha(cena.triangulos, &vaoTriangulos_, &vboTriangulos_);
    enviarMalha(cena.linhas, &vaoLinhas_, &vboLinhas_);
    quantTriangulos_ = static_cast<GLsizei>(cena.triangulos.size());
    quantLinhas_ = static_cast<GLsizei>(cena.linhas.size());
}

void RenderizadorEstereo::apagarImagens() {
    if (fbo_ != 0) glDeleteFramebuffers(1, &fbo_);
    if (fboLeitura_ != 0) glDeleteFramebuffers(1, &fboLeitura_);
    if (cor_ != 0) glDeleteTextures(1, &cor_);
    if (profundidade_ != 0) glDeleteTextures(1, &profundidade_);
    fbo_ = fboLeitura_ = cor_ = profundidade_ = 0;
    gradeEnviada_ = false;
}

bool RenderizadorEstereo::criarImagemSequencial() {
    // Uma textura com os dois olhos lado a lado (cor) e a profundidade do mesmo tamanho.
    const int largura = larguraOlho_ * 2, altura = alturaOlho_;
    glGenTextures(1, &cor_);
    glBindTexture(GL_TEXTURE_2D, cor_);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, largura, altura);
    configurarTextura(GL_TEXTURE_2D);
    glGenTextures(1, &profundidade_);
    glBindTexture(GL_TEXTURE_2D, profundidade_);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH_COMPONENT24, largura, altura);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cor_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, profundidade_, 0);
    const GLenum estado = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        LOG_E("imagem dos olhos (sequencial) incompleta: 0x%x", estado);
        return false;
    }
    return true;
}

bool RenderizadorEstereo::criarImagemMultiview() {
    // Uma textura de duas camadas (uma por olho), cor e profundidade.
    glGenTextures(1, &cor_);
    glBindTexture(GL_TEXTURE_2D_ARRAY, cor_);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_RGBA8, larguraOlho_, alturaOlho_, 2);
    configurarTextura(GL_TEXTURE_2D_ARRAY);
    glGenTextures(1, &profundidade_);
    glBindTexture(GL_TEXTURE_2D_ARRAY, profundidade_);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_DEPTH_COMPONENT24, larguraOlho_, alturaOlho_, 2);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo_);
    glFramebufferTextureMultiviewOVR_(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, cor_, 0, 0, 2);
    glFramebufferTextureMultiviewOVR_(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, profundidade_, 0, 0, 2);
    const GLenum estado = glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glGenFramebuffers(1, &fboLeitura_);  // para ler uma camada de cada vez
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        LOG_E("imagem dos olhos (multiview) incompleta: 0x%x", estado);
        return false;
    }
    return true;
}

bool RenderizadorEstereo::preparar(int larguraTela, int alturaTela) {
    if (!suporteLido_) {
        suporte_ = lerSuporteMultiview(reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS)));
        if (suporte_.multiview || suporte_.multiview2) {
            glGetIntegerv(GL_MAX_VIEWS_OVR, &suporte_.maxVisoes);
            glFramebufferTextureMultiviewOVR_ = reinterpret_cast<FuncTexturaMultiview>(
                eglGetProcAddress("glFramebufferTextureMultiviewOVR"));
            if (glFramebufferTextureMultiviewOVR_ == nullptr) suporte_ = SuporteMultiview{};
        }
        LOG_I("multiview: %s (multiview=%d multiview2=%d visões=%d)",
              suporte_.disponivel() ? "disponível" : "indisponível", suporte_.multiview,
              suporte_.multiview2, suporte_.maxVisoes);
        suporteLido_ = true;
    }
    if (programaSequencial_ == 0) {
        if (!criarProgramas()) return false;
        criarMalhas();
    }

    const ModoEstereo modo = escolherModo(preferencia_, suporte_);
    if (larguraTela != larguraTela_ || alturaTela != alturaTela_ || fbo_ == 0 ||
        modo != modoDasImagens_) {
        apagarImagens();
        // Por enquanto, um pixel da imagem dos olhos por pixel da tela (escala na tarefa 1.5.2).
        larguraOlho_ = larguraTela / 2;
        alturaOlho_ = alturaTela;
        bool ok = modo == ModoEstereo::Multiview ? criarImagemMultiview() : criarImagemSequencial();
        if (!ok && modo == ModoEstereo::Multiview) {
            LOG_E("multiview falhou neste aparelho; voltando ao sequencial");
            apagarImagens();
            suporte_ = SuporteMultiview{};
            ok = criarImagemSequencial();
        }
        if (!ok) return false;
        modoDasImagens_ = suporte_.disponivel() ? modo : ModoEstereo::Sequencial;
        larguraTela_ = larguraTela;
        alturaTela_ = alturaTela;
        LOG_I("estéreo: modo %s, olho %d x %d", nomeModo(modoDasImagens_), larguraOlho_, alturaOlho_);
        malhasCorrecaoValidas_ = false;
    }
    modoAtivo_ = modoDasImagens_;

    correcaoAtiva_ = composicaoAtiva_ = false;
    if (composicaoPedida_) {
        if (!criarProgramasCorrecao()) {
            LOG_E("shader da correção da lente falhou; sem correção");
            correcaoPedida_ = composicaoPedida_ = false;
        } else {
            if (!malhasCorrecaoValidas_) {
                criarMalhasCorrecao();
                malhasCorrecaoValidas_ = true;
            }
            composicaoAtiva_ = true;
            correcaoAtiva_ = correcaoPedida_;
        }
    }
    return true;
}

void RenderizadorEstereo::calcularMvps(const Mat4& cabecaDoMundo, Mat4 mvps[2]) const {
    const float aspecto = static_cast<float>(larguraOlho_) / static_cast<float>(alturaOlho_);
    // Campo de visão vertical do perfil (padrão 40° para cima e para baixo, como o Cardboard
    // V1); o horizontal sai do formato do olho. A malha da lente usa o mesmo campo.
    ConfigEstereo config = config_;
    config.ipdMetros = perfil_.ipdMm / 1000.0f;  // IPD do perfil (1.2.3)
    const Mat4 projecao = projecaoOlho(campoPorAspecto(perfil_.campoVisaoGraus, aspecto), config);
    mvps[0] = projecao * visaoOlho(Olho::Esquerdo, config, cabecaDoMundo);
    mvps[1] = projecao * visaoOlho(Olho::Direito, config, cabecaDoMundo);
}

void RenderizadorEstereo::desenharCena() {
    glBindVertexArray(vaoTriangulos_);
    glDrawArrays(GL_TRIANGLES, 0, quantTriangulos_);
    glBindVertexArray(vaoLinhas_);
    glDrawArrays(GL_LINES, 0, quantLinhas_);
    glBindVertexArray(0);
}

void RenderizadorEstereo::enviarGrade() {
    // Padrão de alinhamento de cada olho. A Imagem é de cima para baixo; a textura do OpenGL,
    // de baixo para cima.
    const size_t linha = static_cast<size_t>(larguraOlho_) * 4;
    std::vector<uint8_t> pixels(linha * alturaOlho_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int olho = 0; olho < 2; ++olho) {
        const Imagem padrao = gerarPadraoAlinhamento(larguraOlho_, alturaOlho_, static_cast<Olho>(olho));
        for (int y = 0; y < alturaOlho_; ++y) {
            std::copy_n(padrao.dados().data() + (alturaOlho_ - 1 - y) * linha, linha, pixels.data() + y * linha);
        }
        if (modoAtivo_ == ModoEstereo::Multiview) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, cor_);
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, olho, larguraOlho_, alturaOlho_, 1, GL_RGBA,
                            GL_UNSIGNED_BYTE, pixels.data());
        } else {
            glBindTexture(GL_TEXTURE_2D, cor_);
            glTexSubImage2D(GL_TEXTURE_2D, 0, olho * larguraOlho_, 0, larguraOlho_, alturaOlho_, GL_RGBA,
                            GL_UNSIGNED_BYTE, pixels.data());
        }
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    gradeEnviada_ = true;
}

void RenderizadorEstereo::desenhar(const Mat4& cabecaDoMundo) {
    if (gradePedida_) {
        // A grade não depende da cabeça: fica parada na imagem dos olhos até a cena voltar.
        if (!gradeEnviada_) enviarGrade();
        copiarParaTela();
        return;
    }
    gradeEnviada_ = false;  // a cena vai sobrescrever a imagem dos olhos

    Mat4 mvps[2];
    calcularMvps(cabecaDoMundo, mvps);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glClearColor(0.05f, 0.08f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    if (modoAtivo_ == ModoEstereo::Multiview) {
        glViewport(0, 0, larguraOlho_, alturaOlho_);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);  // limpa as duas camadas
        glUseProgram(programaMultiview_);
        float matrizes[32];
        std::copy_n(mvps[0].dados(), 16, matrizes);
        std::copy_n(mvps[1].dados(), 16, matrizes + 16);
        glUniformMatrix4fv(uMvpsMultiview_, 2, GL_FALSE, matrizes);
        desenharCena();
    } else {
        glViewport(0, 0, larguraOlho_ * 2, alturaOlho_);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(programaSequencial_);
        for (int olho = 0; olho < 2; ++olho) {
            glViewport(olho * larguraOlho_, 0, larguraOlho_, alturaOlho_);
            glUniformMatrix4fv(uMvpSequencial_, 1, GL_FALSE, mvps[olho].dados());
            desenharCena();
        }
    }
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    copiarParaTela();
}

void RenderizadorEstereo::desenharCorrecao() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, larguraTela_, alturaTela_);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);  // cada olho fica na sua metade da tela
    glActiveTexture(GL_TEXTURE0);
    const bool camadas = modoAtivo_ == ModoEstereo::Multiview;
    glUseProgram(camadas ? programaCorrecaoCamadas_ : programaCorrecao2d_);
    glBindTexture(camadas ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D, cor_);
    for (int olho = 0; olho < 2; ++olho) {
        glScissor(olho * larguraTela_ / 2, 0, larguraTela_ / 2, alturaTela_);
        if (camadas) {
            glUniform1f(uCamada_, static_cast<float>(olho));
        } else {
            glUniform1f(uEscalaU2d_, 0.5f);
            glUniform1f(uDeslocU2d_, 0.5f * static_cast<float>(olho));
        }
        glBindVertexArray(vaoCorrecao_[olho]);
        glDrawElements(GL_TRIANGLE_STRIP, indicesCorrecao_[olho], GL_UNSIGNED_SHORT, nullptr);
    }
    glBindVertexArray(0);
    glDisable(GL_SCISSOR_TEST);
}

void RenderizadorEstereo::copiarParaTela() {
    if (composicaoAtiva_) {
        desenharCorrecao();
        return;
    }
    // Cópia direta, sem correção da lente.
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    if (modoAtivo_ == ModoEstereo::Multiview) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fboLeitura_);
        for (int olho = 0; olho < 2; ++olho) {
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, cor_, 0, olho);
            const int x0 = olho * larguraTela_ / 2, x1 = (olho + 1) * larguraTela_ / 2;
            glBlitFramebuffer(0, 0, larguraOlho_, alturaOlho_, x0, 0, x1, alturaTela_,
                              GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }
    } else {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_);
        glBlitFramebuffer(0, 0, larguraOlho_ * 2, alturaOlho_, 0, 0, larguraTela_, alturaTela_,
                          GL_COLOR_BUFFER_BIT, GL_LINEAR);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool RenderizadorEstereo::capturar(Imagem* saida) {
    if (fbo_ == 0) return false;
    const int largura = larguraOlho_ * 2, altura = alturaOlho_;
    std::vector<uint8_t> pixels(static_cast<size_t>(largura) * altura * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, largura);  // cada olho vai para a sua metade
    if (modoAtivo_ == ModoEstereo::Multiview) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fboLeitura_);
        for (int olho = 0; olho < 2; ++olho) {
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, cor_, 0, olho);
            glReadPixels(0, 0, larguraOlho_, alturaOlho_, GL_RGBA, GL_UNSIGNED_BYTE,
                         pixels.data() + static_cast<size_t>(olho) * larguraOlho_ * 4);
        }
    } else {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_);
        glReadPixels(0, 0, largura, altura, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    // O OpenGL lê de baixo para cima; a Imagem guarda de cima para baixo.
    std::vector<uint8_t> invertida(pixels.size());
    const size_t linha = static_cast<size_t>(largura) * 4;
    for (int y = 0; y < altura; ++y) {
        std::copy_n(pixels.data() + (altura - 1 - y) * linha, linha, invertida.data() + y * linha);
    }
    *saida = Imagem::deRgba(largura, altura, invertida.data());
    return true;
}

bool RenderizadorEstereo::capturarTela(Imagem* saida) {
    if (larguraTela_ <= 0 || alturaTela_ <= 0) return false;
    const int largura = larguraTela_, altura = alturaTela_;
    std::vector<uint8_t> pixels(static_cast<size_t>(largura) * altura * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, largura, altura, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    std::vector<uint8_t> invertida(pixels.size());
    const size_t linha = static_cast<size_t>(largura) * 4;
    for (int y = 0; y < altura; ++y) {
        std::copy_n(pixels.data() + (altura - 1 - y) * linha, linha, invertida.data() + y * linha);
    }
    *saida = Imagem::deRgba(largura, altura, invertida.data());
    return true;
}

void RenderizadorEstereo::esquecerRecursos() {
    programaSequencial_ = programaMultiview_ = 0;
    vaoTriangulos_ = vboTriangulos_ = vaoLinhas_ = vboLinhas_ = 0;
    fbo_ = fboLeitura_ = cor_ = profundidade_ = 0;
    larguraTela_ = alturaTela_ = 0;
    programaCorrecao2d_ = programaCorrecaoCamadas_ = 0;
    for (int olho = 0; olho < 2; ++olho) vaoCorrecao_[olho] = vboCorrecao_[olho] = iboCorrecao_[olho] = 0;
    malhasCorrecaoValidas_ = false;
    correcaoAtiva_ = composicaoAtiva_ = false;
    gradeEnviada_ = false;
    suporteLido_ = false;
    modoDasImagens_ = ModoEstereo::Automatico;
}

}  // namespace androvr
