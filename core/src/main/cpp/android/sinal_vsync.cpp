#include "android/sinal_vsync.h"

#include <android/choreographer.h>
#include <android/log.h>
#include <android/looper.h>
#include <dlfcn.h>

#include <chrono>

#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, "AndroVR", __VA_ARGS__)

namespace androvr {

void SinalVsync::retomar() {
    std::unique_lock trava(mutex_);
    ativo_ = true;
    if (!linha_.joinable()) {
        sair_ = false;
        linha_ = std::thread(&SinalVsync::executar, this);
        return;
    }
    if (looper_ != nullptr) ALooper_wake(looper_);  // a linha volta a pedir os avisos
}

void SinalVsync::pausar() { ativo_ = false; }  // o próximo aviso não pede outro

void SinalVsync::encerrar() {
    {
        std::unique_lock trava(mutex_);
        sair_ = true;
        ativo_ = false;
        if (looper_ != nullptr) ALooper_wake(looper_);
    }
    if (linha_.joinable()) linha_.join();
    aviso_.notify_all();
}

uint64_t SinalVsync::atual() {
    std::unique_lock trava(mutex_);
    return contagem_;
}

uint64_t SinalVsync::esperarDepoisDe(uint64_t ultima, int limiteMs) {
    std::unique_lock trava(mutex_);
    aviso_.wait_for(trava, std::chrono::milliseconds(limiteMs),
                    [&] { return contagem_ > ultima || sair_; });
    return contagem_ > ultima ? contagem_ : ultima;
}

void SinalVsync::executar() {
    ALooper* looper = ALooper_prepare(0);
    ALooper_acquire(looper);
    {
        std::unique_lock trava(mutex_);
        looper_ = looper;
    }
    LOG_I("vsync: desenho no ritmo da tela (Choreographer)");
    while (!sair_) {
        if (ativo_ && !pedidoPendente_) pedirProximo();
        ALooper_pollOnce(-1, nullptr, nullptr, nullptr);  // avisos do Choreographer ou wake
    }
    {
        std::unique_lock trava(mutex_);
        looper_ = nullptr;
    }
    ALooper_release(looper);
}

void SinalVsync::pedirProximo() {
    AChoreographer* coreografo = AChoreographer_getInstance();
    if (coreografo == nullptr) return;
    // A versão de 64 bits só existe a partir do Android 10: procurada na biblioteca do sistema.
    using Pedido64 = void (*)(AChoreographer*, void (*)(int64_t, void*), void*);
    static const auto pedido64 = reinterpret_cast<Pedido64>(
        dlsym(RTLD_DEFAULT, "AChoreographer_postFrameCallback64"));
    pedidoPendente_ = true;
    if (pedido64 != nullptr) {
        pedido64(coreografo, &SinalVsync::aoAtualizar, this);
    } else {
        // Android 8 e 9; o horário (que em 32 bits pode estourar) não é usado aqui.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
        AChoreographer_postFrameCallback(coreografo, &SinalVsync::aoAtualizar32, this);
#pragma clang diagnostic pop
    }
}

void SinalVsync::aoAtualizar(int64_t, void* dados) {
    auto* sinal = static_cast<SinalVsync*>(dados);
    sinal->pedidoPendente_ = false;
    {
        std::unique_lock trava(sinal->mutex_);
        ++sinal->contagem_;
    }
    sinal->aviso_.notify_all();
    if (sinal->ativo_ && !sinal->sair_) sinal->pedirProximo();
}

void SinalVsync::aoAtualizar32(long tempo, void* dados) { aoAtualizar(tempo, dados); }

}  // namespace androvr
