#pragma once

#include <GLES3/gl3.h>

#include "nucleo/camera_estereo.h"
#include "nucleo/imagem.h"
#include "nucleo/matematica.h"

namespace androvr {

/**
 * Desenha a cena uma vez por olho numa imagem fora da tela (os dois olhos lado a lado) e
 * copia essa imagem para a tela. Desenhar fora da tela permite, nas próximas tarefas,
 * aplicar a correção da lente, a reprojeção e a resolução ajustável.
 * Tudo aqui roda na linha de renderização, com o contexto EGL ativo.
 */
class RenderizadorEstereo {
public:
    /** Cria (ou recria, se o tamanho mudou) shaders, malhas e a imagem dos olhos. */
    bool preparar(int larguraTela, int alturaTela);

    /** Desenha os dois olhos e copia para a tela. [cabecaDoMundo]: pose da cabeça (0.4.5). */
    void desenhar(const Mat4& cabecaDoMundo);

    /** Lê a imagem dos dois olhos (de cima para baixo). Chamar logo depois de desenhar. */
    bool capturar(Imagem* saida);

    /** O contexto EGL foi destruído: os objetos do OpenGL já não existem. */
    void esquecerRecursos();

    ConfigEstereo& config() { return config_; }

private:
    bool criarPrograma();
    void criarMalhas();
    bool criarImagemOlhos(int largura, int altura);
    void desenharOlho(Olho olho, const Mat4& cabecaDoMundo);

    ConfigEstereo config_;
    GLuint programa_ = 0;
    GLint uMvp_ = -1;
    GLuint vaoTriangulos_ = 0, vboTriangulos_ = 0, vaoLinhas_ = 0, vboLinhas_ = 0;
    GLsizei quantTriangulos_ = 0, quantLinhas_ = 0;
    GLuint fbo_ = 0, corOlhos_ = 0, profundidade_ = 0;
    int larguraOlho_ = 0, alturaOlho_ = 0;   // tamanho de um olho na imagem fora da tela
    int larguraTela_ = 0, alturaTela_ = 0;
};

}  // namespace androvr
