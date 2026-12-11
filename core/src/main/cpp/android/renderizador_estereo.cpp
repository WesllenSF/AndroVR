#include "android/renderizador_estereo.h"

#include <android/log.h>

#include <algorithm>
#include <vector>

#include "nucleo/cena_teste.h"

#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, "AndroVR", __VA_ARGS__)

namespace androvr {

namespace {

constexpr const char* kShaderVertices = R"(#version 300 es
layout(location = 0) in vec3 aPosicao;
layout(location = 1) in vec3 aCor;
uniform mat4 uMvp;
out vec3 vCor;
void main() {
    vCor = aCor;
    gl_Position = uMvp * vec4(aPosicao, 1.0);
}
)";

constexpr const char* kShaderPixels = R"(#version 300 es
precision mediump float;
in vec3 vCor;
out vec4 corFinal;
void main() {
    corFinal = vec4(vCor, 1.0);
}
)";

GLuint compilar(GLenum tipo, const char* fonte) {
    GLuint shader = glCreateShader(tipo);
    glShaderSource(shader, 1, &fonte, nullptr);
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

}  // namespace

bool RenderizadorEstereo::criarPrograma() {
    GLuint v = compilar(GL_VERTEX_SHADER, kShaderVertices);
    GLuint p = compilar(GL_FRAGMENT_SHADER, kShaderPixels);
    if (v == 0 || p == 0) return false;
    programa_ = glCreateProgram();
    glAttachShader(programa_, v);
    glAttachShader(programa_, p);
    glLinkProgram(programa_);
    glDeleteShader(v);
    glDeleteShader(p);
    GLint ok = 0;
    glGetProgramiv(programa_, GL_LINK_STATUS, &ok);
    if (!ok) {
        LOG_E("erro ao ligar o programa de shaders");
        glDeleteProgram(programa_);
        programa_ = 0;
        return false;
    }
    uMvp_ = glGetUniformLocation(programa_, "uMvp");
    return true;
}

void RenderizadorEstereo::criarMalhas() {
    const Malha cena = criarCenaTeste();
    enviarMalha(cena.triangulos, &vaoTriangulos_, &vboTriangulos_);
    enviarMalha(cena.linhas, &vaoLinhas_, &vboLinhas_);
    quantTriangulos_ = static_cast<GLsizei>(cena.triangulos.size());
    quantLinhas_ = static_cast<GLsizei>(cena.linhas.size());
}

bool RenderizadorEstereo::criarImagemOlhos(int largura, int altura) {
    if (fbo_ != 0) {
        glDeleteFramebuffers(1, &fbo_);
        glDeleteTextures(1, &corOlhos_);
        glDeleteRenderbuffers(1, &profundidade_);
    }
    glGenTextures(1, &corOlhos_);
    glBindTexture(GL_TEXTURE_2D, corOlhos_);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, largura, altura);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenRenderbuffers(1, &profundidade_);
    glBindRenderbuffer(GL_RENDERBUFFER, profundidade_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, largura, altura);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, corOlhos_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade_);
    const GLenum estado = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        LOG_E("imagem dos olhos incompleta: 0x%x", estado);
        return false;
    }
    return true;
}

bool RenderizadorEstereo::preparar(int larguraTela, int alturaTela) {
    if (programa_ == 0) {
        if (!criarPrograma()) return false;
        criarMalhas();
    }
    if (larguraTela != larguraTela_ || alturaTela != alturaTela_ || fbo_ == 0) {
        // Por enquanto, um pixel da imagem dos olhos por pixel da tela (escala na tarefa 1.5.2).
        larguraOlho_ = larguraTela / 2;
        alturaOlho_ = alturaTela;
        if (!criarImagemOlhos(larguraOlho_ * 2, alturaOlho_)) return false;
        larguraTela_ = larguraTela;
        alturaTela_ = alturaTela;
    }
    return true;
}

void RenderizadorEstereo::desenharOlho(Olho olho, const Mat4& cabecaDoMundo) {
    const int x = olho == Olho::Esquerdo ? 0 : larguraOlho_;
    glViewport(x, 0, larguraOlho_, alturaOlho_);
    const float aspecto = static_cast<float>(larguraOlho_) / static_cast<float>(alturaOlho_);
    // Sem lente ainda: campo de visão vertical de 40° para cima e para baixo (como o
    // Cardboard V1); o horizontal sai do formato do olho. A calibração (fase 1) substitui isto.
    const Mat4 mvp = projecaoOlho(campoPorAspecto(40, aspecto), config_) *
                     visaoOlho(olho, config_, cabecaDoMundo);
    glUniformMatrix4fv(uMvp_, 1, GL_FALSE, mvp.dados());
    glBindVertexArray(vaoTriangulos_);
    glDrawArrays(GL_TRIANGLES, 0, quantTriangulos_);
    glBindVertexArray(vaoLinhas_);
    glDrawArrays(GL_LINES, 0, quantLinhas_);
}

void RenderizadorEstereo::desenhar(const Mat4& cabecaDoMundo) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, larguraOlho_ * 2, alturaOlho_);
    glClearColor(0.05f, 0.08f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUseProgram(programa_);
    desenharOlho(Olho::Esquerdo, cabecaDoMundo);
    desenharOlho(Olho::Direito, cabecaDoMundo);
    glBindVertexArray(0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    // Copia para a tela. A correção da lente (fase 1) vai substituir esta cópia direta.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, larguraOlho_ * 2, alturaOlho_, 0, 0, larguraTela_, alturaTela_,
                      GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool RenderizadorEstereo::capturar(Imagem* saida) {
    if (fbo_ == 0) return false;
    const int largura = larguraOlho_ * 2, altura = alturaOlho_;
    std::vector<uint8_t> pixels(static_cast<size_t>(largura) * altura * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo_);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, largura, altura, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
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
    programa_ = 0;
    vaoTriangulos_ = vboTriangulos_ = vaoLinhas_ = vboLinhas_ = 0;
    fbo_ = corOlhos_ = profundidade_ = 0;
    larguraTela_ = alturaTela_ = 0;
}

}  // namespace androvr
