#include "android/contexto_egl.h"

#include <android/log.h>

#include <cstring>

#include "nucleo/medidor_latencia.h"

#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, "AndroVR", __VA_ARGS__)
#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, "AndroVR", __VA_ARGS__)

namespace androvr {

namespace {
constexpr EGLint kOpenGlEs3Bit = 0x0040;  // EGL_OPENGL_ES3_BIT_KHR
}

bool ContextoEgl::iniciar() {
    if (contexto_ != EGL_NO_CONTEXT) return true;
    display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display_ == EGL_NO_DISPLAY || !eglInitialize(display_, nullptr, nullptr)) {
        LOG_E("eglInitialize falhou: 0x%x", eglGetError());
        return false;
    }
    const EGLint atributos[] = {
        EGL_RENDERABLE_TYPE, kOpenGlEs3Bit,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_NONE};
    EGLint quantidade = 0;
    if (!eglChooseConfig(display_, atributos, &config_, 1, &quantidade) || quantidade < 1) {
        LOG_E("nenhuma configuração EGL com OpenGL ES 3: 0x%x", eglGetError());
        return false;
    }
    const EGLint atributosContexto[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    contexto_ = eglCreateContext(display_, config_, EGL_NO_CONTEXT, atributosContexto);
    if (contexto_ == EGL_NO_CONTEXT) {
        LOG_E("eglCreateContext falhou: 0x%x", eglGetError());
        return false;
    }
    return true;
}

bool ContextoEgl::criarSuperficie(ANativeWindow* janela) {
    destruirSuperficie();
    EGLint formato = 0;
    eglGetConfigAttrib(display_, config_, EGL_NATIVE_VISUAL_ID, &formato);
    ANativeWindow_setBuffersGeometry(janela, 0, 0, formato);
    superficie_ = eglCreateWindowSurface(display_, config_, janela, nullptr);
    if (superficie_ == EGL_NO_SURFACE) {
        LOG_E("eglCreateWindowSurface falhou: 0x%x", eglGetError());
        return false;
    }
    if (!eglMakeCurrent(display_, superficie_, superficie_, contexto_)) {
        LOG_E("eglMakeCurrent falhou: 0x%x", eglGetError());
        destruirSuperficie();
        return false;
    }
    eglSwapInterval(display_, 1);  // sincronizado com a tela
    ligarCarimbos();
    return true;
}

void ContextoEgl::ligarCarimbos() {
    carimbos_ = false;
    const char* extensoes = eglQueryString(display_, EGL_EXTENSIONS);
    if (extensoes == nullptr || std::strstr(extensoes, "EGL_ANDROID_get_frame_timestamps") == nullptr) {
        LOG_I("atraso: o aparelho não informa quando o quadro aparece na tela");
        return;
    }
    proximoId_ = reinterpret_cast<PFNEGLGETNEXTFRAMEIDANDROIDPROC>(
        eglGetProcAddress("eglGetNextFrameIdANDROID"));
    carimbosDoQuadro_ = reinterpret_cast<PFNEGLGETFRAMETIMESTAMPSANDROIDPROC>(
        eglGetProcAddress("eglGetFrameTimestampsANDROID"));
    const auto suportado = reinterpret_cast<PFNEGLGETFRAMETIMESTAMPSUPPORTEDANDROIDPROC>(
        eglGetProcAddress("eglGetFrameTimestampSupportedANDROID"));
    if (proximoId_ == nullptr || carimbosDoQuadro_ == nullptr || suportado == nullptr) return;
    if (!eglSurfaceAttrib(display_, superficie_, EGL_TIMESTAMPS_ANDROID, EGL_TRUE)) return;
    carimbos_ = suportado(display_, superficie_, EGL_DISPLAY_PRESENT_TIME_ANDROID) == EGL_TRUE;
    captura_ = carimbos_ &&
               suportado(display_, superficie_, EGL_COMPOSITION_LATCH_TIME_ANDROID) == EGL_TRUE;
    LOG_I("atraso: %s", carimbos_ ? "medido pelo momento em que o quadro aparece na tela"
                                  : "o aparelho não informa o momento na tela");
}

bool ContextoEgl::proximoQuadro(uint64_t* id) {
    if (!carimbos_) return false;  // sem carimbos não há o que casar com o número
    EGLuint64KHR numero = 0;
    if (!proximoId_(display_, superficie_, &numero)) return false;
    *id = numero;
    return true;
}

int64_t ContextoEgl::momentoNaTela(uint64_t id) {
    return carimbos_ ? carimbo(id, EGL_DISPLAY_PRESENT_TIME_ANDROID) : MedidorLatencia::kInvalido;
}

int64_t ContextoEgl::momentoCaptura(uint64_t id) {
    return captura_ ? carimbo(id, EGL_COMPOSITION_LATCH_TIME_ANDROID) : MedidorLatencia::kInvalido;
}

int64_t ContextoEgl::carimbo(uint64_t id, EGLint qual) {
    const EGLint pedido[] = {qual};
    EGLnsecsANDROID valor = 0;
    // Falha (quadro velho demais, fora do histórico do EGL): nunca vai saber.
    if (!carimbosDoQuadro_(display_, superficie_, id, 1, pedido, &valor)) {
        eglGetError();  // limpa o erro
        return MedidorLatencia::kInvalido;
    }
    if (valor == EGL_TIMESTAMP_PENDING_ANDROID) return MedidorLatencia::kPendente;
    if (valor == EGL_TIMESTAMP_INVALID_ANDROID || valor < 0) return MedidorLatencia::kInvalido;
    return valor;
}

void ContextoEgl::destruirSuperficie() {
    if (superficie_ == EGL_NO_SURFACE) return;
    eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display_, superficie_);
    superficie_ = EGL_NO_SURFACE;
    carimbos_ = false;
    captura_ = false;
}

void ContextoEgl::encerrar() {
    destruirSuperficie();
    if (contexto_ != EGL_NO_CONTEXT) eglDestroyContext(display_, contexto_);
    contexto_ = EGL_NO_CONTEXT;
    if (display_ != EGL_NO_DISPLAY) eglTerminate(display_);
    display_ = EGL_NO_DISPLAY;
}

bool ContextoEgl::trocarBuffers() {
    if (eglSwapBuffers(display_, superficie_)) return true;
    const EGLint erro = eglGetError();
    LOG_E("eglSwapBuffers falhou: 0x%x", erro);
    return !(erro == EGL_BAD_SURFACE || erro == EGL_BAD_NATIVE_WINDOW ||
             erro == EGL_CONTEXT_LOST);
}

int ContextoEgl::largura() const {
    EGLint v = 0;
    eglQuerySurface(display_, superficie_, EGL_WIDTH, &v);
    return v;
}

int ContextoEgl::altura() const {
    EGLint v = 0;
    eglQuerySurface(display_, superficie_, EGL_HEIGHT, &v);
    return v;
}

}  // namespace androvr
