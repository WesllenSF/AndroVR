#pragma once

#include <EGL/egl.h>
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
    int largura() const;
    int altura() const;

private:
    EGLDisplay display_ = EGL_NO_DISPLAY;
    EGLConfig config_ = nullptr;
    EGLContext contexto_ = EGL_NO_CONTEXT;
    EGLSurface superficie_ = EGL_NO_SURFACE;
};

}  // namespace androvr
