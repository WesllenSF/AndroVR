#pragma once

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <cstdint>
#include <android/native_window.h>

namespace androvr {

/**
 * Contexto OpenGL ES 3.0 via EGL. O contexto sobrevive à troca de superfície (pausar/retomar
 * o app), para não recarregar texturas e shaders a cada vez.
 */
class ContextoEgl {
public:
    ~ContextoEgl() { encerrar(); }

    /** Cria display, configuração e contexto ES 3 (ainda sem superfície). */
    bool iniciar();
    bool criarSuperficie(ANativeWindow* janela);
    void destruirSuperficie();
    void encerrar();

    /** Mostra o quadro; false se a superfície ou o contexto se perderam. */
    bool trocarBuffers();

    bool temSuperficie() const { return superficie_ != EGL_NO_SURFACE; }

    /**
     * O aparelho informa quando cada quadro apareceu na tela (EGL_ANDROID_get_frame_timestamps)?
     * Ligado ao criar a superfície, se houver.
     */
    bool temCarimbos() const { return carimbos_; }
    /** Número do próximo quadro a ser enviado (chamar antes de trocarBuffers). */
    bool proximoQuadro(uint64_t* id);
    /**
     * Quando o quadro [id] apareceu na tela (CLOCK_MONOTONIC, ns), ou MedidorLatencia::kPendente
     * / kInvalido.
     */
    int64_t momentoNaTela(uint64_t id);
    /**
     * Quando o compositor do Android (SurfaceFlinger) pegou o quadro [id] para montar a tela
     * (CLOCK_MONOTONIC, ns), ou kPendente / kInvalido. É a parte do atraso que o app controla:
     * daí até a tela é o compositor (BUG-010).
     */
    int64_t momentoCaptura(uint64_t id);
    bool temCaptura() const { return captura_; }
    int largura() const;
    int altura() const;

private:
    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLConfig config_ = nullptr;
    EGLContext contexto_ = EGL_NO_CONTEXT;
    EGLSurface superficie_ = EGL_NO_SURFACE;

    void ligarCarimbos();
    bool carimbos_ = false;
    bool captura_ = false;
    int64_t carimbo(uint64_t id, EGLint qual);
    PFNEGLGETNEXTFRAMEIDANDROIDPROC proximoId_ = nullptr;
    PFNEGLGETFRAMETIMESTAMPSANDROIDPROC carimbosDoQuadro_ = nullptr;
};

}  // namespace androvr
