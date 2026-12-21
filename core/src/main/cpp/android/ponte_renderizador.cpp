// Ponte JNI do renderizador (com.androvr.core.Renderizador).
#include <android/native_window_jni.h>
#include <jni.h>

#include "android/laco_renderizacao.h"

using androvr::LacoRenderizacao;

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoSuperficieCriada(JNIEnv* env, jclass, jobject superficie) {
    ANativeWindow* janela = ANativeWindow_fromSurface(env, superficie);
    if (janela == nullptr) return;
    LacoRenderizacao::instancia().superficieCriada(janela);
    ANativeWindow_release(janela);  // o laço guarda a sua própria referência
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoSuperficieDestruida(JNIEnv*, jclass) {
    LacoRenderizacao::instancia().superficieDestruida();
}

extern "C" JNIEXPORT void JNICALL Java_com_androvr_core_Renderizador_nativoPausar(JNIEnv*, jclass) {
    LacoRenderizacao::instancia().pausar();
}

extern "C" JNIEXPORT void JNICALL Java_com_androvr_core_Renderizador_nativoRetomar(JNIEnv*, jclass) {
    LacoRenderizacao::instancia().retomar();
}

extern "C" JNIEXPORT void JNICALL Java_com_androvr_core_Renderizador_nativoEncerrar(JNIEnv*, jclass) {
    LacoRenderizacao::instancia().encerrar();
}

// [versão GL, placa]
extern "C" JNIEXPORT jobjectArray JNICALL
Java_com_androvr_core_Renderizador_nativoInfoTexto(JNIEnv* env, jclass) {
    const auto info = LacoRenderizacao::instancia().info();
    jobjectArray resultado =
        env->NewObjectArray(2, env->FindClass("java/lang/String"), nullptr);
    env->SetObjectArrayElement(resultado, 0, env->NewStringUTF(info.versaoGl.c_str()));
    env->SetObjectArrayElement(resultado, 1, env->NewStringUTF(info.placa.c_str()));
    return resultado;
}

// [glMaior, glMenor, qps, piorQuadroMs, quadros, largura, altura, modoAtivo, multiviewDisponivel,
//  rastreamentoAtivo, orientação x, y, z, w, recentralizações, atrasoMedido, atrasoRecenteMs,
//  previsaoMs, primeiroQuadroMs, capturaRecenteMs, correcaoLenteAtiva]
extern "C" JNIEXPORT jdoubleArray JNICALL
Java_com_androvr_core_Renderizador_nativoInfoNumeros(JNIEnv* env, jclass) {
    const auto i = LacoRenderizacao::instancia().info();
    constexpr jsize kTotal = 21;
    const jdouble valores[kTotal] = {
        static_cast<jdouble>(i.glMaior), static_cast<jdouble>(i.glMenor), i.qps, i.piorQuadroMs,
        static_cast<jdouble>(i.quadros), static_cast<jdouble>(i.largura),
        static_cast<jdouble>(i.altura), static_cast<jdouble>(static_cast<int>(i.modoAtivo)),
        i.multiviewDisponivel ? 1.0 : 0.0, i.rastreamentoAtivo ? 1.0 : 0.0, i.orientacao.x,
        i.orientacao.y, i.orientacao.z, i.orientacao.w, static_cast<jdouble>(i.recentralizacoes),
        i.atrasoMedido ? 1.0 : 0.0, i.atrasoRecenteMs, i.previsaoMs,
        static_cast<jdouble>(i.primeiroQuadroMs), i.capturaRecenteMs,
        i.correcaoLenteAtiva ? 1.0 : 0.0};
    jdoubleArray resultado = env->NewDoubleArray(kTotal);
    env->SetDoubleArrayRegion(resultado, 0, kTotal, valores);
    return resultado;
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoRecentralizar(JNIEnv*, jclass) {
    LacoRenderizacao::instancia().recentralizar();
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoDefinirRastreamento(JNIEnv*, jclass, jboolean ligado) {
    LacoRenderizacao::instancia().definirRastreamento(ligado == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoIniciarMedicao(JNIEnv*, jclass, jdouble hzTela) {
    LacoRenderizacao::instancia().iniciarMedicao(hzTela);
}

// [quadros, segundos, qpsMedio, medianaMs, p99Ms, piorMs, atrasados,
//  atrasoMedido, atraso: amostras, mediaMs, medianaMs, p99Ms, piorMs]
extern "C" JNIEXPORT jdoubleArray JNICALL
Java_com_androvr_core_Renderizador_nativoTerminarMedicao(JNIEnv* env, jclass) {
    const auto m = LacoRenderizacao::instancia().terminarMedicao();
    const auto& r = m.quadros;
    const auto& a = m.atraso;
    constexpr jsize kTotal = 13;
    const jdouble valores[kTotal] = {static_cast<jdouble>(r.quadros), r.segundos, r.qpsMedio,
                                     r.medianaMs, r.p99Ms, r.piorMs,
                                     static_cast<jdouble>(r.atrasados),
                                     m.atrasoMedido ? 1.0 : 0.0, static_cast<jdouble>(a.amostras),
                                     a.mediaMs, a.medianaMs, a.p99Ms, a.piorMs};
    jdoubleArray resultado = env->NewDoubleArray(kTotal);
    env->SetDoubleArrayRegion(resultado, 0, kTotal, valores);
    return resultado;
}

// 0 = automático, 1 = sequencial, 2 = multiview (androvr::ModoEstereo)
extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoDefinirModoEstereo(JNIEnv*, jclass, jint modo) {
    LacoRenderizacao::instancia().definirModoEstereo(static_cast<androvr::ModoEstereo>(modo));
}

// Perfil no texto de PerfilCalibracao::paraTexto(); false se o texto não for de um perfil.
extern "C" JNIEXPORT jboolean JNICALL
Java_com_androvr_core_Renderizador_nativoDefinirPerfil(JNIEnv* env, jclass, jstring texto) {
    const char* c = env->GetStringUTFChars(texto, nullptr);
    bool ok = false;
    const auto perfil = androvr::PerfilCalibracao::deTexto(c ? c : "", &ok);
    if (c) env->ReleaseStringUTFChars(texto, c);
    if (ok) LacoRenderizacao::instancia().definirPerfil(perfil);
    return ok ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoDefinirGrade(JNIEnv*, jclass, jboolean ligada) {
    LacoRenderizacao::instancia().definirGrade(ligada == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_com_androvr_core_Renderizador_nativoDefinirCorrecaoLente(JNIEnv*, jclass, jboolean ligada,
                                                             jfloat pixelsPorMm) {
    LacoRenderizacao::instancia().definirCorrecaoLente(ligada == JNI_TRUE, pixelsPorMm);
}

// Imagem dos dois olhos do próximo quadro: [byte[] RGBA de cima para baixo, int[]{largura, altura}],
// ou null se não chegar a tempo.
extern "C" JNIEXPORT jobjectArray JNICALL
Java_com_androvr_core_Renderizador_nativoCapturarOlhos(JNIEnv* env, jclass, jint limiteMs, jboolean tela) {
    androvr::Imagem imagem(1, 1);
    if (!LacoRenderizacao::instancia().capturarOlhos(limiteMs, &imagem, tela == JNI_TRUE)) return nullptr;
    const auto tamanho = static_cast<jsize>(imagem.dados().size());
    jbyteArray bytes = env->NewByteArray(tamanho);
    env->SetByteArrayRegion(bytes, 0, tamanho, reinterpret_cast<const jbyte*>(imagem.dados().data()));
    const jint dimensoes[2] = {imagem.largura(), imagem.altura()};
    jintArray tam = env->NewIntArray(2);
    env->SetIntArrayRegion(tam, 0, 2, dimensoes);
    jobjectArray resultado = env->NewObjectArray(2, env->FindClass("java/lang/Object"), nullptr);
    env->SetObjectArrayElement(resultado, 0, bytes);
    env->SetObjectArrayElement(resultado, 1, tam);
    return resultado;
}
