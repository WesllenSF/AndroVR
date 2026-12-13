#include "android/renderizador_estereo.h"

#include <EGL/egl.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <string>
#include <vector>

#include "nucleo/cena_teste.h"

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
    }
    modoAtivo_ = modoDasImagens_;
    return true;
}

void RenderizadorEstereo::calcularMvps(const Mat4& cabecaDoMundo, Mat4 mvps[2]) const {
    const float aspecto = static_cast<float>(larguraOlho_) / static_cast<float>(alturaOlho_);
    // Sem lente ainda: campo de visão vertical de 40° para cima e para baixo (como o
    // Cardboard V1); o horizontal sai do formato do olho. A calibração (fase 1) substitui isto.
    const Mat4 projecao = projecaoOlho(campoPorAspecto(40, aspecto), config_);
    mvps[0] = projecao * visaoOlho(Olho::Esquerdo, config_, cabecaDoMundo);
    mvps[1] = projecao * visaoOlho(Olho::Direito, config_, cabecaDoMundo);
}

void RenderizadorEstereo::desenharCena() {
    glBindVertexArray(vaoTriangulos_);
    glDrawArrays(GL_TRIANGLES, 0, quantTriangulos_);
    glBindVertexArray(vaoLinhas_);
    glDrawArrays(GL_LINES, 0, quantLinhas_);
    glBindVertexArray(0);
}

void RenderizadorEstereo::desenhar(const Mat4& cabecaDoMundo) {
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

void RenderizadorEstereo::copiarParaTela() {
    // Cópia direta; a correção da lente (fase 1) vai substituir esta etapa.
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

void RenderizadorEstereo::esquecerRecursos() {
    programaSequencial_ = programaMultiview_ = 0;
    vaoTriangulos_ = vboTriangulos_ = vaoLinhas_ = vboLinhas_ = 0;
    fbo_ = fboLeitura_ = cor_ = profundidade_ = 0;
    larguraTela_ = alturaTela_ = 0;
    suporteLido_ = false;
    modoDasImagens_ = ModoEstereo::Automatico;
}

}  // namespace androvr
