#include "android/rastreador_cabeca.h"

#include <android/log.h>

#include <ctime>

#include "cardboard.h"

#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO, "AndroVR", __VA_ARGS__)
#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, "AndroVR", __VA_ARGS__)

namespace androvr {

RastreadorCabeca::~RastreadorCabeca() {
    std::lock_guard trava(mutex_);
    if (rastreador_ != nullptr) CardboardHeadTracker_destroy(rastreador_);
}

void RastreadorCabeca::retomar() {
    std::lock_guard trava(mutex_);
    if (rastreador_ == nullptr && !tentouCriar_) {
        tentouCriar_ = true;
        rastreador_ = CardboardHeadTracker_create();
        if (rastreador_ == nullptr) {
            LOG_E("rastreamento: o Cardboard não criou o rastreador (Cardboard não iniciado?)");
            return;
        }
        LOG_I("rastreamento: 3DoF com o rastreador do Cardboard");
    }
    if (rastreador_ != nullptr && !rodando_) {
        CardboardHeadTracker_resume(rastreador_);
        rodando_ = true;
    }
}

void RastreadorCabeca::pausar() {
    std::lock_guard trava(mutex_);
    if (rastreador_ != nullptr && rodando_) {
        CardboardHeadTracker_pause(rastreador_);
        rodando_ = false;
    }
}

void RastreadorCabeca::recentralizar() {
    std::lock_guard trava(mutex_);
    if (rastreador_ == nullptr) return;
    CardboardHeadTracker_recenter(rastreador_);
    LOG_I("rastreamento: recentralizado");
}

RastreadorCabeca::Pose RastreadorCabeca::pose(int64_t instanteNs) {
    std::lock_guard trava(mutex_);
    Pose p;
    if (rastreador_ == nullptr) return p;
    float posicao[3] = {0, 0, 0};
    float orientacao[4] = {0, 0, 0, 1};
    // A atividade fica em paisagem fixa (rotação de 90°: kLandscapeLeft).
    CardboardHeadTracker_getPose(rastreador_, instanteNs, kLandscapeLeft, posicao, orientacao);
    p.posicao = {posicao[0], posicao[1], posicao[2]};
    p.orientacao = {orientacao[0], orientacao[1], orientacao[2], orientacao[3]};
    p.ativa = true;
    return p;
}

int64_t RastreadorCabeca::agoraNs() {
    timespec t{};
    clock_gettime(CLOCK_BOOTTIME, &t);
    return static_cast<int64_t>(t.tv_sec) * 1000000000LL + t.tv_nsec;
}

}  // namespace androvr
