#pragma once

#include <GLES3/gl3.h>

#include "nucleo/camera_estereo.h"
#include "nucleo/imagem.h"
#include "nucleo/malha_distorcao.h"
#include "nucleo/matematica.h"
#include "nucleo/modo_estereo.h"

namespace androvr {

/**
 * Desenha a cena para os dois olhos numa imagem fora da tela e copia para a tela.
 * - Sequencial: um olho de cada vez, numa imagem com os dois olhos lado a lado.
 * - Multiview: os dois olhos numa passada só, numa imagem de duas camadas (GL_OVR_multiview).
 * Desenhar fora da tela permite, nas próximas tarefas, aplicar a correção da lente, a
 * reprojeção e a resolução ajustável. Tudo roda na linha de renderização, com o contexto ativo.
 */
class RenderizadorEstereo {
public:
    /** Modo pedido; vale a partir do próximo preparar(). */
    void definirModo(ModoEstereo preferencia) { preferencia_ = preferencia; }

    /**
     * Perfil de calibração e correção da curvatura da lente. [ligada] (1.2.2) liga só a
     * curvatura; a IPD, o deslocamento por olho e a máscara do [perfil] (1.2.3) valem sempre.
     * Quando a curvatura, o deslocamento ou a máscara mexem na imagem, a cópia para a tela passa
     * pela malha; [pixelsPorMm] dá o tamanho físico da tela. Vale no próximo preparar().
     */
    void definirCorrecaoLente(bool ligada, float pixelsPorMm, const PerfilCalibracao& perfil);
    bool correcaoAtiva() const { return correcaoAtiva_; }

    /**
     * Mostra o padrão de alinhamento (grade, círculo, cruz e tracinhos na cor de cada olho) como
     * imagem de cada olho, no lugar da cena 3D.
     * Base do assistente de calibração (1.3.1) e dos testes de imagem de referência (1.2.4).
     */
    void definirGrade(bool ligada) { gradePedida_ = ligada; }

    /** Lê a tela inteira como vai aparecer (de cima para baixo). Chamar depois de desenhar. */
    bool capturarTela(Imagem* saida);

    /** Cria (ou recria) shaders, malhas e imagens dos olhos, conforme o tamanho e o modo. */
    bool preparar(int larguraTela, int alturaTela);

    /** Desenha os dois olhos e copia para a tela. [cabecaDoMundo]: pose da cabeça (0.4.5). */
    void desenhar(const Mat4& cabecaDoMundo);

    /** Lê a imagem dos dois olhos lado a lado (de cima para baixo). Chamar depois de desenhar. */
    bool capturar(Imagem* saida);

    /** O contexto EGL foi destruído: os objetos do OpenGL já não existem. */
    void esquecerRecursos();

    ModoEstereo modoAtivo() const { return modoAtivo_; }
    const SuporteMultiview& suporte() const { return suporte_; }

private:
    bool criarProgramas();
    void criarMalhas();
    void apagarImagens();
    bool criarImagemSequencial();
    bool criarImagemMultiview();
    void calcularMvps(const Mat4& cabecaDoMundo, Mat4 mvps[2]) const;
    void desenharCena();
    void copiarParaTela();
    bool criarProgramasCorrecao();
    void criarMalhasCorrecao();
    void apagarMalhasCorrecao();
    void desenharCorrecao();
    void enviarMascara(GLuint programa);
    void enviarGrade();

    ConfigEstereo config_;
    ModoEstereo preferencia_ = ModoEstereo::Automatico;
    ModoEstereo modoAtivo_ = ModoEstereo::Sequencial;
    SuporteMultiview suporte_;
    bool suporteLido_ = false;

    GLuint programaSequencial_ = 0, programaMultiview_ = 0;
    GLint uMvpSequencial_ = -1, uMvpsMultiview_ = -1;
    GLuint vaoTriangulos_ = 0, vboTriangulos_ = 0, vaoLinhas_ = 0, vboLinhas_ = 0;
    GLsizei quantTriangulos_ = 0, quantLinhas_ = 0;

    GLuint fbo_ = 0, fboLeitura_ = 0, cor_ = 0, profundidade_ = 0;
    ModoEstereo modoDasImagens_ = ModoEstereo::Automatico;  // modo com que fbo_ foi criado
    int larguraOlho_ = 0, alturaOlho_ = 0;
    int larguraTela_ = 0, alturaTela_ = 0;

    // Grade de calibração no lugar da cena: enviada uma vez para a imagem dos olhos.
    bool gradePedida_ = false, gradeEnviada_ = false;

    // Correção da lente.
    bool correcaoPedida_ = false, correcaoAtiva_ = false;
    bool composicaoPedida_ = false, composicaoAtiva_ = false;
    float pixelsPorMm_ = 0;
    PerfilCalibracao perfil_;
    bool malhasCorrecaoValidas_ = false;
    GLuint programaCorrecao2d_ = 0, programaCorrecaoCamadas_ = 0;
    GLint uEscalaU2d_ = -1, uDeslocU2d_ = -1, uCamada_ = -1;
    GLuint vaoCorrecao_[2] = {0, 0}, vboCorrecao_[2] = {0, 0}, iboCorrecao_[2] = {0, 0};
    GLsizei indicesCorrecao_[2] = {0, 0};
};

}  // namespace androvr
