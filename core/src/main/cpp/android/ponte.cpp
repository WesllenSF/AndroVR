// Ponte JNI entre o Kotlin (com.androvr.core.Nucleo) e o núcleo C++.
#include <jni.h>

#include <cstdio>

#include "cardboard.h"
#include "nucleo/compositor_software.h"
#include "nucleo/imagem.h"
#include "nucleo/perfil_calibracao.h"
#include "nucleo/padrao_calibracao.h"
#include "nucleo/versao.h"

namespace {
JavaVM* gVm = nullptr;
}  // namespace

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* /* reservado */) {
    gVm = vm;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_androvr_core_Nucleo_versao(JNIEnv* env, jobject /* este */) {
    return env->NewStringUTF(androvr::versaoNucleo());
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Nucleo_iniciarCardboard(JNIEnv* /* env */, jobject /* este */,
                                             jobject atividade) {
    Cardboard_initializeAndroid(gVm, atividade);
}

// Teste de integração (tarefa 0.2.6): calcula o campo de visão do olho esquerdo de um
// óculos Cardboard V1 numa tela do tamanho informado. Retorna "esq,dir,baixo,cima" em graus.
extern "C" JNIEXPORT jstring JNICALL
Java_com_androvr_core_Nucleo_testeCardboard(JNIEnv* env, jobject /* este */, jint largura,
                                           jint altura) {
    uint8_t* parametros = nullptr;
    int tamanho = 0;
    CardboardQrCode_getCardboardV1DeviceParams(&parametros, &tamanho);
    if (parametros == nullptr || tamanho == 0) {
        return env->NewStringUTF("erro: sem parâmetros do Cardboard V1");
    }
    CardboardLensDistortion* distorcao =
        CardboardLensDistortion_create(parametros, tamanho, largura, altura);
    if (distorcao == nullptr) {
        return env->NewStringUTF("erro: CardboardLensDistortion_create falhou");
    }
    float fov[4] = {0, 0, 0, 0};
    CardboardLensDistortion_getFieldOfView(distorcao, kLeft, fov);
    CardboardLensDistortion_destroy(distorcao);

    constexpr float kGraus = 57.29578f;
    char texto[96];
    std::snprintf(texto, sizeof(texto), "%.1f,%.1f,%.1f,%.1f", fov[0] * kGraus,
                  fov[1] * kGraus, fov[2] * kGraus, fov[3] * kGraus);
    return env->NewStringUTF(texto);
}

// Grade de calibração (tarefa 1.3.1) em bytes RGBA, linhas de cima para baixo.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_androvr_core_Nucleo_gerarGradeCalibracao(JNIEnv* env, jobject /* este */, jint largura,
                                                 jint altura) {
    const androvr::Imagem grade = androvr::gerarGradeCalibracao(largura, altura);
    const auto tamanho = static_cast<jsize>(grade.dados().size());
    jbyteArray resultado = env->NewByteArray(tamanho);
    env->SetByteArrayRegion(resultado, 0, tamanho,
                            reinterpret_cast<const jbyte*>(grade.dados().data()));
    return resultado;
}

// Padrão de alinhamento de um olho (0 = esquerdo, 1 = direito), RGBA de cima para baixo.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_androvr_core_Nucleo_gerarPadraoAlinhamento(JNIEnv* env, jobject /* este */, jint largura,
                                                   jint altura, jint olho) {
    const androvr::Imagem padrao = androvr::gerarPadraoAlinhamento(
        largura, altura, olho == 1 ? androvr::Olho::Direito : androvr::Olho::Esquerdo);
    const auto tamanho = static_cast<jsize>(padrao.dados().size());
    jbyteArray resultado = env->NewByteArray(tamanho);
    env->SetByteArrayRegion(resultado, 0, tamanho,
                            reinterpret_cast<const jbyte*>(padrao.dados().data()));
    return resultado;
}

// Compara duas imagens RGBA do mesmo tamanho (testes de imagem de referência no celular).
// Retorna [pixelsDiferentes, maiorDiferenca].
extern "C" JNIEXPORT jintArray JNICALL
Java_com_androvr_core_Nucleo_compararImagens(JNIEnv* env, jobject /* este */,
                                            jbyteArray esperada, jbyteArray obtida,
                                            jint largura, jint altura, jint toleranciaCanal) {
    const auto tamanho = static_cast<jsize>(largura) * altura * 4;
    if (env->GetArrayLength(esperada) != tamanho || env->GetArrayLength(obtida) != tamanho) {
        return nullptr;
    }
    jbyte* e = env->GetByteArrayElements(esperada, nullptr);
    jbyte* o = env->GetByteArrayElements(obtida, nullptr);
    const auto imgE = androvr::Imagem::deRgba(largura, altura, reinterpret_cast<uint8_t*>(e));
    const auto imgO = androvr::Imagem::deRgba(largura, altura, reinterpret_cast<uint8_t*>(o));
    env->ReleaseByteArrayElements(esperada, e, JNI_ABORT);
    env->ReleaseByteArrayElements(obtida, o, JNI_ABORT);

    const auto r = androvr::comparar(imgE, imgO, {.porCanal = toleranciaCanal});
    const jint valores[2] = {r.pixelsDiferentes, r.maiorDiferenca};
    jintArray resultado = env->NewIntArray(2);
    env->SetIntArrayRegion(resultado, 0, 2, valores);
    return resultado;
}

// Compositor por software (1.2.4): leva a imagem dos olhos lado a lado (RGBA, de cima para baixo)
// para uma tela de [larguraTela] x [alturaTela] como a GPU faz. null se o perfil ou o tamanho
// não servirem.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_androvr_core_Nucleo_comporTela(JNIEnv* env, jobject /* este */, jbyteArray olhos,
                                        jint larguraOlhos, jint alturaOlhos, jstring perfilTexto,
                                        jint larguraTela, jint alturaTela, jfloat pixelsPorMm,
                                        jboolean curvatura) {
    if (env->GetArrayLength(olhos) != static_cast<jsize>(larguraOlhos) * alturaOlhos * 4) return nullptr;
    const char* c = env->GetStringUTFChars(perfilTexto, nullptr);
    bool ok = false;
    const auto perfil = androvr::PerfilCalibracao::deTexto(c ? c : "", &ok);
    if (c) env->ReleaseStringUTFChars(perfilTexto, c);
    if (!ok) return nullptr;
    jbyte* o = env->GetByteArrayElements(olhos, nullptr);
    const auto imagem = androvr::Imagem::deRgba(larguraOlhos, alturaOlhos, reinterpret_cast<uint8_t*>(o));
    env->ReleaseByteArrayElements(olhos, o, JNI_ABORT);
    const auto tela = androvr::comporTela(imagem, perfil.limitado(),
                                          {larguraTela, alturaTela, pixelsPorMm}, curvatura == JNI_TRUE);
    const auto tamanho = static_cast<jsize>(tela.dados().size());
    jbyteArray resultado = env->NewByteArray(tamanho);
    env->SetByteArrayRegion(resultado, 0, tamanho, reinterpret_cast<const jbyte*>(tela.dados().data()));
    return resultado;
}
